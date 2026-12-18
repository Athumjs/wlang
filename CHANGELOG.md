# Changelog

All notable changes to Wlang will be documented in this file.

## [Unreleased]

## [0.3.1] - 2026-12-18

### Added

- Added `\e`, `\033` and `\xHH` escapes sequences.

### Fixed

- Unwrap pointer types in `member expressions`.
- Flags `-S` and `-c` required the `main` function resolved.

## [0.3.0] - 2026-12-15

### Added

- Project configuration file (`wl-cfg`).
- Support implicit array-to-slice conversion.

### Fixed

- `typeof` resolution, string template interpolation, pointer initialization, and struct/array `alloca` handling resolved.
- Resolve dynamic linker path dynamically when linking with `-lc`.
- Flags '-S' and '-c' ignored the output file '-o' resolved.
- Emit copies for same-size floating-point casts.

## [0.2.0] - 2026-12-08

### Added

- Experimental Windows x86-64 backend and runtime (`wrtw.s`).
- Cross-platform standard library structure (`std/common`, `std/linux`, `std/windows`).
- `--no-runtime` CLI flag and `-I<dir>` module search path flag.
- Automated CI/CD pipeline for Linux and Windows builds.

## [0.1.1] - 2026-12-06

### Fixed

- Local Module Resolution: Fixed an issue where local imports failed if the entry source file was located in the current working directory without a parent folder prefix (e.g., wl hello.w).

## [0.1.0] - 2026-12-06

### Added

- First public release of the Wlang compiler, implementing the W26 language specification for Linux x86-64.
