#!/usr/bin/env bash
# Usage: packaging/linux.sh [build-directory [destination]]
set -euo pipefail
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
exec "${PYTHON:-python3}" "$script_dir/package_cxasm.py" --platform linux "$@"
