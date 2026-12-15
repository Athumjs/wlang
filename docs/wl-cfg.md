# Project Configuration

`wl-cfg` is the compiler configuration file.

## Usage

Create a 'wl-cfg' file in the current directory and run:

```bash
wl build
```

> When `wl build` is executed, the compiler looks for the file in the current directory.

## Example

```text
name "my_app"
dir "dist"
version "1.0.0"
entry "src/main.w"
include "include"
define api_url "https://api.example.com"
```

> The executable name is set in the `name` field and the folder where the executable will stay is in the `dir` field.

## Directives Reference

| Directive    | Description                                                     | Example                            |
| ------------ | --------------------------------------------------------------- | ---------------------------------- |
| `name`       | defines the project name.                                       | `name "my_app"`                    |
| `dir`        | defines the project folder.                                     | `dir "dist"`                       |
| `version`    | defines the project version.                                    | `version "1.0.0"`                  |
| `entry`      | defines the input file.                                         | `entry "src/main.w"`               |
| `include`    | adds one or more directories to the module search path.         | `include "include", "app_include"` |
| `lib-paths` | adds one or more directories to the linker library search path.  | `lib-paths "app_libs"`             |
| `libs`       | links against one or more libraries.                            | `libs "c", "m"`                    |
| `objs`       | links additional pre-compiled object files.                     | `objs "objs/header.o"`             |
| `define`     | Injects a global constant into the program.                     | `define AUTHOR "john"`             |

> There is no need to put quotes (e.g., `name my_app`). The directives `include`, `lib-paths`, `libs`, and `objs` can receive more than one value separated by `,`.

## Built-in Project Constants

During `wl build`, the compiler automatically exposes project metadata and custom define entries as global constants in your Wlang code:

+ `_CFG_PROJECT_NAME` - value defined by `name`.
+ `_CFG_PROJECT_VERSION` - value defined by `version`.
+ `_CFG_PROJECT_<key>` - Any custom key defined via `define`.

> Case will follow exactly as defined, there is a difference between uppercase and lowercase.

## Accessing Constants in Wlang

```wlang
import std.io;
using std.io;

set main() {
  printl($"App: {_CFG_PROJECT_NAME} v{_CFG_PROJECT_VERSION}");
  printl($"Endpoint: {_CFG_PROJECT_api_url}");
  return 0;
}
```
