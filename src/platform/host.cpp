#include "platform/host.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <array>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

namespace ebn {
namespace {

std::atomic<int> g_sdl_video_refs{0};

struct WindowDeleter {
    void operator()(SDL_Window* ptr) const noexcept {
        if (ptr != nullptr) {
            if ((SDL_GetWindowFlags(ptr) & SDL_WINDOW_FULLSCREEN) != 0) {
                (void)SDL_SetWindowFullscreen(ptr, false);
            }
            SDL_DestroyWindow(ptr);
        }
    }
};

struct RendererDeleter {
    void operator()(SDL_Renderer* ptr) const noexcept {
        if (ptr != nullptr) {
            SDL_DestroyRenderer(ptr);
        }
    }
};

struct TextureDeleter {
    void operator()(SDL_Texture* ptr) const noexcept {
        if (ptr != nullptr) {
            SDL_DestroyTexture(ptr);
        }
    }
};

struct SurfaceDeleter {
    void operator()(SDL_Surface* ptr) const noexcept {
        if (ptr != nullptr) {
            SDL_DestroySurface(ptr);
        }
    }
};

using WindowPtr = std::unique_ptr<SDL_Window, WindowDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, RendererDeleter>;
using TexturePtr = std::unique_ptr<SDL_Texture, TextureDeleter>;
using SurfacePtr = std::unique_ptr<SDL_Surface, SurfaceDeleter>;

class RenderTargetGuard {
public:
    explicit RenderTargetGuard(SDL_Renderer* renderer) noexcept
        : renderer_(renderer), previous_(SDL_GetRenderTarget(renderer)) {}
    ~RenderTargetGuard() {
        if (renderer_ != nullptr) {
            (void)SDL_SetRenderTarget(renderer_, previous_);
        }
    }

    RenderTargetGuard(const RenderTargetGuard&) = delete;
    RenderTargetGuard& operator=(const RenderTargetGuard&) = delete;

private:
    SDL_Renderer* renderer_{nullptr};
    SDL_Texture* previous_{nullptr};
};

class SdlVideoGuard {
public:
    SdlVideoGuard() noexcept = default;
    ~SdlVideoGuard() { release(); }

    SdlVideoGuard(const SdlVideoGuard&) = delete;
    SdlVideoGuard& operator=(const SdlVideoGuard&) = delete;

    SdlVideoGuard(SdlVideoGuard&& other) noexcept : active_(other.active_) {
        other.active_ = false;
    }

    SdlVideoGuard& operator=(SdlVideoGuard&& other) noexcept {
        if (this != &other) {
            release();
            active_ = other.active_;
            other.active_ = false;
        }
        return *this;
    }

    bool init(std::string* error_out) {
        if (active_) {
            return true;
        }
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
            if (error_out != nullptr) {
                *error_out = std::string("SDL_InitSubSystem(SDL_INIT_VIDEO) failed: ") + SDL_GetError();
            }
            return false;
        }
        g_sdl_video_refs.fetch_add(1, std::memory_order_acq_rel);
        active_ = true;
        return true;
    }

    void release() noexcept {
        if (!active_) {
            return;
        }
        active_ = false;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        if (g_sdl_video_refs.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            SDL_Quit();
        }
    }

private:
    bool active_{false};
};

std::string path_to_utf8(const std::filesystem::path& path) {
    const std::u8string u8 = path.u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
}

void set_error(std::string* out, std::string msg) {
    if (out != nullptr) {
        *out = std::move(msg);
    }
}

TexturePtr create_streaming_texture(
    SDL_Renderer* renderer,
    Size2i size,
    bool alpha_blend,
    std::string* error_out) {
    TexturePtr tex(SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        size.width,
        size.height));
    if (!tex) {
        set_error(error_out, std::string("SDL_CreateTexture failed: ") + SDL_GetError());
        return nullptr;
    }
    SDL_SetTextureScaleMode(tex.get(), SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(tex.get(), alpha_blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    return tex;
}

}  // namespace

struct WindowHost::Impl {
    // Destruction order: textures -> renderer -> window -> SDL video subsystem guard.
    SdlVideoGuard video_guard{};
    WindowPtr window{};
    RendererPtr renderer{};
    TexturePtr fb_texture{};
    TexturePtr hud_texture{};
    std::unique_ptr<SDL_Gamepad, decltype(&SDL_CloseGamepad)> pad{nullptr, SDL_CloseGamepad};
    std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> audio{nullptr, SDL_DestroyAudioStream};

