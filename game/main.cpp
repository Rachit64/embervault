#include "engine/fixed_clock.hpp"
#include "engine/prefetch.hpp"
#include "game/art.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

using namespace game;
namespace fs = std::filesystem;

namespace {
void require(bool success) {
    if (!success) throw std::runtime_error(SDL_GetError());
}

struct Video {
    Video() { require(SDL_Init(SDL_INIT_VIDEO)); }
    ~Video() { SDL_Quit(); }
};

template<class T, auto release>
using Handle = std::unique_ptr<T, decltype(release)>;

void screenshot(Canvas& frame, const char* path) {
    Handle<SDL_Surface, SDL_DestroySurface> surface(
        SDL_CreateSurfaceFrom(Canvas::w, Canvas::h, SDL_PIXELFORMAT_XRGB8888,
                              frame.pixels.data(), Canvas::w * sizeof(Color)),
        SDL_DestroySurface);
    require(surface && SDL_SaveBMP(surface.get(), path));
}
} // namespace

int main(int argc, char** argv) try {
    bool smoke = false;
    const char* image = nullptr;
    for (int i = 1; i < argc; ++i) {
        std::string_view option = argv[i];
        if (option == "--smoke") smoke = true;
        else if (option == "--screenshot" && i + 1 < argc) image = argv[++i];
        else throw std::runtime_error("usage: embervault [--smoke] [--screenshot FILE.bmp]");
    }
    Video video;
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    require(SDL_CreateWindowAndRenderer("Embervault", Canvas::w * 3, Canvas::h * 3,
                                        SDL_WINDOW_RESIZABLE, &win, &ren));
    Handle<SDL_Window, SDL_DestroyWindow> window(win, SDL_DestroyWindow);
    Handle<SDL_Renderer, SDL_DestroyRenderer> renderer(ren, SDL_DestroyRenderer);
    require(SDL_SetRenderLogicalPresentation(ren, Canvas::w, Canvas::h,
                                              SDL_LOGICAL_PRESENTATION_LETTERBOX));
    bool vsync = !smoke && SDL_SetRenderVSync(ren, 1);
    Handle<SDL_Texture, SDL_DestroyTexture> texture(
        SDL_CreateTexture(ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING,
                          Canvas::w, Canvas::h), SDL_DestroyTexture);
    require(texture && SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));

    const char* base = SDL_GetBasePath();
    require(base != nullptr);
    auto path = [root = fs::path(base) / "levels"](int i) {
        return root / (std::to_string(i) + ".txt");
    };
    int number = 1;
    Level current = loadLevel(path(number));
    World world(current);
    engine::Prefetch<fs::path, Level> next(loadLevel);
    auto prefetch = [&] {
        if (number < roomCount && !next.submit(path(number + 1)))
            throw std::logic_error("next room already requested");
    };
    prefetch();

    Canvas canvas;
    Screen screen = Screen::playing;
    engine::FixedClock clock;
    bool debug = false, running = true, pulse = false;
    int frames = 0;
    auto last = SDL_GetTicksNS();

    while (running) {
        auto start = SDL_GetTicksNS();
        int steps = smoke ? 1 : clock.advance(static_cast<std::int64_t>(start - last));
        last = start;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST && screen == Screen::playing && !smoke)
                screen = Screen::paused;
            if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat || smoke) continue;
            switch (event.key.key) {
            case SDLK_ESCAPE:
                if (screen == Screen::playing) screen = Screen::paused;
                else if (screen == Screen::paused) screen = Screen::playing;
                break;
            case SDLK_Q:
                if (screen != Screen::playing) running = false;
                break;
            case SDLK_SPACE: pulse = screen == Screen::playing; break;
            case SDLK_G: world.toggleMode(); debug = true; break;
            case SDLK_F3: debug = !debug; break;
            case SDLK_R:
                if (screen == Screen::waiting) break;
                if (screen == Screen::won) {
                    number = 1;
                    current = loadLevel(path(number));
                    prefetch();
                }
                world = World(current);
                screen = Screen::playing;
                pulse = false;
                break;
            }
        }
        if (!running) break;

        if (screen == Screen::waiting) {
            if (auto loaded = next.poll()) {
                ++number;
                current = std::move(*loaded);
                world = World(current);
                prefetch();
                screen = Screen::playing;
            }
        }

        const auto* held = SDL_GetKeyboardState(nullptr);
        int x = (held[SDL_SCANCODE_D] || held[SDL_SCANCODE_RIGHT])
              - (held[SDL_SCANCODE_A] || held[SDL_SCANCODE_LEFT]);
        int y = (held[SDL_SCANCODE_S] || held[SDL_SCANCODE_DOWN])
              - (held[SDL_SCANCODE_W] || held[SDL_SCANCODE_UP]);
        for (int i = 0; i < steps && screen == Screen::playing; ++i) {
            world.step(smoke ? Input{1, 0, false} : Input{x, y, pulse});
            pulse = false;
            if (!world.health) screen = Screen::defeated;
            if (world.escaped) screen = number == roomCount ? Screen::won : Screen::waiting;
        }
        if (screen != Screen::playing) pulse = false;
        canvas.draw(world, number, screen, debug);
        require(SDL_UpdateTexture(texture.get(), nullptr, canvas.pixels.data(),
                                  Canvas::w * sizeof(Color)));
        require(SDL_RenderClear(ren));
        require(SDL_RenderTexture(ren, texture.get(), nullptr, nullptr));
        require(SDL_RenderPresent(ren));
        if (image) {
            screenshot(canvas, image);
            image = nullptr;
        }
        if (smoke && ++frames == 24) {
            if (world.player.x <= current.spawn.x) throw std::runtime_error("player did not move");
            std::cout << "SDL smoke: renderer=" << SDL_GetRendererName(ren)
                      << " frames=" << frames << " x=" << world.player.x << '\n';
            return 0;
        }
        if (!smoke) {
            constexpr Uint64 period = 1'000'000'000 / engine::FixedClock::hz;
            auto elapsed = SDL_GetTicksNS() - start;
            if (!vsync && elapsed < period) SDL_DelayNS(period - elapsed);
        }
    }
    return smoke ? 1 : 0;
} catch (const std::exception& e) {
    std::cerr << "Embervault: " << e.what() << '\n';
    return 1;
}
