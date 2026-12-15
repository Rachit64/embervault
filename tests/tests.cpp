#include "engine/fixed_clock.hpp"
#include "engine/prefetch.hpp"
#include "game/world.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <future>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace game;
using namespace engine;
using namespace std::chrono_literals;

namespace {

void check(bool ok, std::string_view message) {
    if (!ok) throw std::runtime_error(std::string(message));
}

void testClock() {
    FixedClock clock;
    int ticks = 0;
    for (int i = 0; i < 1000; ++i) ticks += clock.advance(1'000'000);
    check(ticks == 60, "fixed rate");
    check(clock.advance(5'000'000'000) <= 10, "stall cap");
    check(clock.advance(-10) == 0, "negative elapsed time");
}

void testCollisions() {
    ColliderIndex index(64, 64, 8);
    index.add({7, 7, 20, 20});
    index.add({26, 26, 4, 4});
    Stats s;
    check(!overlaps({1, 1, 6, 6}, {7, 1, 2, 2}), "edge contact");
    check(index.query({0, 0, 32, 32}, BroadPhase::grid, s) == 2 && s.checks == 2,
          "a wide object must not be tested twice");
    for (int x = -20; x < 80; ++x)
        for (int y = -20; y < 80; ++y) {
            Box q{x, y, 11, 9};
            auto grid = index.query(q, BroadPhase::grid, s);
            check(grid == index.query(q, BroadPhase::brute, s), "grid parity at edges");
        }
}

void testLevels(const std::filesystem::path& path) {
    Level first = loadLevel(path / "1.txt");
    auto invalid = [&](std::string text) {
        std::istringstream input(text);
        try { parseLevel(input); }
        catch (const std::runtime_error&) { return; }
        throw std::runtime_error("invalid level accepted");
    };
    invalid("");
    std::string raw = first.name + "\n";
    for (auto& row : first.map) raw += row + "\n";
    invalid(raw + "extra");
    auto bad = raw;
    bad[bad.find('#')] = '.';
    invalid(bad);
    bad = raw;
    bad[bad.find('\n') + 1 + cols + 2] = '?';
    invalid(bad);
    bad = raw;
    bad[bad.rfind('P')] = '.';
    invalid(bad);
}

void testWorker() {
    std::promise<void> started, release;
    auto gate = release.get_future();
    Prefetch<int, int> worker([&](int key) {
        if (key == 1) {
            started.set_value();
            gate.wait();
        }
        if (key < 0) throw std::runtime_error("worker exception");
        return key + 3;
    });
    auto fetch = [&] {
        for (int n = 0; n < 2000; ++n) {
            if (auto result = worker.poll()) return *result;
            std::this_thread::sleep_for(1ms);
        }
        throw std::runtime_error("worker timeout");
    };
    check(worker.submit(1), "submit");
    started.get_future().wait();
    const bool blocked = !worker.submit(2) && !worker.poll();
    release.set_value();
    check(blocked && fetch() == 4, "single-slot backpressure");
    check(worker.submit(-1), "resubmit");
    bool caught = false;
    try { fetch(); }
    catch (const std::runtime_error& error) { caught = std::string_view(error.what()) == "worker exception"; }
    check(caught && worker.submit(4) && fetch() == 7, "worker error recovery");
}

// Follow a shortest tile path with the same per-tick inputs as the SDL player.
void walkTo(World& world, Box target) {
    auto cell = [](Box b) { return (b.y + 5) / tile * cols + (b.x + 5) / tile; };
    int start = cell(world.player), end = cell(target);
    std::array<int, cols * rows> parent;
    parent.fill(-1);
    parent[start] = start;
    std::queue<int> todo;
    todo.push(start);
    while (!todo.empty()) {
        int from = todo.front();
        todo.pop();
        for (int to : {from + 1, from - 1, from + cols, from - cols}) {
            if (world.room.map[to / cols][to % cols] == '#' || parent[to] != -1) continue;
            parent[to] = from;
            todo.push(to);
        }
    }
    check(parent[end] != -1, "unreachable goal");
    std::vector<int> path;
    for (int at = end; at != start; at = parent[at]) path.push_back(at - parent[at]);
    for (auto step = path.rbegin(); step != path.rend(); ++step)
        for (int frame = 0; frame < tile / 2; ++frame) {
            bool pulse = std::any_of(world.room.guards.begin(), world.room.guards.end(),
                [&](Patrol p) {
                    int dx = p.body.x - world.player.x, dy = p.body.y - world.player.y;
                    return !p.stunned && dx*dx + dy*dy < 30*30;
                });
            world.step({*step % cols, *step / cols, pulse});
            check(world.health > 0, "player died on test path");
        }
}

void testPlaythrough(const std::filesystem::path& path) {
    for (int n = 1; n <= roomCount; ++n) {
        auto level = loadLevel(path / (std::to_string(n) + ".txt"));
        World locked(level);
        locked.player = level.exit;
        locked.step({});
        check(!locked.escaped, "exit opened too early");
        World stuck(level);
        stuck.room.guards.clear();
        for (int i = 0; i < 250; ++i) stuck.step({-1, 0});
        check(stuck.player.x >= tile, "crossed outer wall");

        World hit(level);
        hit.room.guards = {{hit.player, 0, 0}};
        hit.step({});
        hit.step({});
        check(hit.health == 2, "contact cooldown");
        for (int i = 0; i < 180; ++i) hit.step({});
        check(hit.health == 0, "lost health on prolonged contact");

        for (BroadPhase mode : {BroadPhase::grid, BroadPhase::brute}) {
            World world(level);
            world.mode = mode;
            for (Box gem : level.gems) walkTo(world, gem);
            walkTo(world, level.exit);
            check(world.escaped, "could not leave room");
            std::cout << level.name << ": " << world.tick << " ticks, " << world.health << " hearts\n";
        }
    }
}

} // namespace

int main(int argc, char** argv) try {
    if (argc != 3) return 2;
    std::string_view name(argv[1]);
    if (name == "clock") testClock();
    else if (name == "collisions") testCollisions();
    else if (name == "levels") testLevels(argv[2]);
    else if (name == "worker") testWorker();
    else if (name == "playthrough") testPlaythrough(argv[2]);
    else return 2;
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
