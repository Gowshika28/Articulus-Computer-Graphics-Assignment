#include "Problem3Canvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    Problem3Canvas* canvas = new Problem3Canvas();
    canvas->create(GridVisualConfig::kDefaultWindowWidth,
                   GridVisualConfig::kDefaultWindowHeight,
                   "Extra Credit: Best-Fit Ellipse (Click=Toggle, G=Generate, C=Clear, ESC=Exit)");
    glutMainLoop();
    return 0;
}
