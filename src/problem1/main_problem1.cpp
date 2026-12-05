#include "Problem1Canvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    Problem1Canvas* canvas = new Problem1Canvas();
    canvas->create(GridVisualConfig::kDefaultWindowWidth,
                   GridVisualConfig::kDefaultWindowHeight,
                   "Problem 1: Circle Rasterization (Drag to Draw, C=Clear, ESC=Exit)");
    glutMainLoop();
    return 0;
}