    Size2i fb_size{};
    Size2i hud_size{};
    Size2i window_size{};
    Size2i drawable_size{};
    Size2i saved_windowed_size{};
    Size2i fullscreen_size{};
    float requested_refresh_hz{0.0f};
    WindowMode mode{WindowMode::Windowed};
    int vsync_interval{0};
    std::int32_t max_texture_size{0};

    bool key_left{false};
    bool key_right{false};
    bool key_up{false};
    bool key_down{false};
    std::optional<Point2f> pointer_logical{};

    std::string renderer_name{"N/A"};
    std::string video_driver{"N/A"};

    void refresh_sizes() noexcept {
        if (!window) {
            return;
        }
        int lw = 0;
        int lh = 0;
        if (SDL_GetWindowSize(window.get(), &lw, &lh)) {
            window_size = Size2i{lw, lh};
        }
        int pw = 0;
        int ph = 0;
        if (renderer && SDL_GetCurrentRenderOutputSize(renderer.get(), &pw, &ph) && pw > 0 && ph > 0) {
            drawable_size = Size2i{pw, ph};
        } else if (SDL_GetWindowSizeInPixels(window.get(), &pw, &ph)) {
            drawable_size = Size2i{pw, ph};
        }
        if (mode == WindowMode::Windowed && window_size.is_valid()) {
            saved_windowed_size = window_size;
        }
    }

    bool draw_scene_and_hud(
        const Framebuffer& fb,
        const ViewportLayout& layout,
        const Framebuffer* hud_fb,
        Size2i target_size) const {
        if (fb.size() != fb_size || fb.pixels().empty() ||
            !SDL_UpdateTexture(fb_texture.get(), nullptr, fb.pixels().data(), fb.pitch_bytes())) {
            return false;
        }

        SDL_SetRenderDrawColor(renderer.get(), 6, 8, 12, 255);
        SDL_RenderClear(renderer.get());

        if (!layout.dest.is_empty()) {
            const SDL_FRect dst{
                static_cast<float>(layout.dest.x),
                static_cast<float>(layout.dest.y),
                static_cast<float>(layout.dest.width),
                static_cast<float>(layout.dest.height),
            };
            if (!SDL_RenderTexture(renderer.get(), fb_texture.get(), nullptr, &dst)) {
                return false;
            }
        }

        if (hud_fb != nullptr && hud_texture && hud_fb->size() == hud_size) {
            SDL_UpdateTexture(
                hud_texture.get(),
                nullptr,
                hud_fb->pixels().data(),
                hud_fb->pitch_bytes());

            std::int32_t hud_scale = std::clamp(target_size.height / 720, 1, 6);
            while (hud_scale > 1 &&
                   (hud_size.width * hud_scale + 16 > target_size.width ||
                    hud_size.height * hud_scale + 16 > target_size.height)) {
                --hud_scale;
            }
            if (layout.dest.x >= hud_size.width + 8) {
                while (hud_scale > 1 && hud_size.width * hud_scale + 8 * hud_scale > layout.dest.x) {
                    --hud_scale;
                }
            }
            const std::int32_t margin = 4 * hud_scale;
            const SDL_FRect hud_dst{
                static_cast<float>(margin),
                static_cast<float>(margin),
                static_cast<float>(hud_size.width * hud_scale),
                static_cast<float>(hud_size.height * hud_scale),
            };
            SDL_RenderTexture(renderer.get(), hud_texture.get(), nullptr, &hud_dst);
        }
        return true;
    }

