#include "model.hpp"

#include <sstream>
#include <stdexcept>

bool GridMap::inBounds(const Point& p) const {
    return p.x >= 0 && p.x < width && p.y >= 0 && p.y < height;
}

bool GridMap::isFree(const Point& p) const {
    return inBounds(p) && cells[p.y][p.x] != 1;
}

int GridMap::minimumMoveCost() {
    return 1;
}

int GridMap::moveCost(const Point& p) const {
    if (!isFree(p)) return 0;
    switch (cells[p.y][p.x]) {
        case 2: return 2;
        case 3: return 3;
        case 4: return 5;
        default: return 1;
    }
}

std::string GridMap::terrainName(int cell) {
    switch (cell) {
        case 0: return "道路";
        case 1: return "障碍物";
        case 2: return "草地";
        case 3: return "减速带";
        case 4: return "泥地";
        default: return "未知";
    }
}

bool GridMap::hasWeightedTerrain() const {
    for (const auto& row : cells) {
        for (int cell : row) {
            if (cell >= 2) return true;
        }
    }
    return false;
}

bool GridMap::isValid(std::string& error) const {
    if (width <= 0 || height <= 0) {
        error = "地图宽高必须为正数";
        return false;
    }
    if (width > 200 || height > 200) {
        error = "地图宽高不能超过 200";
        return false;
    }
    if (static_cast<int>(cells.size()) != height) {
        error = "地图行数与高度不一致";
        return false;
    }
    for (int y = 0; y < height; ++y) {
        if (static_cast<int>(cells[y].size()) != width) {
            error = "地图列数与宽度不一致";
            return false;
        }
        for (int x = 0; x < width; ++x) {
            if (cells[y][x] < 0 || cells[y][x] > 4) {
                error = "地图格子必须是 0(道路)、1(障碍)、2(草地)、3(减速带)或 4(泥地)";
                return false;
            }
        }
    }
    if (!inBounds(start) || !inBounds(goal)) {
        error = "起点或终点超出地图范围";
        return false;
    }
    if (!isFree(start) || !isFree(goal)) {
        error = "起点或终点不能位于障碍物上";
        return false;
    }
    return true;
}

GridMap GridMap::createEmpty(int width, int height, Point start, Point goal) {
    GridMap map;
    map.width = width;
    map.height = height;
    map.start = start;
    map.goal = goal;
    map.cells.assign(height, std::vector<int>(width, 0));
    return map;
}

