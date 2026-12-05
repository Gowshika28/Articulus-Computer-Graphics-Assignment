# Algorithm & Mathematics Explanation

This document explains the geometric representations and algorithms used across all parts of the assignment in clear, intuitive English—including step-by-step derivations and examples suitable for a technical interview.

---

## 1. Separation of Coordinate Spaces (`GridLayout`)

A key engineering requirement is separating **canvas pixel space** from **logical 20 × 20 grid space**:

- **Canvas pixel space** `(px, py)`: origin at the top-left corner of the window, X increasing right, Y increasing down, measured in pixels (for example `0..512`).
- **Logical grid space** `(gx, gy)`: continuous real-valued coordinates where the 20 × 20 grid points live at exact integer coordinates `(col, row)` with `col, row ∈ {0, 1, ..., 19}`.

Given window dimensions `(W, H)` and `N = 20`:
```text
cellSize = min(W, H) / (N + 1)
span     = (N - 1) * cellSize
originX  = (W - span) / 2
originY  = (H - span) / 2
```

Mapping formulas:
- **Canvas → Grid**: `gx = (px - originX) / cellSize`, `gy = (py - originY) / cellSize`
- **Grid → Canvas**: `px = originX + gx * cellSize`, `py = originY + gy * cellSize`

**Why this matters:**
1. The circle center `(cx, cy)` in Problem 1 is stored as a continuous `double` pair in grid space without rounding to integers—so it is never snapped to a grid dot.
2. All mathematical algorithms (`rasterizeCircle`, `fitBestCircle`, `fitBestEllipse`) are completely independent of OpenGL, GLUT, and window resolution. Resizing the window automatically scales the visual rendering without changing any logical math.

---

## 2. Problem 1: Circle Rasterization (`rasterizeCircle`)

### Intuitive Idea
Suppose a user clicks at an arbitrary continuous point $C = (c_x, c_y)$ (for example `(12.5, 8.5)`, halfway between four grid dots) and drags to radius $R = 6.185$ grid units.

Which grid points $P = (i, j)$ "nearest represent" the circle?

In a unit-spaced grid (distance `1.0` between adjacent horizontal/vertical neighbors), each point owns a radial band of width `1.0` (`±0.5` grid units) centered along the ideal circle boundary. Therefore, a grid point $P = (i, j)$ qualifies if its Euclidean distance $d = \sqrt{(i - c_x)^2 + (j - c_y)^2}$ satisfies:

$$|d - R| \le 0.5$$

Equivalently, $d \in [\max(0, R - 0.5),\; R + 0.5]$.

### Why `0.5` Grid Units?
- Along any ray from the circle center, consecutive grid lines are separated by at most `1.0` unit (horizontally/vertically) or $\approx 0.707$ diagonally. A half-width of `0.5` captures the nearest grid point(s) to the curve at every angle without leaving gaps for $R \ge 0.5$, while keeping the selected ring tightly bounded.
- Every selected point lies between the **inner circle** and **outer circle**:
  - $R_{\text{inner}} = \min_{P \in S} \|P - C\|_2 \ge R - 0.5$
  - $R_{\text{outer}} = \max_{P \in S} \|P - C\|_2 \le R + 0.5$
- Comparing against the reference screenshot (`image2.png` in `Assignment.docx`) confirms this exact rule: for $C = (12.5, 8.5)$ and $R \approx 6.185$, points at $d = \sqrt{32.5} \approx 5.701$ and $d = \sqrt{44.5} \approx 6.671$ are selected, while $d = \sqrt{30.5} \approx 5.523$ and $d = \sqrt{48.5} \approx 6.964$ are excluded.

### Efficient $O(R)$ Row-Interval Algorithm
Instead of checking all $N^2 = 400$ points unconditionally (which would be $O(N^2)$ on larger grids), `rasterizeCircle` restricts rows to the bounding box:
`row ∈ [max(0, floor(cy - (R + 0.5))), min(N - 1, ceil(cy + (R + 0.5)))]`.

For each row $j$ with vertical offset $dy = j - c_y$:
1. Outer chord half-width: $\Delta x_{\text{outer}} = \sqrt{(R + 0.5)^2 - dy^2}$.
2. If $|dy| \ge R - 0.5$ (top/bottom caps, or $R \le 0.5$), all integer columns in $[c_x - \Delta x_{\text{outer}}, c_x + \Delta x_{\text{outer}}]$ qualify directly.
3. Otherwise, compute the inner chord half-width $\Delta x_{\text{inner}} = \sqrt{(R - 0.5)^2 - dy^2}$ and directly emit only the two left and right arc intervals!

**Edge Case Fallback:** If the user draws a tiny circle (e.g. $R = 0.15$ centered at `(3.5, 3.5)`) where no grid point lies within `0.5` units of $R$, the function safely falls back to selecting the closest grid point(s) minimizing $|d - R|$.

---

## 3. Problem 2: Best-Fit Circle (`fitBestCircle`)

### Goal
Given $M \ge 3$ user-selected points $P_k = (x_k, y_k)$, find the center $C = (c_x, c_y)$ and radius $R > 0$ that minimize the **sum of squared Euclidean (geometric) radial errors**:

