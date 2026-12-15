# WLANG

wlang is a compiled systems language that offers the low-level control of C with a modern syntax that will feel familiar to those coming from TypeScript.

It was designed to be efficient, fast, and independent, capable of doing everything C can do, while adding more abstract features such as slices, methods on structs, string interpolation, and more. 

## Features

+ **Custom Backend:** generation of native assembly without relying on LLVM or external generators.
+ **Native Execution:** compiles and executes binaries without requiring libc.
+ **Interoperability with other languages:** support for `extern` functions and linking with external `.o` files.
+ **Clean, TypeScript-inspired Syntax:** static typing with inference, native slices, methods on structs, and string templates.

## Supported Platforms

| Platform       | Status       |
| -------------- | ------------ |
| Linux x86-64   | Supported    |
| Windows x86-64 | Experimental |

## Prerequisites

- **Linux:** `gcc` (or `clang`), `binutils` (`as` and `ld`).
- **Windows:** MinGW-w64 (`gcc`, `as`, `ld`) - installed automatically via `winget` by `install.ps1` if missing.
- **Building from source:** `CMake` (>= 3.16) and a C17 compiler.

## Usage

### Linux

#### Option 1: Pre-built Release (Recommended)

Download the latest archive from the [Releases](https://github.com/Athumjs/wlang/releases) page, extract it, and run the installer:

```bash
tar -xzf wlang-v0.3.0-linux-x86_64.tar.gz
cd wlang-v0.3.0-linux-x86_64
./scripts/install.sh
```

> By default, `install.sh` installs `wl` to `~/.local/bin` and the standard library/runtime to `~/.local/lib/wlang`. Make sure `~/.local/bin` is in your `PATH`.

#### Option 2: Building from Source

```bash
git clone https://github.com/athumjs/wlang
cd wlang
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix ~/.local
```

### Windows

#### Option 1: Pre-built Release (Recommended)

Download the latest archive from the [Releases](https://github.com/Athumjs/wlang/releases) page, extract it, and run the installer:

```bash
tar -xzf wlang-v0.3.0-windows-x86_64.zip
cd wlang-v0.3.0-windows-x86_64
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1
```

> By default, `install.ps1` installs `wl` to `%LOCALAPPDATA%\wlang\bin` and the standard library/runtime to `%LOCALAPPDATA%\wlang\lib\wlang`. Make sure `%LOCALAPPDATA%\wlang\bin` is in your `PATH`.

#### Option 2: Building from Source

```bash
git clone https://github.com/athumjs/wlang
cd wlang
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Quick Start

```wlang
import std.io;
using std.io;

set main() {
    printl("Hello World!");
    return 0;
}
```

#### Linux

```bash
wl -o hello hello.w
./hello
```

#### Windows

```bash
wl -o hello.exe hello.w
.\hello.exe
```

### CLI Options

```text
Usage: wl [options] file...
        --help or -h: lists the commands.
        --version or -v: W compiler and language version.
        --output or -o: specifies the path to the output file.
        --only-asm or -S: generate only the assembly code.
        --only-obj or -c: generate only the object code.
        --show=[mir|lir]: show specific intermediate representation.
        --no-entry: tells the compiler that there is no entry function.
        --no-runtime: disables the Wlang runtime startup code (implies --no-entry).
        -I<dir>: adds a directory to the module search path.
        -l<lib>: links against the specified library.
        -L<dir>: adds a directory to the library search path.
```

## Language Overview

```wlang
import std.io;
using std.io;

struct Person {
    name: []char;
    age: int;
}

set main() {
    var person: Person = {
        name: "Carlos",
        age: 39
    };
    printl($"Hello, {person.name}!\nYou are {person.age} years old");
    return 0;
}
```

## Standard Library

| Module        | Description                               |
| ------------- | ----------------------------------------- |
| `std.io`      | console input and output                  | 
| `std.fs`      | file and directory manipulation           |
| `std.string`  | string utilities                          |
| `std.type`    | conversions from text to numbers/booleans |
| `std.env`     | command-line arguments                    |
| `std.alloc`   | dynamic memory allocator                  |
| `std.mem`     | low-level memory operations               |

## Roadmap

+ **Standard Library Expansion:** new modules such as `std.json`, and more.
+ **Compiler Optimizations:** additional optimization passes in the MIR and LIR (constant folding, dead code elimination, and improvements to register allocation).
+ **Multi-Architecture:** new backends beyond x86-64 (such as ARM64).

## License

This project is licensed under the [MIT License](LICENSE).
