#include <iostream>
#include <GLUT/glut.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using Point = std::pair<int, int>;

// bresenham.cpp
std::vector<Point> bresenham(int x0, int y0, int x1, int y1);

// polygon_fill.cpp
std::vector<Point> fillPolygon(
    const std::vector<Point>& vertices,
    int& scanBegin,
    int& scanEnd
);

namespace {

constexpr int HEADER_HEIGHT = 100;
constexpr int PICK_RADIUS = 15;

enum class Mode { Line, Polygon };
Mode mode = Mode::Line;

int windowWidth = 960;
int windowHeight = 680;

// 第 1 题的状态
Point p0{130, 180};
Point p1{780, 500};
std::vector<Point> linePixels;
bool waitingForP1 = false;
bool showExamples = true;

// 第 3 题的状态
std::vector<Point> vertices;
std::vector<Point> fillPixels;
int scanBegin = 0;
int scanEnd = 0;
bool showFill = true;

// 直线模式下 0、1 分别代表 P0、P1；多边形模式下表示顶点下标。
int draggedIndex = -1;

// ---------- 公共绘图函数 ----------

void drawText(int x, int y, const std::string& text) {
    glRasterPos2i(x, y);
    for (unsigned char character : text) {
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13, character);
    }
}

void drawPixels(const std::vector<Point>& pixels) {
    glBegin(GL_POINTS);
    for (const auto& [x, y] : pixels) {
        glVertex2i(x, y);
    }
    glEnd();
}

void drawSegment(Point start, Point end) {
    drawPixels(bresenham(start.first, start.second, end.first, end.second));
}

long long distanceSquared(Point a, Point b) {
    const long long dx = static_cast<long long>(a.first) - b.first;
    const long long dy = static_cast<long long>(a.second) - b.second;
    return dx * dx + dy * dy;
}

Point limitToCanvas(int x, int y) {
    const int right = windowWidth - 1;
    const int bottom = windowHeight - 1;
    const int top = std::min(HEADER_HEIGHT, bottom);

    return {
        std::max(0, std::min(x, right)),
        std::max(top, std::min(y, bottom))
    };
}

// ---------- 第 1 题：直线 ----------

void updateLine() {
    linePixels = bresenham(p0.first, p0.second, p1.first, p1.second);
    glutPostRedisplay();
}

void drawEightExamples() {
    const int centerX = windowWidth / 2;
    const int centerY = (HEADER_HEIGHT + windowHeight) / 2;
    const int length = std::min(
        windowWidth / 2 - 30,
        (windowHeight - HEADER_HEIGHT) / 2 - 25
    );

    if (length < 6) {
        return;
    }

    const int s = length / 3;
    const std::array<Point, 8> offsets{{
        { length,  s}, { s,  length}, {-s,  length}, {-length,  s},
        {-length, -s}, {-s, -length}, { s, -length}, { length, -s}
    }};

    glColor3f(0.35f, 0.78f, 1.0f);

    int label = 1;
    for (const auto& [dx, dy] : offsets) {
        const Point end{centerX + dx, centerY + dy};
        drawSegment({centerX, centerY}, end);
        drawText(end.first + 6, end.second, std::to_string(label++));
    }
}

void displayLine() {
    if (showExamples) {
        drawEightExamples();
    }

    glColor3f(1.0f, 0.82f, 0.25f);
    drawPixels(linePixels);
    drawText(p0.first + 8, p0.second - 8, "P0");

    if (p0 != p1) {
        drawText(p1.first + 8, p1.second - 8, "P1");
    }

    std::ostringstream info;
    info << "P0=(" << p0.first << "," << p0.second << ")"
         << "   P1=(" << p1.first << "," << p1.second << ")"
         << "   Pixels=" << linePixels.size();

    glColor3f(0.94f, 0.94f, 0.96f);
    drawText(16, 21, "Task 1: Bresenham line | Press 3 for polygon fill");
    drawText(16, 42, info.str());
    drawText(16, 63, "Left click: set endpoints | Right drag: move endpoint");
    drawText(16, 84, waitingForP1
        ? "Next click: P1 | E: examples | R: reset | Esc: exit"
        : "Next click: P0 | E: examples | R: reset | Esc: exit");
}

// ---------- 第 3 题：多边形 ----------

void updatePolygon() {
    fillPixels = fillPolygon(vertices, scanBegin, scanEnd);
    glutPostRedisplay();
}

void loadPolygon(bool concave) {
    if (concave) {
        // U 形凹八边形。上半部分的扫描线有两个分离的填充区间。
        vertices = {
            {180, 180}, {340, 180}, {340, 420}, {600, 420},
            {600, 180}, {760, 180}, {760, 590}, {180, 590}
        };
    } else {
        vertices = {
            {180, 330}, {300, 170}, {600, 170},
            {760, 330}, {640, 560}, {300, 590}
        };
    }

    draggedIndex = -1;
    showFill = true;
    updatePolygon();
}

