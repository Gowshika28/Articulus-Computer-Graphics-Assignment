#include "CircleAlgorithms.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace {

const double kHalfGridBand = 0.5;
const double kTieEpsilon = 1e-9;
const double kPi = std::atan2(0.0, -1.0);

//! Append integer x in [xStart, xEnd] for row `row` if inside [0, gridSize - 1].
void appendRowInterval(int row, int xStart, int xEnd, int gridSize,
                       const LogicalPoint& center,
                       std::vector<GridCoord>& outPoints,
                       double& minDist, double& maxDist)
{
    const int clampedStart = std::max(0, xStart);
    const int clampedEnd = std::min(gridSize - 1, xEnd);
    const double dy = static_cast<double>(row) - center.y;

    for (int col = clampedStart; col <= clampedEnd; ++col) {
        const double dx = static_cast<double>(col) - center.x;
        const double d = std::hypot(dx, dy);
        outPoints.push_back({ col, row });
        minDist = std::min(minDist, d);
        maxDist = std::max(maxDist, d);
    }
}

//! Invert a 3x3 matrix using Gaussian elimination with partial pivoting.
//! Returns false if the matrix is singular or ill-conditioned.
bool invert3x3(const std::array<std::array<double, 3>, 3>& mat,
               std::array<std::array<double, 3>, 3>& invOut)
{
    double aug[3][6] = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            aug[r][c] = mat[r][c];
            aug[r][c + 3] = (r == c) ? 1.0 : 0.0;
        }
    }

    double normScale = 0.0;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            normScale = std::max(normScale, std::abs(mat[r][c]));
        }
    }
    if (normScale <= 1e-14) {
        return false;
    }

    for (int col = 0; col < 3; ++col) {
        int pivotRow = col;
        double maxVal = std::abs(aug[col][col]);
        for (int r = col + 1; r < 3; ++r) {
            if (std::abs(aug[r][col]) > maxVal) {
                maxVal = std::abs(aug[r][col]);
                pivotRow = r;
            }
        }
        if (maxVal <= 1e-12 * normScale) {
            return false;
        }
        if (pivotRow != col) {
            for (int c = 0; c < 6; ++c) {
                std::swap(aug[col][c], aug[pivotRow][c]);
            }
        }

        const double pivot = aug[col][col];
        for (int c = 0; c < 6; ++c) {
            aug[col][c] /= pivot;
        }
        for (int r = 0; r < 3; ++r) {
            if (r == col) {
                continue;
            }
            const double factor = aug[r][col];
            for (int c = 0; c < 6; ++c) {
                aug[r][c] -= factor * aug[col][c];
            }
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            invOut[r][c] = aug[r][c + 3];
        }
    }
    return true;
}

//! Find all distinct real eigenvalues of a 3x3 real matrix M by solving its characteristic cubic.
std::vector<double> realEigenvalues3x3(const std::array<std::array<double, 3>, 3>& m)
{
    // Characteristic polynomial: lambda^3 + c2*lambda^2 + c1*lambda + c0 = 0
    const double trace = m[0][0] + m[1][1] + m[2][2];
    const double m01 = m[0][1] * m[1][0];
    const double m02 = m[0][2] * m[2][0];
    const double m12 = m[1][2] * m[2][1];
    const double c2 = -trace;
    const double c1 = (m[0][0] * m[1][1] - m01)
                    + (m[0][0] * m[2][2] - m02)
                    + (m[1][1] * m[2][2] - m12);
    const double det =
        m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
        m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
        m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    const double c0 = -det;

    // Depress cubic via lambda = t - c2 / 3 -> t^3 + p*t + q = 0
    const double shift = c2 / 3.0;
    const double p = c1 - c2 * c2 / 3.0;
    const double q = (2.0 * c2 * c2 * c2) / 27.0 - (c1 * c2) / 3.0 + c0;
    const double discriminant = (q * q) / 4.0 + (p * p * p) / 27.0;

    std::vector<double> roots;
    if (discriminant > 1e-14) {
        // One real root
        const double sqrtD = std::sqrt(discriminant);
        const double u = std::cbrt(-q * 0.5 + sqrtD);
        const double v = std::cbrt(-q * 0.5 - sqrtD);
        roots.push_back(u + v - shift);
    } else if (std::abs(discriminant) <= 1e-14) {
        if (std::abs(q) <= 1e-14) {
            roots.push_back(-shift);
        } else {
            const double u = std::cbrt(-q * 0.5);
            roots.push_back(2.0 * u - shift);
            roots.push_back(-u - shift);
        }
    } else {
        // Three distinct real roots (trigonometric Vieta formula)
        const double r = std::sqrt(-p / 3.0);
        double cosArg = (-q * 0.5) / (r * r * r);
        cosArg = std::max(-1.0, std::min(1.0, cosArg));
        const double phi = std::acos(cosArg);
        for (int k = 0; k < 3; ++k) {
            const double t = 2.0 * r * std::cos((phi + 2.0 * kPi * k) / 3.0);
            roots.push_back(t - shift);
        }
    }

    // Polish each root with a few Newton-Raphson iterations on f(x) = x^3 + c2 x^2 + c1 x + c0
    for (std::size_t i = 0; i < roots.size(); ++i) {
        double x = roots[i];
        for (int iter = 0; iter < 6; ++iter) {
            const double fx = ((x + c2) * x + c1) * x + c0;
            const double dfx = (3.0 * x + 2.0 * c2) * x + c1;
            if (std::abs(dfx) <= 1e-15) {
                break;
            }
            x -= fx / dfx;
        }
        roots[i] = x;
    }
    return roots;
}

