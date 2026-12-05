#ifndef CircleAlgorithms_h
#define CircleAlgorithms_h

#include "Grid2D.h"
#include <string>
#include <vector>

//! Output of Problem 1: discrete grid points representing a circle and its bounding radii.
struct CircleRasterizationResult
{
    std::vector<GridCoord> selectedPoints;
    double innerRadius;
    double outerRadius;
    bool hasPoints;
};

//! Output of Problem 2: least-squares best-fit circle parameters and diagnostic status.
struct CircleFitResult
{
    bool success;
    LogicalPoint center;
    double radius;
    double rmsError;
    std::string statusMessage;
};

//! Output of Extra Credit: direct least-squares best-fit ellipse parameters and status.
struct EllipseFitResult
{
    bool success;
    LogicalPoint center;
    double semiMajor;
    double semiMinor;
    double angleRad;
    double rmsRadialError;
    std::string statusMessage;
};

namespace CircleAlgorithms {

//! Problem 1: Rasterize a continuous circle (center, radius) onto a gridSize x gridSize grid.
//! All calculations are performed in logical grid space without snapping the circle center.
//! A grid point qualifies as a nearest neighbor if |distance(point, center) - radius| <= 0.5
//! grid units (with a closest-point fallback for very small radii where the band is empty).
CircleRasterizationResult rasterizeCircle(const LogicalPoint& center, double radius, int gridSize);

//! Problem 2: Compute the best-fit circle for a set of selected points using
//! centroid-centered Kasa algebraic initialization followed by Levenberg-Marquardt
//! geometric (orthogonal Euclidean distance) least-squares refinement.
CircleFitResult fitBestCircle(const std::vector<LogicalPoint>& points);

//! Extra Credit: Compute the best-fit ellipse for a set of selected points using
//! Halir & Flusser's numerically stable direct least-squares ellipse fitting algorithm.
EllipseFitResult fitBestEllipse(const std::vector<LogicalPoint>& points);

} // namespace CircleAlgorithms

#endif // CircleAlgorithms_h
