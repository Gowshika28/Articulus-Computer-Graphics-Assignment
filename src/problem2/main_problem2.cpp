#include "Problem2Canvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    Problem2Canvas* canvas = new Problem2Canvas();
    canvas->create(GridVisualConfig::kDefaultWindowWidth,
                   GridVisualConfig::kDefaultWindowHeight,
                   "Problem 2: Best-Fit Circle (Click=Toggle, G=Generate, C=Clear, ESC=Exit)");
    glutMainLoop();
    return 0;
}
