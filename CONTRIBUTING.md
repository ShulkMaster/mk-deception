# Contributing to MK Deception (GC)

## Prerequisites

- Own a copy of *Mortal Kombat: Deception* (GameCube, USA, DOL-GQNE-USA)
- Python 3.10+, ninja, Wine or [wibo](https://github.com/decompals/wibo)
- [objdiff](https://github.com/encounter/objdiff) for local diffing

## Project status

### GameCube:

The GameCube version of the game has been fully decompiled and linked, but it still has a lot of artifacts
from the matching campaign, like made-up names for some helpers that can be compared against the retail .MAP and ELF
files on the ISO. It needs cleanups and also improvements in some matches: finding cleaner ways to remove `gotos`, using named struct members instead of pointer byte offsets, and finding `sizeof` calls and constants to replace magic numbers.

### PlayStation 2:

Probably the most widespread version of the game, but the one with the least information available. It is still useful to cross-reference the GameCube MAP to find the inlined helpers and functions that the GC linker stripped but still left a sign of in the `.data` sections.

### Xbox:

This one is the most helpful for the new cleanup and refinement pass. It was compiled with no optimizations, so source reconstruction is significantly easier. It also means it preserves all function calls directly with no inlining, so pairing it with the GC map helps identify where a `pragma` in MWCC was used to force a match
when it could have been an inline helper, a getter, an accessor or similar. It also helps to reconstruct control flow and the spelling of expressions.


All files and functions are already present in the repository, and the file structure is expected to remain stable.


### Naming conventions

- Follow the project naming guidelines in [docs/naming_conventions.md](docs/naming_conventions.md) when updating names.

### PRs

- Use a separate branch for each PR (do not develop directly on `main`).
- Prefer work in this order:
  - functions near 100% for PS2 or Xbox
  - struct layout reconstructions
  - new inlined helpers extracted
- Prefer work in the shared gameplay and game system over low level platform matching
- Keep PRs small and isolated when possible:
  - one function or one file per PR when feasible
  - avoid giant PRs with thousands of changed lines
- For existing files and functions, avoid creating new files; headers are the only exception.
- Document the reason for any regression or struct / struct member rename in the PR description.
- Include a brief summary and any assumptions in the PR description.

## Thanks

Thank you for your interest and for helping move the decompilation forward in small, reviewable steps.
