#include "model.hpp"
#include "pathfinding.hpp"
#include "storage.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

int passedTests = 0;
int failedTests = 0;

void check(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void runTest(const std::string& name, void (*test)()) {
    try {
        test();
        ++passedTests;
        std::cout << "[PASS] " << name << '\n';
    } catch (const std::exception& e) {
        ++failedTests;
        std::cout << "[FAIL] " << name << " : " << e.what() << '\n';
    }
}

void checkValid(const GridMap& map, const SearchResult& result) {
    std::string error;
    check(validatePath(map, result, error), "路径校验失败：" + error);
}

void testStartEqualsGoal() {
    GridMap map = GridMap::createEmpty(4, 4, {2, 2}, {2, 2});
    const SearchResult result = findPath(map, Algorithm::AStar);
    check(result.found, "起点等于终点时应找到路径");
    check(result.pathCost == 0, "路径代价应为 0");
    check(result.path.size() == 1, "路径应只包含起点");
    checkValid(map, result);
}

void testStraightLine() {
    GridMap map = GridMap::createEmpty(6, 3, {0, 1}, {5, 1});
    const SearchResult result = findPath(map, Algorithm::AStar);
    check(result.found, "空地图应找到路径");
    check(result.pathCost == 5, "直线路径长度应为 5");
    checkValid(map, result);
}

void testObstacleDetour() {
    GridMap map = GridMap::createEmpty(5, 3, {0, 1}, {4, 1});
    map.cells[1][2] = 1;
    const SearchResult astar = findPath(map, Algorithm::AStar);
    const SearchResult bfs = findPath(map, Algorithm::BFS);
    check(astar.found, "障碍绕行应找到路径");
    check(astar.pathCost == 6, "绕行路径长度应为 6");
    check(astar.pathCost == bfs.pathCost, "A* 与 BFS 路径长度应一致");
    checkValid(map, astar);
}

void testNarrowCorridor() {
    GridMap map = GridMap::createEmpty(7, 5, {0, 0}, {6, 4});
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            map.cells[y][x] = 1;
        }
    }
    const std::vector<Point> corridor = {
        {0, 0}, {1, 0}, {2, 0}, {2, 1}, {2, 2},
        {3, 2}, {4, 2}, {4, 3}, {4, 4}, {5, 4}, {6, 4}
    };
    for (const Point& p : corridor) map.cells[p.y][p.x] = 0;
    const SearchResult result = findPath(map, Algorithm::AStar);
    check(result.found, "狭长通道应找到路径");
    check(result.pathCost == 10, "狭长通道路径长度应为 10");
    checkValid(map, result);
}

void testUnreachable() {
    GridMap map = GridMap::createEmpty(5, 3, {0, 1}, {4, 1});
    for (int y = 0; y < map.height; ++y) map.cells[y][2] = 1;
    const SearchResult astar = findPath(map, Algorithm::AStar);
    const SearchResult dijkstra = findPath(map, Algorithm::Dijkstra);
    const SearchResult bfs = findPath(map, Algorithm::BFS);
    check(!astar.found && !dijkstra.found && !bfs.found, "被墙隔开时三种算法都应判定不可达");
}

void testRandomMapsAgainstBFS() {
    std::mt19937 rng(20261215);
    int reachableCases = 0;
    int unreachableCases = 0;
    for (int iteration = 0; iteration < 300; ++iteration) {
        const int width = 3 + static_cast<int>(rng() % 13);
        const int height = 3 + static_cast<int>(rng() % 11);
        const Point start{static_cast<int>(rng() % width), static_cast<int>(rng() % height)};
        Point goal{static_cast<int>(rng() % width), static_cast<int>(rng() % height)};
        if (goal == start) goal.x = (goal.x + 1) % width;
        GridMap map = GridMap::createEmpty(width, height, start, goal);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (rng() % 100 < 28) map.cells[y][x] = 1;
            }
        }
        map.cells[start.y][start.x] = 0;
        map.cells[goal.y][goal.x] = 0;

        const SearchResult astar = findPath(map, Algorithm::AStar);
        const SearchResult dijkstra = findPath(map, Algorithm::Dijkstra);
        const SearchResult bfs = findPath(map, Algorithm::BFS);
        check(astar.found == bfs.found, "A* 与 BFS 可达性不一致");
        check(dijkstra.found == bfs.found, "Dijkstra 与 BFS 可达性不一致");
        if (bfs.found) {
            ++reachableCases;
            check(astar.pathCost == bfs.pathCost, "A* 路径不是最短路");
            check(dijkstra.pathCost == bfs.pathCost, "Dijkstra 路径不是最短路");
            checkValid(map, astar);
            checkValid(map, dijkstra);
            checkValid(map, bfs);
        } else {
            ++unreachableCases;
        }
    }
    std::cout << "  随机地图统计：可达 " << reachableCases
              << "，不可达 " << unreachableCases << '\n';
    check(reachableCases > 100 && unreachableCases > 20, "随机测试覆盖不足");
}