//! Compute a unit-length nullspace vector of (M - lambda * I) by taking cross products of rows.
bool nullVectorForEigenvalue(const std::array<std::array<double, 3>, 3>& m,
                             double lambda,
                             std::array<double, 3>& outVec)
{
    std::array<std::array<double, 3>, 3> rows = m;
    rows[0][0] -= lambda;
    rows[1][1] -= lambda;
    rows[2][2] -= lambda;

    auto cross = [](const std::array<double, 3>& a, const std::array<double, 3>& b) {
        return std::array<double, 3>{
            a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0]
        };
    };

    const std::array<std::array<double, 3>, 3> candidates = {
        cross(rows[0], rows[1]),
        cross(rows[0], rows[2]),
        cross(rows[1], rows[2])
    };

    double bestNorm = 0.0;
    std::array<double, 3> bestVec = { 0.0, 0.0, 0.0 };
    for (int i = 0; i < 3; ++i) {
        const double n = std::sqrt(candidates[i][0] * candidates[i][0] +
                                   candidates[i][1] * candidates[i][1] +
                                   candidates[i][2] * candidates[i][2]);
        if (n > bestNorm) {
            bestNorm = n;
            bestVec = candidates[i];
        }
    }

    if (bestNorm <= 1e-15) {
        return false;
    }

    outVec = { bestVec[0] / bestNorm, bestVec[1] / bestNorm, bestVec[2] / bestNorm };
    return true;
}

} // namespace

