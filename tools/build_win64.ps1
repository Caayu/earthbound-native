<#
.SYNOPSIS
    Reproducible Windows x64 configure, build, test, stage, and run helper.

.DESCRIPTION
    Loads an MSVC x64 developer environment (vcvars64.bat), locates vcpkg
    (VCPKG_ROOT, VCPKG_INSTALLATION_ROOT, or Visual Studio's bundled VC\vcpkg),
    runs CMake/Ninja/CTest presets from CMakePresets.json, optionally stages a
    self-contained git-ignored Release bundle with third-party notices and
    SHA256SUMS.txt, and optionally launches earthbound-native.exe.
#>
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Config = 'Release',

    [switch]$SkipConfigure,
    [switch]$SkipBuild,
    [switch]$Test,
    [switch]$Stage,
    [switch]$Run,
    [switch]$WarningsAsErrors,

    [string]$StageDir = '',
    [string[]]$AppArgs = @()
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Invoke-Checked {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string[]]$Arguments = @()
    )
    Write-Host ">> $FilePath $($Arguments -join ' ')"
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed with exit code ${LASTEXITCODE}: $FilePath"
    }
}

function Get-VisualStudioRoots {
    $roots = New-Object System.Collections.Generic.List[string]
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $found = & $vswhere -all -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -sort -property installationPath
        foreach ($line in $found) {
            if (-not [string]::IsNullOrWhiteSpace($line) -and (Test-Path $line)) {
                $roots.Add($line.Trim())
            }
        }
    }
    $vsBase = Join-Path $env:ProgramFiles 'Microsoft Visual Studio'
    if (Test-Path $vsBase) {
        $candidates = Get-ChildItem -Path $vsBase -Directory -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending
        foreach ($ver in $candidates) {
            foreach ($edition in @('Enterprise', 'Professional', 'Community', 'BuildTools', 'Preview')) {
                $cand = Join-Path $ver.FullName $edition
                if ((Test-Path $cand) -and (-not $roots.Contains($cand))) {
                    $roots.Add($cand)
                }
            }
        }
    }
    return $roots
}

function Test-HasMsvcX64 {
    param([Parameter(Mandatory = $true)][string]$VsRoot)
    $vcvars = Join-Path $VsRoot 'VC\Auxiliary\Build\vcvars64.bat'
    if (-not (Test-Path $vcvars)) {
        return $false
    }
    $msvcRoot = Join-Path $VsRoot 'VC\Tools\MSVC'
    if (-not (Test-Path $msvcRoot)) {
        return $false
    }
    $cl = Get-ChildItem -Path $msvcRoot -Filter 'cl.exe' -Recurse -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match 'Hostx64\\x64\\cl\.exe$' } |
        Select-Object -First 1
    return ($null -ne $cl)
}