    bool save_target_bmp(const std::filesystem::path& path, std::string* error_out) const {
        if (!renderer) {
            set_error(error_out, "Renderer is not initialized.");
            return false;
        }
        std::error_code ec;
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path(), ec);
            if (ec) {
                set_error(error_out, "Failed to create capture directory: " + ec.message());
                return false;
            }
        }
        SurfacePtr surface(SDL_RenderReadPixels(renderer.get(), nullptr));
        if (!surface) {
            set_error(error_out, std::string("SDL_RenderReadPixels failed: ") + SDL_GetError());
            return false;
        }
        const std::string utf8 = path_to_utf8(path);
        if (!SDL_SaveBMP(surface.get(), utf8.c_str())) {
            set_error(error_out, std::string("SDL_SaveBMP failed: ") + SDL_GetError());
            return false;
        }
        return true;
    }
};

WindowHost::WindowHost(std::unique_ptr<Impl> impl) noexcept : impl_(std::move(impl)) {}
WindowHost::~WindowHost() = default;
WindowHost::WindowHost(WindowHost&&) noexcept = default;
WindowHost& WindowHost::operator=(WindowHost&&) noexcept = default;

std::unique_ptr<WindowHost> WindowHost::create(const HostConfig& config, std::string* error_out) {
    if (!config.window_size.is_valid()) {
        set_error(error_out, "Invalid initial window size.");
        return nullptr;
    }
    if (!config.framebuffer_size.is_valid() || !config.hud_size.is_valid()) {
        set_error(error_out, "Invalid framebuffer or HUD texture size.");
        return nullptr;
    }

    auto impl = std::make_unique<Impl>();
    if (!impl->video_guard.init(error_out)) {
        return nullptr;
    }

    if (const char* drv = SDL_GetCurrentVideoDriver(); drv != nullptr) {
        impl->video_driver = drv;
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (config.start_hidden) {
        flags |= SDL_WINDOW_HIDDEN;
    }

    impl->window.reset(SDL_CreateWindow(
        config.title.c_str(),
        config.window_size.width,
        config.window_size.height,
        flags));
    if (!impl->window) {
        set_error(error_out, std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        return nullptr;
    }

    if (config.min_window_size.is_valid()) {
        SDL_SetWindowMinimumSize(
            impl->window.get(),
            config.min_window_size.width,
            config.min_window_size.height);
    }

    impl->renderer.reset(SDL_CreateRenderer(impl->window.get(), nullptr));
    if (!impl->renderer) {
        set_error(error_out, std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
        return nullptr;
    }

    if (const char* rname = SDL_GetRendererName(impl->renderer.get()); rname != nullptr) {
        impl->renderer_name = rname;
    }

    const SDL_PropertiesID props = SDL_GetRendererProperties(impl->renderer.get());
    if (props != 0) {
        const Sint64 max_tex =
            SDL_GetNumberProperty(props, SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 0);
        if (max_tex > 0 && max_tex <= std::numeric_limits<std::int32_t>::max()) {
            impl->max_texture_size = static_cast<std::int32_t>(max_tex);
        }
    }

    impl->fb_size = config.framebuffer_size;
    impl->hud_size = config.hud_size;
    impl->fullscreen_size = config.fullscreen_size;
    impl->requested_refresh_hz = config.refresh_hz;

    impl->fb_texture = create_streaming_texture(impl->renderer.get(), impl->fb_size, false, error_out);
    if (!impl->fb_texture) {
        return nullptr;
    }
    impl->hud_texture = create_streaming_texture(impl->renderer.get(), impl->hud_size, true, error_out);
    if (!impl->hud_texture) {
        return nullptr;
    }

    impl->saved_windowed_size = config.window_size;
    impl->refresh_sizes();

    std::unique_ptr<WindowHost> host(new WindowHost(std::move(impl)));
    (void)host->set_vsync_interval(config.vsync_interval);
    if (config.mode != WindowMode::Windowed) {
        (void)host->set_window_mode(config.mode);
    }
    return host;
}

bool WindowHost::set_vsync_interval(int interval) {
    if (!impl_ || !impl_->renderer) {
        return false;
    }
    bool ok = SDL_SetRenderVSync(impl_->renderer.get(), interval);
    if (!ok && interval == SDL_RENDERER_VSYNC_ADAPTIVE) {
        ok = SDL_SetRenderVSync(impl_->renderer.get(), 1);
    }
    int actual = 0;
    if (SDL_GetRenderVSync(impl_->renderer.get(), &actual)) {
        impl_->vsync_interval = actual;
    } else if (ok) {
        impl_->vsync_interval = interval;
    } else {
        impl_->vsync_interval = 0;
    }
    return ok && (impl_->vsync_interval == interval);
}

std::filesystem::path WindowHost::choose_cartridge() {
    SdlVideoGuard video;
    std::string error;
    if (!video.init(&error)) {
        throw std::runtime_error(error);
    }
    struct Selection {
        std::atomic<bool> ready{};
        std::string path;
        std::string failure;
    } result;
    static constexpr SDL_DialogFileFilter types[] = {{"SNES cartridge", "sfc;smc"}};
    SDL_ShowOpenFileDialog([](void* data, const char* const* files, int) {
        auto& selection = *static_cast<Selection*>(data);
        if (!files) {
            selection.failure = SDL_GetError();
        } else if (files[0]) {
            selection.path = files[0];
        }
        selection.ready.store(true, std::memory_order_release);
    }, &result, nullptr, types, 1, nullptr, false);
    while (!result.ready.load(std::memory_order_acquire)) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    if (!result.failure.empty()) {
        throw std::runtime_error(result.failure);
    }
    return std::filesystem::path(std::u8string(result.path.begin(), result.path.end()));
}

void WindowHost::show_error(const char* message) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SNES Runtime", message, nullptr);
}

bool WindowHost::start_player_io(int sample_rate) {
    // SDL sends a device-added event for each already connected controller.
    (void)SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        return false;
    }
    const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, sample_rate};
    impl_->audio.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr));
    if (!impl_->audio || !SDL_ResumeAudioStreamDevice(impl_->audio.get())) {
        impl_->audio.reset();
        return false;
    }
    return true;
}

