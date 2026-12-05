# Contributing to Wlang

Thanks for your interest in contributing to wlang.
You are welcome to contribute, report bugs, or suggest improvements to the compiler.

## Development Setup

Clone the repository:
```bash
git clone https://github.com/athumjs/wlang
cd wlang
```
Configure the project (with AddressSanitizer enabled for debugging):
```bash
cmake -B build -DENABLE_ASAN=ON
```
Build:
```bash
cmake --build build
```

> AddressSanitizer (`ASan`) is optional (`OFF` by default for release builds), so enabling `-DENABLE_ASAN=ON` is recommended during development to catch memory leaks and segmentation faults.

## Project Structure

+ `src/front` - This folder contains the separate stages for the lexical, syntactic, and semantic analyzers.
+ `src/middle` - This folder contains the steps for generating the intermediate mid-level representation and all the optimizations involved.
+ `src/back` - This folder contains the steps for generating the low-level intermediate representation, at various levels, as well as all associated optimizations, SSA deconstruction, liveness analysis, register allocation, and assembly generation. 
+ `std` - This folder contains the source code for the standard library.
+ `runtime` - This folder contains the compiler runtime.
+ `include` - This folder contains the headers for the compiler modules.

## Code Style

+ 2-space indentation, braces in the same style as the project: `void func(...) {`.
+ Maintain compatibility with standalone execution, without a mandatory dependency on libc.
+ Any memory allocated during compilation should preferably use the compiler's arena allocator rather than standalone calls to `malloc`/`free`, thereby preventing leaks.

## Commit Messages & Pull Requests

Always submit pull requests to the `dev` branch or to a branch of your own. **Never to `main`**.
The commit messages are: `<type>: <description>;` and commits should always be in English!
Where `<type>` is one of:
+ `feat` - new functionality.
+ `fix` - bug fix.
+ `docs` - documentation.
+ `refactor` - code changes that do not alter behavior.
+ `test` - tests.
+ `chore` - maintenance work.
