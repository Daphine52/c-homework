#pragma once

#include "model.hpp"
#include "pathfinding.hpp"

#include <string>

bool saveMap(const std::string& path, const GridMap& map, std::string& error);
bool loadMap(const std::string& path, GridMap& map, std::string& error);

bool saveSearchResult(const std::string& path, const SearchResult& result, std::string& error);
