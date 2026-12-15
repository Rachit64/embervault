#include "engine/collision.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

using namespace engine;

int main() {
    constexpr int side = 1024, objects = 1024, probes = 10000;
    ColliderIndex index(side, side, 16);
    std::mt19937 random(42);
    auto coordinate = [&] { return static_cast<int>(random() % (side - 24)); };
    for (int i = 0; i < objects; ++i) index.add({coordinate(), coordinate(), 20, 14});
    std::vector<Box> queries;
    for (int i = 0; i < probes; ++i) queries.push_back({coordinate(), coordinate(), 10, 10});

    Stats grid, brute;
    for (Box q : queries) {
        if (index.query(q, BroadPhase::grid, grid) != index.query(q, BroadPhase::brute, brute))
            throw std::runtime_error("different hit counts for the same probe");
    }
    if (grid.checks >= brute.checks || grid.hits == 0)
        throw std::runtime_error("invalid benchmark fixture");

    auto timeBatch = [&](BroadPhase mode) {
        Stats s;
        auto start = std::chrono::steady_clock::now();
        for (Box q : queries) index.query(q, mode, s);
        auto stop = std::chrono::steady_clock::now();
        if (s.hits != brute.hits) throw std::runtime_error("inconsistent replay");
        return std::chrono::duration<double, std::milli>(stop - start).count();
    };

    std::array<double, 7> a{}, b{};
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (i % 2) b[i] = timeBatch(BroadPhase::grid);
        a[i] = timeBatch(BroadPhase::brute);
        if (!(i % 2)) b[i] = timeBatch(BroadPhase::grid);
    }
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    std::cout << "seed=42 colliders=" << objects << " queries=" << probes
              << " per_query_parity=yes hits=" << brute.hits << '\n'
              << std::fixed << std::setprecision(3)
              << "brute checks=" << brute.checks << " median_ms=" << a[3] << '\n'
              << "grid  checks=" << grid.checks << " median_ms=" << b[3] << '\n'
              << "fewer exact box tests=" << 100.0 * (1.0 - double(grid.checks) / brute.checks)
              << "%\n";
}
