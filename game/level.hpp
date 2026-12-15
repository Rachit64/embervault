#pragma once

#include "engine/collision.hpp"

#include <filesystem>
#include <istream>
#include <string>
#include <vector>

namespace game {
using engine::Box;
inline constexpr int tile = 16, cols = 23, rows = 13, roomCount = 3;
inline constexpr int width = cols * tile, height = rows * tile;

struct Patrol {
    Box body;
    int dx, dy;
    int stunned = 0;
};

struct Level {
    std::string name;
    std::vector<std::string> map;
    Box spawn{}, exit{};
    std::vector<Box> gems;
    std::vector<Patrol> guards;
};

Level parseLevel(std::istream& input);
Level loadLevel(const std::filesystem::path& file);

} // namespace game
