#include "Problem3Canvas.h"

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {
const char* const kBaseTitle = "Extra Credit: Best-Fit Ellipse (Click=Toggle, G=Generate, C=Clear, ESC=Exit)";
const double kRadToDeg = 180.0 / std::atan2(0.0, -1.0);
} // namespace

Problem3Canvas::Problem3Canvas()
    : GridCanvas(GridVisualConfig::kGridDimension)
{
    _fitResult.success = false;
}

Problem3Canvas::~Problem3Canvas()
{
}

void Problem3Canvas::resetAll()
{
    _grid.reset();
    _fitResult = EllipseFitResult();
    _fitResult.success = false;
    setWindowTitle(kBaseTitle);
}

void Problem3Canvas::generateBestFit()
{
    const std::vector<LogicalPoint> selected = _grid.getSelectedLogicalPoints();
    _fitResult = CircleAlgorithms::fitBestEllipse(selected);

    if (_fitResult.success) {
        std::ostringstream summary;
        summary << std::fixed << std::setprecision(2)
                << "Extra Credit | Ellipse: C=(" << _fitResult.center.x << ", " << _fitResult.center.y
                << ") a=" << _fitResult.semiMajor << " b=" << _fitResult.semiMinor
                << " angle=" << (_fitResult.angleRad * kRadToDeg) << " deg"
                << " | RMS=" << _fitResult.rmsRadialError;
        setWindowTitle(summary.str());
        std::cout << summary.str() << std::endl;
    } else {
        setWindowTitle("Extra Credit | " + _fitResult.statusMessage);
        std::cout << "Extra Credit: " << _fitResult.statusMessage << std::endl;
    }
}

void Problem3Canvas::display()
{
    clear();

    drawGridPoints();

    if (_fitResult.success) {
        const GridLayout layout = currentLayout();
        const LogicalPoint centerCanvas = layout.gridToCanvas(_fitResult.center.x, _fitResult.center.y);
        const GLfloat rxPx = static_cast<GLfloat>(_fitResult.semiMajor * layout.cellSize);
        const GLfloat ryPx = static_cast<GLfloat>(_fitResult.semiMinor * layout.cellSize);

        drawEllipse(static_cast<GLfloat>(centerCanvas.x),
                    static_cast<GLfloat>(centerCanvas.y),
                    rxPx,
                    ryPx,
                    static_cast<GLfloat>(_fitResult.angleRad),
                    GridVisualConfig::kUserCircleColor.r,
                    GridVisualConfig::kUserCircleColor.g,
                    GridVisualConfig::kUserCircleColor.b,
                    GridVisualConfig::kThickLineWidthPx);
    }

    swapBuffers();
}

void Problem3Canvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    GridCoord toggled;
    if (_grid.togglePointAtCanvasPos(static_cast<double>(x), static_cast<double>(y),
                                     _width, _height, &toggled)) {
        _fitResult.success = false;

        std::ostringstream title;
        title << "Extra Credit | Selected points: " << _grid.selectedCount()
              << " (G=Fit Ellipse, C=Clear)";
        setWindowTitle(title.str());
        std::cout << "Toggled (" << toggled.col << ", " << toggled.row << ") -> "
                  << (_grid.isSelected(toggled.col, toggled.row) ? "Blue" : "Gray")
                  << " | Total selected: " << _grid.selectedCount() << std::endl;
        refresh();
    }
}

void Problem3Canvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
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
        std::cout << "Extra Credit: Grid and fit cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
