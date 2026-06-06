#! /bin/bash
set -euo pipefail

# Flash the px-pro bitstream to the Papilio Pro using the Papilio Loader.
# Resolve the repo root so this works regardless of the current directory.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

sudo /opt/GadgetFactory/papilio-loader/programmer/linux32/papilio-prog \
  -f "$REPO_ROOT/rtl/px_pro.bit" \
  -b /opt/GadgetFactory/papilio-loader/programmer/bscan_spi_xc6slx9.bit \
  -r \
  -v
