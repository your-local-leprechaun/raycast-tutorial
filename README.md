# OpenGL Template

A small starting point for pixel-based OpenGL projects (in the style of 3DSage's
"Make Your Own Doom Style 3D Engine" tutorial). It uses **SFML 3** for the window and
input and **OpenGL 3.3** for drawing. You draw everything one pixel at a time with
`pixel(x, y, r, g, b)` on a low-res grid that gets scaled up to fill the window.

## Requirements

- A C++17 compiler (MinGW-w64 / MSYS2 g++, MSVC, or Clang)
- [CMake](https://cmake.org/download/) 3.28 or newer
- Git (CMake uses it to download SFML on the first configure)

SFML is downloaded and built automatically, so you don't need to install it.

## Build and run

```sh
git clone https://github.com/<your-username>/opengl-base-template.git
cd opengl-base-template

cmake -S . -B build              # first time only (downloads SFML, takes a minute)
cmake --build build --target run # build and launch
```

`cmake --build build` builds without launching. The executable is written to `build/app.exe`.

**VS Code:** install the *CMake Tools* and *C/C++* extensions and open the folder.
It configures automatically. Then press **F5** to debug, or click ▶ in the status bar.

## Where to put your code

Everything you need is in **`src/main.cpp`**:

| Section     | What it's for |
|-------------|---------------|
| `SETTINGS`  | Window title, pixel grid `SIZE`, and `SCALE` |
| Game state  | Your global variables (player position, map, etc.) |
| `setup()`   | Runs once before the first frame |
| `update(dt)`| Runs every frame. Read input and move things. `dt` is seconds since the last frame |
| `draw()`    | Runs every frame after `update`. Draw with `pixel()` |

`src/engine.hpp` / `src/engine.cpp` handle the window and OpenGL. You normally don't need to edit them.

## API

```cpp
pixel(x, y, sf::Color::Red);         // draw one pixel; (0,0) is the top-left corner
pixel(x, y, sf::Color(255, 128, 0)); // any RGB color
clear(sf::Color::Black);             // fill the whole screen
screenWidth(); screenHeight(); // size of the pixel grid
keyDown(sf::Keyboard::Key::W); // true while a key is held
mousePixel();                  // mouse position on the grid, or (-1,-1) if outside
timeSeconds();                 // seconds since start
```

Off-screen pixels are ignored, so you don't need to bounds-check. Press **Esc** to quit.
Resizing the window keeps pixels square and centers the image with black bars.

## Starting a new project from this template

On GitHub, click **Use this template → Create a new repository** (turn on
*Template repository* under the repo's Settings first). Or just clone it and change
`TITLE` in `main.cpp` and `project(...)` in `CMakeLists.txt`.

## How it works

`pixel()` writes into an RGB buffer in memory. Each frame, the buffer is uploaded to an
OpenGL texture and drawn on a single triangle that covers the window, using
nearest-neighbour filtering so every pixel stays a crisp square.