namespace CircleAlgorithms {

CircleRasterizationResult rasterizeCircle(const LogicalPoint& center, double radius, int gridSize)
{
    CircleRasterizationResult result;
    result.innerRadius = 0.0;
    result.outerRadius = 0.0;
    result.hasPoints = false;

    if (gridSize <= 0 || !std::isfinite(center.x) || !std::isfinite(center.y) ||
        !std::isfinite(radius) || radius < 0.0) {
        return result;
    }

    // Primary rasterization rule: all grid points inside the radial band [R - 0.5, R + 0.5].
    // Instead of testing all N^2 grid points, prune to the circle's bounding rows and compute
    // the exact column intervals per row in O(R) total work.
    const double rOuter = radius + kHalfGridBand;
    const double rInner = std::max(0.0, radius - kHalfGridBand);
    const double rOuterSq = rOuter * rOuter;
    const double rInnerSq = rInner * rInner;

    const int rowMin = std::max(0, static_cast<int>(std::floor(center.y - rOuter)));
    const int rowMax = std::min(gridSize - 1, static_cast<int>(std::ceil(center.y + rOuter)));

    double minDist = std::numeric_limits<double>::infinity();
    double maxDist = 0.0;

    for (int row = rowMin; row <= rowMax; ++row) {
        const double dy = static_cast<double>(row) - center.y;
        const double dySq = dy * dy;
        if (dySq > rOuterSq) {
            continue;
        }

        const double dxOuter = std::sqrt(std::max(0.0, rOuterSq - dySq));
        const int xOuterMin = static_cast<int>(std::ceil(center.x - dxOuter - kTieEpsilon));
        const int xOuterMax = static_cast<int>(std::floor(center.x + dxOuter + kTieEpsilon));
        if (xOuterMin > xOuterMax) {
            continue;
        }

        if (rInner <= 0.0 || dySq >= rInnerSq) {
            // Entire outer span is inside the band (either R <= 0.5 or row is in top/bottom cap).
            appendRowInterval(row, xOuterMin, xOuterMax, gridSize, center,
                              result.selectedPoints, minDist, maxDist);
        } else {
            // Two symmetric arcs: [xOuterMin, xInnerLeft] and [xInnerRight, xOuterMax].
            const double dxInner = std::sqrt(std::max(0.0, rInnerSq - dySq));
            const int xInnerLeft = static_cast<int>(std::floor(center.x - dxInner + kTieEpsilon));
            const int xInnerRight = static_cast<int>(std::ceil(center.x + dxInner - kTieEpsilon));

            if (xInnerLeft >= xInnerRight) {
                appendRowInterval(row, xOuterMin, xOuterMax, gridSize, center,
                                  result.selectedPoints, minDist, maxDist);
            } else {
                if (xOuterMin <= xInnerLeft) {
                    appendRowInterval(row, xOuterMin, xInnerLeft, gridSize, center,
                                      result.selectedPoints, minDist, maxDist);
                }
                if (xInnerRight <= xOuterMax) {
                    appendRowInterval(row, xInnerRight, xOuterMax, gridSize, center,
                                      result.selectedPoints, minDist, maxDist);
                }
            }
        }
    }

    // Fallback for tiny circles (e.g., R < 0.21 centered inside a grid cell) or circles completely
    // outside the grid where no grid point fell within 0.5 units of the boundary.
    if (result.selectedPoints.empty()) {
        double bestErr = std::numeric_limits<double>::infinity();
        for (int row = 0; row < gridSize; ++row) {
            const double dy = static_cast<double>(row) - center.y;
            for (int col = 0; col < gridSize; ++col) {
                const double dx = static_cast<double>(col) - center.x;
                const double d = std::hypot(dx, dy);
                const double err = std::abs(d - radius);
                if (err + kTieEpsilon < bestErr) {
                    bestErr = err;
                    result.selectedPoints.clear();
                    result.selectedPoints.push_back({ col, row });
                    minDist = d;
                    maxDist = d;
                } else if (std::abs(err - bestErr) <= kTieEpsilon) {
                    result.selectedPoints.push_back({ col, row });
                    minDist = std::min(minDist, d);
                    maxDist = std::max(maxDist, d);
                }
            }
        }
    }

    if (!result.selectedPoints.empty()) {
        result.hasPoints = true;
        result.innerRadius = minDist;
        result.outerRadius = maxDist;
    }
    return result;
}

CircleFitResult fitBestCircle(const std::vector<LogicalPoint>& points)
{
    CircleFitResult result;
    result.success = false;
    result.center = { 0.0, 0.0 };
    result.radius = 0.0;
    result.rmsError = 0.0;

    const std::size_t n = points.size();
    if (n < 3) {
        result.statusMessage = "Need at least 3 non-collinear points to fit a circle (currently selected: " +
                               std::to_string(n) + ").";
        return result;
    }

    // Step 1: Center points around their centroid to improve numerical conditioning.
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        meanX += points[i].x;
        meanY += points[i].y;
    }
    meanX /= static_cast<double>(n);
    meanY /= static_cast<double>(n);

    double suu = 0.0, suv = 0.0, svv = 0.0;
    double suuu = 0.0, suuv = 0.0, suvv = 0.0, svvv = 0.0;

    for (std::size_t i = 0; i < n; ++i) {
        const double u = points[i].x - meanX;
        const double v = points[i].y - meanY;
        const double uu = u * u;
        const double vv = v * v;
        suu += uu;
        suv += u * v;
        svv += vv;
        suuu += uu * u;
        suuv += uu * v;
        suvv += u * vv;
        svvv += vv * v;
    }

    const double trace = suu + svv;
    if (trace <= 1e-12) {
        result.statusMessage = "Selected points are coincident; cannot fit a circle.";
        return result;
    }

    // Step 2: Kasa algebraic least-squares fit (2x2 system in centered coordinates).
    const double det = suu * svv - suv * suv;
    if (std::abs(det) <= 1e-10 * trace * trace) {
        result.statusMessage = "Selected points are collinear; cannot define a unique circle.";
        return result;
    }

    const double rhs1 = 0.5 * (suuu + suvv);
    const double rhs2 = 0.5 * (suuv + svvv);
    const double uc = (rhs1 * svv - rhs2 * suv) / det;
    const double vc = (suu * rhs2 - suv * rhs1) / det;

