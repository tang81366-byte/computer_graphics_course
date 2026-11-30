#include <cstdlib>
#include <utility>
#include <vector>

// 返回从 (x0, y0) 到 (x1, y1) 的全部像素，包含两个端点。
std::vector<std::pair<int, int>> bresenham(
    int x0, int y0, int x1, int y1
) {
    const bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);

    // 交换后，第一个坐标始终是长轴坐标。
    if (steep) {
        std::swap(x0, y0);
        std::swap(x1, y1);
    }

    const int dx = std::abs(x1 - x0);
    const int dy = std::abs(y1 - y0);
    const int stepX = (x0 < x1) ? 1 : -1;
    const int stepY = (y0 < y1) ? 1 : -1;

    int x = x0;
    int y = y0;
    int decision = 2 * dy - dx;

    std::vector<std::pair<int, int>> pixels;
    pixels.reserve(dx + 1);

    while (true) {
        if (steep) {
            pixels.emplace_back(y, x);
        } else {
            pixels.emplace_back(x, y);
        }

        // 起终点重合时，输出一个像素后也会在这里结束。
        if (x == x1) {
            break;
        }

        if (decision >= 0) {
            y += stepY;
            decision -= 2 * dx;
        }

        x += stepX;
        decision += 2 * dy;
    }

    return pixels;
}