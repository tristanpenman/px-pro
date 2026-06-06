#!/usr/bin/env bash
set -euo pipefail

# Generate the px-pro FPGA bitstream (rtl/px_pro.bit) from the Xilinx ISE
# project, using a self-contained ISE 14.7 Docker environment.
#
# This is the single entry point: it builds the Docker image if needed, then
# runs the full ISE implementation flow inside a container to produce the
# bitstream. Once it completes, flash the board with scripts/flash.sh.
#
# Prerequisites (one-time setup):
#   1. Docker installed and running.
#   2. The ISE 14.7 installer tarball placed in scripts/docker/:
#        Xilinx_ISE_DS_Lin_14.7_1015_1.tar
#      (download it from the AMD/Xilinx website).
#   3. A valid Xilinx WebPACK licence at the repository root: Xilinx.lic

# Resolve the directory of this script and the repository root.
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
DOCKER_DIR="$SCRIPT_DIR/docker"

IMAGE="ise-14.7"
BIT_FILE="rtl/px_pro.bit"

# Path to the in-container build script, as seen from inside the container
# (the repo is mounted at /workspace).
CONTAINER_BUILD_SCRIPT="/workspace/scripts/docker/build-bitstream.sh"

# Ensure the ISE installer tarball is present before attempting a build.
if [ ! -f "$DOCKER_DIR/Xilinx_ISE_DS_Lin_14.7_1015_1.tar" ]; then
  echo "Missing ISE installer tarball:" >&2
  echo "  $DOCKER_DIR/Xilinx_ISE_DS_Lin_14.7_1015_1.tar" >&2
  echo "Download Xilinx_ISE_DS_Lin_14.7_1015_1.tar from the AMD website and place it there." >&2
  exit 1
fi

# Ensure the Xilinx licence is present (the container expects it at
# /workspace/Xilinx.lic via XILINXD_LICENSE_FILE).
if [ ! -f "$REPO_ROOT/Xilinx.lic" ]; then
  echo "Missing Xilinx.lic file. Please copy it into the repository root:" >&2
  echo "  $REPO_ROOT/Xilinx.lic" >&2
  exit 1
fi

# Build the Docker image (fast/no-op if it already exists and is up to date).
docker build -t "$IMAGE" -f "$DOCKER_DIR/Dockerfile" "$DOCKER_DIR"

# Run the build inside the container. We create a user/group that matches the
# host UID/GID so the generated files (the .bit and intermediates) are owned by
# you, not by root. The container entrypoint sources the ISE environment.
container_cmds=$(cat <<END
set -e
groupadd -g $(id -g) builder 2>/dev/null || true
useradd -u $(id -u) -g $(id -g) -m -s /bin/bash builder 2>/dev/null || true
su builder -c "bash ${CONTAINER_BUILD_SCRIPT}"
END
)

docker run --rm -v "$REPO_ROOT":/workspace "$IMAGE" "$container_cmds"

echo
if [ -f "$REPO_ROOT/$BIT_FILE" ]; then
  echo "Build complete: $BIT_FILE"
  echo "Flash it to the Papilio Pro with: scripts/flash.sh"
else
  echo "Build failed: no bitstream was produced." >&2
  exit 1
fi