    double cx = meanX + uc;
    double cy = meanY + vc;
    double radius = std::sqrt(std::max(0.0, uc * uc + vc * vc + trace / static_cast<double>(n)));

    // Step 3: Levenberg-Marquardt geometric refinement minimizing sum (||P_i - C|| - R)^2.
    auto computeCost = [&](double testCx, double testCy, double testR) {
        double cost = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            const double d = std::hypot(points[i].x - testCx, points[i].y - testCy);
            const double e = d - testR;
            cost += e * e;
        }
        return cost;
    };

    double currentCost = computeCost(cx, cy, radius);
    double lambda = 1e-4;

    for (int iter = 0; iter < 30; ++iter) {
        // Normal equations J^T J * delta = -J^T r for parameters (cx, cy, R)
        double h[3][3] = {};
        double g[3] = {};

        for (std::size_t i = 0; i < n; ++i) {
            const double dx = cx - points[i].x;
            const double dy = cy - points[i].y;
            const double dist = std::hypot(dx, dy);
            if (dist <= 1e-12) {
                continue;
            }
            const double res = dist - radius;
            const double j0 = dx / dist;
            const double j1 = dy / dist;
            const double j2 = -1.0;

            h[0][0] += j0 * j0; h[0][1] += j0 * j1; h[0][2] += j0 * j2;
            h[1][1] += j1 * j1; h[1][2] += j1 * j2;
            h[2][2] += j2 * j2;

            g[0] += j0 * res;
            g[1] += j1 * res;
            g[2] += j2 * res;
        }
        h[1][0] = h[0][1];
        h[2][0] = h[0][2];
        h[2][1] = h[1][2];

        std::array<std::array<double, 3>, 3> damped = {{
            {{ h[0][0] + lambda, h[0][1],          h[0][2] }},
            {{ h[1][0],          h[1][1] + lambda, h[1][2] }},
            {{ h[2][0],          h[2][1],          h[2][2] + lambda }}
        }};

        std::array<std::array<double, 3>, 3> invDamped;
        if (!invert3x3(damped, invDamped)) {
            lambda *= 10.0;
            continue;
        }

        const double dCx = -(invDamped[0][0] * g[0] + invDamped[0][1] * g[1] + invDamped[0][2] * g[2]);
        const double dCy = -(invDamped[1][0] * g[0] + invDamped[1][1] * g[1] + invDamped[1][2] * g[2]);
        const double dR  = -(invDamped[2][0] * g[0] + invDamped[2][1] * g[1] + invDamped[2][2] * g[2]);

        const double stepNorm = std::sqrt(dCx * dCx + dCy * dCy + dR * dR);
        if (stepNorm < 1e-10) {
            break;
        }

        const double nextCx = cx + dCx;
        const double nextCy = cy + dCy;
        const double nextR  = radius + dR;
        if (nextR > 0.0 && std::isfinite(nextCx) && std::isfinite(nextCy) && std::isfinite(nextR)) {
            const double nextCost = computeCost(nextCx, nextCy, nextR);
            if (nextCost <= currentCost) {
                cx = nextCx;
                cy = nextCy;
                radius = nextR;
                currentCost = nextCost;
                lambda = std::max(1e-9, lambda * 0.25);
                continue;
            }
        }
        lambda *= 10.0;
        if (lambda > 1e8) {
            break;
        }
    }

    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(radius) || radius <= 1e-9) {
        result.statusMessage = "Degenerate point configuration; unable to fit a valid circle.";
        return result;
    }

    result.success = true;
    result.center = { cx, cy };
    result.radius = radius;
    result.rmsError = std::sqrt(currentCost / static_cast<double>(n));
    result.statusMessage = "Best-fit circle computed successfully.";
    return result;
}

