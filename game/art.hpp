#pragma once

#include "game/world.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace game {

using Color = std::uint32_t;
enum class Screen { playing, paused, defeated, won, waiting };

struct Canvas {
    static constexpr int w = 384, h = 288;
    std::array<Color, w * h> pixels{};
    void rect(int x, int y, int width, int height, Color color);
    void glow(int x, int y, int radius, Color color);
    void text(int x, int y, std::string_view label, Color color, int scale = 1);
    void center(int y, std::string_view label, Color color, int scale = 1);
    void draw(const World& world, int number, Screen screen, bool debug);
};

} // namespace game