std::uint16_t WindowHost::joypad() const noexcept {
    constexpr std::array keys{
        SDL_SCANCODE_Z, SDL_SCANCODE_A, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_RETURN,
        SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_X, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_C};
    constexpr std::array buttons{
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_BACK,
        SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN,
        SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER};
    const bool* state = SDL_GetKeyboardState(nullptr);
    const bool alt = (SDL_GetModState() & SDL_KMOD_ALT) != 0;
    std::uint16_t mask = 0;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if ((state[keys[i]] && !(alt && keys[i] == SDL_SCANCODE_RETURN)) ||
            (impl_->pad && SDL_GetGamepadButton(impl_->pad.get(), buttons[i]))) {
            mask |= static_cast<std::uint16_t>(1U << i);
        }
    }
    return mask;
}

void WindowHost::queue_audio(std::span<const std::int16_t> samples) {
    // Bound latency during stalls or if the audio device stops draining.
    if (impl_->audio && SDL_GetAudioStreamQueued(impl_->audio.get()) < 19200) {
        SDL_PutAudioStreamData(impl_->audio.get(), samples.data(), static_cast<int>(samples.size_bytes()));
    }
}

void WindowHost::clear_audio() {
    if (impl_->audio) {
        SDL_ClearAudioStream(impl_->audio.get());
    }
}

