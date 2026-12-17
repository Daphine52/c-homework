#pragma once

#include "model.hpp"

#include <vector>

enum class Algorithm {
    AStar = 0,
    Dijkstra = 1,
    BFS = 2
};

struct SearchFrame {
    Point expanded;
    std::vector<Point> frontier;
    std::size_t exploredCount = 0;
    bool goalReached = false;
};

struct SearchResult {
    bool found = false;
    bool weighted = false;
    int pathCost = 0;
    int pathSteps = 0;
    int expandedNodes = 0;
    int generatedNodes = 0;
    std::vector<Point> path;
    std::vector<Point> visitedOrder;
    std::vector<SearchFrame> frames;
    std::string error;
    Algorithm algorithm = Algorithm::AStar;
};

SearchResult findPath(const GridMap& map, Algorithm algorithm, bool recordVisited = false);

// 回放控制器只管理帧索引，不持有地图或搜索结果，避免切片造成额外开销。
class ReplayController {
public:
    void load(const SearchResult& result);
    bool hasResult() const { return frameCount_ > 0; }
    int frameCount() const { return frameCount_; }
    int frameIndex() const { return index_; }
    bool atEnd() const { return hasResult() && index_ == frameCount_ - 1; }
    void reset();
    bool stepForward();
    bool stepBack();
    bool jumpTo(int index);
    const SearchFrame* frame(const SearchResult& result) const;
private:
    int frameCount_ = 0;
    int index_ = -1;
};

bool validatePath(const GridMap& map, const SearchResult& result, std::string& error);

std::string algorithmName(Algorithm algorithm);
