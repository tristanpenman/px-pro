#!/usr/bin/env bash
set -euo pipefail

# This script runs *inside* the ISE 14.7 Docker container, where the px-pro
# repository is mounted at /workspace. It drives the Xilinx ISE command line
# tools (xtclsh) to synthesise the design and generate a bitstream (.bit).
#
# It is not meant to be run directly on the host - use scripts/rtl.sh instead.

# Make sure the ISE environment is available, even when invoked via `su`,
# which can reset PATH. This mirrors the container entrypoint.
ENV_FILE=/opt/Xilinx/14.7/ISE_DS/settings64.sh
if [ -f "$ENV_FILE" ]; then
  had_nounset=0
  [[ $- == *u* ]] && had_nounset=1 && set +u
  set -o allexport
  # shellcheck disable=SC1090
  source "$ENV_FILE"
  set +o allexport
  [[ $had_nounset -eq 1 ]] && set -u
fi

cd /workspace

# ISE project file (relative to the repo root) and the resulting bitstream.
# The project's "Working Directory" is configured as ../../rtl, so the .bit
# is written to rtl/px_pro.bit.
ISE_PROJ="rtl/project/px_pro.xise"
BIT_FILE="rtl/px_pro.bit"

if [ ! -f "$ISE_PROJ" ]; then
  echo "Could not find ISE project: $ISE_PROJ" >&2
  exit 1
fi

# Back up any previous bitstream so a failed build doesn't leave a stale .bit
# masquerading as a fresh one.
if [ -f "$BIT_FILE" ]; then
  echo "Moving previous ${BIT_FILE} to ${BIT_FILE}.bak"
  mv "$BIT_FILE" "${BIT_FILE}.bak"
fi

echo "Building ISE project: ${ISE_PROJ}"

# Run xtclsh from the project directory so that relative paths in the project
# (including the working directory) resolve correctly.
cd "$(dirname "$ISE_PROJ")"

xtclsh <<'EOF'
# Open the existing ISE project
project open "px_pro.xise"

# Run the full implementation flow and generate the bitstream:
#   - Synthesize
#   - Translate
#   - Map
#   - Place & Route
#   - Generate Programming File (.bit)
process run "Implement Design"
process run "Generate Programming File"

# Save and close
project save
project close
EOF
