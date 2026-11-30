#!/usr/bin/env python3
"""Stage CXAsm's CMake install tree for distribution."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--platform", choices=("linux", "windows"), required=True)
    parser.add_argument("build", nargs="?", help="configured, built CMake directory")
    parser.add_argument("destination", nargs="?", help="new package directory")
    args = parser.parse_args()

    root = Path(__file__).resolve().parent.parent
    presets = ("release",) if args.platform == "linux" else ("msvc-x64", "msvc-arm64", "release")
    candidates = [root / "build", *(root / "build" / preset for preset in presets)]
    build = Path(args.build) if args.build else next(
        (path for path in candidates if (path / "cmake_install.cmake").is_file()), candidates[0]
    )
    destination = Path(args.destination) if args.destination else root / "release" / args.platform
    executable = "cxasm.exe" if args.platform == "windows" else "cxasm"

    try:
        if not (build / "cmake_install.cmake").is_file():
            raise ValueError(f"{build}: CMake build directory not found")
        if destination.exists() or destination.is_symlink():
            raise ValueError(f"{destination}: destination already exists")
        destination.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix=".cxasm-package-", dir=destination.parent) as temporary:
            package = Path(temporary).resolve() / "install"
            subprocess.run(
                ["cmake", "--install", str(build), "--config", "Release", "--prefix", str(package)],
                check=True,
            )
            if not (package / "bin" / executable).is_file():
                raise ValueError(f"the CMake install did not produce bin/{executable}")
            if destination.exists() or destination.is_symlink():
                raise ValueError(f"{destination}: destination appeared while packaging")
            package.rename(destination)
    except (OSError, subprocess.CalledProcessError, ValueError) as error:
        sys.exit(f"cxasm package: {error}")
    print(f"Packaged {destination.resolve()}")


if __name__ == "__main__":
    main()
