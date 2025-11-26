# Qt_CAD

This repository contains a simple Qt OpenGL CAD viewer (`Qt_CAD`) that uses code from the `CAD_lib` workspace.

Usage

Build with CMake (from the repository root):

```bash
mkdir -p build && cd build
cmake ..
make -j
./Qt_CAD
```

Notes

- The viewer uses OpenGL via Qt's `QOpenGLWidget`.
- Grid, axes and curves are rendered unlit; meshes use basic lighting.