$$E(c_x, c_y, R) = \sum_{k=1}^{M} \left( \sqrt{(x_k - c_x)^2 + (y_k - c_y)^2} - R \right)^2$$

### Why Two Stages? (Kåsa Initialization + Levenberg-Marquardt Refinement)
Nonlinear least squares needs a good starting point. We combine two classic methods:

#### Stage 1: Centroid-Centered Kåsa Algebraic Fit (Closed-Form, $O(M)$)
1. Shift points to their centroid $(\bar{x}, \bar{y})$: $u_k = x_k - \bar{x}$, $v_k = y_k - \bar{y}$.
   Centering prevents catastrophic cancellation when coordinates are large or offset from `(0, 0)`.
2. Expand the algebraic error $(u_k - a)^2 + (v_k - b)^2 - R^2 = 0$ as a linear equation in $(a, b, c)$ where $c = R^2 - a^2 - b^2$.
3. Because $\sum u_k = 0$ and $\sum v_k = 0$, the $3 \times 3$ normal equations simplify to a $2 \times 2$ linear system:
   $$\begin{bmatrix} S_{uu} & S_{uv} \\ S_{uv} & S_{vv} \end{bmatrix} \begin{bmatrix} a \\ b \end{bmatrix} = \frac{1}{2} \begin{bmatrix} S_{uuu} + S_{uvv} \\ S_{uuv} + S_{vvv} \end{bmatrix}$$
4. **Exact Collinearity Check:** The determinant $\det = S_{uu} S_{vv} - S_{uv}^2$ vanishes *if and only if* all points lie on a single straight line. Checking $|\det| \le 10^{-10}(S_{uu} + S_{vv})^2$ cleanly detects collinear configurations before any division occurs.

#### Stage 2: Levenberg-Marquardt Geometric Refinement
Kåsa's algebraic fit minimizes squared *area* residuals $(d_k^2 - R^2)^2$, which slightly underestimates $R$ when points only cover a short arc.
Starting from Kåsa's $(c_x, c_y, R)$, we run damped Gauss-Newton (Levenberg-Marquardt) on the true radial residuals $r_k = d_k - R$:
- Jacobian row for point $k$: $J_k = \left[\frac{c_x - x_k}{d_k},\; \frac{c_y - y_k}{d_k},\; -1\right]$.
- Solve $(J^T J + \lambda I)\,\Delta = -J^T r$, reducing damping $\lambda$ on improvement and increasing $\lambda$ otherwise.
- Typically converges to $10^{-10}$ precision in 3–8 iterations.

### Example
For points `(0, 5)`, `(5, 0)`, `(10, 5)`:
- Centroid is `(5, 10/3)`.
- Kåsa + LM recovers exact center `C = (5.0, 5.0)`, radius `R = 5.0`, and `RMS = 0.0`.

---

## 4. Extra Credit: Best-Fit Ellipse (`fitBestEllipse`)

### Mathematical Formulation
A general conic is defined by:
$$A x^2 + B x y + C y^2 + D x + E y + F = 0$$
It represents an **ellipse** if and only if the quadratic discriminant satisfies:
$$4AC - B^2 > 0$$

### Halíř & Flusser (1998) Direct Least-Squares Fit
Standard naive least squares can fit a hyperbola or parabola when points only sample part of an ellipse. Fitzgibbon, Pilu & Fisher (1999) constrained the problem using $4AC - B^2 = 1$, and **Halíř & Flusser (1998)** stabilized it numerically by eliminating the linear parameters via a Schur complement:

1. **Normalize points:** Subtract centroid $(\bar{x}, \bar{y})$ and divide by RMS radius `scale` so coordinates have unit magnitude.
2. **Partition scatter matrices:**
   - $D_1 = [u_k^2,\; u_k v_k,\; v_k^2]$ (quadratic part)
   - $D_2 = [u_k,\; v_k,\; 1]$ (linear part)
   - $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$ (each is $3 \times 3$).
3. **Schur complement:** If $S_3$ is singular (fewer than 5 points or collinear), reject safely. Otherwise compute:
   $$T = -S_3^{-1} S_2^T, \qquad M = C_1^{-1}(S_1 + S_2 T)$$
   where $C_1^{-1} = \begin{bmatrix} 0 & 0 & 1/2 \\ 0 & -1 & 0 \\ 1/2 & 0 & 0 \end{bmatrix}$.
4. **Exact $3 \times 3$ Eigenproblem:** Solve the characteristic cubic of $M$ via Vieta's trigonometric / Cardano formula + Newton polishing, compute nullspace eigenvectors $\mathbf{a}_1 = [A, B, C]^T$, and pick the eigenvector satisfying $4AC - B^2 > 0$ with minimum residual.
5. **Convert back to geometry:** Compute $\mathbf{a}_2 = T \mathbf{a}_1 = [D, E, F]^T$, extract center $(u_0, v_0)$, semi-axes $(a, b)$, and tilt angle $\theta$, then un-scale back to grid space.
