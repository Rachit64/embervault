#include "game/art.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace game {
namespace {
constexpr int left = 8, top = 34;
constexpr Color ink = 0x0c0e19, white = 0xfff4d8, gold = 0xffc05e;
constexpr Color ice = 0x64ffe3, red = 0xff5368, dim = 0x939bc2;

struct Palette { Color ground, grout, stone, trim, face, moss, light; };
constexpr Palette themes[] = {
    {0x272338, 0x1c192e, 0x585476, 0x8983a0, 0x36324f, 0x548267, 0xfc7834},
    {0x142d3e, 0x0e1d2e, 0x365b76, 0x7795af, 0x233854, 0x49a194, 0x27baff},
    {0x2c1d3d, 0x1d132e, 0x694e82, 0x9f80bf, 0x44295e, 0x9564aa, 0xe858cb}
};

// Five columns per glyph, least significant bit at the top.
constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/-.:+";
constexpr unsigned char glyphs[][5] = {
    {126,9,9,9,126}, {127,73,73,73,54}, {62,65,65,65,34}, {127,65,65,34,28},
    {127,73,73,73,65}, {127,9,9,9,1}, {62,65,73,73,122}, {127,8,8,8,127},
    {65,65,127,65,65}, {32,64,65,63,1}, {127,8,20,34,65}, {127,64,64,64,64},
    {127,2,12,2,127}, {127,4,8,16,127}, {62,65,65,65,62}, {127,9,9,9,6},
    {62,65,81,33,94}, {127,9,25,41,70}, {70,73,73,73,49}, {1,1,127,1,1},
    {63,64,64,64,63}, {31,32,64,32,31}, {63,64,56,64,63}, {99,20,8,20,99},
    {3,4,120,4,3}, {97,81,73,69,67}, {62,81,73,69,62}, {0,66,127,64,0},
    {98,81,73,73,70}, {34,65,73,73,54}, {24,20,18,127,16}, {39,69,69,69,57},
    {62,73,73,73,50}, {1,113,9,5,3}, {54,73,73,73,54}, {6,73,73,73,62},
    {96,16,8,4,3}, {8,8,8,8,8}, {0,96,96,0,0}, {0,0,54,0,0}, {8,8,62,8,8}
};

void spark(Canvas& c, int x, int y, Color color) {
    c.rect(x - 2, y, 5, 1, color);
    c.rect(x, y - 2, 1, 5, color);
}

void heart(Canvas& c, int x, int y, bool full) {
    constexpr int widths[] = {3, 5, 5, 5, 4, 3, 2, 1};
    Color color = full ? red : 0x473e59;
    c.rect(x - 4, y, 3, 1, color);
    c.rect(x + 1, y, 3, 1, color);
    for (int i = 1; i < 8; ++i) c.rect(x - widths[i], y + i, 2 * widths[i], 1, color);
    if (full) c.rect(x - 3, y + 1, 2, 2, 0xffbba4);
}

void gem(Canvas& c, int x, int y) {
    for (int i = -5; i <= 5; ++i) {
        int r = 4 - std::abs(i) * 4 / 5;
        c.rect(x - r, y + i, r + 1, 1, i < 0 ? white : ice);
        c.rect(x + 1, y + i, r, 1, i < 0 ? ice : 0x08aeba);
    }
}

void torch(Canvas& c, int x, int y, int t, Color light) {
    c.rect(x - 3, y - 2, 6, 5, ink);
    c.rect(x - 1, y + 1, 2, 5, 0x8c6347);
    c.rect(x - 4, y, 8, 2, 0xbc835d);
    c.rect(x - 3, y - 5, 6, 5, light);
    c.rect(x - 2 + t % 2, y - 7, 3, 5, light);
    c.rect(x + (t % 3) - 1, y - 8 - t % 3, 2, 5, light);
    c.rect(x - 1, y - 5, 2, 5, white);
    c.rect(x - 4 + t % 8, y - 10 - t % 4, 1, 1, gold);
    c.glow(x, y - 2, 29 + t % 4, light);
}

void chamber(Canvas& c, const World& world, int number) {
    const auto& map = world.room.map;
    Palette p = themes[number - 1];
    c.rect(left, top, width, height, p.grout);
    for (int j = 0; j < rows; ++j) {
        for (int i = 0; i < cols; ++i) {
            int x = left + i * tile, y = top + j * tile;
            const int v = (i * 37 + j * 773 + i * j * 31) % 131;
            if (map[j][i] != '#') {
                c.rect(x, y, 15, 15, p.ground + (v % 3) * 0x020203);
                c.rect(x + 1, y, 12, 1, p.ground + 0x07070a);
                c.rect(x + v % 11 + 1, y + v % 7 + 3, 2, 1, p.grout);
                if (v % 5 == 1) {
                    c.rect(x + 7, y + 9, 4, 2, p.grout);
                    c.rect(x + 6, y + 8, 4, 1, p.face);
                    c.rect(x + 11, y + 6, 2, 1, p.face);
                }
                if (map[j - 1][i] == '#') {
                    c.rect(x, y, tile, 4, p.grout);
                    c.rect(x, y, tile, 2, ink);
                }
                if (map[j][i - 1] == '#') c.rect(x, y, 2, tile, p.grout);
                continue;
            }
            c.rect(x, y, tile, tile, ink);
            c.rect(x, y + 6, 15, 8, p.face);
            c.rect(x + 1, y + 10, 13, 1, p.grout);
            c.rect(x + 6 + v % 5, y + 11, 1, 3, p.grout);
            c.rect(x, y, 15, 8, p.stone + (v % 3) * 0x030303);
            c.rect(x + 1, y, 13, 1, p.trim);
            c.rect(x, y + 1, 1, 5, p.trim);
            c.rect(x + 2, y + 6, 12, 1, p.face);
            if (v % 3 == 1) c.rect(x + 7, y + 3, 5, 1, p.face);
            if (v % 4 == 0) {
                for (int k = 0; k < 3; ++k) {
                    int len = 2 + (v + 3*k) % 8;
                    c.rect(x + 3*k + 1, y + 3, 2, len, p.moss);
                    c.rect(x + 3*k + 1, y + 3, 2, 2, p.moss + 0x253222);
                }
            }
        }
    }
    for (int i : {3, 11, 19})
        torch(c, left + i*tile + 8, top + 12, world.tick / 7 + i, p.light);
    for (int j : {4, 9}) {
        torch(c, left + 8, top + j*tile + 11, world.tick / 8 + j, p.light);
        torch(c, left + width - 8, top + j*tile + 11, world.tick / 8 + j + 2, p.light);
    }
}

void gate(Canvas& c, int x, int y, bool open) {
    const Color rune = open ? ice : gold;
    c.rect(x - 8, y - 8, 16, 16, ink);
    c.rect(x - 6, y - 10, 12, 2, 0xa38e78);
    c.rect(x - 8, y - 8, 16, 2, gold);
    c.rect(x - 8, y - 6, 2, 14, 0xae795d);
    c.rect(x + 6, y - 6, 2, 14, 0xae795d);
    c.rect(x - 8, y + 7, 16, 2, 0xa38e78);
    if (open) {
        c.rect(x - 5, y - 5, 10, 12, 0x147583);
        c.rect(x - 3, y - 3, 6, 9, ice);
        c.rect(x - 1, y - 2, 2, 8, white);
    } else {
        for (int k = -4; k <= 4; k += 4) c.rect(x + k, y - 6, 1, 13, 0x6b4a4a);
        c.rect(x - 2, y - 4, 5, 4, gold);
        c.rect(x - 1, y - 3, 3, 3, ink);
        c.rect(x - 3, y - 1, 7, 6, gold);
        c.rect(x, y, 1, 3, ink);
    }
    c.glow(x, y, open ? 27 : 13, rune);
}

void guard(Canvas& c, const Patrol& p, int tick) {
    int x = left + p.body.x + 5, y = top + p.body.y + 5;
    Color light = p.stunned ? 0x90b6e3 : red;
    c.rect(x - 6, y + 5, 12, 2, ink);
    y -= 2 + (tick / 12) % 2;
    c.glow(x, y, 17, light);
    c.rect(x - 5, y - 5, 10, 10, 0x521f48);
    c.rect(x - 7, y - 3, 14, 6, 0x6a2354);
    c.rect(x - 5, y - 4, 10, 8, light);
    for (int sign : {-1, 1}) {
        c.rect(x + sign * 5 - 1, y - 7, 2, 7, light);
        c.rect(x + sign * 4 - 1, y + 3, 2, 3, light);
    }
    c.rect(x - 5, y - 2, 10, 5, ink);
    c.rect(x - 3, y, 2, p.stunned ? 1 : 2, white);
    c.rect(x + 1, y, 2, p.stunned ? 1 : 2, white);
    if (p.stunned) spark(c, x, y - 8, ice);
}

void hero(Canvas& c, const World& world) {
    int x = left + world.player.x + 5, y = top + world.player.y + 5;
    int gait = world.walking ? (world.tick / 5) % 2 : 0;
    c.rect(x - 7, y + 4, 14, 3, ink);
    if (world.immunity && (world.tick / 5) % 2) return;
    c.glow(x, y, 19, 0xffb251);
    c.rect(x - 4, y + 3, 3, 4 - gait, 0x83534b);
    c.rect(x + 1, y + 3, 3, 3 + gait, 0x83534b);
    y -= gait;
    c.rect(x - 5, y - 2, 10, 6, 0x307897);
    c.rect(x - 3, y - 1, 5, 5, 0x6fc2ba);
    c.rect(x - 6 * world.facing - 2, y + 1, 5, 2, 0xf25137);
    c.rect(x - 8 * world.facing - 2, y + 2 + gait, 4, 2, 0xff8d48);
    c.rect(x - 5, y - 1, 11, 3, 0xf65335);
    c.rect(x - 4, y, 7, 1, gold);
    c.rect(x - 7, y - 8, 14, 7, 0xb78060);
    c.rect(x - 6, y - 10, 12, 8, white);
    c.rect(x - 4, y - 12, 8, 4, white);
    c.rect(x - 5 + world.facing, y - 7, 10, 6, ink);
    c.rect(x - 3 + world.facing, y - 6, 2, 3, ice);
    c.rect(x + 1 + world.facing, y - 6, 2, 3, ice);
}

} // namespace