function Import-MsvcEnvironment {
    param([string[]]$VsRoots)
    if (Get-Command 'cl.exe' -ErrorAction SilentlyContinue) {
        return
    }
    $selected = $null
    foreach ($root in $VsRoots) {
        if (Test-HasMsvcX64 -VsRoot $root) {
            $selected = $root
            break
        }
    }
    if ($null -eq $selected) {
        throw 'MSVC x64 toolset (cl.exe + vcvars64.bat) was not found. Install Visual Studio Desktop development with C++.'
    }
    $vcvars = Join-Path $selected 'VC\Auxiliary\Build\vcvars64.bat'
    Write-Host "Loading MSVC x64 environment from: $vcvars"
    $envLines = cmd.exe /d /c "call `"$vcvars`" >nul 2>&1 && set"
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to initialize MSVC environment via $vcvars"
    }
    foreach ($line in $envLines) {
        $eq = $line.IndexOf('=')
        if ($eq -gt 0) {
            $name = $line.Substring(0, $eq)
            $value = $line.Substring($eq + 1)
            [System.Environment]::SetEnvironmentVariable($name, $value, 'Process')
        }
    }
}

function Resolve-VcpkgRoot {
    param([string[]]$VsRoots)
    $candidates = New-Object System.Collections.Generic.List[string]
    if (-not [string]::IsNullOrWhiteSpace($env:VCPKG_ROOT)) {
        $candidates.Add($env:VCPKG_ROOT)
    }
    if (-not [string]::IsNullOrWhiteSpace($env:VCPKG_INSTALLATION_ROOT)) {
        $candidates.Add($env:VCPKG_INSTALLATION_ROOT)
    }
    foreach ($root in $VsRoots) {
        $candidates.Add((Join-Path $root 'VC\vcpkg'))
    }
    foreach ($extra in @('C:\vcpkg', 'C:\tools\vcpkg', (Join-Path $env:USERPROFILE 'vcpkg'))) {
        $candidates.Add($extra)
    }
    foreach ($cand in $candidates) {
        $tc = Join-Path $cand 'scripts\buildsystems\vcpkg.cmake'
        if (Test-Path $tc) {
            return $cand
        }
    }
    throw 'vcpkg was not found. Set VCPKG_ROOT or install Visual Studio vcpkg package manager.'
}

function Write-Sha256Manifest {
    param([Parameter(Mandatory = $true)][string]$RootDir)
    $resolvedRoot = (Resolve-Path $RootDir).Path.TrimEnd('\')
    $files = Get-ChildItem -Path $resolvedRoot -File -Recurse |
        Where-Object { $_.Name -ne 'SHA256SUMS.txt' } |
        Sort-Object FullName
    $lines = New-Object System.Collections.Generic.List[string]
    foreach ($file in $files) {
        $hash = (Get-FileHash -Path $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
        $rel = $file.FullName.Substring($resolvedRoot.Length + 1).Replace('\', '/')
        $lines.Add("$hash  $rel")
    }
    $content = ($lines -join "`n") + "`n"
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText((Join-Path $resolvedRoot 'SHA256SUMS.txt'), $content, $utf8NoBom)
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$preset = if ($Config -eq 'Debug') { 'win64-debug' } else { 'win64-release' }
$buildDir = Join-Path $repoRoot "build\$preset"
$builtExe = Join-Path $buildDir 'src\app\earthbound-native.exe'

if ([string]::IsNullOrWhiteSpace($StageDir)) {
    $StageDir = Join-Path $repoRoot ("dist\win64-" + $Config.ToLowerInvariant())
}

Push-Location $repoRoot
try {
    $vsRoots = @(Get-VisualStudioRoots)

    if (-not $SkipConfigure -or -not $SkipBuild -or $Test) {
        Import-MsvcEnvironment -VsRoots $vsRoots
        $vcpkgRoot = Resolve-VcpkgRoot -VsRoots $vsRoots
        $env:VCPKG_ROOT = $vcpkgRoot
        if ([string]::IsNullOrWhiteSpace($env:VCPKG_DOWNLOADS)) {
            $downloads = Join-Path $env:LOCALAPPDATA 'vcpkg\downloads'
            New-Item -ItemType Directory -Path $downloads -Force | Out-Null
            $env:VCPKG_DOWNLOADS = $downloads
        }
        Write-Host "Using VCPKG_ROOT: $vcpkgRoot"
    }

    if (-not $SkipConfigure) {
        $cfgArgs = @('--preset', $preset)
        if ($WarningsAsErrors) {
            $cfgArgs += '-DEBN_WARNINGS_AS_ERRORS=ON'
        } else {
            $cfgArgs += '-DEBN_WARNINGS_AS_ERRORS=OFF'
        }
        Invoke-Checked -FilePath 'cmake' -Arguments $cfgArgs
    }

    if (-not $SkipBuild) {
        Invoke-Checked -FilePath 'cmake' -Arguments @('--build', '--preset', $preset)
    }

    if ($Test) {
        Invoke-Checked -FilePath 'ctest' -Arguments @('--preset', $preset, '--output-on-failure')
    }

    $exeToRun = $builtExe
    if ($Stage) {
        if (-not (Test-Path $builtExe)) {
            throw "Built executable not found at $builtExe. Run without -SkipBuild first."
        }
        $sdlDll = Join-Path (Split-Path $builtExe -Parent) 'SDL3.dll'
        if (-not (Test-Path $sdlDll)) {
            throw "SDL3.dll not found next to $builtExe."
        }
        $sdlCopyright = Join-Path $buildDir 'vcpkg_installed\x64-windows\share\sdl3\copyright'
        if (-not (Test-Path $sdlCopyright)) {
            throw "SDL3 copyright notice not found at $sdlCopyright."
        }
        $lakeLicense = Join-Path $buildDir 'src\snes\lakesnes\LICENSE.txt'
        if (-not (Test-Path -LiteralPath $lakeLicense -PathType Leaf)) {
            throw "LakeSnes license not found at $lakeLicense."
        }

        if (Test-Path $StageDir) {
            Remove-Item -Path $StageDir -Recurse -Force
        }
        $licensesDir = Join-Path $StageDir 'licenses'
        New-Item -ItemType Directory -Path $licensesDir -Force | Out-Null

        Copy-Item -Path $builtExe -Destination (Join-Path $StageDir 'earthbound-native.exe') -Force
        Copy-Item -Path $sdlDll -Destination (Join-Path $StageDir 'SDL3.dll') -Force
        Copy-Item -Path (Join-Path $repoRoot 'LICENSE') -Destination (Join-Path $StageDir 'LICENSE') -Force
        Copy-Item -Path (Join-Path $repoRoot 'THIRD_PARTY_NOTICES.md') -Destination (Join-Path $StageDir 'THIRD_PARTY_NOTICES.md') -Force
        Copy-Item -Path $sdlCopyright -Destination (Join-Path $licensesDir 'sdl3-copyright.txt') -Force
        Copy-Item -LiteralPath $lakeLicense -Destination (Join-Path $licensesDir 'lakesnes.txt') -Force
        Copy-Item -LiteralPath (Join-Path $repoRoot 'docs\PLAY.md') -Destination (Join-Path $StageDir 'PLAY.md') -Force

        Write-Sha256Manifest -RootDir $StageDir
        $stagedExe = (Resolve-Path (Join-Path $StageDir 'earthbound-native.exe')).Path
        $exeToRun = $stagedExe
        Write-Host "Staged bundle: $(Resolve-Path $StageDir)"
        Write-Host "Executable:    $stagedExe"
    }

    if ($Run) {
        if (-not (Test-Path $exeToRun)) {
            $fallback = Join-Path $StageDir 'earthbound-native.exe'
            if (Test-Path $fallback) {
                $exeToRun = $fallback
            } else {
                throw "Executable not found at $exeToRun."
            }
        }
        Invoke-Checked -FilePath $exeToRun -Arguments $AppArgs
    }
} finally {
    Pop-Location
}
