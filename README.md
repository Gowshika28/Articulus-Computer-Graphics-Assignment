# Software Engineer C++ Assignment — Circle Rasterization, Best-Fit Circle & Best-Fit Ellipse

## 1. Assignment Overview

This repository contains the complete, tested implementation of the **Software Engineer C++ Assignment**, preserving the provided OpenGL/GLUT `Canvas` framework and 32-bit `glut32` library:

- **Problem 1 — Circle Rasterization (`Problem1_CircleRasterization.exe`)**: Displays a 20 × 20 grid of 400 gray points. Users press, drag, and release the left mouse button to define an un-snapped circle center and radius; on release, nearest-neighbor grid points are highlighted in blue alongside the original user circle (thick blue) and inner/outer bounding circles (thin red).
- **Problem 2 — Best-Fit Circle (`Problem2_BestFitCircle.exe`)**: Displays a 20 × 20 grid where clicking toggles points between gray and blue. Pressing `G` computes and renders the least-squares best-fit circle; pressing `C` resets the grid.
- **Extra Credit — Best-Fit Ellipse (`Problem3_BestFitEllipse.exe`)**: Extends Problem 2 to compute and render the direct least-squares best-fit ellipse when pressing `G`.

---

## 2. Technologies Used

- **Language**: C++17 (`std::vector`, `std::array`, `std::unique_ptr`, `<cmath>`)
- **Graphics**: OpenGL (`opengl32`, `glu32`) and Win32 GLUT 3.7 (`glut.h`, `glut32.lib`, `glut32.dll`, 32-bit x86)
- **Compiler / IDE**: 32-bit `i686-w64-mingw32-g++` (LLVM-MinGW UCRT) configured for VS Code on Windows (`tasks.json`, `launch.json`, `c_cpp_properties.json`) and `build.ps1`
- **No third-party math/graphics libraries** beyond the supplied GLUT/OpenGL stack

---

## 3. Project Architecture

```text
articulus_assignment/
├── .vscode/
│   ├── c_cpp_properties.json   # VS Code C++ IntelliSense configuration
│   ├── launch.json             # VS Code launch/debug targets
│   └── tasks.json              # VS Code build & test tasks
├── original/                   # Preserved original Assignment.docx and Assignment.zip
├── Assignment/                 # Unpacked outer Assignment.zip
├── Assignment_extracted/       # Unpacked nested VS2013 starter project
├── third_party/glut/           # Supplied glut.h, glut32.lib, glut32.dll (32-bit x86)
├── src/
│   ├── common/
│   │   ├── Canvas.h / .cpp         # Preserved GLUT/OpenGL window wrapper + float/ellipse draw helpers
│   │   ├── Grid2D.h / .cpp         # Logical 20x20 grid state & Canvas<->Grid coordinate transforms
│   │   ├── GridCanvas.h / .cpp     # Shared grid rendering base class (eliminates duplication)
│   │   └── CircleAlgorithms.h/.cpp # Pure math: rasterizeCircle, fitBestCircle, fitBestEllipse
│   ├── problem1/
│   │   ├── Problem1Canvas.h / .cpp
│   │   └── main_problem1.cpp
│   ├── problem2/
│   │   ├── Problem2Canvas.h / .cpp
│   │   └── main_problem2.cpp
│   └── extra_credit/
│       ├── Problem3Canvas.h / .cpp
│       └── main_problem3.cpp
├── tests/
│   ├── test_algorithms.cpp     # Standalone C++ unit tests for all algorithms & edge cases
│   └── verify_gui.ps1          # Automated Windows GUI launch, input simulation & screenshot capture
├── build/bin/                  # Compiled executables + glut32.dll
├── screenshots/                # Captured screenshots from the running applications
├── build.ps1                   # One-command Windows build script
├── ALGORITHM_EXPLANATION.md    # Beginner-friendly math & interview guide
└── README.md                   # This file
```

---

## 4. Explanation of Problem 1 (Circle Rasterization)

- **Strict Space Separation**: `GridLayout` translates mouse pixel coordinates `(px, py)` into continuous grid coordinates `(gx, gy)` without snapping the circle center to integer grid indices.
- **Interactive Dragging**:
  - `GLUT_DOWN`: Clears any previous result, stores the exact continuous center `C = (cx, cy)`, and begins dragging.
  - `GLUT_MOTION`: Updates radius `R = hypot(cursor - C)` continuously and renders a live thick blue preview circle.
  - `GLUT_UP`: Rasterizes the circle in logical grid space, highlights selected grid dots in bright blue (`RGB(0, 0, 255)`), draws the user's original circle in thick blue (`RGB(0, 0, 160)`), and draws the inner and outer bounding circles in thin red (`RGB(255, 0, 0)`).

