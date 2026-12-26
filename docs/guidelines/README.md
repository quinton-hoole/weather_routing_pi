# Project guidelines

How we work on weather_routing_pi: for human contributors and AI agents
alike. These files are plain Markdown and tool independent; edit them as
preferences change.

| File | Covers |
|---|---|
| [WORKFLOW.md](WORKFLOW.md) | Branches, commits, PRs, CI, manual testing, versions, reporting |
| [CODE_STYLE.md](CODE_STYLE.md) | C++, CMake and Python conventions |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Module map, boundaries, where new code goes |
| [UI_DESIGN.md](UI_DESIGN.md) | Dialogs, layout, wording, units, messages |
| [TESTING.md](TESTING.md) | Unit and end-to-end tests, test data |

## How the files relate

- [`/AGENTS.md`](../../AGENTS.md) is the entry point: project summary,
  build commands, the few hard rules, and links here. Agents load it every
  session, so it stays short.
- `/CLAUDE.md` (Claude Code) and `/GEMINI.md` (Gemini CLI, Antigravity)
  only import `AGENTS.md`. Codex and Cursor read `AGENTS.md` directly.
- [`/CONTRIBUTING.md`](../../CONTRIBUTING.md) is the entry point for people.
- The files here hold the detail, read when relevant.

## Conventions in these files

- **Must** sections are rules; **Prefer** sections are defaults that may be
  broken with a stated reason.
- `<!-- EDIT: ... -->` comments mark guesses or open choices for the
  maintainer to settle.
- Personal preferences that apply to all projects belong in each tool's
  user-level file (`~/.claude/CLAUDE.md`, `~/.codex/AGENTS.md`,
  `~/.gemini/GEMINI.md`), not here.
