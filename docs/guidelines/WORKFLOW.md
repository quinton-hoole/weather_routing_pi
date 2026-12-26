# Workflow

How changes get from an idea to `master`: branches, commits, pull
requests, CI, manual testing and reporting.

## Must

- **One change per branch and PR.** Branch from up-to-date `master`, named
  `YYYY-MM-DD-short-topic` (e.g. `2026-12-23-fix-config-save-truncation`).
  Dependent changes may be stacked on each other's branches; say so at the
  top of the PR ("Stacked on #NN").
- **PRs target the fork**: `quinton-hoole/weather_routing_pi`, base
  `master`.
- **Never merge.** The maintainer merges after reviewing and testing.
- **Plugin code changes need a manual test build.** Commit, then configure
  from scratch and build the tarball, so its version (`…+<date>.<hash>`)
  identifies the commit. Copy it to `~/opencpn-test-tarballs/` named
  `PR<NN>-<topic>-<original name>`. The PR says what to test and what to
  expect. Test-only or documentation-only PRs don't need one; say so.
- **CI must be green** before asking for review. If it fails, find the
  cause from the logs before changing anything.
- **Never commit** secrets, credentials, generated build output, or private
  data. Stage explicit paths.
- **No `git stash`, `git reset --hard` or `git checkout .`** in a working
  tree that may hold someone else's uncommitted files.

## Commits

- Subject: imperative, ≤ 72 characters, optionally prefixed with an area
  (`e2e:`, `CI:`, `test:`).
- Body: what changed and why; the problem it fixes, not a diff narration.
- One logical change per commit; don't mix formatting with behaviour
  changes.
- Commits made by an agent carry its `Co-Authored-By:` trailer.

## Pull requests

A PR description has, in order:

1. Context: stacked on what, test-only or not, manual test needed or not.
2. **What** changed and **why**.
3. **Testing**: what was run and the results (numbers, not "works").
4. **Not verified / open questions**: anything unchecked, guessed or
   needing a decision.
5. Manual test instructions and the tarball name, if applicable.

<!-- EDIT: PR template preferences, e.g. screenshots for UI changes. -->

## Definition of done

- The change does what was asked and nothing more.
- Tests added or updated; all tests pass locally and in CI.
- Documentation (README, these guidelines, code comments) updated where
  behaviour changed.
- Manual test build provided for plugin changes.

## Reporting and confidence

- Say what was **verified** (and how) separately from what is **inferred**.
  "The log shows X" is evidence; "X is probably because Y" is a hypothesis,
  so label it and say how it could be confirmed.
- Before asserting a negative ("never happens", "not used"), check that the
  search was broad enough.
- When a fix fails, say which part of the diagnosis that undermines.
- When the maintainer's report contradicts a theory, the report wins.
- Bugs found along the way that are out of scope are reported, not fixed
  silently in the same PR.

## Prefer

- Small PRs that are quick to review over large ones.
- Asking before decisions that are hard to reverse or that change
  user-visible behaviour; proceeding on sensible defaults otherwise, and
  saying which default was chosen.
- Fixing root causes over symptoms; no workarounds without saying so.

<!-- EDIT: release process, changelog policy, version bump rules. -->
