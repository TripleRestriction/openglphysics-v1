# OpenGLPhysics-v1
A small project made in 7 days to learn OpenGL and mess around with some physics.

## Build instructions
### Linux
Make sure you have GLFW. Get it from your distro's package manager.
```
make
./game.out
```
### Windows
I used MSYS2 UCRT64 to test it.
Get the dependencies:
```
pacman -S --needed mingw-w64-ucrt-x86_64-gcc make mingw-w64-ucrt-x86_64-glfw
```
Build and run:
```
make
./game.exe
```
## Showcase
![](media/engine.gif)
![](media/1.png)

## NOTE:
If the fps is too low then lower the `totalIters` variable in `DrawAll@ObjectHandler.cpp`.

## Known issues
Raycasting logic to pickup and move objects is horrible. Prefer the ImGui window instead.

Poorly optimized; O(n^2) time complexity (n = number of Object3D)

Issues with Shadow mapping.

## Resources used
Victor Gordan's OpenGL playlist

Game Physics in One Weekend by Gregory Hodges

LearnOpenGL.com

GLFW, GLAD, GLM and Dear ImGui