# Test Report

## 1. Build Verification

- **Compiler**: `i686-w64-mingw32-g++.exe` (32-bit x86 target, LLVM-MinGW UCRT 23.1.6)
- **Flags**: `-std=c++17 -O2 -static -Wall -Wextra -pedantic -D_STDCALL_SUPPORTED -DGLUT_DISABLE_ATEXIT_HACK -DGLUT_NO_LIB_PRAGMA`
- **Linked Libraries**: `third_party/glut/glut32.lib`, `opengl32`, `glu32`, `winmm`, `gdi32`
- **Build Command**: `powershell -ExecutionPolicy Bypass -File .\build.ps1 -Target all -RunTests`
- **Result**: All 4 executables (`test_algorithms.exe`, `Problem1_CircleRasterization.exe`, `Problem2_BestFitCircle.exe`, `Problem3_BestFitEllipse.exe`) built with **0 errors and 0 warnings**.

## 2. Automated Unit Tests (`build/bin/test_algorithms.exe`)

Total: **28 passed, 0 failed**.

| Category | Test Case | Status | Verification Type |
| :--- | :--- | :--- | :--- |
| Grid2D | Initializes 20×20 all gray (0 selected) | PASS | Automated C++ |
| GridLayout | Preserves un-snapped fractional coordinates | PASS | Automated C++ |
| Grid2D | Toggles point near `(0,0)` to blue | PASS | Automated C++ |
| Grid2D | Reports `(0,0)` selected | PASS | Automated C++ |
| Grid2D | Toggles point `(0,0)` back to gray | PASS | Automated C++ |
| Grid2D | Reports `(0,0)` deselected | PASS | Automated C++ |
| Grid2D | Ignores click in empty margin outside hit radius | PASS | Automated C++ |
| Grid2D | Reset clears all selections | PASS | Automated C++ |
| Problem 1 | Fractional center `(12.5, 8.5)`, `R=6.185` matches exact `\|d-R\|<=0.5` band | PASS | Automated C++ |
| Problem 1 | `innerRadius <= R <= outerRadius` within `[R-0.5, R+0.5]` | PASS | Automated C++ |
| Problem 1 | Grid-centered `(10, 10)`, `R=5.0` matches exact band | PASS | Automated C++ |
| Problem 1 | Grid-centered `R=5.0` has `innerRadius == 5.0` | PASS | Automated C++ |
| Problem 1 | Tiny circle at `(3.5, 3.5)`, `R=0.15` selects 4 nearest points | PASS | Automated C++ |
| Problem 1 | Small circle `R=1.0` matches exact band | PASS | Automated C++ |
| Problem 1 | Large boundary-clipped circle `(2, 2)`, `R=15` stays in `[0,19]` | PASS | Automated C++ |
| Problem 2 | 0 points rejected safely | PASS | Automated C++ |
| Problem 2 | 1 point rejected safely | PASS | Automated C++ |
| Problem 2 | 2 points rejected safely | PASS | Automated C++ |
| Problem 2 | Horizontal collinear points rejected safely | PASS | Automated C++ |
| Problem 2 | Vertical collinear points rejected safely | PASS | Automated C++ |
| Problem 2 | Diagonal collinear points rejected safely | PASS | Automated C++ |
| Problem 2 | Exact 3-point circle recovers `C=(5,5), R=5` (`RMS < 1e-6`) | PASS | Automated C++ |
| Problem 2 | Short arc fit converges cleanly with low RMS error | PASS | Automated C++ |
| Problem 2 | Recovers original circle from rasterized grid points within `0.25` units | PASS | Automated C++ |
| Extra Credit | `< 5` points rejected safely | PASS | Automated C++ |
| Extra Credit | Collinear 5 points rejected safely | PASS | Automated C++ |
| Extra Credit | Exact axis-aligned ellipse recovered (`a=6, b=3`) | PASS | Automated C++ |
| Extra Credit | Exact rotated ellipse recovered (`a=7, b=2.5, 35°`) | PASS | Automated C++ |

## 3. Automated GUI Verification (`tests/verify_gui.ps1`)

All 3 executables were launched as native Windows OpenGL/GLUT processes, driven via Win32 mouse/keyboard messages, and visually verified via captured screenshots:

| Application | Scenario Tested | Status | Screenshot |
| :--- | :--- | :--- | :--- |
| Problem 1 | Initial 20×20 gray grid display | PASS | `screenshots/problem1_initial_grid.png` |
| Problem 1 | Left-down + mouse drag live preview circle | PASS | `screenshots/problem1_dragging.png` |
| Problem 1 | Release: blue dots + thick blue circle + thin red inner/outer circles | PASS | `screenshots/problem1_rasterized.png` |
| Problem 1 | Second drag resets previous circle and rasterizes new grid-centered circle | PASS | `screenshots/problem1_second_circle.png` |
| Problem 1 | `ESC` exits cleanly | PASS | Verified exit code |
| Problem 2 | `G` with 0 points and 3 collinear points (no crash) | PASS | Verified process alive |
| Problem 2 | Toggle point blue then back to gray, select circle points, press `G` | PASS | `screenshots/problem2_best_fit_circle.png` |
| Problem 2 | Press `C` resets all points to gray and clears circle | PASS | `screenshots/problem2_cleared.png` |
| Problem 2 | `ESC` exits cleanly | PASS | Verified exit code |
| Extra Credit | Select tilted ellipse points, press `G` draws best-fit ellipse | PASS | `screenshots/problem3_best_fit_ellipse.png` |
| Extra Credit | `ESC` exits cleanly | PASS | Verified exit code |
