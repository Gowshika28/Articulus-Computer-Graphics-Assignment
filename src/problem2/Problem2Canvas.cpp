#include "Problem2Canvas.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
const char* const kBaseTitle = "Problem 2: Best-Fit Circle (Click=Toggle, G=Generate, C=Clear, ESC=Exit)";
} // namespace

Problem2Canvas::Problem2Canvas()
    : GridCanvas(GridVisualConfig::kGridDimension)
{
    _fitResult.success = false;
}

Problem2Canvas::~Problem2Canvas()
{
}

void Problem2Canvas::resetAll()
{
    _grid.reset();
    _fitResult = CircleFitResult();
    _fitResult.success = false;
    setWindowTitle(kBaseTitle);
}

void Problem2Canvas::generateBestFit()
{
    const std::vector<LogicalPoint> selected = _grid.getSelectedLogicalPoints();
    _fitResult = CircleAlgorithms::fitBestCircle(selected);

    if (_fitResult.success) {
        std::ostringstream summary;
        summary << std::fixed << std::setprecision(3)
                << "Problem 2 | Best-Fit Circle: C=(" << _fitResult.center.x << ", " << _fitResult.center.y
                << ") R=" << _fitResult.radius
                << " | RMS=" << _fitResult.rmsError;
        setWindowTitle(summary.str());
        std::cout << summary.str() << std::endl;
    } else {
        setWindowTitle("Problem 2 | " + _fitResult.statusMessage);
        std::cout << "Problem 2: " << _fitResult.statusMessage << std::endl;
    }
}

void Problem2Canvas::display()
{
    clear();

    drawGridPoints();

    if (_fitResult.success) {
        const GridLayout layout = currentLayout();
        const LogicalPoint centerCanvas = layout.gridToCanvas(_fitResult.center.x, _fitResult.center.y);
        const GLfloat radiusPx = static_cast<GLfloat>(_fitResult.radius * layout.cellSize);

        drawCircle(static_cast<GLfloat>(centerCanvas.x),
                   static_cast<GLfloat>(centerCanvas.y),
                   radiusPx,
                   GridVisualConfig::kUserCircleColor.r,
                   GridVisualConfig::kUserCircleColor.g,
                   GridVisualConfig::kUserCircleColor.b,
                   GridVisualConfig::kThickLineWidthPx);
    }

    swapBuffers();
}

void Problem2Canvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    GridCoord toggled;
    if (_grid.togglePointAtCanvasPos(static_cast<double>(x), static_cast<double>(y),
                                     _width, _height, &toggled)) {
        // Clear any previous fitted circle so the display stays consistent with the edited point set.
        _fitResult.success = false;

        std::ostringstream title;
        title << "Problem 2 | Selected points: " << _grid.selectedCount()
              << " (G=Fit Circle, C=Clear)";
        setWindowTitle(title.str());
        std::cout << "Toggled (" << toggled.col << ", " << toggled.row << ") -> "
                  << (_grid.isSelected(toggled.col, toggled.row) ? "Blue" : "Gray")
                  << " | Total selected: " << _grid.selectedCount() << std::endl;
        refresh();
    }
}

void Problem2Canvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g':
    case 'G':
        generateBestFit();
        refresh();
        break;
    case 'c':
    case 'C':
        resetAll();
        std::cout << "Problem 2: Grid and fit cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
