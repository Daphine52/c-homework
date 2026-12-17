#include "model.hpp"
#include "pathfinding.hpp"
#include "storage.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>

namespace {

GridMap makeDefaultMap() {
    GridMap map = GridMap::createEmpty(10, 8, {0, 7}, {9, 0});
    const std::vector<Point> obstacles = {
        {2, 1}, {2, 2}, {2, 3}, {2, 4}, {2, 5},
        {5, 2}, {6, 2}, {7, 2}, {5, 3}, {5, 4},
        {7, 5}, {7, 6}, {8, 6}
    };
    for (const Point& p : obstacles) map.cells[p.y][p.x] = 1;
    return map;
}

int readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return minValue;
        }
        try {
            std::size_t consumed = 0;
            const long long value = std::stoll(line, &consumed);
            if (consumed == line.size() && value >= minValue && value <= maxValue) {
                return static_cast<int>(value);
            }
        } catch (...) {
            // 非法输入统一提示后重试。
        }
        std::cout << "输入无效，请输入 " << minValue << " 到 " << maxValue << " 之间的整数。\n";
    }
}

Point readPoint(const std::string& prompt, const GridMap& map) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) return map.start;
        std::istringstream in(line);
        int x = -1;
        int y = -1;
        char extra = '\0';
        if (in >> x >> y && !(in >> extra)) {
            const Point p{x, y};
            if (map.inBounds(p)) return p;
        }
        std::cout << "坐标无效，请输入地图范围内的两个整数，例如：3 4\n";
    }
}

std::string readPath(const std::string& prompt) {
    std::cout << prompt;
    std::string path;
    std::getline(std::cin, path);
    return path;
}

void printMap(const GridMap& map, const SearchResult* lastResult = nullptr) {
    std::cout << "\n地图尺寸：" << map.width << " x " << map.height << "\n";
    std::cout << "图例：# 障碍物，S 起点，G 终点，* 路径，. 道路(1)，g 草地(2)，= 减速带(3)，m 泥地(5)\n";
    std::cout << "    ";
    for (int x = 0; x < map.width; ++x) std::cout << std::setw(3) << x;
    std::cout << '\n';

    std::vector<std::vector<char>> display(map.height, std::vector<char>(map.width, '.'));
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            switch (map.cells[y][x]) {
                case 1: display[y][x] = '#'; break;
                case 2: display[y][x] = 'g'; break;
                case 3: display[y][x] = '='; break;
                case 4: display[y][x] = 'm'; break;
                default: display[y][x] = '.'; break;
            }
        }
    }
    if (lastResult && lastResult->found) {
        for (const Point& p : lastResult->path) {
            if (p != map.start && p != map.goal) display[p.y][p.x] = '*';
        }
    }
    display[map.start.y][map.start.x] = 'S';
    display[map.goal.y][map.goal.x] = 'G';

    for (int y = 0; y < map.height; ++y) {
        std::cout << std::setw(3) << y << ' ';
        for (int x = 0; x < map.width; ++x) std::cout << std::setw(3) << display[y][x];
        std::cout << '\n';
    }
}

void printResult(const SearchResult& result) {
    std::cout << "\n===== " << algorithmName(result.algorithm) << " 结果 =====\n";
    if (!result.found) {
        std::cout << (result.error.empty() ? "未找到从起点到终点的路径。" : result.error) << '\n';
        std::cout << "扩展节点数：" << result.expandedNodes << '\n';
        return;
    }
    std::cout << "路径步数：" << result.pathSteps << '\n';
    std::cout << "路径代价：" << result.pathCost << '\n';
    std::cout << "扩展节点数：" << result.expandedNodes << '\n';
    std::cout << "生成节点数：" << result.generatedNodes << '\n';
    std::cout << "路径坐标：";
    for (std::size_t i = 0; i < result.path.size(); ++i) {
        if (i) std::cout << " -> ";
        std::cout << '(' << result.path[i].x << ',' << result.path[i].y << ')';
    }
    std::cout << '\n';
}

void createMap(GridMap& map) {
    const int width = readInt("请输入地图宽度：", 2, 200);
    const int height = readInt("请输入地图高度：", 2, 200);
    GridMap created = GridMap::createEmpty(width, height, {0, height - 1}, {width - 1, 0});
    std::cout << "新地图已创建，默认起点为左下角，终点为右上角。\n";
    std::cout << "可在编辑菜单中修改起点、终点和障碍物。\n";
    map = std::move(created);
}

