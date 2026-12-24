## Controls

| Input | Action |
|---|---|
| Left click on a ball | Select it and edit its properties in the panel |
| Left drag on a ball | Push it around (set **Mouse drag force** above 0) |
| Right click on a ball | Delete it |
| `-` / `=` | Decrease / increase UI font size |
| F11 | Switch fullscreen mode |

## Building

The finished build ends up in `build/`.

### Linux

Install the dependencies.

**Arch**

```bash
sudo pacman -S base-devel vulkan-devel glfw glm shaderc onetbb libxi libxxf86vm libxrandr
```

**Debian / Ubuntu**

```bash
sudo apt install build-essential libvulkan-dev vulkan-validationlayers \
    libglfw3-dev libglm-dev libtbb-dev libx11-dev libxxf86vm-dev libxrandr-dev libxi-dev glslc
```

**Fedora**

```bash
sudo dnf install gcc-c++ make vulkan-loader-devel vulkan-validation-layers \
    glfw-devel glm-devel tbb-devel libX11-devel libXxf86vm-devel libXrandr-devel libXi-devel glslc
```

If your release has no `glslc` package, get it from the [Vulkan SDK](https://vulkan.lunarg.com/sdk/home).

Then build and run:

```bash
make -f Makefile.linux
./build/RUN_THIS.sh
```

### Windows

Install [MSYS2](https://www.msys2.org/), open the **MSYS2 UCRT64** shell (not MINGW64) and run:

```bash
pacman -Syu
pacman -S make \
    mingw-w64-ucrt-x86_64-gcc \
    mingw-w64-ucrt-x86_64-glfw \
    mingw-w64-ucrt-x86_64-glm \
    mingw-w64-ucrt-x86_64-tbb \
    mingw-w64-ucrt-x86_64-vulkan-headers \
    mingw-w64-ucrt-x86_64-vulkan-loader \
    mingw-w64-ucrt-x86_64-shaderc
```

Then go to the project folder, build and run:

```bash
cd /c/Users/UserName/Desktop/ball-simulation-vulkan
make -f Makefile.windows
cd build && ./Gra.exe
```

## Cleaning

```bash
make -f Makefile.linux clean     # or Makefile.windows
```

## Project layout

```
src/            sources, headers and font.ttf
src/imgui/      Dear ImGui and its backends
src/shaders/    GLSL shaders
bin/            object files and compiled shaders (generated)
build/          the runnable game (generated)
```
