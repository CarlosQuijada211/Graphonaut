# Graphonaut

**Graphonaut** is an interactive mathematical graphing application built from scratch in **C++** and **OpenGL**. It parses mathematical expressions in real time and renders them smoothly, combining computer graphics, numerical analysis, and performance optimization.

## History and Educational Purpose

This project was born a few years ago with a very clear goal: **to learn C++ in depth** by tackling a real, visually challenging problem. It was developed at a time when AI-assisted programming was not yet an everyday standard, meaning the vast majority of the architecture, mathematical logic, memory management, and OpenGL integration were researched, debugged, and written **completely by hand**.

More than just a graphing calculator, **Graphonaut** represents a hands-on exercise in connecting fundamental concepts of software engineering and applied mathematics:

* **Low-level programming and resource management:** Memory handling, pointers, compilation, and linking external libraries in C++.
* **Computer graphics (OpenGL):** Using the programmable pipeline (VAOs, VBOs, and GLSL shaders) to draw dynamic geometry and on-screen text.
* **Applied numerical analysis:** Translating continuous functions into discrete screen segments without sacrificing visual accuracy or frames per second (FPS).

## The Core Challenge: Optimization and Adaptive Sampling

One of the most interesting and instructive aspects of building a grapher from scratch is solving the trade-off between **visual precision** and **performance**.

### Why not use a fixed step?

The simplest way to plot a function $f(x)$ over an interval $[a, b]$ is to divide the domain into $N$ equidistant points with a constant step $\Delta x = \frac{b - a}{N}$ and connect them with line segments. However, this naive approach has two major flaws:

1. **Wasted resources in smooth regions:** If a function is nearly linear (such as $f(x) = 2x + 1$ or the flat sections of a curve), computing thousands of points produces the exact same straight line, bottlenecking the CPU and sending unnecessary vertices to the GPU.
2. **Loss of detail in critical regions:** If the function oscillates rapidly (such as $f(x) = \sin(1/x)$) or has sharp slope changes and asymptotes (such as $f(x) = \tan(x)$), a fixed step that is too large "skips" over peaks and valleys, resulting in jagged, inaccurate plots or visual artifacts.

### How does Graphonaut decide when to plot finely and when not to?

To solve this, the graphing engine implements an **optimization and adaptive sampling system**. Instead of treating the entire domain uniformly, the program dynamically evaluates the local behavior of the function and the camera's zoom level:

* **Curvature and slope-change detection:** As consecutive points are evaluated, the system analyzes how much the curve's inclination varies. If the change in slope between one segment and the next exceeds a tolerance threshold, the region is classified as *high complexity* and subdivided with a much finer step $\Delta x$.
* **Coarse resolution in flat zones:** When the function maintains an approximately straight trend (minimal angular variation), the algorithm allows larger steps, saving mathematical expression evaluations and drastically reducing the number of vertices sent to OpenGL.
* **Adaptation to zoom level and field of view:** Sampling density adjusts based on the visible range of the camera. When zooming in, the system recalculates fine details only within the visible window, avoiding processing regions outside the screen (basic frustum/viewport culling).

Thanks to this approach, an intelligent balance is achieved: **maximum smoothness where the human eye notices curvature, and maximum speed where the geometry is simple**.

## Architecture and Technical Features

* **Dynamic expression evaluation:** Integration with **ExprTk** (`exprtk.hpp`), allowing user-entered mathematical strings to be parsed and compiled for high-performance repeated evaluation.
* **Modern OpenGL graphics pipeline:**
  * Dedicated GLSL shaders for plotting curves and axes (`shader.vs`, `shader.fs`).
  * Shaders for UI elements and bounding boxes (`box.vs`, `box.fs`).
  * Specific shaders for text rendering (`text.vs`, `text.fs`).
* **Interactive camera system:** Encapsulated in `camera.h`, enabling smooth panning across the plane and fluid zooming.
* **Typography rendering:** A combination of **FreeType** for high-quality TrueType (`.ttf`) fonts and `stb_easy_font.h` for lightweight debug or quick UI text.

## Project Structure

```text
Graphonaut/
├── assets/
│   └── fonts/          # TrueType (.ttf) fonts used for UI and labels
├── dlls/               # Dynamic libraries required at runtime (Windows)
├── include/            # Custom header files (camera.h, shader.h)
├── shaders/            # GLSL vertex (.vs) and fragment (.fs) shaders
├── src/                # Main source code (Graphonaut.cpp)
├── vendor/             # Third-party dependencies (GLAD, ExprTk, stb_easy_font)
├── Graphonaut.slnx     # Visual Studio solution file
├── Graphonaut.vcxproj  # Visual Studio project file
└── README.md           # Project documentation
```

## Technologies and Dependencies

| Component | Technology | Role in the Project |
| :--- | :--- | :--- |
| **Language** | C++ | Core logic, data structures, and numerical optimization. |
| **Graphics** | OpenGL + [GLAD](https://glad.dav1d.de/) | Hardware-accelerated rendering and modern OpenGL function loading. |
| **Windowing & Input** | FreeGLUT (`freeglut.dll`) | Graphics context, window management, and keyboard/mouse events. |
| **Math Parser** | [ExprTk](https://github.com/ArashPartow/exprtk) | Fast parsing and evaluation of mathematical formulas. |
| **Typography** | [FreeType](https://freetype.org/) + `stb_easy_font` | Rendering numeric axes, formulas, and on-screen labels. |

## Requirements and Installation

### Prerequisites

* **Windows** operating system.
* **Microsoft Visual Studio** with the *Desktop development with C++* workload.
* Graphics drivers with OpenGL support.

### How to Build and Run

1. Clone this repository:
   ```bash
   git clone https://github.com/carlosquijada211/graphonaut.git
   cd graphonaut
   ```
2. Open `Graphonaut.slnx` (or `Graphonaut.vcxproj`) with **Visual Studio**.
3. Make sure the dynamic libraries `freeglut.dll` and `freetype.dll` (located in `dlls/`) are available in the generated executable directory (e.g., `x64/Debug/` or `x64/Release/`).
4. Select your desired configuration (**Debug** or **Release**) and press **F5** to build and run.

## Key Takeaways

Building **Graphonaut** by hand left behind valuable lessons that remain fundamental in software development:

* Understanding the real computational cost of evaluating a mathematical function thousands of times per second and how algorithmic decisions directly impact visual smoothness.
* Learning how to structure a C++ project by separating responsibilities (camera, shaders, core logic, and third-party dependencies).
* Appreciating manual debugging of linking errors, pointers, and GLSL shaders as the best way to truly understand how a computer works under the hood.

## Author

* **Carlos Quijada** — [@carlosquijada211](https://github.com/carlosquijada211)
