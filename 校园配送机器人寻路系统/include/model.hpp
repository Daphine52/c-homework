#pragma once

#include <string>
#include <vector>

struct Point {
    int x = 0;
    int y = 0;

    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }

    bool operator!=(const Point& other) const {
        return !(*this == other);
    }
};

struct GridMap {
    int width = 0;
    int height = 0;
    Point start;
    Point goal;
    // 0=道路(代价1)，1=障碍物，2=草地(代价2)，3=减速带(代价3)，4=泥地(代价5)
    std::vector<std::vector<int>> cells;

    bool inBounds(const Point& p) const;
    bool isFree(const Point& p) const;
    int moveCost(const Point& p) const;
    bool hasWeightedTerrain() const;
    static int minimumMoveCost();
    static std::string terrainName(int cell);
    bool isValid(std::string& error) const;

    static GridMap createEmpty(int width, int height, Point start, Point goal);
};