void testMapSaveLoad() {
    GridMap map = GridMap::createEmpty(6, 4, {0, 3}, {5, 0});
    map.cells[2][2] = 1;
    map.cells[1][4] = 1;

    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "campus_robot_test_map.txt";
    std::string error;
    check(saveMap(path.string(), map, error), "保存地图失败：" + error);

    GridMap loaded;
    check(loadMap(path.string(), loaded, error), "加载地图失败：" + error);
    check(loaded.width == map.width && loaded.height == map.height, "地图尺寸不一致");
    check(loaded.start == map.start && loaded.goal == map.goal, "起终点不一致");
    check(loaded.cells == map.cells, "地图格子不一致");
    std::filesystem::remove(path);
}

void testMalformedMapFile() {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "campus_robot_bad_map.txt";
    {
        std::ofstream out(path);
        out << "NOT_A_MAP\n";
    }
    GridMap map;
    std::string error;
    check(!loadMap(path.string(), map, error), "非法文件不应加载成功");
    check(!error.empty(), "非法文件应返回错误信息");
    std::filesystem::remove(path);
}

void testResultSave() {
    GridMap map = GridMap::createEmpty(5, 3, {0, 1}, {4, 1});
    map.cells[1][2] = 1;
    const SearchResult result = findPath(map, Algorithm::AStar);
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "campus_robot_result.txt";
    std::string error;
    check(saveSearchResult(path.string(), result, error), "保存结果失败：" + error);
    std::ifstream in(path);
    std::string header;
    std::getline(in, header);
    check(header == "SEARCH_RESULT 2", "结果文件头不正确");
    in.close();
    std::filesystem::remove(path);
}

void testWeightedDetour() {
    GridMap map = GridMap::createEmpty(3, 3, {0, 1}, {2, 1});
    map.cells[1][1] = 4;  // 直线穿过泥地，代价 5。
    map.cells[2][0] = 1;
    map.cells[2][1] = 1;  // 封住下方绕行，只比较泥地与草地两条路线。
    map.cells[0][0] = 2;
    map.cells[0][1] = 0;
    map.cells[0][2] = 0;  // 上方草地绕行后回到道路，代价 2+1+1+1=5，优于泥地直线代价 6。
    const SearchResult astar = findPath(map, Algorithm::AStar);
    const SearchResult dijkstra = findPath(map, Algorithm::Dijkstra);
    check(astar.found && astar.pathCost == 5, "加权 A* 应选择代价为 5 的草地绕行");
    check(astar.pathSteps == 4, "加权路径应记录 4 步");
    check(dijkstra.found && dijkstra.pathCost == 5, "Dijkstra 加权结果应一致");
    checkValid(map, astar);
    checkValid(map, dijkstra);
    const SearchResult bfs = findPath(map, Algorithm::BFS);
    check(!bfs.found && bfs.error.find("BFS") != std::string::npos, "加权地图应拒绝 BFS 并说明原因");
}

void testWeightedRandomMaps() {
    std::mt19937 rng(20261217);
    int reachable = 0;
    int unreachable = 0;
    for (int iteration = 0; iteration < 300; ++iteration) {
        const int width = 3 + static_cast<int>(rng() % 12);
        const int height = 3 + static_cast<int>(rng() % 10);
        const Point start{static_cast<int>(rng() % width), static_cast<int>(rng() % height)};
        Point goal{static_cast<int>(rng() % width), static_cast<int>(rng() % height)};
        if (goal == start) goal.x = (goal.x + 1) % width;
        GridMap map = GridMap::createEmpty(width, height, start, goal);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                if (rng() % 100 < 25) map.cells[y][x] = 1;
                else if (rng() % 100 < 55) map.cells[y][x] = 2 + static_cast<int>(rng() % 3);
            }
        }
        map.cells[start.y][start.x] = 0;
        map.cells[goal.y][goal.x] = 0;
        const SearchResult astar = findPath(map, Algorithm::AStar);
        const SearchResult dijkstra = findPath(map, Algorithm::Dijkstra);
        check(astar.found == dijkstra.found, "加权地图上 A* 与 Dijkstra 可达性不一致");
        if (astar.found) {
            ++reachable;
            check(astar.pathCost == dijkstra.pathCost, "加权 A* 代价不是最优");
            checkValid(map, astar);
            checkValid(map, dijkstra);
        } else {
            ++unreachable;
        }
    }
    std::cout << "  加权随机地图统计：可达 " << reachable << "，不可达 " << unreachable << '\n';
    check(reachable > 50 && unreachable > 10, "加权随机测试覆盖不足");
}

