# Git Version-Control Evidence

This document tracks version control milestones, commit history, and repository configuration for the Unified Engineering Workbench project.

---

## 1. Repository Configuration
- **Default Branch:** `main`
- **Remote:** Local workspace initialization
- **Tools:** Git for Windows (v2.53.0)

---

## 2. Milestone Commit Log

| Milestone | Commit Hash | Message / Summary | Scope |
| :--- | :--- | :--- | :--- |
| **Foundation** | `46a816e` | `feat(core): scaffold project foundation, C++17 backend, and React dashboard` | Scaffold project structure, CMake config, C++ HTTP health endpoint, React UI dashboard with connection status, tests, and documentation. |
| **Documentation** | `f04bf1b` | `docs(git): record initial foundation milestone commit hash` | Update GIT_EVIDENCE.md with root commit hash. |
| **Build Fix** | `71c0e20` | `fix(cmake): add enable_testing() to root CMakeLists for ctest discovery` | Enable CTest test discovery from the root build folder. |

---

## 3. Workflow Rules
1. **Atomic Commits:** Each commit represents a single logical feature, fix, or documentation update.
2. **Descriptive Messages:** Following standard Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`, `chore:`).
3. **Traceability:** All major architectural changes and AI pair programming sessions are cross-referenced in `AI_USAGE_LOG.md`.
