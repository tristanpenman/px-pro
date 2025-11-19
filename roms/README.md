# Roms

This directory will contain source code for the PX Pro BIOS, and various sample ROMs.

## Hello

A simple Hello World example. Writes the ASCII string "Hello World" to 0x0200.

This ROM can be built using [cc65](https://github.com/cc65/cc65), either installed locally, or via Docker.

If `cc65` is installed locally, you can run `make` directly:

```
make -C hello
```

To use a Docker image, you will need to start a container based on [gstolarz/cc65:alpine](https://hub.docker.com/r/gstolarz/cc65):

```
docker run \
  --platform linux/amd64 \
  --rm \
  -u $(id -u):$(id -g) \
  -v $PWD:/workdir \
  -it gstolarz/cc65:alpine \
  make -C hello
```
