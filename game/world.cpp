#include "game/world.hpp"

#include <algorithm>
#include <utility>

namespace game {

World::World(Level level) : room(std::move(level)), player(room.spawn) {
    total = static_cast<int>(room.gems.size());
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x)
            if (room.map[y][x] == '#') walls_.add({x * tile, y * tile, tile, tile});
}

bool World::move(Box& body, int dx, int dy) {
    Box next = body;
    next.x += dx;
    next.y += dy;
    if (walls_.query(next, mode, stats)) return false;
    body = next;
    return true;
}

void World::toggleMode() {
    mode = mode == engine::BroadPhase::grid ? engine::BroadPhase::brute
                                           : engine::BroadPhase::grid;
    stats = {};
}

void World::step(Input input) {
    if (escaped || !health) return;
    ++tick;
    if (immunity) --immunity;
    if (cooldown) --cooldown;

    int speed = 2;
    if (input.x && input.y) {
        // Average sqrt(2) pixels on each axis for diagonal motion.
        diagonal_ += 1414;
        speed = diagonal_ / 1000;
        diagonal_ %= 1000;
    }
    if (input.x) facing = input.x;
    const Box previous = player;
    if (input.x) move(player, speed * input.x, 0);
    if (input.y) move(player, 0, speed * input.y);
    walking = player != previous;

    if (input.pulse && !cooldown) {
        origin = player;
        cooldown = cooldownTicks;
        for (auto& guard : room.guards) {
            const int x = player.x - guard.body.x, y = player.y - guard.body.y;
            if (x*x + y*y <= radius * radius) guard.stunned = 80;
        }
    }
    for (auto& guard : room.guards) {
        if (guard.stunned) {
            --guard.stunned;
            continue;
        }
        if (!move(guard.body, guard.dx, guard.dy)) {
            guard.dx *= -1;
            guard.dy *= -1;
        }
        if (!immunity && engine::overlaps(player, guard.body)) {
            --health;
            immunity = 85;
        }
    }
    if (!health) return;
    std::erase_if(room.gems, [&](Box gem) { return engine::overlaps(player, gem); });
    escaped = room.gems.empty() && engine::overlaps(player, room.exit);
}

} // namespace game
