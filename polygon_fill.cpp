#include <algorithm>
#include <map>
#include <utility>
#include <vector>

using Point = std::pair<int, int>;

namespace {

struct Edge {
    int yMax;             // 有效范围的上限，不包含这一行
    long long numerator;  // 当前交点 x 的分子
    long long dy;         // 分母，始终大于 0
    long long dx;         // 扫描下一行时，分子的增量
};

// 求 ceil(n / d)。d > 0，对负数坐标也适用。
int ceilFraction(long long n, long long d) {
    const long long quotient = n / d;
    return static_cast<int>(quotient + (n % d > 0));
}

bool compareEdges(const Edge& a, const Edge& b) {
    // 交叉相乘，比较两个分数，无需转为浮点数。
    const long long left = a.numerator * b.dy;
    const long long right = b.numerator * a.dy;

    if (left != right) {
        return left < right;
    }

    // 交点重合时按 dx/dy 排列，同时保留两条边。
    return a.dx * b.dy < b.dx * a.dy;
}

}  // namespace

// 输入：按边界顺序排列的简单多边形顶点。
// 输出：填充像素，以及实际扫描的范围 [scanBegin, scanEnd)。
std::vector<Point> fillPolygon(
    const std::vector<Point>& vertices,
    int& scanBegin,
    int& scanEnd
) {
    std::vector<Point> pixels;
    scanBegin = 0;
    scanEnd = 0;

    if (vertices.size() < 3) {
        return pixels;
    }

    // ET：按边开始生效的扫描线 yMin 分桶。
    std::map<int, std::vector<Edge>> edgeTable;
    int maxY = vertices.front().second;

    for (std::size_t i = 0; i < vertices.size(); ++i) {
        Point a = vertices[i];
        Point b = vertices[(i + 1) % vertices.size()];

        if (a.second == b.second) {
            continue;  // 水平边不参与交点计数
        }

        if (a.second > b.second) {
            std::swap(a, b);
        }

        const long long dy = static_cast<long long>(b.second) - a.second;
        const long long dx = static_cast<long long>(b.first) - a.first;

        // 在起始扫描线 y = a.y 上，交点 x = a.x。
        edgeTable[a.second].push_back({
            b.second,
            static_cast<long long>(a.first) * dy,
            dy,
            dx
        });

        maxY = std::max(maxY, b.second);
    }

    if (edgeTable.empty()) {
        return pixels;
    }

    scanBegin = edgeTable.begin()->first;
    scanEnd = maxY;

    std::vector<Edge> activeEdges;  // AET

    for (int y = scanBegin; y < scanEnd; ++y) {
        // 1. 删除本行已经失效的边。
        activeEdges.erase(
            std::remove_if(
                activeEdges.begin(), activeEdges.end(),
                [y](const Edge& edge) { return edge.yMax <= y; }
            ),
            activeEdges.end()
        );

        // 2. 加入从本行开始生效的边。
        const auto bucket = edgeTable.find(y);
        if (bucket != edgeTable.end()) {
            activeEdges.insert(
                activeEdges.end(),
                bucket->second.begin(),
                bucket->second.end()
            );
        }

        // 3. 按交点从左到右排序，依据奇偶规则两两配对。
        std::sort(activeEdges.begin(), activeEdges.end(), compareEdges);

        for (std::size_t i = 0; i + 1 < activeEdges.size(); i += 2) {
            const Edge& leftEdge = activeEdges[i];
            const Edge& rightEdge = activeEdges[i + 1];

            const int left = ceilFraction(leftEdge.numerator, leftEdge.dy);
            const int right = ceilFraction(rightEdge.numerator, rightEdge.dy);

            // 填充 ceil(xLeft) <= x < ceil(xRight)。
            for (int x = left; x < right; ++x) {
                pixels.emplace_back(x, y);
            }
        }

        // 4. 更新下一行的交点：x += dx/dy。
        for (Edge& edge : activeEdges) {
            edge.numerator += edge.dx;
        }
    }

    return pixels;
}