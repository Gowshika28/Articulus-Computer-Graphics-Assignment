#include "GridCanvas.h"

GridCanvas::GridCanvas(int gridSize)
    : _grid(gridSize)
{
}

GridCanvas::~GridCanvas()
{
}

GridLayout GridCanvas::currentLayout() const
{
    return GridLayout::FromCanvasSize(_width, _height, _grid.size());
}

void GridCanvas::drawGridPoints()
{
    const GridLayout layout = currentLayout();
    const int n = _grid.size();

    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            const LogicalPoint canvasPos = layout.gridToCanvas(static_cast<double>(col), static_cast<double>(row));
            const ColorRGB& color = _grid.isSelected(col, row)
                                      ? GridVisualConfig::kBluePointColor
                                      : GridVisualConfig::kGrayPointColor;
            drawPoint(static_cast<GLfloat>(canvasPos.x),
                      static_cast<GLfloat>(canvasPos.y),
                      color.r, color.g, color.b,
                      GridVisualConfig::kPointDiameterPx);
        }
    }
}
