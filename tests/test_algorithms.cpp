#include "CircleAlgorithms.h"
#include "Grid2D.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int gPassCount = 0;
int gFailCount = 0;

void check(bool condition, const std::string& name, const std::string& detail = "")
{
    if (condition) {
        ++gPassCount;
        std::cout << "[PASS] " << name << std::endl;
    } else {
        ++gFailCount;
        std::cout << "[FAIL] " << name;
        if (!detail.empty()) {
            std::cout << " -> " << detail;
        }
        std::cout << std::endl;
    }
}

bool nearVal(double a, double b, double tol = 1e-3)
{
    return std::abs(a - b) <= tol;
}

// Reference O(N^2) brute-force check to verify our O(R) row-interval rasterizer matches 100%.
std::vector<GridCoord> bruteForceBand(const LogicalPoint& center, double radius, int gridSize)
{
    std::vector<GridCoord> pts;
    for (int r = 0; r < gridSize; ++r) {
        for (int c = 0; c < gridSize; ++c) {
            const double d = std::hypot(static_cast<double>(c) - center.x,
                                        static_cast<double>(r) - center.y);
            if (std::abs(d - radius) <= 0.5) {
                pts.push_back({ c, r });
            }
        }
    }
    return pts;
}

bool sameCoords(const std::vector<GridCoord>& a, const std::vector<GridCoord>& b)
{
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].col != b[i].col || a[i].row != b[i].row) return false;
    }
    return true;
}

} // namespace