void testWeightedMapSaveLoadAndLegacy() {
    GridMap map = GridMap::createEmpty(5, 3, {0, 1}, {4, 1});
    map.cells[1][2] = 3;
    map.cells[2][3] = 4;
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "campus_robot_weighted_map.txt";
    std::string error;
    check(saveMap(path.string(), map, error), "保存加权地图失败：" + error);
    GridMap loaded;
    check(loadMap(path.string(), loaded, error), "加载加权地图失败：" + error);
    check(loaded.cells == map.cells && loaded.hasWeightedTerrain(), "加权地形未正确往返");
    std::filesystem::remove(path);

    const std::filesystem::path legacy = std::filesystem::temp_directory_path() / "campus_robot_legacy_map.txt";
    {
        std::ofstream out(legacy);
        out << "GRID_MAP 1\n3 3\n0 1\n2 1\n0 0 0\n0 0 0\n0 0 0\n";
    }
    check(loadMap(legacy.string(), loaded, error), "旧版等代价地图应能加载");
    check(!loaded.hasWeightedTerrain(), "旧版地图不应被识别为加权地图");
    std::filesystem::remove(legacy);
}

void testReplayController() {
    GridMap map = GridMap::createEmpty(4, 3, {0, 1}, {3, 1});
    map.cells[1][1] = 1;
    const SearchResult result = findPath(map, Algorithm::AStar, true);
    check(result.frames.size() == static_cast<std::size_t>(result.expandedNodes), "每帧应对应一次节点扩展");
    check(result.frames.back().goalReached, "最后一帧应标记到达终点");
    ReplayController replay;
    replay.load(result);
    check(replay.hasResult() && replay.frameIndex() == 0, "回放应从首帧开始");
    check(replay.frame(result)->exploredCount == 1, "首帧应已探索起点");
    while (replay.stepForward()) {}
    check(replay.atEnd(), "回放应能前进到末帧");
    check(replay.frame(result)->goalReached, "末帧应到达终点");
    while (replay.stepBack()) {}
    check(replay.frameIndex() == 0, "回放应能后退到首帧");
    check(!replay.stepBack(), "首帧不能继续后退");
    check(replay.jumpTo(1) && replay.frameIndex() == 1, "回放应能跳转到指定帧");
    check(!replay.jumpTo(9999), "越界跳转应被拒绝");
    replay.reset();
    check(replay.frameIndex() == 0, "重置应回到首帧");
}

void testInvalidMapRejected() {
    GridMap map = GridMap::createEmpty(3, 3, {0, 0}, {2, 2});
    map.cells[0][0] = 1;
    std::string error;
    check(!map.isValid(error), "起点位于障碍物上时应判定无效");
    const SearchResult result = findPath(map, Algorithm::AStar);
    check(!result.found, "无效地图不应产生路径");
}

}  // namespace

int main() {
    std::cout << "校园配送机器人寻路系统自动测试\n";
    std::cout << "================================\n";
    runTest("起点等于终点", testStartEqualsGoal);
    runTest("空地图直线路径", testStraightLine);
    runTest("障碍物绕行", testObstacleDetour);
    runTest("狭长通道", testNarrowCorridor);
    runTest("终点不可达", testUnreachable);
    runTest("300 张随机地图与 BFS 交叉验证", testRandomMapsAgainstBFS);
    runTest("地图保存与加载", testMapSaveLoad);
    runTest("非法地图文件处理", testMalformedMapFile);
    runTest("寻路结果保存", testResultSave);
    runTest("无效地图拒绝寻路", testInvalidMapRejected);
    runTest("加权地形绕行与 BFS 边界", testWeightedDetour);
    runTest("300 张加权随机地图与 Dijkstra 交叉验证", testWeightedRandomMaps);
    runTest("加权地图读写与旧版兼容", testWeightedMapSaveLoadAndLegacy);
    runTest("寻路回放控制器", testReplayController);
    std::cout << "================================\n";
    std::cout << "通过：" << passedTests << "，失败：" << failedTests << '\n';
    return failedTests == 0 ? 0 : 1;
}
