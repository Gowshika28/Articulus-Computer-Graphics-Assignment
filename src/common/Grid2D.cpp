#include "Grid2D.h"
#include <algorithm>
#include <cmath>

GridLayout GridLayout::FromCanvasSize(unsigned int canvasWidth, unsigned int canvasHeight, int gridSize)
{
    const double w = static_cast<double>(std::max(1u, canvasWidth));
    const double h = static_cast<double>(std::max(1u, canvasHeight));
    const int n = std::max(2, gridSize);

    // Reserve one cell spacing of margin on each side so all N points sit cleanly inside the window.
    const double minDim = std::min(w, h);
    const double cellSize = minDim / static_cast<double>(n + 1);
    const double span = static_cast<double>(n - 1) * cellSize;

    GridLayout layout;
    layout.cellSize = cellSize;
    layout.originX = (w - span) * 0.5;
    layout.originY = (h - span) * 0.5;
    return layout;
}

LogicalPoint GridLayout::canvasToGrid(double pixelX, double pixelY) const
{
    if (cellSize <= 0.0) {
        return { 0.0, 0.0 };
    }
    return { (pixelX - originX) / cellSize, (pixelY - originY) / cellSize };
}

LogicalPoint GridLayout::gridToCanvas(double gridX, double gridY) const
{
    return { originX + gridX * cellSize, originY + gridY * cellSize };
}

LogicalPoint GridLayout::gridToCanvas(const GridCoord& coord) const
{
    return gridToCanvas(static_cast<double>(coord.col), static_cast<double>(coord.row));
}

Grid2D::Grid2D(int size)
    : _size(std::max(1, size))
    , _selected(static_cast<std::size_t>(_size * _size), false)
{
}

int Grid2D::size() const
{
    return _size;
}

void Grid2D::reset()
{
    std::fill(_selected.begin(), _selected.end(), false);
}

bool Grid2D::isValidCoord(int col, int row) const
{
    return col >= 0 && col < _size && row >= 0 && row < _size;
}

bool Grid2D::isSelected(int col, int row) const
{
    if (!isValidCoord(col, row)) {
        return false;
    }
    return _selected[static_cast<std::size_t>(row * _size + col)];
}

void Grid2D::setSelected(int col, int row, bool selected)
{
    if (!isValidCoord(col, row)) {
        return;
    }
    _selected[static_cast<std::size_t>(row * _size + col)] = selected;
}

void Grid2D::setSelectedPoints(const std::vector<GridCoord>& coords)
{
    for (std::size_t i = 0; i < coords.size(); ++i) {
        setSelected(coords[i].col, coords[i].row, true);
    }
}

bool Grid2D::togglePointAtCanvasPos(double pixelX, double pixelY,
                                    unsigned int canvasWidth, unsigned int canvasHeight,
                                    GridCoord* outToggled)
{
    const GridLayout layout = GridLayout::FromCanvasSize(canvasWidth, canvasHeight, _size);
    const LogicalPoint gridPos = layout.canvasToGrid(pixelX, pixelY);

    const int col = static_cast<int>(std::llround(gridPos.x));
    const int row = static_cast<int>(std::llround(gridPos.y));
    if (!isValidCoord(col, row)) {
        return false;
    }

    const double dx = gridPos.x - static_cast<double>(col);
    const double dy = gridPos.y - static_cast<double>(row);
    const double dist = std::hypot(dx, dy);
    if (dist > GridVisualConfig::kHitRadiusGridUnits) {
        return false;
    }

    const std::size_t index = static_cast<std::size_t>(row * _size + col);
    _selected[index] = !_selected[index];

    if (outToggled != nullptr) {
        outToggled->col = col;
        outToggled->row = row;
    }
    return true;
}

int Grid2D::selectedCount() const
{
    int count = 0;
    for (std::size_t i = 0; i < _selected.size(); ++i) {
        if (_selected[i]) {
            ++count;
        }
    }
    return count;
}

std::vector<GridCoord> Grid2D::getSelectedCoords() const
{
    std::vector<GridCoord> result;
    for (int row = 0; row < _size; ++row) {
        for (int col = 0; col < _size; ++col) {
            if (isSelected(col, row)) {
                result.push_back({ col, row });
            }
        }
    }
    return result;
}

std::vector<LogicalPoint> Grid2D::getSelectedLogicalPoints() const
{
    std::vector<LogicalPoint> result;
    for (int row = 0; row < _size; ++row) {
        for (int col = 0; col < _size; ++col) {
            if (isSelected(col, row)) {
                result.push_back({ static_cast<double>(col), static_cast<double>(row) });
            }
        }
    }
    return result;
}
