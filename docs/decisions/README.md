# Architecture Decision Records (ADRs)

Durable technical, security, licensing, and scope decisions live here.
Statuses: `Proposed` | `Accepted` | `Superseded by ADR-XXXX` | `Deprecated`.
Never silently rewrite an `Accepted` ADR; add a new ADR that supersedes it.

## Index

| ADR | Title | Status | Date |
| --- | --- | --- | --- |
| [ADR-0001](ADR-0001-repository-security-and-pre-commit.md) | Repository Security & Pre-Commit Guard | Accepted | 2026-12-17 |
| [ADR-0002](ADR-0002-initial-graphics-direction.md) | Initial Graphics Direction | Accepted | 2026-12-17 |
| [ADR-0003](ADR-0003-technical-foundation-and-cpp-architecture.md) | Technical Foundation & C++ Architecture | Accepted | 2026-12-17 |
| [ADR-0004](ADR-0004-repository-license.md) | Repository License (`MIT`) | Accepted | 2026-12-17 |
| [ADR-0005](ADR-0005-native-dependencies-and-vcpkg-baseline.md) | Native Dependencies, Graphics Backend & vcpkg Baseline | Accepted | 2026-12-17 |
| [ADR-0006](ADR-0006-multi-agent-interoperability.md) | Multi-Agent Interoperability (Gemini, Claude Code & Codex) | Accepted | 2026-12-17 |
| [ADR-0007](ADR-0007-static-translation.md) | Static translation of synthetic 65C816 programs | Accepted | 2026-12-17 |
| [ADR-0008](ADR-0008-snes-runtime.md) | SNES compatibility runtime | Accepted | 2026-12-17 |

## Template

```markdown
# ADR-XXXX: <Short Title>

- **Status:** Proposed
- **Date:** YYYY-MM-DD
- **Milestone:** vX.Y.Z

## Context
Why this decision is needed now.

## Decision
What we are doing (concrete and verifiable).

## Consequences
Trade-offs, constraints, and follow-up actions.
```
