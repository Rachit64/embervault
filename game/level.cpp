#include "game/level.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace game {

Level parseLevel(std::istream& input) {
    Level level;
    auto read = [&] {
        std::string line;
        std::getline(input, line);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    };
    level.name = read();
    if (level.name.empty() || level.name.size() > 20)
        throw std::runtime_error("invalid room name");

    int starts = 0, exits = 0;
    for (int y = 0; y < rows; ++y) {
        auto line = read();
        if (line.size() != cols) throw std::runtime_error("expected 23 cells per row");
        for (int x = 0; x < cols; ++x) {
            char c = line[x];
            if ((!x || !y || x == cols - 1 || y == rows - 1) && c != '#')
                throw std::runtime_error("unsealed room boundary");
            Box body{x * tile + 3, y * tile + 3, 10, 10};
            switch (c) {
            case '#': case '.': break;
            case 'P': level.spawn = body; ++starts; break;
            case 'E': level.exit = body; ++exits; break;
            case '*': level.gems.push_back(body); break;
            case 'H': level.guards.push_back({body, 1, 0}); break;
            case 'V': level.guards.push_back({body, 0, 1}); break;
            default: throw std::runtime_error("unknown tile");
            }
        }
        level.map.push_back(std::move(line));
    }
    if (starts != 1 || exits != 1 || level.gems.empty() || input.peek() != EOF)
        throw std::runtime_error("expected one start, one exit, gems and 13 rows");
    return level;
}

Level loadLevel(const std::filesystem::path& file) {
    std::ifstream input(file);
    if (!input) throw std::runtime_error("cannot read " + file.string());
    return parseLevel(input);
}

} // namespace game
