# ISE 14.7 Docker environment

This directory contains a Dockerfile and supporting scripts that set up a
headless Xilinx ISE 14.7 build environment. It is used by
[`../rtl.sh`](../rtl.sh) to synthesise the px-pro design and generate an FPGA
bitstream without needing ISE installed on the host.

## Prerequisites

1. Download `Xilinx_ISE_DS_Lin_14.7_1015_1.tar` from the AMD/Xilinx website and
   place it in this directory. It is large and is intentionally not committed.
2. Place a valid Xilinx WebPACK licence (`Xilinx.lic`) in the repository root.
   The container reads it via `XILINXD_LICENSE_FILE=/workspace/Xilinx.lic`.

## Usage

You normally don't invoke anything here directly. From the repository root, run:

```bash
./scripts/rtl.sh
```

That builds this image (once) and runs the ISE flow to produce
`rtl/px_pro.bit`.

## Contents

- `Dockerfile` — Ubuntu 18.04 base with the 32-bit libraries ISE needs, plus a
  headless ISE WebPACK install.
- `scripts/headless-install.sh` — batch install response file for ISE WebPACK.
- `scripts/docker-entrypoint.sh` — sources the ISE environment before running a
  command.
- `build-bitstream.sh` — runs *inside* the container to drive `xtclsh` through
  the implementation flow. Invoked by `../rtl.sh`.