HostEvents WindowHost::poll_events() {
    HostEvents out{};
    if (!impl_ || !impl_->window) {
        out.quit_requested = true;
        return out;
    }

    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_GAMEPAD_ADDED:
                if (!impl_->pad) {
                    impl_->pad.reset(SDL_OpenGamepad(event.gdevice.which));
                }
                break;
            case SDL_EVENT_GAMEPAD_REMOVED:
                if (impl_->pad && SDL_GetGamepadID(impl_->pad.get()) == event.gdevice.which) {
                    impl_->pad.reset();
                }
                break;
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                out.quit_requested = true;
                break;

            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
            case SDL_EVENT_WINDOW_MAXIMIZED:
            case SDL_EVENT_WINDOW_RESTORED:
            case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
                impl_->refresh_sizes();
                out.resized = true;
                break;

            case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
                impl_->mode = WindowMode::Windowed;
                impl_->refresh_sizes();
                out.resized = true;
                break;

            case SDL_EVENT_MOUSE_MOTION:
                impl_->pointer_logical = Point2f{
                    static_cast<double>(event.motion.x),
                    static_cast<double>(event.motion.y),
                };
                break;

            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                impl_->pointer_logical.reset();
                break;

            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP: {
                const bool down = (event.type == SDL_EVENT_KEY_DOWN);
                const bool fresh_press = down && !event.key.repeat;
                const SDL_Keycode key = event.key.key;
                const bool alt = (event.key.mod & SDL_KMOD_ALT) != 0;

                switch (key) {
                    case SDLK_LEFT:
                    case SDLK_A:
                        impl_->key_left = down;
                        break;
                    case SDLK_RIGHT:
                    case SDLK_D:
                        impl_->key_right = down;
                        break;
                    case SDLK_UP:
                    case SDLK_W:
                        impl_->key_up = down;
                        break;
                    case SDLK_DOWN:
                    case SDLK_S:
                        impl_->key_down = down;
                        break;
                    default:
                        break;
                }

                if (fresh_press) {
                    switch (key) {
                        case SDLK_F1:
                            out.toggle_hud = true;
                            break;
                        case SDLK_F2:
                            out.toggle_aspect = true;
                            break;
                        case SDLK_F3:
                            out.toggle_vsync = true;
                            break;
                        case SDLK_F10:
                            out.cycle_mode = true;
                            break;
                        case SDLK_F11:
                            out.toggle_borderless = true;
                            break;
                        case SDLK_F12:
                            out.capture_requested = true;
                            break;
                        case SDLK_RETURN:
                        case SDLK_KP_ENTER:
                            if (alt) {
                                out.toggle_fullscreen = true;
                            }
                            break;
                        case SDLK_TAB:
                            out.demo.toggle_scene_pressed = true;
                            break;
                        case SDLK_P:
                        case SDLK_SPACE:
                            out.demo.pause_pressed = true;
                            break;
                        case SDLK_R:
                            out.demo.reset_pressed = true;
                            break;
                        case SDLK_Q:
                            out.quit_requested = true;
                            break;
                        case SDLK_ESCAPE:
                            out.escape_pressed = true;
                            break;
                        default:
                            break;
                    }
                }
                break;
            }

            default:
                break;
        }
    }

    out.demo.left = impl_->key_left;
    out.demo.right = impl_->key_right;
    out.demo.up = impl_->key_up;
    out.demo.down = impl_->key_down;
    return out;
}