void editMap(GridMap& map) {
    while (true) {
        std::cout << "\n===== 地图编辑 =====\n";
        std::cout << "1. 设置/取消障碍物\n";
        std::cout << "2. 设置起点\n";
        std::cout << "3. 设置终点\n";
        std::cout << "4. 清空全部障碍物\n";
        std::cout << "5. 设置地形（0道路 1障碍 2草地 3减速带 4泥地）\n";
        std::cout << "0. 返回主菜单\n";
        const int choice = readInt("请选择：", 0, 5);
        if (choice == 0) return;

        if (choice == 4) {
            for (auto& row : map.cells) {
                std::fill(row.begin(), row.end(), 0);
            }
            std::cout << "已清空全部障碍物。\n";
            continue;
        }

        const Point p = readPoint("请输入坐标 x y：", map);
        if (choice == 1) {
            map.cells[p.y][p.x] = map.cells[p.y][p.x] == 1 ? 0 : 1;
            if (p == map.start || p == map.goal) map.cells[p.y][p.x] = 0;
            std::cout << "已切换格子状态。起点和终点不能成为障碍物。\n";
        } else if (choice == 5) {
            const int terrain = readInt("请输入地形编号：", 0, 4);
            if (p == map.start || p == map.goal) {
                std::cout << "起点和终点必须保持可通行，未修改该格。\n";
            } else {
                map.cells[p.y][p.x] = terrain;
                std::cout << "地形已设置为：" << GridMap::terrainName(terrain) << '\n';
            }
        } else if (choice == 2) {
            map.cells[p.y][p.x] = 0;
            map.start = p;
            std::cout << "起点已更新。\n";
        } else if (choice == 3) {
            map.cells[p.y][p.x] = 0;
            map.goal = p;
            std::cout << "终点已更新。\n";
        }
        printMap(map);
    }
}

void runSearch(GridMap& map, SearchResult& lastResult, Algorithm algorithm) {
    lastResult = findPath(map, algorithm, true);
    printResult(lastResult);
    if (lastResult.found) {
        std::string error;
        if (!validatePath(map, lastResult, error)) {
            std::cout << "内部校验失败：" << error << '\n';
        }
    }
    printMap(map, &lastResult);
}

void compareAlgorithms(const GridMap& map) {
    const SearchResult astar = findPath(map, Algorithm::AStar);
    const SearchResult dijkstra = findPath(map, Algorithm::Dijkstra);
    const SearchResult bfs = findPath(map, Algorithm::BFS);

    std::cout << '\n';
    if (map.hasWeightedTerrain()) {
        std::cout << "当前为加权地图，BFS 仅适用于等代价地图，跳过 BFS 校验。\n";
    }
    std::cout << "算法\t\t是否找到\t路径长度\t扩展节点\t生成节点\n";
    const SearchResult results[] = {astar, dijkstra, bfs};
    for (const SearchResult& result : results) {
        std::cout << algorithmName(result.algorithm) << "\t\t"
                  << (result.found ? "是" : "否") << "\t\t"
                  << (result.found ? std::to_string(result.pathCost) : "-") << "\t\t"
                  << result.expandedNodes << "\t\t"
                  << result.generatedNodes << '\n';
    }

    if (map.hasWeightedTerrain()) {
        if (astar.found == dijkstra.found && (!astar.found || astar.pathCost == dijkstra.pathCost)) {
            std::cout << "\n加权地图上 A* 与 Dijkstra 的结果一致。\n";
        } else {
            std::cout << "\nA* 与 Dijkstra 结果不一致，请检查实现。\n";
        }
    } else if (astar.found && dijkstra.found && bfs.found) {
        std::cout << "\n三种算法均找到路径。";
        if (astar.pathCost == dijkstra.pathCost && astar.pathCost == bfs.pathCost) {
            std::cout << "路径长度一致，A* 最短性通过 BFS/Dijkstra 交叉验证。\n";
        } else {
            std::cout << "路径长度不一致，请检查实现。\n";
        }
    } else if (!astar.found && !dijkstra.found && !bfs.found) {
        std::cout << "\n三种算法均未找到路径，终点不可达。\n";
    } else {
        std::cout << "\n不同算法的可达性结果不一致，请检查实现。\n";
    }
}

