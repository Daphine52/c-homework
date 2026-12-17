#include "pathfinding.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <utility>

namespace {

constexpr int dx[4] = {0, 1, 0, -1};
constexpr int dy[4] = {-1, 0, 1, 0};

int manhattan(const Point& a, const Point& b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

int pointHash(const Point& p, int width) {
    return p.y * width + p.x;
}

struct OpenNode {
    Point point;
    int g = 0;
    int h = 0;
    int f = 0;
};

struct OpenNodeCompare {
    bool operator()(const OpenNode& a, const OpenNode& b) const {
        if (a.f != b.f) return a.f > b.f;
        if (a.h != b.h) return a.h > b.h;
        if (a.point.y != b.point.y) return a.point.y > b.point.y;
        return a.point.x > b.point.x;
    }
};

std::vector<Point> reconstructPath(
    const Point& start,
    const Point& goal,
    const std::vector<int>& cameFrom,
    int width) {
    std::vector<Point> path;
    int current = pointHash(goal, width);
    const int startId = pointHash(start, width);
    while (current != -1) {
        path.push_back({current % width, current / width});
        if (current == startId) break;
        current = cameFrom[current];
    }
    std::reverse(path.begin(), path.end());
    return path;
}

void recordFrame(SearchResult& result, const Point& expanded,
                 const std::vector<Point>& frontier, bool goalReached) {
    if (result.frames.capacity() == result.frames.size()) {
        result.frames.reserve(result.frames.size() + 64);
    }
    result.frames.push_back({expanded, frontier, result.visitedOrder.size(), goalReached});
}

SearchResult runAStarOrDijkstra(
    const GridMap& map,
    Algorithm algorithm,
    bool recordVisited) {
    SearchResult result;
    result.algorithm = algorithm;
    result.weighted = map.hasWeightedTerrain();

    const int total = map.width * map.height;
    const int infinity = std::numeric_limits<int>::max() / 4;
    std::vector<int> gScore(total, infinity);
    std::vector<int> cameFrom(total, -1);
    std::vector<char> closed(total, 0);

    const bool useHeuristic = algorithm == Algorithm::AStar;
    const int startId = pointHash(map.start, map.width);
    const auto heuristic = [&](const Point& p) {
        // 最小进入代价为 1，因此曼哈顿距离在加权地图上仍然是可采纳启发函数。
        return useHeuristic ? manhattan(p, map.goal) * GridMap::minimumMoveCost() : 0;
    };

    std::priority_queue<OpenNode, std::vector<OpenNode>, OpenNodeCompare> open;
    gScore[startId] = 0;
    const int startH = heuristic(map.start);
    open.push({map.start, 0, startH, startH});
    ++result.generatedNodes;

    while (!open.empty()) {
        const OpenNode current = open.top();
        open.pop();

        const int currentId = pointHash(current.point, map.width);
        if (closed[currentId]) continue;
        if (current.g != gScore[currentId]) continue;

        closed[currentId] = 1;
        ++result.expandedNodes;
        if (recordVisited) result.visitedOrder.push_back(current.point);

        const bool reachedGoal = current.point == map.goal;
        if (recordVisited) {
            std::vector<Point> frontier;
            auto copy = open;
            while (!copy.empty()) {
                frontier.push_back(copy.top().point);
                copy.pop();
            }
            recordFrame(result, current.point, frontier, reachedGoal);
        }

        if (reachedGoal) {
            result.found = true;
            result.pathCost = current.g;
            result.path = reconstructPath(map.start, map.goal, cameFrom, map.width);
            result.pathSteps = static_cast<int>(result.path.size()) - 1;
            return result;
        }

        for (int dir = 0; dir < 4; ++dir) {
            const Point next{current.point.x + dx[dir], current.point.y + dy[dir]};
            if (!map.isFree(next)) continue;

            const int nextId = pointHash(next, map.width);
            if (closed[nextId]) continue;

            const int tentative = current.g + map.moveCost(next);
            if (tentative >= gScore[nextId]) continue;

            gScore[nextId] = tentative;
            cameFrom[nextId] = currentId;
            const int h = heuristic(next);
            open.push({next, tentative, h, tentative + h});
            ++result.generatedNodes;
        }
    }
    return result;
}

SearchResult runBFS(const GridMap& map, bool recordVisited) {
    SearchResult result;
    result.algorithm = Algorithm::BFS;
    result.weighted = map.hasWeightedTerrain();
    if (result.weighted) {
        result.error = "BFS 只校验等代价地图；当前包含加权地形，请使用 Dijkstra 校验。";
        return result;
    }

    std::vector<int> cameFrom(map.width * map.height, -1);
    std::vector<char> visited(map.width * map.height, 0);
    std::queue<std::pair<Point, int>> queue;

    const int startId = pointHash(map.start, map.width);
    visited[startId] = 1;
    queue.push({map.start, 0});
    ++result.generatedNodes;

    while (!queue.empty()) {
        const auto [current, distance] = queue.front();
        queue.pop();
        ++result.expandedNodes;
        if (recordVisited) result.visitedOrder.push_back(current);

        const bool reachedGoal = current == map.goal;
        if (recordVisited) {
            std::vector<Point> frontier;
            auto copy = queue;
            while (!copy.empty()) {
                frontier.push_back(copy.front().first);
                copy.pop();
            }
            recordFrame(result, current, frontier, reachedGoal);
        }

        if (reachedGoal) {
            result.found = true;
            result.pathCost = distance;
            result.path = reconstructPath(map.start, map.goal, cameFrom, map.width);
            result.pathSteps = static_cast<int>(result.path.size()) - 1;
            return result;
        }

        for (int dir = 0; dir < 4; ++dir) {
            const Point next{current.x + dx[dir], current.y + dy[dir]};
            if (!map.isFree(next)) continue;
            const int nextId = pointHash(next, map.width);
            if (visited[nextId]) continue;

            visited[nextId] = 1;
            cameFrom[nextId] = pointHash(current, map.width);
            queue.push({next, distance + 1});
            ++result.generatedNodes;
        }
    }
    return result;
}

}  // namespace

std::string algorithmName(Algorithm algorithm) {
    switch (algorithm) {
        case Algorithm::AStar: return "A*";
        case Algorithm::Dijkstra: return "Dijkstra";
        case Algorithm::BFS: return "BFS";
        default: return "未知算法";
    }
}

SearchResult findPath(const GridMap& map, Algorithm algorithm, bool recordVisited) {
    std::string error;
    if (!map.isValid(error)) {
        SearchResult result;
        result.algorithm = algorithm;
        result.error = "地图无效：" + error;
        return result;
    }
    if (algorithm == Algorithm::BFS) {
        return runBFS(map, recordVisited);
    }
    return runAStarOrDijkstra(map, algorithm, recordVisited);
}

bool validatePath(const GridMap& map, const SearchResult& result, std::string& error) {
    if (!result.found) {
        error = result.error.empty() ? "结果标记为未找到路径" : result.error;
        return false;
    }
    if (result.path.empty()) {
        error = "路径为空";
        return false;
    }
    if (result.path.front() != map.start || result.path.back() != map.goal) {
        error = "路径起点或终点不正确";
        return false;
    }
    for (const Point& p : result.path) {
        if (!map.isFree(p)) {
            error = "路径经过障碍物或越界";
            return false;
        }
    }
    for (std::size_t i = 1; i < result.path.size(); ++i) {
        if (manhattan(result.path[i - 1], result.path[i]) != 1) {
            error = "路径中存在非上下左右相邻的一步";
            return false;
        }
    }
    int actualCost = 0;
    for (std::size_t i = 1; i < result.path.size(); ++i) {
        actualCost += map.moveCost(result.path[i]);
    }
    if (actualCost != result.pathCost) {
        error = "路径代价与 pathCost 不一致";
        return false;
    }
    if (static_cast<int>(result.path.size()) - 1 != result.pathSteps) {
        error = "路径步数与 pathSteps 不一致";
        return false;
    }
    return true;
}

void ReplayController::load(const SearchResult& result) {
    frameCount_ = static_cast<int>(result.frames.size());
    index_ = frameCount_ > 0 ? 0 : -1;
}

void ReplayController::reset() {
    index_ = hasResult() ? 0 : -1;
}

bool ReplayController::stepForward() {
    if (!hasResult() || atEnd()) return false;
    ++index_;
    return true;
}

bool ReplayController::stepBack() {
    if (!hasResult() || index_ <= 0) return false;
    --index_;
    return true;
}

bool ReplayController::jumpTo(int index) {
    if (!hasResult() || index < 0 || index >= frameCount_) return false;
    index_ = index;
    return true;
}

const SearchFrame* ReplayController::frame(const SearchResult& result) const {
    if (!hasResult() || index_ < 0 || index_ >= static_cast<int>(result.frames.size())) {
        return nullptr;
    }
    return &result.frames[static_cast<std::size_t>(index_)];
}