bool WindowHost::set_window_mode(WindowMode mode) {
    if (!impl_ || !impl_->window) {
        return false;
    }
    if (impl_->mode == mode) {
        impl_->refresh_sizes();
        return true;
    }

    if (impl_->mode == WindowMode::Windowed && impl_->window_size.is_valid()) {
        impl_->saved_windowed_size = impl_->window_size;
    }

    bool ok = false;
    switch (mode) {
        case WindowMode::Windowed:
            ok = SDL_SetWindowFullscreen(impl_->window.get(), false);
            if (ok) {
                SDL_SetWindowBordered(impl_->window.get(), true);
                if (impl_->saved_windowed_size.is_valid()) {
                    SDL_SetWindowSize(
                        impl_->window.get(),
                        impl_->saved_windowed_size.width,
                        impl_->saved_windowed_size.height);
                }
                impl_->mode = WindowMode::Windowed;
            }
            break;

        case WindowMode::Borderless:
            if (SDL_SetWindowFullscreenMode(impl_->window.get(), nullptr) &&
                SDL_SetWindowFullscreen(impl_->window.get(), true)) {
                impl_->mode = WindowMode::Borderless;
                ok = true;
            }
            break;

        case WindowMode::ExclusiveFullscreen: {
            const SDL_DisplayID display_id = SDL_GetDisplayForWindow(impl_->window.get());
            SDL_DisplayMode closest{};
            const SDL_DisplayMode* chosen = nullptr;
            if (display_id != 0 &&
                (impl_->fullscreen_size.is_valid() || impl_->requested_refresh_hz > 0.0f)) {
                const SDL_DisplayMode* desktop = SDL_GetDesktopDisplayMode(display_id);
                const int req_w = impl_->fullscreen_size.is_valid()
                                      ? impl_->fullscreen_size.width
                                      : (desktop != nullptr ? desktop->w : impl_->saved_windowed_size.width);
                const int req_h = impl_->fullscreen_size.is_valid()
                                      ? impl_->fullscreen_size.height
                                      : (desktop != nullptr ? desktop->h : impl_->saved_windowed_size.height);
                if (SDL_GetClosestFullscreenDisplayMode(
                        display_id, req_w, req_h, impl_->requested_refresh_hz, false, &closest)) {
                    chosen = &closest;
                }
            }
            if (chosen == nullptr && display_id != 0) {
                chosen = SDL_GetDesktopDisplayMode(display_id);
            }
            if (chosen != nullptr &&
                SDL_SetWindowFullscreenMode(impl_->window.get(), chosen) &&
                SDL_SetWindowFullscreen(impl_->window.get(), true)) {
                impl_->mode = WindowMode::ExclusiveFullscreen;
                ok = true;
            }
            break;
        }
    }

    SDL_PumpEvents();
    impl_->refresh_sizes();
    return ok;
}

bool WindowHost::resize(Size2i logical_size) {
    if (!impl_ || !impl_->window || !logical_size.is_valid()) {
        return false;
    }
    if (impl_->mode != WindowMode::Windowed) {
        return false;
    }
    if (!SDL_SetWindowSize(impl_->window.get(), logical_size.width, logical_size.height)) {
        return false;
    }
    SDL_PumpEvents();
    impl_->refresh_sizes();
    return true;
}

bool WindowHost::present(
    const Framebuffer& fb,
    const ViewportLayout& layout,
    const Framebuffer* hud_fb,
    const std::filesystem::path* capture_bmp_path,
    std::string* capture_error_out) {
    if (!impl_ || !impl_->renderer || !impl_->fb_texture) {
        return false;
    }

    // A cartridge can change the number of visible lines on any frame.
    if (fb.size() != impl_->fb_size) {
        auto replacement = create_streaming_texture(impl_->renderer.get(), fb.size(), false, capture_error_out);
        if (!replacement) {
            return false;
        }
        impl_->fb_texture = std::move(replacement);
        impl_->fb_size = fb.size();
    }
    if (!impl_->draw_scene_and_hud(fb, layout, hud_fb, impl_->drawable_size)) {
        return false;
    }

    bool capture_ok = true;
    if (capture_bmp_path != nullptr) {
        capture_ok = impl_->save_target_bmp(*capture_bmp_path, capture_error_out);
    }

    return SDL_RenderPresent(impl_->renderer.get()) && capture_ok;
}

