#include "Canvas.h"
#include <cmath>

namespace {
const GLfloat kDefaultPointSize = 10.0f;
const GLfloat kDefaultLineWidth = 1.3f;
const int kCircleSlices = 144;
const GLfloat kTwoPi = 2.0f * std::atan2(0.0f, -1.0f);
} // namespace

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
    : _width(0)
    , _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMove(int /*x*/, int /*y*/)
{
    // Default implementation does nothing; subclasses override if drag tracking is needed.
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::setWindowTitle(const std::string& title)
{
    glutSetWindowTitle(title.c_str());
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPoint(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), red, green, blue, kDefaultPointSize);
}

void Canvas::drawPoint(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue, GLfloat pointSize)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glPointSize(pointSize);
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
    glPointSize(kDefaultPointSize);
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircle(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy),
               static_cast<GLfloat>(radius), red, green, blue, kDefaultLineWidth);
}

void Canvas::drawCircle(GLfloat cx, GLfloat cy, GLfloat radius,
                        GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    drawEllipse(cx, cy, radius, radius, 0.0f, red, green, blue, lineWidth);
}

void Canvas::drawEllipse(GLfloat cx, GLfloat cy, GLfloat rx, GLfloat ry, GLfloat angleRad,
                         GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    if (rx <= 0.0f || ry <= 0.0f) {
        return;
    }

    const GLfloat cosA = std::cos(angleRad);
    const GLfloat sinA = std::sin(angleRad);
    const GLfloat deltaAngle = kTwoPi / static_cast<GLfloat>(kCircleSlices);

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < kCircleSlices; ++i, t += deltaAngle) {
        const GLfloat localX = rx * std::cos(t);
        const GLfloat localY = ry * std::sin(t);
        const GLfloat canvasX = cx + localX * cosA - localY * sinA;
        const GLfloat canvasY = cy + localX * sinA + localY * cosA;
        const GLfloat glY = static_cast<GLfloat>(_height) - canvasY;
        glVertex2f(canvasX + 0.5f, glY + 0.5f);
    }
    glEnd();
    glLineWidth(kDefaultLineWidth);
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = (height == 0) ? 1 : height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

namespace {

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMove(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

} // namespace

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = (height == 0) ? 1 : height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glPointSize(kDefaultPointSize);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