EllipseFitResult fitBestEllipse(const std::vector<LogicalPoint>& points)
{
    EllipseFitResult result;
    result.success = false;
    result.center = { 0.0, 0.0 };
    result.semiMajor = 0.0;
    result.semiMinor = 0.0;
    result.angleRad = 0.0;
    result.rmsRadialError = 0.0;

    const std::size_t n = points.size();
    if (n < 5) {
        result.statusMessage = "Need at least 5 non-collinear points to fit an ellipse (currently selected: " +
                               std::to_string(n) + ").";
        return result;
    }

    // Center and normalize point coordinates for numerical conditioning.
    double meanX = 0.0;
    double meanY = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        meanX += points[i].x;
        meanY += points[i].y;
    }
    meanX /= static_cast<double>(n);
    meanY /= static_cast<double>(n);

    double meanSqRadius = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double dx = points[i].x - meanX;
        const double dy = points[i].y - meanY;
        meanSqRadius += dx * dx + dy * dy;
    }
    const double scale = std::sqrt(meanSqRadius / static_cast<double>(n));
    if (scale <= 1e-12) {
        result.statusMessage = "Selected points are coincident; cannot fit an ellipse.";
        return result;
    }

    // Build scatter sub-matrices S1 = D1^T D1, S2 = D1^T D2, S3 = D2^T D2
    // where D1_i = [u^2, u*v, v^2] and D2_i = [u, v, 1] in normalized coordinates.
    std::array<std::array<double, 3>, 3> s1 = {};
    std::array<std::array<double, 3>, 3> s2 = {};
    std::array<std::array<double, 3>, 3> s3 = {};

    for (std::size_t i = 0; i < n; ++i) {
        const double u = (points[i].x - meanX) / scale;
        const double v = (points[i].y - meanY) / scale;
        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                s1[r][c] += d1[r] * d1[c];
                s2[r][c] += d1[r] * d2[c];
                s3[r][c] += d2[r] * d2[c];
            }
        }
    }

    // S3 is singular when points are collinear or fail to span 2D space.
    std::array<std::array<double, 3>, 3> s3Inv;
    if (!invert3x3(s3, s3Inv)) {
        result.statusMessage = "Selected points are collinear or degenerate; cannot fit an ellipse.";
        return result;
    }

    // T = -S3^-1 * S2^T
    std::array<std::array<double, 3>, 3> tMat = {};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += s3Inv[r][k] * s2[c][k];
            }
            tMat[r][c] = -sum;
        }
    }

    // Reduced scatter matrix M0 = S1 + S2 * T
    std::array<std::array<double, 3>, 3> m0 = s1;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += s2[r][k] * tMat[k][c];
            }
            m0[r][c] += sum;
        }
    }

    // Apply C1^-1 = [[0, 0, 0.5], [0, -1, 0], [0.5, 0, 0]] to obtain M = C1^-1 * M0.
    std::array<std::array<double, 3>, 3> mMat = {{
        {{  0.5 * m0[2][0],  0.5 * m0[2][1],  0.5 * m0[2][2] }},
        {{ -1.0 * m0[1][0], -1.0 * m0[1][1], -1.0 * m0[1][2] }},
        {{  0.5 * m0[0][0],  0.5 * m0[0][1],  0.5 * m0[0][2] }}
    }};

    // Find eigenvector a1 = [a, b, c]^T satisfying ellipse constraint 4*a*c - b^2 > 0.
    const std::vector<double> eigVals = realEigenvalues3x3(mMat);
    bool foundEllipse = false;
    std::array<double, 3> a1 = { 0.0, 0.0, 0.0 };
    double bestResidual = std::numeric_limits<double>::infinity();

    for (std::size_t i = 0; i < eigVals.size(); ++i) {
        std::array<double, 3> vec;
        if (!nullVectorForEigenvalue(mMat, eigVals[i], vec)) {
            continue;
        }
        const double disc = 4.0 * vec[0] * vec[2] - vec[1] * vec[1];
        if (disc > 1e-10) {
            // Evaluate algebraic scatter value a1^T M0 a1; the optimal ellipse minimizes this.
            double cost = 0.0;
            for (int r = 0; r < 3; ++r) {
                for (int c = 0; c < 3; ++c) {
                    cost += vec[r] * m0[r][c] * vec[c];
                }
            }
            if (cost < bestResidual) {
                bestResidual = cost;
                a1 = vec;
                foundEllipse = true;
            }
        }
    }

    if (!foundEllipse) {
        result.statusMessage = "Selected points do not define a valid ellipse (degenerate or hyperbolic configuration).";
        return result;
    }

    // Linear coefficients a2 = T * a1 = [d, e, f]^T in normalized coordinates.
    std::array<double, 3> a2 = { 0.0, 0.0, 0.0 };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            a2[r] += tMat[r][c] * a1[c];
        }
    }

    // Extract center, semi-axes, and orientation in normalized coordinates, then un-scale.
    double A = a1[0];
    double B = a1[1];
    double C = a1[2];
    double D = a2[0];
    double E = a2[1];
    double F = a2[2];

    const double denom = B * B - 4.0 * A * C; // < 0 for ellipse
    if (denom >= -1e-12) {
        result.statusMessage = "Conic fit is not an ellipse (discriminant non-negative).";
        return result;
    }

    const double u0 = (2.0 * C * D - B * E) / denom;
    const double v0 = (2.0 * A * E - B * D) / denom;

    // Evaluate constant term shifted to center: F_c = A*u0^2 + B*u0*v0 + C*v0^2 + D*u0 + E*v0 + F.
    // Standard form around center: A*(u-u0)^2 + B*(u-u0)*(v-v0) + C*(v-v0)^2 = -F_c.
    const double fc = A * u0 * u0 + B * u0 * v0 + C * v0 * v0 + D * u0 + E * v0 + F;
    const double rhs = -fc;
    if (std::abs(rhs) <= 1e-14) {
        result.statusMessage = "Degenerate zero-area ellipse.";
        return result;
    }

    // Ensure positive-definite quadratic form on LHS (flip signs if needed).
    if ((A + C) * rhs < 0.0) {
        result.statusMessage = "Degenerate imaginary ellipse (no real locus).";
        return result;
    }

    const double normFactor = 1.0 / rhs;
    const double An = A * normFactor;
    const double Bn = B * normFactor;
    const double Cn = C * normFactor;

    const double diff = An - Cn;
    const double root = std::hypot(diff, Bn);
    const double lambda1 = 0.5 * ((An + Cn) - root);
    const double lambda2 = 0.5 * ((An + Cn) + root);
    if (lambda1 <= 1e-12 || lambda2 <= 1e-12) {
        result.statusMessage = "Degenerate unbounded or collapsed ellipse.";
        return result;
    }

    // Semi-axes in normalized space: 1 / sqrt(lambda)
    const double rxNorm = 1.0 / std::sqrt(lambda1); // larger semi-axis
    const double ryNorm = 1.0 / std::sqrt(lambda2); // smaller semi-axis

    double theta = 0.0;
    if (std::abs(Bn) > 1e-14 || std::abs(diff) > 1e-14) {
        theta = 0.5 * std::atan2(Bn, diff);
        // Align theta with the major axis (eigenvalue lambda1 = (An + Cn - root)/2).
        // For An*x^2 + Bn*x*y + Cn*y^2, rotation by 0.5*atan2(Bn, An-Cn) gives lambda_max along x
        // if An > Cn; adding pi/2 swaps to the smaller eigenvalue (semi-major axis).
        theta += kPi * 0.5;
    }

    result.center = { meanX + u0 * scale, meanY + v0 * scale };
    result.semiMajor = rxNorm * scale;
    result.semiMinor = ryNorm * scale;
    if (result.semiMajor < result.semiMinor) {
        std::swap(result.semiMajor, result.semiMinor);
        theta += kPi * 0.5;
    }

    // Wrap angle into [-pi/2, pi/2] for clean reporting.
    while (theta > kPi * 0.5) theta -= kPi;
    while (theta <= -kPi * 0.5) theta += kPi;
    result.angleRad = theta;

    if (!std::isfinite(result.center.x) || !std::isfinite(result.center.y) ||
        !std::isfinite(result.semiMajor) || !std::isfinite(result.semiMinor) ||
        result.semiMajor > 500.0 || result.semiMinor <= 1e-6) {
        result.statusMessage = "Fitted ellipse is numerically unstable or unbounded for these points.";
        return result;
    }

    // Compute approximate RMS radial distance error from points to the ellipse curve.
    const double cosT = std::cos(-result.angleRad);
    const double sinT = std::sin(-result.angleRad);
    double sumSqErr = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double dx = points[i].x - result.center.x;
        const double dy = points[i].y - result.center.y;
        const double lx = dx * cosT - dy * sinT;
        const double ly = dx * sinT + dy * cosT;
        const double phi = std::atan2(ly / result.semiMinor, lx / result.semiMajor);
        const double ex = result.semiMajor * std::cos(phi);
        const double ey = result.semiMinor * std::sin(phi);
        const double d = std::hypot(lx - ex, ly - ey);
        sumSqErr += d * d;
    }

    result.rmsRadialError = std::sqrt(sumSqErr / static_cast<double>(n));
    result.success = true;
    result.statusMessage = "Best-fit ellipse computed successfully.";
    return result;
}

} // namespace CircleAlgorithms
