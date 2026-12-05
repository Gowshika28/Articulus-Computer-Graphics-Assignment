#ifndef Problem2Canvas_h
#define Problem2Canvas_h

#include "CircleAlgorithms.h"
#include "GridCanvas.h"

//! Interactive canvas for Problem 2: Best-Fit Circle.
//! - Left click toggles grid points between gray and blue.
//! - Pressing 'G' computes and displays the least-squares best-fit circle.
//! - Pressing 'C' resets all points to gray and clears the fitted circle.
class Problem2Canvas : public GridCanvas
{
public:
    Problem2Canvas();
    virtual ~Problem2Canvas();

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void resetAll();
    void generateBestFit();

private:
    CircleFitResult _fitResult;
};

#endif // Problem2Canvas_h
