# CLAUDE.md: Neon Kit

Guidance for Claude (and anyone else) working in this repository.
**Read HANDOVER.md (private, not in this repo) first** in every new session. It says where we left off.

## Project
A framework for arcade-style games in **C17 + SDL3** (SDL_GPU on Vulkan), built with CMake, extracted from two finished
games, Neon Bulwark (`~/neon-bulwark`) and Neon Thicket (`~/neon-thicket`).
[PLAN.md](PLAN.md) is the plan and its milestones. The developer uses **CLion** and has **basic C experience**: this
project doubles as a way to learn C memory and pointers.
**Status: planning (K0 done, K1 is next).**

## How we work
- **Extract, don't invent:** copy what the two games share, from the newer one (Thicket) first; add a feature only when a game needs it.
- **Every game stays buildable.** From K5 on, a kit change is not done until the ported games and the sample game still build, pass their tests, and (for pure refactors) give the same replay fingerprint.
- **Comment for a learner:** every file starts with a block saying its job; explain ownership, lifetimes, `const`, `sizeof`, arrays vs pointers.
- Size limits (enforced by a test once the code is in): a `src/` file at most 800 lines, a test file 1200, a function 80.
- A change is **done** only when: zero warnings (GCC, and Clang if non-trivial), tests pass, clang-tidy clean, it runs under ASan, and the docs are updated.

## Documentation
Update docs as part of the change: PLAN.md (decisions, milestones), ARCHITECTURE.md (once there is code), TECH_DEBT.md (shortcuts),
HANDOVER.md (end of every session: state, branch, next steps, open questions), README.md (what a user needs).

## The author's review (important)
Everything that is merged was viewed, played, heard or read by the author and approved by them; a short "yes", "merge"
or "go ahead" means exactly that. In any document, never describe work they approved as untried, unfinished or waiting for a look. Write "reviewed and approved by the author". Work not yet shown to them is described as
awaiting their review in chat only.

## Git workflow
- **Never work on `main` directly.** Each milestone or feature gets its own branch (`feature/k1-import`, ...).
- Commit when the author approves; merging to `main` needs their go-ahead. After a merge, delete the branch.
- Commit messages end with the Co-Authored-By attribution line.
- Remote: the author's private GitLab (create `neon-kit` there when asked). A public GitHub copy is made from a filtered clone by a publish script outside this repo (K4), as for the two games: never add a GitHub remote here. Don't push anywhere unless asked.

## Assets
Generated with the local ComfyUI (`~/ai/ComfyUI`); the pipeline and the rules about recording every prompt and seed and pinning every model's licence come from the two games (K4).