void displayPolygon() {
    // 先画填充，再叠加边界，使边界清晰可见。
    if (showFill) {
        glColor3f(0.16f, 0.68f, 0.48f);
        drawPixels(fillPixels);
    }

    glColor3f(1.0f, 0.80f, 0.25f);
    if (vertices.size() >= 2) {
        for (std::size_t i = 1; i < vertices.size(); ++i) {
            drawSegment(vertices[i - 1], vertices[i]);
        }
        if (vertices.size() >= 3) {
            drawSegment(vertices.back(), vertices.front());
        }
    }

    // 放大顶点作为鼠标拖动提示。
    glColor3f(1.0f, 0.42f, 0.32f);
    glPointSize(7.0f);
    drawPixels(vertices);
    glPointSize(1.0f);

    std::ostringstream info;
    info << "Vertices=" << vertices.size() << "   Scanlines=";
    if (scanBegin < scanEnd) {
        info << scanBegin << ".." << scanEnd - 1;
    } else {
        info << "none";
    }
    info << "   Fill pixels=" << fillPixels.size();

    glColor3f(0.94f, 0.94f, 0.96f);
    drawText(16, 21, "Task 3: ET/AET polygon fill | Press 1 for lines");
    drawText(16, 42, info.str());
    drawText(16, 63, "Left click: append vertex | Right drag: move vertex");
    drawText(16, 84, "V: convex | N: concave | F: toggle fill | R: clear | Esc: exit");
}

// ---------- 窗口回调 ----------

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.5f, 0.5f, 0.0f);
    glPointSize(1.0f);

    if (mode == Mode::Line) {
        displayLine();
    } else {
        displayPolygon();
    }

    glutSwapBuffers();
}

void reshape(int width, int height) {
    windowWidth = std::max(width, 1);
    windowHeight = std::max(height, 1);

    glViewport(0, 0, windowWidth, windowHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, windowWidth, windowHeight, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_RIGHT_BUTTON && state == GLUT_UP) {
        draggedIndex = -1;
        return;
    }

    if (state != GLUT_DOWN || y < HEADER_HEIGHT) {
        return;
    }

    const Point clicked{x, y};

    if (button == GLUT_LEFT_BUTTON) {
        draggedIndex = -1;

        if (mode == Mode::Line) {
            if (waitingForP1) {
                p1 = clicked;
            } else {
                p0 = p1 = clicked;
            }
            waitingForP1 = !waitingForP1;
            updateLine();
        } else {
            vertices.push_back(clicked);
            updatePolygon();
        }
        return;
    }

    if (button != GLUT_RIGHT_BUTTON) {
        return;
    }

    draggedIndex = -1;
    constexpr long long radiusSquared = PICK_RADIUS * PICK_RADIUS;

    if (mode == Mode::Line) {
        const auto d0 = distanceSquared(clicked, p0);
        const auto d1 = distanceSquared(clicked, p1);

        if (std::min(d0, d1) <= radiusSquared) {
            draggedIndex = (d0 <= d1) ? 0 : 1;
            waitingForP1 = false;
            glutPostRedisplay();
        }
    } else {
        // 在拾取半径内选择离鼠标最近的顶点。
        long long best = radiusSquared + 1;

        for (std::size_t i = 0; i < vertices.size(); ++i) {
            const auto distance = distanceSquared(clicked, vertices[i]);
            if (distance < best) {
                best = distance;
                draggedIndex = static_cast<int>(i);
            }
        }
    }
}

void motion(int x, int y) {
    if (draggedIndex < 0) {
        return;
    }

    const Point position = limitToCanvas(x, y);

    if (mode == Mode::Line) {
        if (draggedIndex == 0) {
            p0 = position;
        } else {
            p1 = position;
        }
        updateLine();
    } else {
        vertices[draggedIndex] = position;
        updatePolygon();  // 拖动时实时重新计算填充区间
    }
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(EXIT_SUCCESS);
    }

    if (key == '1' || key == '3') {
        mode = (key == '1') ? Mode::Line : Mode::Polygon;
        draggedIndex = -1;
        glutPostRedisplay();
        return;
    }

    if (mode == Mode::Polygon) {
        switch (key) {
            case 'v': case 'V':
                loadPolygon(false);
                break;

            case 'n': case 'N':
                loadPolygon(true);
                break;

            case 'f': case 'F':
                showFill = !showFill;
                glutPostRedisplay();
                break;

            case 'r': case 'R':
                vertices.clear();
                draggedIndex = -1;
                showFill = true;
                updatePolygon();
                break;
        }
    } else {
        switch (key) {
            case 'e': case 'E':
                showExamples = !showExamples;
                glutPostRedisplay();
                break;

            case 'r': case 'R':
                p0 = limitToCanvas(windowWidth / 6, HEADER_HEIGHT + 50);
                p1 = limitToCanvas(windowWidth * 4 / 5, windowHeight * 3 / 4);
                waitingForP1 = false;
                draggedIndex = -1;
                showExamples = true;
                updateLine();
                break;
        }
    }
}

}  // namespace

// 沿用 main.cpp 已经调用的入口函数。
int runDemo(int argc, char** argv) {
    // 先在终端选择算法，选好后再创建窗口。
    std::cout << "请选择要运行的算法：\n"
              << "  1. Bresenham 直线生成算法\n"
              << "  3. 多边形扫描线填充算法\n"
              << "  0. 退出程序\n";

    std::string choice;
    while (true) {
        std::cout << "请输入编号并按回车： " << std::flush;

        if (!std::getline(std::cin, choice) || choice == "0") {
            return 0;
        }

        if (choice == "1") {
            mode = Mode::Line;
            break;
        }
        if (choice == "3") {
            mode = Mode::Polygon;
            break;
        }

        std::cout << "请输入 1、3 或 0。\n";
    }

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Computer Graphics: Line and Polygon");

    glClearColor(0.07f, 0.09f, 0.13f, 1.0f);
    glDisable(GL_POINT_SMOOTH);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);

    // 准备两个示例，方便进入窗口后用 1、3 随时切换。
    updateLine();
    loadPolygon(true);

    glutMainLoop();
    return 0;
}