int main()
{
    std::cout << "=== Running Automated Unit Tests ===" << std::endl;

    // -------------------------------------------------------------------------
    // Grid2D & Coordinate Separation Tests
    // -------------------------------------------------------------------------
    {
        Grid2D grid(20);
        check(grid.size() == 20 && grid.selectedCount() == 0, "Grid2D initializes 20x20 all gray");

        const GridLayout layout = GridLayout::FromCanvasSize(512, 512, 20);
        const LogicalPoint px = layout.gridToCanvas(12.5, 8.5);
        const LogicalPoint back = layout.canvasToGrid(px.x, px.y);
        check(nearVal(back.x, 12.5, 1e-9) && nearVal(back.y, 8.5, 1e-9),
              "GridLayout preserves un-snapped fractional coordinates");

        const LogicalPoint p00 = layout.gridToCanvas(0, 0);
        check(grid.togglePointAtCanvasPos(p00.x + 2.0, p00.y - 2.0, 512, 512),
              "Grid2D toggles point near (0,0) to blue");
        check(grid.isSelected(0, 0) && grid.selectedCount() == 1,
              "Grid2D reports (0,0) selected");
        check(grid.togglePointAtCanvasPos(p00.x, p00.y, 512, 512),
              "Grid2D toggles point (0,0) back to gray");
        check(!grid.isSelected(0, 0) && grid.selectedCount() == 0,
              "Grid2D reports (0,0) deselected");

        check(!grid.togglePointAtCanvasPos(1.0, 1.0, 512, 512),
              "Grid2D ignores click in empty margin outside hit radius");

        grid.setSelected(5, 7, true);
        grid.reset();
        check(grid.selectedCount() == 0, "Grid2D reset clears all selections");
    }

    // -------------------------------------------------------------------------
    // Problem 1: Circle Rasterization Tests
    // -------------------------------------------------------------------------
    {
        // 1. Reference screenshot case: un-snapped center (12.5, 8.5), R = 6.185
        const LogicalPoint cRef = { 12.5, 8.5 };
        const double rRef = 6.185;
        const CircleRasterizationResult resRef = CircleAlgorithms::rasterizeCircle(cRef, rRef, 20);
        const std::vector<GridCoord> expectedRef = bruteForceBand(cRef, rRef, 20);
        check(resRef.hasPoints && sameCoords(resRef.selectedPoints, expectedRef),
              "P1: Fractional center (12.5, 8.5), R=6.185 matches exact band");
        check(resRef.innerRadius <= rRef && resRef.outerRadius >= rRef &&
              resRef.innerRadius >= rRef - 0.5 && resRef.outerRadius <= rRef + 0.5,
              "P1: Inner <= R <= Outer within [R-0.5, R+0.5]");

        // 2. Circle centered exactly on a grid point (10, 10), R = 5.0
        const LogicalPoint cGrid = { 10.0, 10.0 };
        const CircleRasterizationResult resGrid = CircleAlgorithms::rasterizeCircle(cGrid, 5.0, 20);
        check(resGrid.hasPoints && sameCoords(resGrid.selectedPoints, bruteForceBand(cGrid, 5.0, 20)),
              "P1: Grid-centered circle (10, 10), R=5.0 matches exact band");
        check(nearVal(resGrid.innerRadius, 5.0, 1e-6),
              "P1: Grid-centered R=5.0 has innerRadius == 5.0");

        // 3. Small circle inside a cell (3.5, 3.5), R = 0.15 (triggers nearest fallback)
        const CircleRasterizationResult resTiny = CircleAlgorithms::rasterizeCircle({ 3.5, 3.5 }, 0.15, 20);
        check(resTiny.hasPoints && resTiny.selectedPoints.size() == 4,
              "P1: Tiny circle at cell center selects 4 symmetric nearest points");

        // 4. Small circle R = 1.0
        const CircleRasterizationResult resSmall = CircleAlgorithms::rasterizeCircle({ 4.2, 4.7 }, 1.0, 20);
        check(resSmall.hasPoints && sameCoords(resSmall.selectedPoints, bruteForceBand({ 4.2, 4.7 }, 1.0, 20)),
              "P1: Small circle R=1.0 matches exact band");

        // 5. Large circle clipping against window/grid boundaries
        const CircleRasterizationResult resLarge = CircleAlgorithms::rasterizeCircle({ 2.0, 2.0 }, 15.0, 20);
        bool allInBounds = true;
        for (std::size_t i = 0; i < resLarge.selectedPoints.size(); ++i) {
            const GridCoord& p = resLarge.selectedPoints[i];
            if (p.col < 0 || p.col >= 20 || p.row < 0 || p.row >= 20) allInBounds = false;
        }
        check(resLarge.hasPoints && allInBounds &&
              sameCoords(resLarge.selectedPoints, bruteForceBand({ 2.0, 2.0 }, 15.0, 20)),
              "P1: Large boundary-clipped circle stays within [0,19] and matches exact band");
    }

    // -------------------------------------------------------------------------
    // Problem 2: Best-Fit Circle Tests
    // -------------------------------------------------------------------------
    {
        // 1. Insufficient points (0, 1, 2)
        check(!CircleAlgorithms::fitBestCircle({}).success, "P2: 0 points rejected safely");
        check(!CircleAlgorithms::fitBestCircle({ { 5.0, 5.0 } }).success, "P2: 1 point rejected safely");
        check(!CircleAlgorithms::fitBestCircle({ { 5.0, 5.0 }, { 9.0, 5.0 } }).success,
              "P2: 2 points rejected safely");

        // 2. Degenerate collinear points (horizontal, vertical, diagonal)
        check(!CircleAlgorithms::fitBestCircle({ { 1, 5 }, { 5, 5 }, { 10, 5 }, { 15, 5 } }).success,
              "P2: Horizontal collinear points rejected safely");
        check(!CircleAlgorithms::fitBestCircle({ { 4, 1 }, { 4, 6 }, { 4, 12 } }).success,
              "P2: Vertical collinear points rejected safely");
        check(!CircleAlgorithms::fitBestCircle({ { 2, 2 }, { 6, 6 }, { 11, 11 }, { 15, 15 } }).success,
              "P2: Diagonal collinear points rejected safely");

        // 3. Exact 3-point circle: (0, 5), (5, 0), (10, 5) -> C=(5,5), R=5
        const CircleFitResult fit3 = CircleAlgorithms::fitBestCircle({ { 0, 5 }, { 5, 0 }, { 10, 5 } });
        check(fit3.success && nearVal(fit3.center.x, 5.0) && nearVal(fit3.center.y, 5.0) &&
              nearVal(fit3.radius, 5.0) && nearVal(fit3.rmsError, 0.0, 1e-6),
              "P2: Exact 3-point circle recovers C=(5,5), R=5");

        // 4. Short arc on grid points (tests Levenberg-Marquardt geometric accuracy)
        // Center (10, 10), R = 8: points at (2, 10), (10, 2), (18, 10), (10, 18), (4, 5), (16, 5)
        const std::vector<LogicalPoint> arcPts = {
            { 9.0, 2.0 }, { 10.0, 2.0 }, { 11.0, 2.0 }, { 14.0, 3.0 }, { 6.0, 3.0 }
        };
        const CircleFitResult fitArc = CircleAlgorithms::fitBestCircle(arcPts);
        check(fitArc.success && fitArc.rmsError < 0.3 && fitArc.radius > 4.0 && fitArc.radius < 15.0,
              "P2: Short arc fit converges cleanly with low RMS error");

        // 5. Noisy rasterized circle recovery
        const CircleRasterizationResult raster = CircleAlgorithms::rasterizeCircle({ 9.3, 10.4 }, 5.7, 20);
        std::vector<LogicalPoint> rasterPts;
        for (std::size_t i = 0; i < raster.selectedPoints.size(); ++i) {
            rasterPts.push_back({ static_cast<double>(raster.selectedPoints[i].col),
                                  static_cast<double>(raster.selectedPoints[i].row) });
        }
        const CircleFitResult fitRaster = CircleAlgorithms::fitBestCircle(rasterPts);
        check(fitRaster.success &&
              nearVal(fitRaster.center.x, 9.3, 0.25) &&
              nearVal(fitRaster.center.y, 10.4, 0.25) &&
              nearVal(fitRaster.radius, 5.7, 0.25),
              "P2: Recovers original circle from rasterized grid points within 0.25 grid units");
    }

    // -------------------------------------------------------------------------
    // Extra Credit: Best-Fit Ellipse Tests
    // -------------------------------------------------------------------------
    {
        // 1. Insufficient and degenerate points
        check(!CircleAlgorithms::fitBestEllipse({ { 1, 1 }, { 2, 2 }, { 3, 4 }, { 5, 1 } }).success,
              "EC: <5 points rejected safely");
        check(!CircleAlgorithms::fitBestEllipse({ { 1, 3 }, { 3, 3 }, { 5, 3 }, { 7, 3 }, { 9, 3 } }).success,
              "EC: Collinear 5 points rejected safely");

        // 2. Exact axis-aligned ellipse: C=(9.5, 10.5), a=6.0, b=3.0
        std::vector<LogicalPoint> axisEllipse;
        const double pi = std::atan2(0.0, -1.0);
        for (int k = 0; k < 12; ++k) {
            const double t = (2.0 * pi * k) / 12.0;
            axisEllipse.push_back({ 9.5 + 6.0 * std::cos(t), 10.5 + 3.0 * std::sin(t) });
        }
        const EllipseFitResult eAxis = CircleAlgorithms::fitBestEllipse(axisEllipse);
        check(eAxis.success &&
              nearVal(eAxis.center.x, 9.5, 1e-3) && nearVal(eAxis.center.y, 10.5, 1e-3) &&
              nearVal(eAxis.semiMajor, 6.0, 1e-3) && nearVal(eAxis.semiMinor, 3.0, 1e-3),
              "EC: Recovers exact axis-aligned ellipse parameters");

        // 3. Rotated ellipse: C=(10, 9), a=7.0, b=2.5, angle=35 deg
        const double angle = 35.0 * pi / 180.0;
        std::vector<LogicalPoint> rotEllipse;
        for (int k = 0; k < 10; ++k) {
            const double t = (2.0 * pi * k) / 10.0;
            const double lx = 7.0 * std::cos(t);
            const double ly = 2.5 * std::sin(t);
            rotEllipse.push_back({
                10.0 + lx * std::cos(angle) - ly * std::sin(angle),
                9.0  + lx * std::sin(angle) + ly * std::cos(angle)
            });
        }
        const EllipseFitResult eRot = CircleAlgorithms::fitBestEllipse(rotEllipse);
        check(eRot.success &&
              nearVal(eRot.center.x, 10.0, 1e-3) && nearVal(eRot.center.y, 9.0, 1e-3) &&
              nearVal(eRot.semiMajor, 7.0, 1e-3) && nearVal(eRot.semiMinor, 2.5, 1e-3) &&
              nearVal(eRot.angleRad, angle, 1e-3),
              "EC: Recovers exact rotated ellipse (center, semi-axes, 35 deg angle)");
    }

    std::cout << "=== Summary: " << gPassCount << " passed, " << gFailCount << " failed ===" << std::endl;
    return (gFailCount == 0) ? 0 : 1;
}