void Canvas::rect(int x, int y, int width, int height, Color color) {
    int end = std::min(w, x + width);
    x = std::max(0, x);
    if (end <= x) return;
    for (int row = std::max(0, y); row < std::min(h, y + height); ++row)
        std::fill_n(pixels.data() + row*w + x, end - x, color);
}

void Canvas::glow(int x, int y, int radius, Color color) {
    for (int j = std::max(0, y - radius); j <= std::min(h - 1, y + radius); ++j) {
        for (int i = std::max(0, x - radius); i <= std::min(w - 1, x + radius); ++i) {
            int d = (i-x)*(i-x) + (j-y)*(j-y);
            int a = 96 - 96*d / (radius*radius);
            if (a <= 0) continue;
            Color& dst = pixels[j*w + i];
            auto mix = [&](int shift) {
                return std::min(255u, ((dst >> shift) & 255u) +
                               ((color >> shift) & 255u) * a*a / 24576u) << shift;
            };
            dst = mix(16) | mix(8) | mix(0);
        }
    }
}

void Canvas::text(int x, int y, std::string_view label, Color color, int scale) {
    for (char ch : label) {
        auto i = alphabet.find(ch);
        if (i != std::string_view::npos)
            for (int col = 0; col < 5; ++col)
                for (int row = 0; row < 7; ++row)
                    if (glyphs[i][col] & (1 << row))
                        rect(x + scale * col, y + scale * row, scale, scale, color);
        x += 6 * scale;
    }
}

