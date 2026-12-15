#include "engine/collision.hpp"

#include <algorithm>
#include <stdexcept>

namespace engine {

bool overlaps(Box a, Box b) {
    return a.x < b.x + b.w && b.x < a.x + a.w &&
           a.y < b.y + b.h && b.y < a.y + a.h;
}

ColliderIndex::ColliderIndex(int width, int height, int cell) : cell_(cell) {
    if (width <= 0 || height <= 0 || cell <= 0)
        throw std::invalid_argument("positive grid dimensions required");
    columns_ = 1 + (width - 1) / cell;
    rows_ = 1 + (height - 1) / cell;
    buckets_.resize(static_cast<std::size_t>(columns_) * rows_);
}

template<class Visit>
void ColliderIndex::cells(Box box, Visit visit) const {
    const int right = std::min(columns_ * cell_, box.x + box.w);
    const int bottom = std::min(rows_ * cell_, box.y + box.h);
    if (right <= 0 || bottom <= 0 || box.x >= right || box.y >= bottom) return;
    for (int y = std::max(0, box.y) / cell_; y <= (bottom - 1) / cell_; ++y)
        for (int x = std::max(0, box.x) / cell_; x <= (right - 1) / cell_; ++x)
            visit(y * columns_ + x);
}

void ColliderIndex::add(Box box) {
    if (box.w <= 0 || box.h <= 0 || box.x < 0 || box.y < 0 ||
        box.x + box.w > columns_ * cell_ || box.y + box.h > rows_ * cell_)
        throw std::invalid_argument("collider outside grid");
    cells(box, [&](int cell) { buckets_[cell].push_back(objects_.size()); });
    objects_.push_back(box);
    lastSeen_.push_back(0);
}

std::size_t ColliderIndex::query(Box box, BroadPhase mode, Stats& stats) {
    ++stats.queries;
    if (box.w <= 0 || box.h <= 0) return 0;
    std::size_t hits = 0;
    auto test = [&](const Box& candidate) {
        ++stats.checks;
        if (overlaps(box, candidate)) ++hits;
    };

    if (mode == BroadPhase::brute) {
        for (const Box& candidate : objects_) test(candidate);
    } else {
        if (++stamp_ == 0) {
            std::fill(lastSeen_.begin(), lastSeen_.end(), 0);
            ++stamp_;
        }
        cells(box, [&](int cell) {
            for (std::size_t id : buckets_[cell]) {
                if (lastSeen_[id] == stamp_) continue;
                lastSeen_[id] = stamp_;
                test(objects_[id]);
            }
        });
    }
    stats.hits += hits;
    return hits;
}

} // namespace engine
