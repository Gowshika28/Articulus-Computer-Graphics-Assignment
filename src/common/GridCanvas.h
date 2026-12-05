#ifndef GridCanvas_h
#define GridCanvas_h

#include "Canvas.h"
#include "Grid2D.h"

//! GridCanvas extends Canvas with shared 20x20 grid state and rendering logic
//! so Problem 1, Problem 2, and Extra Credit do not duplicate grid drawing code.
class GridCanvas : public Canvas
{
public:
    explicit GridCanvas(int gridSize = GridVisualConfig::kGridDimension);
    virtual ~GridCanvas();

protected:
    //! Render all grid points (gray when unselected, bright blue when selected).
    void drawGridPoints();

    //! Return the active layout mapping between canvas pixels and logical grid coordinates.
    GridLayout currentLayout() const;

protected:
    Grid2D _grid;
};

#endif // GridCanvas_h
