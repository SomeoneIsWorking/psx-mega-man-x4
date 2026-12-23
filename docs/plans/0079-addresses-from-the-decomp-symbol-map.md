---
id: "0079"
title: Guest addresses from the decomp's symbol map
status: planned
created: 2026-12-23
---

The decomp is `external/mmx4`, our fork (AGPL-3.0, as this repository) of the matching decomp of this exact executable. The port
writes 261 addresses in main memory by hand. `docs/our-names.md` there lists each beside the decomp's name; 139 the symbol file
lacks are in `config/port.us.txt`.

## Design

The shared `SomeoneIsWorking/symbol-constants`, pinned by this repository, turns `config/symbols.us.txt` and `config/port.us.txt`
into headers under `build/`. The generated headers carry names and numbers only, and stay in this repository's build.

## Order

1. `config/images.toml` in the fork (a port commit), the generator pinned and the headers built.
2. The addresses that have a name, one directory of `game/` at a time, under the decomp's names.
3. Fields of `g_Player`, `engine_obj` and `background_objects` as the structure plus its field, from the fork's layouts file.
4. Return points inside a function as the function plus an offset; the scratchpad words from a map of their own.
5. A compile-time comparison of the old constants with the new ones, then a build.