void replaySearch(const GridMap& map, const SearchResult& result) {
    if (result.frames.empty()) {
        std::cout << "暂无可回放记录，请先执行寻路。\n";
        return;
    }
    ReplayController replay;
    replay.load(result);
    const int delay = readInt("请输入每帧延时毫秒数（0-500）：", 0, 500);
    while (true) {
        const SearchFrame* frame = replay.frame(result);
        if (!frame) break;
        std::vector<std::vector<char>> display(map.height, std::vector<char>(map.width, '.'));
        for (int y = 0; y < map.height; ++y) {
            for (int x = 0; x < map.width; ++x) {
                switch (map.cells[y][x]) {
                    case 1: display[y][x] = '#'; break;
                    case 2: display[y][x] = 'g'; break;
                    case 3: display[y][x] = '='; break;
                    case 4: display[y][x] = 'm'; break;
                    default: break;
                }
            }
        }
        for (std::size_t i = 0; i < frame->exploredCount; ++i) {
            const Point& p = result.visitedOrder[i];
            if (map.cells[p.y][p.x] == 0) display[p.y][p.x] = '-';
        }
        for (const Point& p : frame->frontier) display[p.y][p.x] = 'o';
        display[frame->expanded.y][frame->expanded.x] = '@';
        if (frame->goalReached) {
            for (const Point& p : result.path) {
                if (p != map.start && p != map.goal) display[p.y][p.x] = '*';
            }
        }
        display[map.start.y][map.start.x] = 'S';
        display[map.goal.y][map.goal.x] = 'G';
        std::cout << "\n回放帧 " << replay.frameIndex() + 1 << '/' << replay.frameCount()
                  << "，当前扩展 (" << frame->expanded.x << ',' << frame->expanded.y << ")\n";
        for (int y = 0; y < map.height; ++y) {
            for (int x = 0; x < map.width; ++x) std::cout << display[y][x];
            std::cout << '\n';
        }
        if (frame->goalReached) std::cout << "到达终点，路径步数 " << result.pathSteps
                                         << "，总代价 " << result.pathCost << '\n';
        if (delay > 0) std::this_thread::sleep_for(std::chrono::milliseconds(delay));
        if (!replay.stepForward()) break;
    }
}

}  // namespace

int main() {
    GridMap map = makeDefaultMap();
    SearchResult lastResult;
    bool hasLastResult = false;

    std::cout << "========================================\n";
    std::cout << "      校园配送机器人寻路系统\n";
    std::cout << "========================================\n";

    while (true) {
        std::cout << "\n===== 主菜单 =====\n";
        std::cout << "1. 新建地图\n";
        std::cout << "2. 加载地图文件\n";
        std::cout << "3. 保存地图文件\n";
        std::cout << "4. 显示地图\n";
        std::cout << "5. 编辑地图\n";
        std::cout << "6. A* 寻路\n";
        std::cout << "7. Dijkstra 寻路\n";
        std::cout << "8. BFS 最短路径校验\n";
        std::cout << "9. 三种算法对比\n";
        std::cout << "10. 保存最近一次寻路结果\n";
        std::cout << "11. 回放最近一次寻路过程\n";
        std::cout << "0. 退出\n";
        const int choice = readInt("请选择：", 0, 11);
        if (choice == 0) {
            std::cout << "程序已退出。\n";
            break;
        }

        std::string error;
        switch (choice) {
            case 1:
                createMap(map);
                hasLastResult = false;
                break;
            case 2: {
                const std::string path = readPath("请输入地图文件路径：");
                GridMap loaded;
                if (loadMap(path, loaded, error)) {
                    map = std::move(loaded);
                    hasLastResult = false;
                    std::cout << "地图加载成功。\n";
                    printMap(map);
                } else {
                    std::cout << "加载失败：" << error << '\n';
                }
                break;
            }
            case 3: {
                const std::string path = readPath("请输入地图保存路径：");
                if (saveMap(path, map, error)) {
                    std::cout << "地图保存成功。\n";
                } else {
                    std::cout << "保存失败：" << error << '\n';
                }
                break;
            }
            case 4:
                printMap(map, hasLastResult ? &lastResult : nullptr);
                break;
            case 5:
                editMap(map);
                hasLastResult = false;
                break;
            case 6:
                runSearch(map, lastResult, Algorithm::AStar);
                hasLastResult = true;
                break;
            case 7:
                runSearch(map, lastResult, Algorithm::Dijkstra);
                hasLastResult = true;
                break;
            case 8:
                runSearch(map, lastResult, Algorithm::BFS);
                hasLastResult = true;
                break;
            case 9:
                compareAlgorithms(map);
                break;
            case 10: {
                if (!hasLastResult) {
                    std::cout << "尚未执行寻路，请先运行一种算法。\n";
                    break;
                }
                const std::string path = readPath("请输入寻路结果保存路径：");
                if (saveSearchResult(path, lastResult, error)) {
                    std::cout << "寻路结果保存成功。\n";
                } else {
                    std::cout << "保存失败：" << error << '\n';
                }
                break;
            }
            case 11:
                if (!hasLastResult) {
                    std::cout << "尚未执行寻路，请先运行一种算法。\n";
                } else {
                    replaySearch(map, lastResult);
                }
                break;
            default:
                break;
        }
    }
    return 0;
}
