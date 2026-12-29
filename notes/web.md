# Web build

The browser version is built from the same `px-emu` target as the desktop emulator. Configure CMake with Emscripten's `emcmake` wrapper to select the browser-specific build paths:

```sh
emcmake cmake -S . -B embuild -DCMAKE_BUILD_TYPE=Release
cmake --build embuild --parallel
```

When `EMSCRIPTEN` is enabled, CMake defines `PX_EMSCRIPTEN` and uses Emscripten's GLFW support. The web build uses WebGL 1 with the OpenGL ES 2 ImGui renderer, while the desktop build uses native GLFW, OpenGL 2.1, and Native File Dialog Extended.

The web build also uses the browser canvas and Emscripten main loop, including a resize callback, instead of creating a native window and running a blocking desktop loop. Native file dialog initialization is omitted in the browser.

## Loading ROMs

The browser build does not include a ROM in its output. In the emulator, choose **File → Open ROM** to open the browser's file picker. The page accepts `.rom` and `.bin` files. JavaScript reads the selected file into memory, writes it to Emscripten's virtual filesystem at `/tmp/px-pro-upload.rom`, and calls the exported `pxLoadUploadedRom` C++ function. That function loads the ROM through the same bus used by the desktop emulator and resets CPU and timing state after a successful load.

The HTML page exposes Emscripten's filesystem runtime method for this upload path. No `.data` file is generated or needed by the current web build.

## GitHub Pages

This repo includes a [GitHub workflow](../.github/workflows/deploy.yml) that builds and deploys the browser version when a GitHub release is published for a tag. The workflow checks that the release is the latest published release, checks out that tag, configures and builds with Emscripten 3.1.51. The build stages `index.html`, `px-emu.js`, and `px-emu.wasm`. It then publishes those files to the `gh-pages` branch using `peaceiris/actions-gh-pages`.

### Older releases

Publishing an older release after a newer one exists is skipped by the latest-release check. Pushing a tag by itself does not trigger this workflow. GitHub Pages must be configured to publish from the root of the `gh-pages` branch after the workflow creates it.

A separate [Emscripten workflow](../.github/workflows/emscripten.yml) performs build checks for pushes, pull requests, and manual runs. It builds the browser output and uploads it as an artifact, but does not deploy to GitHub Pages.
