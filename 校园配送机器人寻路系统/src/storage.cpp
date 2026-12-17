#include "storage.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

bool saveMap(const std::string& path, const GridMap& map, std::string& error) {
    std::string validationError;
    if (!map.isValid(validationError)) {
        error = "无法保存无效地图：" + validationError;
        return false;
    }

    std::ofstream out(std::filesystem::u8path(path));
    if (!out) {
        error = "无法打开文件进行写入：" + path;
        return false;
    }

    out << "GRID_MAP 2\n";
    out << map.width << ' ' << map.height << '\n';
    out << map.start.x << ' ' << map.start.y << '\n';
    out << map.goal.x << ' ' << map.goal.y << '\n';
    for (int y = 0; y < map.height; ++y) {
        for (int x = 0; x < map.width; ++x) {
            if (x) out << ' ';
            out << map.cells[y][x];
        }
        out << '\n';
    }
    if (!out) {
        error = "写入地图文件时发生错误";
        return false;
    }
    return true;
}

bool loadMap(const std::string& path, GridMap& map, std::string& error) {
    std::ifstream in(std::filesystem::u8path(path));
    if (!in) {
        error = "无法打开地图文件：" + path;
        return false;
    }

    std::string magic;
    int version = 0;
    if (!(in >> magic >> version) || magic != "GRID_MAP" || (version != 1 && version != 2)) {
        error = "地图文件格式错误：需要 GRID_MAP 1 或 GRID_MAP 2 文件头";
        return false;
    }

    GridMap loaded;
    if (!(in >> loaded.width >> loaded.height)) {
        error = "地图文件缺少宽高";
        return false;
    }
    if (!(in >> loaded.start.x >> loaded.start.y)) {
        error = "地图文件缺少起点";
        return false;
    }
    if (!(in >> loaded.goal.x >> loaded.goal.y)) {
        error = "地图文件缺少终点";
        return false;
    }
    if (loaded.width <= 0 || loaded.height <= 0 || loaded.width > 200 || loaded.height > 200) {
        error = "地图宽高无效";
        return false;
    }

    loaded.cells.assign(loaded.height, std::vector<int>(loaded.width, 0));
    for (int y = 0; y < loaded.height; ++y) {
        for (int x = 0; x < loaded.width; ++x) {
            int value = -1;
            const int maxCell = version >= 2 ? 4 : 1;
            if (!(in >> value) || value < 0 || value > maxCell) {
                error = "地图格子数据缺失或包含非法值";
                return false;
            }
            loaded.cells[y][x] = value;
        }
    }

    std::string extra;
    if (in >> extra) {
        error = "地图文件末尾存在多余数据";
        return false;
    }

    std::string validationError;
    if (!loaded.isValid(validationError)) {
        error = "地图内容无效：" + validationError;
        return false;
    }

    map = std::move(loaded);
    return true;
}

bool saveSearchResult(const std::string& path, const SearchResult& result, std::string& error) {
    std::ofstream out(std::filesystem::u8path(path));
    if (!out) {
        error = "无法打开文件进行写入：" + path;
        return false;
    }

    out << "SEARCH_RESULT 2\n";
    out << "algorithm " << algorithmName(result.algorithm) << '\n';
    out << "found " << (result.found ? 1 : 0) << '\n';
    out << "weighted " << (result.weighted ? 1 : 0) << '\n';
    out << "path_cost " << result.pathCost << '\n';
    out << "path_steps " << result.pathSteps << '\n';
    out << "replay_frames " << result.frames.size() << '\n';
    out << "expanded_nodes " << result.expandedNodes << '\n';
    out << "generated_nodes " << result.generatedNodes << '\n';
    out << "path_size " << result.path.size() << '\n';
    for (const Point& p : result.path) {
        out << p.x << ' ' << p.y << '\n';
    }
    if (!out) {
        error = "写入寻路结果时发生错误";
        return false;
    }
    return true;
}
