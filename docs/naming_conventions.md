# Naming conventions

Names come from retail evidence, not from a style guide. The GameCube linker map
is the primary source. When no retail evidence backs a name, the function is
named by its address and a struct is named by its inferred use. No casing or
prefix rule is applied to a recovered name, and none is invented for a missing
one.

## Order of evidence for function names

1. **The GameCube retail MAP.** It lists every function the linker saw,
   including the ones it stripped (`UNUSED`, with name, size and owning
   object). Use the name exactly as spelled there, including odd capitalization
   and prefixes such as `p_`, `r_`, `x_`, `gc_`, `mk_`, `plyr_`. The same names
   are recorded in `config/GQNE5D/symbols.txt`.
2. **Other retail strings in the binary:** debug and assert messages, message
   prefixes that carry a function name, and source-path strings. They confirm or
   supply a name only when they state it.
3. **The other versions.** PS2 (`SLUS_208.81`) and Xbox (`4D570019`) are
   evidence for a function's existence and shape, not a naming source of their
   own. A function that the GC MAP names keeps its GC name on every version.
   Where an Xbox pairing exists for a function and the pairing is verified by
   the function body and size, use the paired GC name.
4. **No retail evidence: `fn_<address>`.** A function that no source names, for
   example a helper that the PS2 or Xbox build emits out of line but the GC
   build inlined, is named `fn_` followed by its address in hex, as written in
   that version's `symbols.txt`. Use the PS2 address when PS2 has the function,
   and the Xbox address when only Xbox shows it. Do not invent a descriptive
   name for it.

Rules that follow from this order:

- Restore a MAP-named helper under its MAP name, as a plain function. Do not add
  wrapper names for code that retail has no symbol for.
- A linker-stripped function named only by the MAP keeps that name. If its body
  is a best-evidence reconstruction it carries the provisional marker.
  If nothing can be evidenced beyond its data, it stays a layout
  stub `fn_stubN`; the name is the marker.
- A function pairing found by order or label alone is a lead. Identify the
  function by body and size before naming anything after it.

## Structs, members and types

- Name a struct by its inferred use, such as `PlyrPdata` or `KonquestWaypoint`.
  The inference rests on accesses, callers and callees, strings, allocation
  sizes and the layout seen on other versions. Keep a type name neutral when the
  role is uncertain.
- Name an unknown member by its verified offset (`field_1C`) and unknown
  padding by offset (`pad_20`). Replace an offset name only once the member's
  role and type are supported. Do not invent fields to make a match.
- Prefer named members to pointer byte offsets, `sizeof` to literal sizes, and
  named constants to magic numbers, once the evidence supports the name.
- One struct has one canonical view. Duplicate views of the same layout are
  merged, not renamed.
- Check a layout on every version that has it: a member or alignment that only
  one version shows is recorded as a platform difference, not hidden in a cast.

## Locals, macros and constants

- Local names rarely survive in retail. Choose a short name that states the
  confirmed behavior. Use `arg1` or `var1` only while the meaning is unknown.
- The Xbox build is unoptimized and orders stack slots by local variable name,
  so a local name that reproduces the Xbox frame is evidence worth keeping.
- Macros and enum constants follow the API that owns them. A new project-local
  macro uses `MK_SCREAMING_SNAKE_CASE`. Library constants keep their prefixes.

## Checklist before introducing a name

1. Search `config/GQNE5D/symbols.txt` and the retail MAP by address and range,
   including the `UNUSED` entries.
2. Check callers, callees, relocations, strings, headers and the neighboring
   functions in the same retail unit.
3. Check the PS2 and Xbox build for the same function, and confirm the pairing
   by body and size.
4. If nothing names it, use `fn_<address>` and keep the struct and member names
   neutral.
5. State the reason for a non-canonical name in the PR description so it can be
   replaced when stronger evidence appears.
