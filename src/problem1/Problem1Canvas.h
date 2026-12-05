#ifndef Problem1Canvas_h
#define Problem1Canvas_h

#include "CircleAlgorithms.h"
#include "GridCanvas.h"

//! Interactive canvas for Problem 1: Circle Rasterization.
//! - Left mouse down sets the exact (un-snapped) circle center and clears any previous result.
//! - Mouse drag updates the circle radius dynamically and displays a live preview.
//! - Left mouse release rasterizes the circle onto the 20x20 grid (blue points) and draws
//!   the original circle (thick blue) plus inner and outer bounding circles (thin red).
class Problem1Canvas : public GridCanvas
{
public:
    Problem1Canvas();
    virtual ~Problem1Canvas();

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMove(int x, int y) override;

private:
    void resetState();
    void updateDragRadius(int pixelX, int pixelY);

private:
    bool _isDragging;
    bool _hasRasterized;
    LogicalPoint _centerGrid;
    double _radiusGrid;
    CircleRasterizationResult _rasterResult;
};

#endif // Problem1Canvas_h