---

## 5. Explanation of Problem 2 (Best-Fit Circle) & Extra Credit (Best-Fit Ellipse)

- **Problem 2**: Left-clicking within `0.45` grid units of any dot toggles it between gray and blue. Pressing `G` runs two-stage least-squares circle fitting (`fitBestCircle`) and draws the best-fit circle in thick blue. Pressing `C` resets all 400 points to gray and clears the circle.
- **Extra Credit**: Left-clicking toggles dots identically. Pressing `G` runs Halíř & Flusser's direct least-squares ellipse fit (`fitBestEllipse`) requiring at least 5 non-collinear points. Pressing `C` resets the grid.
- **Safe Edge-Case Handling**: Fewer than 3 points (circle) or 5 points (ellipse), coincident points, and collinear configurations are detected via scale-invariant determinant/singularity checks and reported clearly in the console and window title without crashing or producing `NaN`.

---

## 6. Mathematical Formulas & 7. Algorithms Implemented

See [ALGORITHM_EXPLANATION.md](ALGORITHM_EXPLANATION.md) for full derivations, formulas, and interview-ready walkthroughs:
1. **Problem 1**: Row-interval bounding-box pruning in $O(R)$ selecting grid points with $|\|P - C\|_2 - R| \le 0.5$ grid units (plus closest-point fallback for tiny radii), with $R_{\text{inner}} = \min \|P - C\|_2$ and $R_{\text{outer}} = \max \|P - C\|_2$.
2. **Problem 2**: Centroid-centered Kåsa algebraic least squares ($2 \times 2$ linear system) followed by Levenberg-Marquardt geometric refinement minimizing $\sum (\|P_k - C\|_2 - R)^2$.
3. **Extra Credit**: Halíř & Flusser (1998) Schur-complement direct least-squares ellipse fit enforcing $4AC - B^2 > 0$.

---

## 8. Mouse Controls

| Application | Left Click Down | Mouse Drag | Left Click Release |
| :--- | :--- | :--- | :--- |
| **Problem 1** | Resets grid & sets exact circle center | Dynamically updates radius & preview | Rasterizes circle, draws thick blue + thin red circles |
| **Problem 2** | Toggles clicked grid point (Gray ↔ Blue) | — | — |
| **Extra Credit** | Toggles clicked grid point (Gray ↔ Blue) | — | — |

---

## 9. Keyboard Controls

| Key | Problem 1 | Problem 2 | Extra Credit |
| :--- | :--- | :--- | :--- |
| `G` / `g` | — | Compute & draw best-fit circle | Compute & draw best-fit ellipse |
| `C` / `c` | Reset grid to initial gray state | Reset grid & clear fitted circle | Reset grid & clear fitted ellipse |
| `R` / `r` | Reset grid to initial gray state | — | — |
| `ESC` | Exit application | Exit application | Exit application |

---

## 10. Build Instructions

From the project root in PowerShell or VS Code Terminal:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Target all -RunTests
```

Or in VS Code, press `Ctrl+Shift+B` to run the default build task (`Build All (Problems 1, 2, Extra Credit & Tests)`).

---

## 11. Run Instructions

```powershell
cd .\build\bin
.\Problem1_CircleRasterization.exe
.\Problem2_BestFitCircle.exe
.\Problem3_BestFitEllipse.exe
.\test_algorithms.exe
```

(`glut32.dll` is automatically copied into `build\bin\` next to the executables.)

---

## 12. Testing Results

- **Automated C++ Unit Tests (`test_algorithms.exe`)**: **28 / 28 passed, 0 failed**.
- **Automated Windows GUI & Visual Verification (`tests/verify_gui.ps1`)**: All 3 applications (`Problem1_CircleRasterization.exe`, `Problem2_BestFitCircle.exe`, `Problem3_BestFitEllipse.exe`) launched natively, processed simulated Win32 mouse/keyboard events, exited cleanly on `ESC`, and produced verified screenshots in `screenshots/`.

See [TEST_REPORT.md](TEST_REPORT.md) for the complete test matrix.

## 13. Known Limitations

- **Windowing Framework**: Uses the supplied 32-bit `glut32.dll` (`0x014C` x86), so binaries must be built as 32-bit x86 (`i686-w64-mingw32-g++` or Visual Studio `Win32`).
- **Collinear / Insufficient Point Sets**: In Problem 2 (< 3 points or collinear) and Extra Credit (< 5 points or collinear/hyperbolic), no curve is drawn and a diagnostic message is printed to the console and window title bar.
- **Original VS 2013 Solution**: Preserved unmodified under `Assignment_extracted/` (targeting toolset `v120`); VS Code builds use `build.ps1` + `.vscode/tasks.json` with `i686-w64-mingw32-g++`.
