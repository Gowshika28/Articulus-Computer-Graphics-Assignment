#ifndef Grid2D_h
#define Grid2D_h

#include <vector>

//! Continuous 2D point in either logical grid space or canvas pixel space.
struct LogicalPoint
{
    double x;
    double y;
};

//! Discrete integer grid coordinate (column, row) in [0, size - 1].
struct GridCoord
{
    int col;
    int row;
};

//! RGB color triplet (0-255 per channel).
struct ColorRGB
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

//! Shared visual constants for the 20x20 grid applications.
namespace GridVisualConfig {
const int kGridDimension = 20;
const unsigned int kDefaultWindowWidth = 512;
const unsigned int kDefaultWindowHeight = 512;
const float kPointDiameterPx = 10.5f;
const float kThinLineWidthPx = 1.3f;
const float kThickLineWidthPx = 3.0f;
const double kHitRadiusGridUnits = 0.45;

const ColorRGB kGrayPointColor = { 190, 190, 190 };
const ColorRGB kBluePointColor = { 0, 0, 255 };
const ColorRGB kUserCircleColor = { 0, 0, 160 };
const ColorRGB kBoundCircleColor = { 255, 0, 0 };
} // namespace GridVisualConfig

//! Represents the mapping between canvas pixel coordinates and the logical [0, N-1] grid space.
//! Keeping this transform explicit enforces a strict separation between screen rendering and math logic.
struct GridLayout
{
    double originX;
    double originY;
    double cellSize;

    //! Compute a centered, square grid layout for a canvas of the given pixel dimensions.
    static GridLayout FromCanvasSize(unsigned int canvasWidth, unsigned int canvasHeight, int gridSize);

    //! Convert a pixel coordinate on the canvas into continuous logical grid coordinates.
    LogicalPoint canvasToGrid(double pixelX, double pixelY) const;

    //! Convert a continuous logical grid coordinate into canvas pixel coordinates.
    LogicalPoint gridToCanvas(double gridX, double gridY) const;

    //! Convert a discrete grid cell coordinate into canvas pixel coordinates.
    LogicalPoint gridToCanvas(const GridCoord& coord) const;
};

//! Encapsulates the 20x20 grid state (selected/blue vs. unselected/gray) and point queries.
class Grid2D
{
public:
    //! Construct a square grid of size x size points (default 20x20 = 400 points), initially all unselected.
    explicit Grid2D(int size = GridVisualConfig::kGridDimension);

    //! Return the grid dimension N (for an N x N grid).
    int size() const;

    //! Reset all grid points to their default unselected (gray) state.
    void reset();

    //! Return true if (col, row) is within [0, size - 1].
    bool isValidCoord(int col, int row) const;

    //! Return true if the grid point at (col, row) is currently selected (blue).
    bool isSelected(int col, int row) const;

    //! Set the selection state of the grid point at (col, row).
    void setSelected(int col, int row, bool selected);

    //! Select a batch of grid coordinates (ignoring any out-of-bounds coordinates).
    void setSelectedPoints(const std::vector<GridCoord>& coords);

    //! Toggle the selection state of the grid point closest to a canvas pixel click,
    //! provided the click lies within GridVisualConfig::kHitRadiusGridUnits of that point.
    //! \return true if a grid point was hit and toggled, false otherwise.
    bool togglePointAtCanvasPos(double pixelX, double pixelY,
                                unsigned int canvasWidth, unsigned int canvasHeight,
                                GridCoord* outToggled = nullptr);

    //! Return the count of currently selected points.
    int selectedCount() const;

    //! Return all currently selected points as discrete grid coordinates.
    std::vector<GridCoord> getSelectedCoords() const;

    //! Return all currently selected points in continuous logical grid coordinates.
    std::vector<LogicalPoint> getSelectedLogicalPoints() const;

private:
    int _size;
    std::vector<bool> _selected;
};

#endif // Grid2D_h
