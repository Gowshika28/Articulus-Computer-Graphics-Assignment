#include "Problem1Canvas.h"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
const char* const kBaseTitle = "Problem 1: Circle Rasterization (Drag to Draw, C=Clear, ESC=Exit)";
} // namespace

Problem1Canvas::Problem1Canvas()
    : GridCanvas(GridVisualConfig::kGridDimension)
    , _isDragging(false)
    , _hasRasterized(false)
    , _centerGrid{ 0.0, 0.0 }
    , _radiusGrid(0.0)
{
}

Problem1Canvas::~Problem1Canvas()
{
}

void Problem1Canvas::resetState()
{
    _grid.reset();
    _isDragging = false;
    _hasRasterized = false;
    _radiusGrid = 0.0;
    _rasterResult = CircleRasterizationResult();
    setWindowTitle(kBaseTitle);
}

void Problem1Canvas::updateDragRadius(int pixelX, int pixelY)
{
    const GridLayout layout = currentLayout();
    const LogicalPoint cursorGrid = layout.canvasToGrid(static_cast<double>(pixelX), static_cast<double>(pixelY));
    _radiusGrid = std::hypot(cursorGrid.x - _centerGrid.x, cursorGrid.y - _centerGrid.y);
}

void Problem1Canvas::display()
{
    clear();

    // Draw the 20x20 grid (gray points, plus blue selected points after release).
    drawGridPoints();

    const GridLayout layout = currentLayout();
    const LogicalPoint centerCanvas = layout.gridToCanvas(_centerGrid.x, _centerGrid.y);

    if (_isDragging && _radiusGrid > 0.0) {
        // Live preview circle while user holds and drags the left mouse button.
        const GLfloat radiusPx = static_cast<GLfloat>(_radiusGrid * layout.cellSize);
        drawCircle(static_cast<GLfloat>(centerCanvas.x),
                   static_cast<GLfloat>(centerCanvas.y),
                   radiusPx,
                   GridVisualConfig::kUserCircleColor.r,
                   GridVisualConfig::kUserCircleColor.g,
                   GridVisualConfig::kUserCircleColor.b,
                   GridVisualConfig::kThickLineWidthPx);
    } else if (_hasRasterized) {
        // 1. Original user-specified circle in thick blue.
        const GLfloat userRadiusPx = static_cast<GLfloat>(_radiusGrid * layout.cellSize);
        drawCircle(static_cast<GLfloat>(centerCanvas.x),
                   static_cast<GLfloat>(centerCanvas.y),
                   userRadiusPx,
                   GridVisualConfig::kUserCircleColor.r,
                   GridVisualConfig::kUserCircleColor.g,
                   GridVisualConfig::kUserCircleColor.b,
                   GridVisualConfig::kThickLineWidthPx);

        // 2. Inner and outer circles for the highlighted point set in thin red.
        if (_rasterResult.hasPoints) {
            if (_rasterResult.innerRadius > 0.0) {
                const GLfloat innerPx = static_cast<GLfloat>(_rasterResult.innerRadius * layout.cellSize);
                drawCircle(static_cast<GLfloat>(centerCanvas.x),
                           static_cast<GLfloat>(centerCanvas.y),
                           innerPx,
                           GridVisualConfig::kBoundCircleColor.r,
                           GridVisualConfig::kBoundCircleColor.g,
                           GridVisualConfig::kBoundCircleColor.b,
                           GridVisualConfig::kThinLineWidthPx);
            }
            if (_rasterResult.outerRadius > 0.0) {
                const GLfloat outerPx = static_cast<GLfloat>(_rasterResult.outerRadius * layout.cellSize);
                drawCircle(static_cast<GLfloat>(centerCanvas.x),
                           static_cast<GLfloat>(centerCanvas.y),
                           outerPx,
                           GridVisualConfig::kBoundCircleColor.r,
                           GridVisualConfig::kBoundCircleColor.g,
                           GridVisualConfig::kBoundCircleColor.b,
                           GridVisualConfig::kThinLineWidthPx);
            }
        }
    }

    swapBuffers();
}

void Problem1Canvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    if (state == GLUT_DOWN) {
        // Starting a new circle returns the grid to its initial gray state.
        resetState();
        const GridLayout layout = currentLayout();
        _centerGrid = layout.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
        _isDragging = true;
        _radiusGrid = 0.0;
        refresh();
    } else if (state == GLUT_UP && _isDragging) {
        updateDragRadius(x, y);
        _isDragging = false;

        if (_radiusGrid <= 1e-4) {
            // Simple click without drag: keep grid cleanly reset.
            resetState();
            refresh();
            return;
        }

        _rasterResult = CircleAlgorithms::rasterizeCircle(_centerGrid, _radiusGrid, _grid.size());
        _grid.setSelectedPoints(_rasterResult.selectedPoints);
        _hasRasterized = true;

        std::ostringstream summary;
        summary << std::fixed << std::setprecision(2)
                << "Problem 1 | C=(" << _centerGrid.x << ", " << _centerGrid.y
                << ") R=" << _radiusGrid
                << " | Points=" << _rasterResult.selectedPoints.size()
                << " | Inner=" << _rasterResult.innerRadius
                << " Outer=" << _rasterResult.outerRadius;
        setWindowTitle(summary.str());
        std::cout << summary.str() << std::endl;

        refresh();
    }
}

void Problem1Canvas::onMouseMove(int x, int y)
{
    if (!_isDragging) {
        return;
    }
    updateDragRadius(x, y);
    refresh();
}

void Problem1Canvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'c':
    case 'C':
    case 'r':
    case 'R':
        resetState();
        std::cout << "Problem 1: Grid reset." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
