#ifndef Problem3Canvas_h
#define Problem3Canvas_h

#include "CircleAlgorithms.h"
#include "GridCanvas.h"

//! Interactive canvas for Extra Credit: Best-Fit Ellipse.
//! - Left click toggles grid points between gray and blue.
//! - Pressing 'G' computes and displays the direct least-squares best-fit ellipse.
//! - Pressing 'C' resets all points to gray and clears the fitted ellipse.
class Problem3Canvas : public GridCanvas
{
public:
    Problem3Canvas();
    virtual ~Problem3Canvas();

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void resetAll();
    void generateBestFit();

private:
    EllipseFitResult _fitResult;
};

#endif // Problem3Canvas_h
