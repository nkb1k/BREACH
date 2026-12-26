#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
# Optional, untracked local ESP-IDF install paths.
if ! command -v idf.py >/dev/null && [[ -f toolchain.local.sh ]]; then
    source ./toolchain.local.sh
fi
if ! command -v idf.py >/dev/null; then
    echo "Activate ESP-IDF 5.5.4 (source /path/to/esp-idf/export.sh) and retry." >&2
    exit 1
fi
if [[ -n "${MANAGED:-}" ]]; then
    export IDF_COMPONENT_MANAGER=0
    idf.py -DMANAGED="$MANAGED" build
else
    idf.py build
fi
