#pragma once

#include "game/level.hpp"

namespace game {

struct Input {
    int x = 0, y = 0;
    bool pulse = false;
};

class World {
    engine::ColliderIndex walls_{width, height, tile};
    int diagonal_ = 0;
    bool move(Box& body, int dx, int dy);

public:
    explicit World(Level level);
    void step(Input input);
    void toggleMode();
    std::size_t wallCount() const { return walls_.count(); }

    Level room;
    Box player;
    Box origin{};
    engine::BroadPhase mode = engine::BroadPhase::grid;
    engine::Stats stats{};
    int tick = 0, health = 3, immunity = 0, cooldown = 0;
    int total = 0, facing = 1;
    bool escaped = false, walking = false;
    static constexpr int cooldownTicks = 105, radius = 52;
};

} // namespace game
