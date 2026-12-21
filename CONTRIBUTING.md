# Contributing to MK Deception (GC)

## Prerequisites

- Own a copy of *Mortal Kombat: Deception* (GameCube, USA, DOL-GQNE-USA)
- Python 3.10+, ninja, Wine or [wibo](https://github.com/decompals/wibo)
- [objdiff](https://github.com/encounter/objdiff) for local diffing

## Project status

### Gamecube:

the Gamecube version of the game has been fully decompiled and link but still has a lot of artifacs
from the matching campaing like made up names for some helpers than can be compare agains te retail .MAP and elf
files on the ISO. So it needs cleanups and also improvements in some matches like find cleaner ways to remove `gotos`, named struct memebers instead of pointer byte offsets and finding `sizeof` calls and contants to replace magic numbers.

### Play Station 2:

Probably the most widespread version of the game but the one with least information available still useful to cross ref the gamecube MAP to find the inlined helpers and funcitions the GC linker striped but still left a sing of in the `.data` sections

### Xbox:
This one its the most helpul for the new cleanup and refiment pass, it was compiled with no optimizations so
source recontruction its significantly easier. It also means it preserves all function calls directly with no inlining so pairing that with the GC map helps identifiying where a `pragma` in MWCC was used to force a match
when it could hae been a inline helper or getter accesor or similar. it also helper better recontruct control flow and spelling for expressions.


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
