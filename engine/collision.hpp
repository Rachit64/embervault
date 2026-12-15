#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace engine {

struct Box {
    int x, y, w, h;
    bool operator==(const Box&) const = default;
};

bool overlaps(Box a, Box b);
enum class BroadPhase { grid, brute };

struct Stats {
    std::uint64_t queries = 0, checks = 0, hits = 0;
};

// A static set of colliders. Half-open bounds: touching edges do not overlap.
// Query stamps deduplicate objects spanning several cells. Use on one thread.
class ColliderIndex {
    int columns_, rows_, cell_;
    std::vector<Box> objects_;
    std::vector<std::vector<std::size_t>> buckets_;
    std::vector<std::uint32_t> lastSeen_;
    std::uint32_t stamp_ = 0;

    template<class Visit>
    void cells(Box box, Visit visit) const;

public:
    ColliderIndex(int width, int height, int cell);
    void add(Box box);
    std::size_t count() const { return objects_.size(); }
    std::size_t query(Box box, BroadPhase mode, Stats& stats);
};

} // namespace engine
