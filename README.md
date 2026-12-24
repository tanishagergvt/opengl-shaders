# OpenGL Shaders

An interactive viewer for surface shaders and image effects, written in C++, OpenGL, and GLSL with Qt. Made by Tanisha Gerg for CIS 4600 (Computer Graphics) at the University of Pennsylvania, Spring 2026.

![A snowman melting into a rainbow puddle and back](images/melting-rainbow.gif)

![Six effects: glossy, gold, surface normals, edges, retro pixels, and Game of Life](images/effects.png)

## Surface shaders

These change how the model itself looks.

| Shader | What it does |
|---|---|
| **Melting Rainbow** | Melts the model into a puddle and back. Worley noise makes it drip, and the colors shift as it flattens. |
| **Blinn-Phong** | Adds soft shading and a glossy highlight |
| **Matcap** | Takes its color from a picture of a sphere, for looks like gold, silver, and wax |
| **Lambert** | Plain matte shading |

## Post-process effects

These change the finished image. The scene is first drawn to a texture, and then a second pass runs the effect on it.

| Effect | What it does |
|---|---|
| **Game of Life** | Turns the scene into living cells and runs Conway's Game of Life on them. It starts over when you move the camera. |
| **Retro Pixels** | Big pixels that slowly change size, scanlines, and a small color palette |
| **Sobel** | Finds and draws the edges |
| **Gaussian Blur** | Softens the image with an 11x11 blur |

The Game of Life has to remember the last generation to work out the next one. It uses two frame buffers that take turns: one holds the current cells while the other is drawn, and then they swap.

## Where to look

| Path | What's in it |
|---|---|
| `shaders/` | All of the GLSL. Start with `melt.vert.glsl` and `conway.frag.glsl`. |
| `src/mygl.cpp` | The two render passes, and the Game of Life buffers |
| `src/camera.cpp` | Orbit, pan, and zoom |

## Controls

Pick shaders and effects in the Control Panel window.

| Input | Action |
|---|---|
| Left drag | Orbit |
| Right drag | Pan |
| Scroll | Zoom |

## Build and run

You need Qt 6, a graphics card that supports OpenGL 3.3, and [GLM](https://github.com/g-truc/glm), a math library.

1. Install GLM. On a Mac with Homebrew, run `brew install glm`. Otherwise, download it and copy its inner `glm` folder to `include/glm`.
2. Open `opengl-shaders.pro` in Qt Creator.
3. Choose a Qt 6 desktop kit, then build and run.

## Credits

The course provided the app framework, the Lambert shader, and the matcap images. I wrote the other shaders and effects, the camera movement, and the render passes. The snowman and background were generated for this repository. Models are loaded with [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader).
