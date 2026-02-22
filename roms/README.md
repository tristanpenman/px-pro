# ROMs

This directory will contain source code for the PX Pro BIOS, and various sample ROMs.

## Prerequisites

Building ROMs requires `make`, `ca65` and `python3`.

### Install cc65 / ca65

On macOS using Homebrew:

```bash
brew install cc65
```

On Ubuntu using `apt`:

```bash
apt install cc65
```

## BIOS

A minimal BIOS ROM that performs reset initialisation and exposes a banner in RAM:

- Writes `"PX PRO BIOS M1"` to `$0300` (null-terminated).
- Writes boot state byte `$01` to `$02FF` once init completes.
- Enters an infinite idle loop.

Build with:

```bash
make -C bios
```

This produces a `bios.bin` that can be used with the emulator, and `bios.coe` file that can be used to populate block ROM in RTL / VHDL implementation.

## Hello

A simple Hello World example. Writes the ASCII string "Hello World" to 0x0200.

This ROM can be built using [cc65](https://github.com/cc65/cc65), either installed locally, or via Docker.

If `cc65` is installed locally, you can run `make` directly:

```bash
make -C hello
```

To use a Docker image, you will need to start a container based on [gstolarz/cc65:alpine](https://hub.docker.com/r/gstolarz/cc65):

```bash
docker run \
  --platform linux/amd64 \
  --rm \
  -u $(id -u):$(id -g) \
  -v $PWD:/workdir \
  -it gstolarz/cc65:alpine \
  make -C hello
```
