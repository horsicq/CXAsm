# Building CXAsm

| Requirement | Details |
| --- | --- |
| CMake | 3.21 or newer |
| Compiler | A C11 compiler |
| Ninja | Required for the `ninja-release` preset |
| Visual Studio | Visual Studio 2022 for the MSVC presets |

## Get the source

```sh
git clone --recurse-submodules https://github.com/horsicq/CXAsm.git
cd CXAsm
```

For an existing clone, initialize the dependencies with
`git submodule update --init --recursive`.

| Dependency | Role | CMake override |
| --- | --- | --- |
| xxasm | Assembler | `XXASM_SOURCE_DIR` |
| cdisasm | Processor IDs and instruction validation | `XXASM_CDISASM_SOURCE_DIR` |
| xxfclib | File I/O | `XXASM_XXFCLIB_SOURCE_DIR` |

The maintained source tree can use sibling checkouts under `../_mylibs/`.
A GitHub checkout uses the submodules under `dep/`. Set an override with
`-DVARIABLE=/path/to/checkout` when your dependencies live elsewhere.

## Configure, build, and test

| Preset | Host / target | Executable |
| --- | --- | --- |
| `ninja-release` | Host platform with Ninja | `build/release/bin/Release/cxasm` (add `.exe` on Windows) |
| `windows-msvc-x64` | Windows x64 | `build/msvc-x64/bin/Release/cxasm.exe` |
| `windows-msvc-arm64` | Windows ARM64 | `build/msvc-arm64/bin/Release/cxasm.exe` |

```sh
cmake --preset ninja-release
cmake --build --preset ninja-release
ctest --preset ninja-release
```

Use the same preset for all three commands. To install a Ninja build, run
`cmake --install build/release --prefix /path/to/install`.

The `CXAsm` build target links its dependencies statically. CTest runs the
registered command-line tests. A development tree with `tests/` also enables
the file-based tests.

## Package a release build

The packaging scripts require Python 3 and a compiled Release build. Pass the
CMake build directory and a new destination directory.

| Platform | Command |
| --- | --- |
| Linux | `bash packaging/linux.sh build/release release/linux` |
| Windows | `packaging\windows.bat build\msvc-x64 release\windows` |

The package puts the executable in `bin/` and documentation and license notices
in `share/`. The [Beta prerelease](https://github.com/horsicq/CXAsm/releases/tag/Beta)
is updated after successful Linux and Windows builds and tests on `master`.