bool WindowHost::render_offscreen_bmp(
    Size2i target_size,
    const Framebuffer& fb,
    const ViewportLayout& layout,
    const Framebuffer* hud_fb,
    const std::filesystem::path& capture_bmp_path,
    std::string* error_out) {
    if (!impl_ || !impl_->renderer || !impl_->fb_texture) {
        set_error(error_out, "Host renderer is not initialized.");
        return false;
    }
    if (!target_size.is_valid()) {
        set_error(error_out, "Invalid offscreen target size.");
        return false;
    }
    if (impl_->max_texture_size > 0 &&
        (target_size.width > impl_->max_texture_size ||
         target_size.height > impl_->max_texture_size)) {
        set_error(
            error_out,
            "Offscreen target exceeds renderer max_texture_size (" +
                std::to_string(impl_->max_texture_size) + ").");
        return false;
    }

    TexturePtr target(SDL_CreateTexture(
        impl_->renderer.get(),
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_TARGET,
        target_size.width,
        target_size.height));
    if (!target) {
        set_error(error_out, std::string("SDL_CreateTexture(TARGET) failed: ") + SDL_GetError());
        return false;
    }
    SDL_SetTextureScaleMode(target.get(), SDL_SCALEMODE_NEAREST);

    RenderTargetGuard guard(impl_->renderer.get());
    if (!SDL_SetRenderTarget(impl_->renderer.get(), target.get())) {
        set_error(error_out, std::string("SDL_SetRenderTarget failed: ") + SDL_GetError());
        return false;
    }

    if (!impl_->draw_scene_and_hud(fb, layout, hud_fb, target_size)) {
        return false;
    }
    return impl_->save_target_bmp(capture_bmp_path, error_out);
}

Size2i WindowHost::window_size() const noexcept {
    return impl_ ? impl_->window_size : Size2i{};
}

Size2i WindowHost::drawable_size() const noexcept {
    return impl_ ? impl_->drawable_size : Size2i{};
}

WindowMode WindowHost::window_mode() const noexcept {
    return impl_ ? impl_->mode : WindowMode::Windowed;
}

int WindowHost::vsync_interval() const noexcept {
    return impl_ ? impl_->vsync_interval : 0;
}

float WindowHost::display_refresh_hz() const noexcept {
    if (!impl_ || !impl_->window) {
        return 0.0f;
    }
    if (impl_->mode == WindowMode::ExclusiveFullscreen) {
        if (const SDL_DisplayMode* fs = SDL_GetWindowFullscreenMode(impl_->window.get());
            fs != nullptr && fs->refresh_rate > 0.0f) {
            return fs->refresh_rate;
        }
    }
    const SDL_DisplayID id = SDL_GetDisplayForWindow(impl_->window.get());
    const SDL_DisplayMode* cur = (id != 0) ? SDL_GetCurrentDisplayMode(id) : nullptr;
    return (cur != nullptr) ? cur->refresh_rate : 0.0f;
}

std::int32_t WindowHost::max_texture_size() const noexcept {
    return impl_ ? impl_->max_texture_size : 0;
}

bool WindowHost::verify_nearest_scale_mode() const noexcept {
    if (!impl_ || !impl_->fb_texture || !impl_->hud_texture) {
        return false;
    }
    SDL_ScaleMode fb_mode = SDL_SCALEMODE_INVALID;
    SDL_ScaleMode hud_mode = SDL_SCALEMODE_INVALID;
    return SDL_GetTextureScaleMode(impl_->fb_texture.get(), &fb_mode) &&
           SDL_GetTextureScaleMode(impl_->hud_texture.get(), &hud_mode) &&
           fb_mode == SDL_SCALEMODE_NEAREST && hud_mode == SDL_SCALEMODE_NEAREST;
}

std::optional<Point2f> WindowHost::pointer_logical() const noexcept {
    return impl_ ? impl_->pointer_logical : std::nullopt;
}

const char* WindowHost::renderer_name() const noexcept {
    return impl_ ? impl_->renderer_name.c_str() : "N/A";
}

const char* WindowHost::video_driver_name() const noexcept {
    return impl_ ? impl_->video_driver.c_str() : "N/A";
}

Nanoseconds WindowHost::monotonic_now_ns() noexcept {
    return static_cast<Nanoseconds>(SDL_GetTicksNS());
}

}  // namespace ebn
