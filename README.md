# Embervault

A small C++20 dungeon engine and a three-room game. Collect the twelve crystals, dodge the sentries and reach each gate. The rooms, walking sprites, torchlight and bitmap lettering are drawn in code. SDL3 handles the window, input and presentation.

## Build and play

Use a C++20 compiler, CMake 3.20+ and SDL3 3.2 or later. If CMake cannot find SDL3, it downloads and builds a SHA-256-pinned SDL 3.2.20 archive. On Linux that fallback still needs the [platform development packages](https://wiki.libsdl.org/SDL3/README-linux). On macOS, Xcode command-line tools, CMake and an existing SDL3 package work too.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/embervault
```

Use a single-configuration generator for these paths. CMake copies `levels/` next to the executable. You can run it from another working directory as long as the maps stay there. For a build without video dependencies, configure with `-DBUILD_GAME=OFF`: the engine, tests and benchmark still build.

| Key | Action |
| --- | --- |
| WASD or arrows | Move. Collect crystals by touching them. |
| Space | Stun nearby sentries. Watch the pulse gauge before using it again. |
| R | Restart this room, or replay the game after clearing it. |
| Esc, then Q | Pause, then quit. Esc again resumes. |
| F3 | Show wall queries, exact box tests and overlaps for this run. |
| G | Switch between grid and brute force. The counters restart at zero. |

A hit costs one heart. Hits have a short cooldown. Each new room restores three hearts. An unlocked gate glows cyan. The pulse reaches through walls.

## Where things live

- `engine/fixed_clock.hpp` carries fractional ticks at 60 Hz and limits catch-up after a stall. Simulation never depends on a render frame's duration.
- `engine/collision.*` indexes static boxes in 16-pixel cells. Every query visits the cells its box touches and uses a stamp to avoid retesting wide objects. Edge contact does not count as overlap. Both modes run the same exact test. Actors move one axis at a time; guard contact and crystals are separate from the wall index.
- `engine/prefetch.hpp` owns a worker thread. Its single slot can be queued, loading or ready; a second request is refused until the first is consumed. Parsing happens outside the mutex. The main thread polls for a result when the gate opens. Shutdown wakes and joins the worker, allowing any active read to finish. SDL objects stay on the main thread.
- `game/world.cpp` holds the per-tick rules. `game/main.cpp` connects the room loader, controls and renderer. `game/art.cpp` paints a 384 × 288 canvas, scaled with nearest-neighbor filtering.

Each level contains a name and 13 rows of 23 cells. Use `#` for a wall, `.` for an open tile, `P` and `E` for the start and gate, `*` for a crystal and `H` or `V` for a horizontal or vertical patrol. The border must be solid. Rebuild after changing a map.

## Check the implementation

```sh
./build/collision_bench
./build/dungeon_tests playthrough levels
./build/embervault --smoke --screenshot first.bmp
```

The playthrough test uses breadth-first search to choose a path, then sends movement and stun inputs through the normal simulation. It checks all three rooms with both collision modes, including locked exits, damage cooldown and wall blocking. The smoke test creates an SDL window, moves the player for 24 frames and checks that presentation succeeds. CTest runs it with a dummy video driver and software renderer; the direct command uses the desktop driver. The optional BMP captures the first logical frame.

### Reproducible collision workload

The benchmark places 1,024 static 20 × 14 boxes in a 1,024 × 1,024 world and issues 10,000 queries with 10 × 10 boxes. It uses the same Mersenne Twister sequence (seed 42) for both methods, checks each query's hit count, then alternates execution order over seven timed batches.

| Method | Exact box tests | Overlaps |
| --- | ---: | ---: |
| Brute force | 10,240,000 | 6,678 |
| Uniform grid | 16,487 | 6,678 |

That is **99.84% fewer exact box tests** for this synthetic scene. It is not an FPS claim. Timings exclude construction and rendering. The grid pays for bucket lookups, extra storage and deduplication, and it can still visit every object in a dense scene.