void Canvas::center(int y, std::string_view label, Color color, int scale) {
    text((w - int(label.size()) * 6 * scale) / 2, y, label, color, scale);
}

void Canvas::draw(const World& world, int number, Screen screen, bool debug) {
    pixels.fill(ink);
    chamber(*this, world, number);
    auto& level = world.room;
    gate(*this, left + level.exit.x + 5, top + level.exit.y + 5, level.gems.empty());
    for (Box item : level.gems) {
        int x = left + item.x + 5, y = top + item.y + 5;
        rect(x - 4, y + 5, 8, 2, ink);
        y -= 2 + int(2 * std::sin((world.tick + x) * .07));
        glow(x, y, 17, 0x28dfd2);
        gem(*this, x, y);
        if ((world.tick + x) % 70 < 30) spark(*this, x + 5, y - 6, white);
    }
    for (const Patrol& p : level.guards) guard(*this, p, world.tick);
    int elapsed = World::cooldownTicks - world.cooldown;
    if (elapsed < 16) {
        int radius = (elapsed + 1) * World::radius / 16;
        for (int i = 0; i < 240; ++i) {
            double angle = i * .02618;
            rect(left + world.origin.x + 5 + int(radius * std::cos(angle)),
                 top + world.origin.y + 5 + int(radius * std::sin(angle)), 1, 1, ice);
        }
    }
    hero(*this, world);
    rect(0, 0, w, top, ink);
    rect(0, top + height, w, h - top - height, ink);
    rect(left, 29, width, 1, 0x453954);
    rect(left, 246, width, 1, 0x453954);
    text(10, 8, "EMBER", gold, 2);
    text(70, 8, "VAULT", white, 2);
    text(159, 11, "0" + std::to_string(number) + "/03", gold);
    text(197, 11, level.name, white);
    for (int i = 0; i < 3; ++i) heart(*this, 332 + 17*i, 11, i < world.health);
    gem(*this, 15, 259);
    const auto collected = world.total - int(level.gems.size());
    text(27, 256, std::to_string(collected) + "/" + std::to_string(world.total) + " CRYSTALS", ice);
    center(256, level.gems.empty() ? "GATE OPEN - ENTER" : "COLLECT ALL CRYSTALS", gold);
    text(287, 256, "PULSE", white);
    rect(322, 256, 51, 7, 0x37344a);
    rect(322, 256, 51 * elapsed / World::cooldownTicks, 7, ice);

    if (debug) {
        const auto& s = world.stats;
        std::string name = world.mode == engine::BroadPhase::grid ? "GRID" : "BRUTE";
        center(273, "G " + name + "   QUERIES " + std::to_string(s.queries) +
               "   CHECKS " + std::to_string(s.checks) + "   HITS " + std::to_string(s.hits), ice);
    } else {
        center(273, "WASD MOVE    SPACE STUN    R RETRY    ESC PAUSE    F3 STATS", dim);
    }

    if (screen != Screen::playing) {
        rect(65, 110, 254, 68, ink);
        rect(68, 113, 248, 62, 0x302743);
        rect(68, 113, 248, 1, gold);
        std::string_view title = "LOADING", hint = "OPENING NEXT GATE";
        if (screen == Screen::paused) { title = "PAUSED"; hint = "ESC RESUME   /   Q QUIT"; }
        if (screen == Screen::defeated) { title = "LIGHT LOST"; hint = "R RETRY THIS ROOM"; }
        if (screen == Screen::won) { title = "VAULT CLEARED"; hint = "R PLAY AGAIN   /   Q QUIT"; }
        center(126, title, gold, 2);
        center(154, hint, white);
    }
}

} // namespace game
