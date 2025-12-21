# NYCU CG2025 Final Project



## Dependencies

### 2D Morphing

- Python 3.x
- numpy
- matplotlib
- scipy
- scikit-image


### 3D Morphing

- [glfw](https://github.com/glfw/glfw) - Windowing and input handling
- [glad](https://github.com/Dav1dde/glad) - OpenGL loader
- [glm](https://github.com/g-truc/glm) - Mathematics library
- [imgui](https://github.com/ocornut/imgui) - GUI library

**Build Requirements:**
- CMake 3.16 or later
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+, or MinGW-w64)
- OpenGL 3.3+ drivers

**Note:** The provided Makefile is designed for Unix-like systems (Linux/macOS). Windows users should use CMake directly or CMake GUI for project configuration and building.



## How to run

Run 2D morphing:
```bash
make 2D
```

Run 3D morphing:
```bash
make 3D
```

Build only (3D)
```bash=
make build
```