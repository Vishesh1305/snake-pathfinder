#include "App/Application.h"
#include "App/Preferences.h"
#include "App/Resources.h"
#include "Core/Simulation.h"
#include "raylib.h"
#include "rlgl.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>

namespace snake {
namespace {
constexpr Color background{8, 13, 24, 255}, panel{15, 24, 39, 255}, border{35, 54, 70, 255};
constexpr Color text{221, 235, 242, 255}, muted{132, 157, 177, 255}, emerald{55, 232, 170, 255};
constexpr Color cyan{69, 195, 234, 255}, orange{255, 177, 77, 255}, pink{255, 100, 130, 255};
struct Interface {
    Resources &assets;
    bool blocked = false, used = false;
    void label(const std::string &value, float x, float y, float size = 16, Color color = text) const {
        DrawTextEx(assets.font, value.c_str(), {x, y}, size, 1, color);
    }
    void box(Rectangle r, Color color = panel) const {
        DrawRectangleRounded(r, .06f, 6, color);
        DrawRectangleRoundedLinesEx(r, .06f, 6, 1, border);
    }
    bool button(Rectangle r, const std::string &title, bool selected = false, bool enabled = true) {
        bool hover = enabled && !blocked && CheckCollisionPointRec(GetMousePosition(), r);
        DrawRectangleRounded(r, .12f, 6,
                             !enabled   ? Color{18, 27, 40, 255}
                             : selected ? Color{26, 76, 68, 255}
                             : hover    ? Color{37, 54, 72, 255}
                                        : Color{24, 37, 54, 255});
        DrawRectangleRoundedLinesEx(r, .12f, 6, 1, selected ? emerald : border);
        const auto width = MeasureTextEx(assets.font, title.c_str(), 15, 1).x;
        label(title, r.x + (r.width - width) / 2, r.y + (r.height - 15) / 2, 15,
              !enabled   ? Color{71, 89, 108, 255}
              : selected ? emerald
                         : text);
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            used = true;
            assets.sound(1);
            return true;
        }
        return false;
    }
    bool toggle(Rectangle r, const std::string &title, bool &value) {
        if (button(r, (value ? "[x] " : "[ ] ") + title, value)) {
            value = !value;
            return true;
        }
        return false;
    }
    void slider(float x, float y, float w, const std::string &title, float &value, float low, float high) {
        char display[96];
        std::snprintf(display, sizeof(display), "%s   %.2f", title.c_str(), value);
        label(display, x, y, 14, muted);
        Rectangle hit{x, y + 18, w, 20};
        if (!blocked && CheckCollisionPointRec(GetMousePosition(), hit) &&
            IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            value = low + (high - low) * std::clamp((GetMouseX() - x) / w, 0.f, 1.f);
            used = true;
        }
        DrawRectangleRounded({x, y + 25, w, 5}, .8f, 4, border);
        DrawRectangleRounded({x, y + 25, w * (value - low) / (high - low), 5}, .8f, 4, cyan);
        DrawCircleV({x + w * (value - low) / (high - low), y + 27.5f}, 5, emerald);
    }
};
float rotation(Cell delta) {
    return std::atan2(static_cast<float>(delta.y), static_cast<float>(delta.x)) * RAD2DEG;
}
struct Session {
    Preferences preferences;
    Simulation simulation;
    Config pending;
    bool menu = true, quit = false, dropdown = false, seedFocus = false;
    bool pathChooser = false, resumeAfterChoice = false;
    int tab = 0, menuPage = 0;
    float accumulator = 0, playback = 0, flash = 0;
    std::uint64_t lastSearch = 0;
    std::string seed = "42";
    void refresh() {
        // Manual assistance promises an optimal route; DFS remains an automatic
        // laboratory option, explicitly labeled as nonoptimal.
        if (!simulation.automatic && simulation.algorithm == Algorithm::DFS) {
            simulation.algorithm = Algorithm::BFS;
            preferences.algorithm = static_cast<int>(Algorithm::BFS);
        }
        simulation.refreshPath();
        playback = 0;
        lastSearch = simulation.stats.searches;
    }
    void choosePath() {
        pathChooser = true;
        dropdown = seedFocus = false;
        resumeAfterChoice = simulation.status == Status::Running;
        if (resumeAfterChoice)
            simulation.pause();
        accumulator = 0;
    }
    void closePathChoice() {
        pathChooser = false;
        if (resumeAfterChoice && simulation.status == Status::Paused)
            simulation.pause();
        resumeAfterChoice = false;
    }
    void regenerate() {
        try {
            pending.seed = static_cast<unsigned>(std::stoul(seed));
        } catch (...) {
            seed = std::to_string(pending.seed);
        }
        simulation.config = pending;
        simulation.reset(false);
        refresh();
        accumulator = 0;
    }
};
void sprite(Resources &resources, int tile, Rectangle cell, float angle, Color tint = WHITE) {
    if (resources.atlas.id)
        DrawTexturePro(resources.atlas, {tile * 32.f, 0, 32, 32},
                       {cell.x + cell.width / 2, cell.y + cell.height / 2, cell.width, cell.height},
                       {cell.width / 2, cell.height / 2}, angle, tint);
    else
        DrawRectangleRounded({cell.x + 2, cell.y + 2, cell.width - 4, cell.height - 4}, .3f, 4, tint);
}
void board(Interface &ui, Session &state, Rectangle viewport) {
    const auto &sim = state.simulation;
    ui.box(viewport);
    const float cell = std::floor(
        std::min((viewport.width - 36) / sim.grid.width, (viewport.height - 36) / sim.grid.height));
    const float bx = viewport.x + (viewport.width - cell * sim.grid.width) / 2;
    const float by = viewport.y + (viewport.height - cell * sim.grid.height) / 2;
    auto rect = [&](Cell p) { return Rectangle{bx + p.x * cell, by + p.y * cell, cell, cell}; };
    for (int y = 0; y < sim.grid.height; ++y)
        for (int x = 0; x < sim.grid.width; ++x) {
            Cell p{x, y};
            auto r = rect(p);
            DrawRectangleRec(r, ((x + y) & 1) ? Color{12, 23, 35, 255} : Color{14, 26, 39, 255});
            DrawRectangleLinesEx(r, 1, Color{22, 37, 49, 255});
            if (!sim.grid.walkable(p))
                sprite(ui.assets, 5, r, 0, WHITE);
            else if (sim.grid.cost(p) > 1) {
                DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4},
                                 sim.grid.cost(p) > 3 ? Color{64, 43, 54, 255} : Color{50, 45, 37, 255});
                if (cell >= 18)
                    ui.label(std::to_string(sim.grid.cost(p)), r.x + cell * .35f, r.y + cell * .2f,
                             cell * .5f, orange);
            }
        }
    const auto expanded = std::min(static_cast<size_t>(state.playback), sim.route.exploration.size());
    if (state.preferences.exploration) {
        for (size_t i = 0; i < expanded; ++i) {
            auto r = rect(sim.route.exploration[i]);
            DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4}, {29, 92, 109, 150});
        }
        if (expanded > 0 && expanded <= sim.route.frontiers.size())
            for (auto p : sim.route.frontiers[expanded - 1]) {
                auto r = rect(p);
                DrawRectangleLinesEx({r.x + 3, r.y + 3, r.width - 6, r.height - 6}, 2, orange);
            }
    }
    // Automatic movement replans every tick, so exploration playback may never
    // finish before the next search. Keep its current route visible throughout.
    const bool showRoute = sim.automatic || state.preferences.path;
    if (showRoute && sim.route.found) {
        for (const Cell p : sim.route.path) {
            const auto r = rect(p);
            const Rectangle highlight{r.x + 2, r.y + 2, r.width - 4, r.height - 4};
            DrawRectangleRec(highlight, Fade(cyan, .24f));
            DrawRectangleLinesEx(highlight, 1, Fade(cyan, .8f));
        }
        for (size_t i = 1; i < sim.route.path.size(); ++i) {
            auto a = rect(sim.route.path[i - 1]), b = rect(sim.route.path[i]);
            DrawLineEx({a.x + cell / 2, a.y + cell / 2}, {b.x + cell / 2, b.y + cell / 2},
                       std::max(2.f, cell * .12f), cyan);
        }
    }
    if (sim.fruit)
        sprite(ui.assets, 4, rect(*sim.fruit), 0, WHITE);
    for (size_t i = sim.body.size(); i-- > 0;) {
        int tile = 1;
        float angle = 0;
        if (i == 0) {
            tile = 0;
            angle = rotation(sim.direction);
        } else if (i + 1 == sim.body.size()) {
            tile = 3;
            angle = rotation({sim.body[i - 1].x - sim.body[i].x, sim.body[i - 1].y - sim.body[i].y});
        } else {
            Cell a{sim.body[i - 1].x - sim.body[i].x, sim.body[i - 1].y - sim.body[i].y};
            Cell b{sim.body[i + 1].x - sim.body[i].x, sim.body[i + 1].y - sim.body[i].y};
            if (a.x != b.x && a.y != b.y) {
                tile = 2;
                // Canonical corner connects left and down; rotate its two openings.
                if ((a.x == -1 || b.x == -1) && (a.y == 1 || b.y == 1))
                    angle = 0;
                else if ((a.x == -1 || b.x == -1) && (a.y == -1 || b.y == -1))
                    angle = 90;
                else if ((a.x == 1 || b.x == 1) && (a.y == -1 || b.y == -1))
                    angle = 180;
                else
                    angle = 270;
            } else
                angle = a.x ? 0.f : 90.f;
        }
        sprite(ui.assets, tile, rect(sim.body[i]), angle, WHITE);
    }
    if (!sim.body.empty()) {
        auto r = rect(sim.body.front());
        DrawRectangleLinesEx(r, 1, emerald);
    }
    if (state.flash > 0)
        DrawRectangleLinesEx({bx - 2, by - 2, cell * sim.grid.width + 4, cell * sim.grid.height + 4}, 3,
                             Fade(emerald, state.flash));
    const bool inspectingRoute =
        showRoute && sim.route.found && (sim.status == Status::Stopped || sim.status == Status::Paused);
    if (sim.status != Status::Running && !inspectingRoute) {
        const float w = std::min(viewport.width - 40, 360.f);
        Rectangle banner{viewport.x + (viewport.width - w) / 2, viewport.y + viewport.height / 2 - 48, w, 96};
        ui.box(banner, Color{11, 22, 35, 240});
        ui.label(name(sim.status), banner.x + 20, banner.y + 16, 26,
                 sim.status == Status::GameOver ? pink : emerald);
        const char *hint = sim.status == Status::Paused    ? "Space resumes  /  Step advances"
                           : sim.status == Status::Stopped ? "Press Start to launch"
                                                           : "R restarts  /  Menu returns";
        ui.label(hint, banner.x + 20, banner.y + 56, 14, muted);
    }
}
void audioSettings(Interface &ui, Session &state, float x, float y, float width) {
    ui.slider(x, y, width, "Master", state.preferences.master, 0, 1);
    ui.slider(x, y + 48, width, "Music", state.preferences.music, 0, 1);
    ui.slider(x, y + 96, width, "Sound effects", state.preferences.effects, 0, 1);
    ui.toggle({x, y + 150, width, 32}, "Mute all audio", state.preferences.mute);
    if (ui.button({x, y + 194, width, 32}, "Toggle fullscreen  [F11]"))
        ToggleBorderlessWindowed();
    ui.label("Settings save automatically on exit.", x, y + 242, 14, muted);
}
void sidePanel(Interface &ui, Session &state, Rectangle area) {
    auto &sim = state.simulation;
    auto &prefs = state.preferences;
    ui.box(area);
    float x = area.x + 16, y = area.y + 16, w = area.width - 32, gap = 7;
    const char *tabs[]{"RUN", "WORLD", "AUDIO"};
    for (int i = 0; i < 3; ++i)
        if (ui.button({x + i * (w + gap) / 3, y, (w - 2 * gap) / 3, 31}, tabs[i], state.tab == i)) {
            state.tab = i;
            state.dropdown = false;
            state.seedFocus = false;
        }
    y += 48;
    if (state.tab == 2) {
        audioSettings(ui, state, x, y, w);
        return;
    }
    if (state.tab == 1) {
        ui.label("ENVIRONMENT", x, y, 13, muted);
        y += 25;
        const char *maps[]{"Empty arena", "Obstacle field", "Procedural maze", "Demonstration"};
        for (int i = 0; i < 4; ++i)
            if (ui.button({x, y + i * 36, w, 30}, maps[i], static_cast<int>(state.pending.environment) == i))
                state.pending.environment = static_cast<Environment>(i);
        y += 152;
        ui.slider(x, y, w, "Obstacle density", state.pending.density, 0, .4f);
        y += 46;
        ui.slider(x, y, w, "Maze complexity", state.pending.complexity, 0, 1);
        y += 46;
        ui.toggle({x, y, w, 30}, "Weighted terrain (cost 1 / 3 / 5)", state.pending.weighted);
        y += 45;
        ui.label("GRID SIZE", x, y, 13, muted);
        y += 23;
        if (ui.button({x, y, w / 2 - 4, 30}, "- Width"))
            state.pending.width = std::max(12, state.pending.width - 2);
        if (ui.button({x + w / 2 + 4, y, w / 2 - 4, 30}, "+ Width"))
            state.pending.width = std::min(48, state.pending.width + 2);
        y += 36;
        if (ui.button({x, y, w / 2 - 4, 30}, "- Height"))
            state.pending.height = std::max(10, state.pending.height - 2);
        if (ui.button({x + w / 2 + 4, y, w / 2 - 4, 30}, "+ Height"))
            state.pending.height = std::min(36, state.pending.height + 2);
        y += 39;
        ui.label(std::to_string(state.pending.width) + " x " + std::to_string(state.pending.height) +
                     " cells",
                 x, y, 14, emerald);
        y += 30;
        ui.label("RANDOM SEED", x, y, 13, muted);
        y += 23;
        Rectangle input{x, y, w, 32};
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            state.seedFocus = CheckCollisionPointRec(GetMousePosition(), input);
        DrawRectangleRounded(input, .1f, 4, Color{22, 35, 51, 255});
        DrawRectangleRoundedLinesEx(input, .1f, 4, 1, state.seedFocus ? cyan : border);
        ui.label(state.seed + (state.seedFocus && static_cast<int>(GetTime() * 2) % 2 ? "_" : ""), x + 10,
                 y + 7, 16);
        if (state.seedFocus) {
            int c = GetCharPressed();
            while (c > 0) {
                if (c >= '0' && c <= '9' && state.seed.size() < 9)
                    state.seed += static_cast<char>(c);
                c = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && !state.seed.empty())
                state.seed.pop_back();
            if (IsKeyPressed(KEY_ENTER))
                state.seedFocus = false;
        }
        y += 44;
        if (ui.button({x, y, w, 36}, "Generate + reset safely", true)) {
            state.regenerate();
            state.seedFocus = false;
        }
        y += 48;
        ui.label("Generate applies these world settings.", x, y, 13, muted);
        ui.label("Weights affect route cost, not speed.", x, y + 21, 13, muted);
        return;
    }
    if (ui.button({x, y, w / 2 - 4, 31}, "Manual", !sim.automatic)) {
        sim.automatic = false;
        state.refresh();
    }
    if (ui.button({x + w / 2 + 4, y, w / 2 - 4, 31}, "Automatic", sim.automatic)) {
        sim.automatic = true;
        state.refresh();
    }
    y += 45;
    ui.label("PATHFINDING ALGORITHM", x, y, 13, muted);
    y += 24;
    const float dropdownY = y;
    if (ui.button({x, y, w, 32}, std::string(name(sim.algorithm)) + "    v", true))
        state.dropdown = !state.dropdown;
    y += 43;
    bool previousBlock = ui.blocked;
    ui.blocked = previousBlock || state.dropdown;
    if (ui.button({x, y, w / 2 - 4, 31}, "Start", false, sim.status != Status::Running)) {
        sim.start();
        state.refresh();
        ui.assets.sound(2);
    }
    if (ui.button({x + w / 2 + 4, y, w / 2 - 4, 31}, "Stop", false, sim.status != Status::Stopped)) {
        sim.stop();
        ui.assets.sound(3);
    }
    y += 38;
    if (ui.button({x, y, w / 2 - 4, 31}, sim.status == Status::Paused ? "Resume" : "Pause", false,
                  sim.status == Status::Running || sim.status == Status::Paused))
        sim.pause();
    if (ui.button({x + w / 2 + 4, y, w / 2 - 4, 31}, "Restart")) {
        sim.reset();
        state.refresh();
    }
    y += 38;
    if (ui.button({x, y, w, 31}, "Step simulation", false, sim.status == Status::Paused)) {
        sim.tick(true);
        state.playback = 0;
    }
    y += 42;
    ui.slider(x, y, w, "Movement ticks / second", prefs.speed, 1, 40);
    y += 47;
    ui.toggle({x, y, w, 29}, "Automatic restart", sim.autoRestart);
    prefs.autoRestart = sim.autoRestart;
    y += 40;
    ui.label("SEARCH PLAYBACK", x, y, 13, muted);
    y += 23;
    const char *modes[]{"Instant", "Animate", "Step"};
    for (int i = 0; i < 3; ++i)
        if (ui.button({x + i * (w + 6) / 3, y, (w - 12) / 3, 29}, modes[i], prefs.playback == i)) {
            prefs.playback = i;
            state.playback = 0;
        }
    y += 39;
    ui.slider(x, y, w, "Exploration nodes / second", prefs.explorationSpeed, 1, 400);
    y += 46;
    if (ui.button({x, y, w, 29}, "Advance one search node", false, prefs.playback == 2 && prefs.exploration))
        state.playback += 1;
    y += 36;
    if (sim.automatic)
        ui.button({x, y, w, 29}, "Route + cells always highlighted", true, false);
    else if (ui.button({x, y, w, 29}, "Choose path algorithm  [P]", prefs.path))
        state.choosePath();
    y += 35;
    ui.toggle({x, y, w, 29}, "Show explored + frontier", prefs.exploration);
    y += 40;
    ui.label(sim.algorithm == Algorithm::DFS ? "DFS: discovered route, not optimal"
                                             : "BFS: fewest steps / Dijkstra: lowest cost",
             x, y, 12, muted);
    ui.label("Pause to inspect a stable search.", x, y + 20, 13, muted);
    ui.blocked = previousBlock;
    if (state.dropdown) {
        for (int i = 0; i < 3; ++i)
            if (ui.button({x, dropdownY + 36 + i * 35, w, 34},
                          i == 1 && !sim.automatic ? "DFS (not optimal)" : name(static_cast<Algorithm>(i)),
                          static_cast<int>(sim.algorithm) == i, sim.automatic || i != 1)) {
                sim.algorithm = static_cast<Algorithm>(i);
                prefs.algorithm = i;
                state.dropdown = false;
                state.refresh();
            }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            !CheckCollisionPointRec(GetMousePosition(), {x, dropdownY, w, 141}))
            state.dropdown = false;
    }
}
void pathDialog(Interface &ui, Session &state, float width, float height) {
    DrawRectangle(0, 0, static_cast<int>(width), static_cast<int>(height), Fade(BLACK, .72f));
    const Rectangle area{(width - 540) / 2, (height - 330) / 2, 540, 330};
    ui.box(area);
    ui.blocked = false;
    const float x = area.x + 24, y = area.y + 22;
    ui.label("Choose your path algorithm", x, y, 24, emerald);
    ui.label("BFS finds the fewest moves. Dijkstra finds lowest cost.", x, y + 40, 15, muted);
    ui.label("Both respect walls, obstacles and snake occupancy.", x, y + 64, 15, muted);
    if (ui.button({x, y + 104, 492, 40}, "BFS - optimal number of moves")) {
        state.simulation.algorithm = Algorithm::BFS;
        state.preferences.algorithm = static_cast<int>(Algorithm::BFS);
        state.preferences.path = true;
        state.refresh();
        state.closePathChoice();
    }
    if (ui.button({x, y + 156, 492, 40}, "Dijkstra - optimal terrain cost")) {
        state.simulation.algorithm = Algorithm::Dijkstra;
        state.preferences.algorithm = static_cast<int>(Algorithm::Dijkstra);
        state.preferences.path = true;
        state.refresh();
        state.closePathChoice();
    }
    ui.label("DFS is nonoptimal; available in Automatic mode.", x, y + 211, 14, muted);
    if (ui.button({x, y + 250, 238, 34}, "Hide path")) {
        state.preferences.path = false;
        state.closePathChoice();
    }
    if (ui.button({x + 254, y + 250, 238, 34}, "Cancel  [Esc]") || IsKeyPressed(KEY_ESCAPE))
        state.closePathChoice();
}
void statistics(Interface &ui, const Session &state, Rectangle area) {
    const auto &s = state.simulation;
    ui.box(area);
    float x = area.x + 18, y = area.y + 14;
    ui.label("TELEMETRY / LIVE", x, y, 13, muted);
    const std::array<std::pair<std::string, std::string>, 8> values{
        {{"SCORE", std::to_string(s.score)},
         {"BEST", std::to_string(s.stats.highScore)},
         {"LENGTH", std::to_string(s.body.size())},
         {"FRUITS", std::to_string(s.stats.fruits)},
         {"EXPLORED", std::to_string(s.route.visited)},
         {"PATH EDGES", std::to_string(s.route.length)},
         {"PATH COST", std::to_string(s.route.cost)},
         {"RUNS", std::to_string(s.stats.runs)}}};
    const float col = (area.width - 36) / 4;
    for (size_t i = 0; i < values.size(); ++i) {
        float a = x + static_cast<float>(i % 4) * col, b = y + 28 + static_cast<float>(i / 4) * 53;
        ui.label(values[i].first, a, b, 11, muted);
        ui.label(values[i].second, a, b + 17, 23, i < 4 ? emerald : cyan);
    }
    char timing[180];
    std::snprintf(timing, sizeof(timing), "Search %.1f us  |  Average %.1f us  |  Time %.1f s  |  %d FPS",
                  s.route.microseconds,
                  s.stats.searches ? s.stats.searchMicroseconds / static_cast<double>(s.stats.searches) : 0,
                  s.stats.seconds, GetFPS());
    ui.label(timing, x, area.y + area.height - 18, 12, muted);
}
void mainMenu(Interface &ui, Session &state, float width, float height) {
    if (ui.assets.artwork.id) {
        const float imageWidth = width * .58f;
        const float imageHeight = imageWidth * static_cast<float>(ui.assets.artwork.height) /
                                  static_cast<float>(ui.assets.artwork.width);
        DrawTexturePro(
            ui.assets.artwork,
            {0, 0, static_cast<float>(ui.assets.artwork.width), static_cast<float>(ui.assets.artwork.height)},
            {width - imageWidth, (height - imageHeight) / 2, imageWidth, imageHeight}, {0, 0}, 0,
            Fade(WHITE, .7f));
        DrawRectangleGradientH(0, 0, static_cast<int>(width), static_cast<int>(height), background,
                               Fade(background, 0));
    }
    ui.label("A L G O R I T H M   A R C A D E", 64, 55, 15, emerald);
    ui.label("SNAKE", 60, 116, 78);
    ui.label("/ PATHFINDER", 64, 204, 31, cyan);
    ui.label("Find a route. Understand the search. Survive.", 64, 257, 18, muted);
    if (state.menuPage == 0) {
        const char *entries[]{"Manual Game", "Automatic Simulation", "Settings", "Controls", "Credits",
                              "Exit"};
        for (int i = 0; i < 6; ++i)
            if (ui.button({64, 315.f + i * 53, 340, 41}, entries[i], i == 1)) {
                if (i < 2) {
                    state.simulation.automatic = i == 1;
                    state.simulation.reset();
                    state.refresh();
                    state.menu = false;
                    ui.assets.sound(2);
                } else if (i == 5)
                    state.quit = true;
                else
                    state.menuPage = i;
            }
    } else {
        ui.box({54, 302, 620, height - 370}, Color{12, 23, 38, 245});
        if (state.menuPage == 2)
            audioSettings(ui, state, 76, 325, 370);
        else if (state.menuPage == 3) {
            const char *lines[]{"WASD / Arrows   Move in Manual mode",
                                "Space   Pause / Resume",
                                "P   Toggle pathfinding assistance",
                                "R   Restart the current map",
                                "Escape   Pause, then return to menu",
                                "F11   Borderless fullscreen",
                                "Step simulation   One tick while paused",
                                "Search Step   Explore one node at a time",
                                "World tab   Seed, maze, weights and grid size"};
            for (int i = 0; i < 9; ++i)
                ui.label(lines[i], 76, 326.f + i * 29, 17, i == 0 ? emerald : text);
        } else {
            const char *lines[]{"ENGINEERING + VISUALS",
                                "C++20 / Raylib 5.5 / Premake5",
                                "Original procedural arcade sprites",
                                "Original synthesized music and sound",
                                "Raylib default font: third-party notices included",
                                "BFS and DFS implemented from scratch",
                                "Dijkstra supports weighted navigation",
                                "Survival heuristics do not guarantee survival.",
                                "See Assets/CREDITS.md for asset details."};
            for (int i = 0; i < 9; ++i)
                ui.label(lines[i], 76, 326.f + i * 29, 16, i == 0 ? emerald : muted);
        }
        if (ui.button({76, height - 114, 180, 34}, "Back to menu"))
            state.menuPage = 0;
    }
    ui.label("DETERMINISTIC WORLDS  /  THREE SEARCH ALGORITHMS  /  ONE MORE RUN", 64, height - 35, 12, muted);
}
} // namespace
int runApplication(int argc, char **argv) {
    bool smoke = false, smokeMenu = false;
    std::string screenshot;
    int smokeFrames = 120;
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--smoke-test") {
            smoke = true;
            if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0)
                screenshot = argv[++i];
        } else if (argument == "--smoke-menu") {
            smokeMenu = true;
        } else if (argument == "--smoke-frames" && i + 1 < argc) {
            try {
                smokeFrames = std::clamp(std::stoi(argv[++i]), 1, 36000);
            } catch (...) {
                smokeFrames = 120;
            }
        }
    }
    Session state;
    state.preferences.load();
    // Keep core tests/replays seeded, while each interactive launch gets a new
    // obstacle layout. The visible seed can still be edited to reproduce it.
    state.simulation.config.seed = static_cast<unsigned>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count() % 1000000000);
    state.simulation.config.environment = Environment::Obstacles;
    state.simulation.reset(false);
    state.seed = std::to_string(state.simulation.config.seed);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT);
    InitWindow(state.preferences.width, state.preferences.height, "SNAKE / PATHFINDER");
    if (!IsWindowReady())
        return 1;
    const int monitor = GetCurrentMonitor();
    Vector2 windowScale{1, 1};
#if defined(_WIN32)
    windowScale = GetWindowScaleDPI();
#endif
    SetWindowMinSize(static_cast<int>(1060 * windowScale.x), static_cast<int>(760 * windowScale.y));
    const int availableWidth =
        std::max(1060, static_cast<int>(GetMonitorWidth(monitor) / windowScale.x) - 32);
    const int availableHeight =
        std::max(760, static_cast<int>(GetMonitorHeight(monitor) / windowScale.y) - 80);
    if (state.preferences.width > availableWidth || state.preferences.height > availableHeight) {
        // Preferences saved on a larger display must not push controls offscreen.
        SetWindowSize(static_cast<int>(std::min(state.preferences.width, availableWidth) * windowScale.x),
                      static_cast<int>(std::min(state.preferences.height, availableHeight) * windowScale.y));
        const Vector2 origin = GetMonitorPosition(monitor);
        SetWindowPosition(static_cast<int>(origin.x) + 16, static_cast<int>(origin.y) + 32);
    }
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    if (state.preferences.fullscreen && !smoke)
        ToggleBorderlessWindowed();
    {
        // Raylib resolves the executable directory on each supported platform.
        Resources resources(std::filesystem::path(GetApplicationDirectory()) / "Assets");
        Interface ui{resources};
        state.simulation.algorithm = static_cast<Algorithm>(state.preferences.algorithm);
        state.simulation.autoRestart = state.preferences.autoRestart;
        state.simulation.stats.highScore = state.preferences.highScore;
        state.pending = state.simulation.config;
        if (smoke && !smokeMenu) {
            state.menu = false;
            state.simulation.reset();
            state.refresh();
        }
        int frames = 0;
        while (!WindowShouldClose() && !state.quit) {
            const float dt = std::min(GetFrameTime(), .1f);
            bool pathShortcutPressed = false;
            // The press queue also catches a quick P tap released between two
            // frames, which IsKeyPressed's held-state comparison can miss.
            for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed())
                pathShortcutPressed = pathShortcutPressed || key == KEY_P;
            if (IsKeyPressed(KEY_F11))
                ToggleBorderlessWindowed();
            resources.audio(state.menu                   ? 0
                            : state.simulation.automatic ? 2
                                                         : 1,
                            state.preferences.mute ? 0 : state.preferences.master, state.preferences.music,
                            state.preferences.effects);
            auto &sim = state.simulation;
            if (!state.menu) {
                const bool keyboardEnabled = !state.pathChooser && !state.seedFocus && !state.dropdown &&
                                             !IsMouseButtonDown(MOUSE_BUTTON_LEFT);
                if (keyboardEnabled) {
                    if (IsKeyPressed(KEY_ESCAPE)) {
                        if (sim.status == Status::Running)
                            sim.pause();
                        else
                            state.menu = true;
                    }
                    if (IsKeyPressed(KEY_SPACE) &&
                        (sim.status == Status::Running || sim.status == Status::Paused))
                        sim.pause();
                    if ((pathShortcutPressed || IsKeyPressed(KEY_P)) && !sim.automatic) {
                        state.choosePath();
                    }
                    if (IsKeyPressed(KEY_R)) {
                        sim.reset();
                        state.refresh();
                    }
                    if (!sim.automatic && sim.status == Status::Running) {
                        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
                            sim.requestDirection({0, -1});
                        if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))
                            sim.requestDirection({0, 1});
                        if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))
                            sim.requestDirection({-1, 0});
                        if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT))
                            sim.requestDirection({1, 0});
                    }
                }
                const bool restarting =
                    sim.autoRestart && (sim.status == Status::GameOver || sim.status == Status::Victory);
                if (!state.pathChooser && (sim.status == Status::Running || restarting)) {
                    if (sim.status == Status::Running)
                        sim.stats.seconds += dt;
                    state.accumulator += dt;
                    const float interval = 1 / state.preferences.speed;
                    for (int steps = 0; state.accumulator >= interval && steps < 8 &&
                                        (sim.status == Status::Running || restarting);
                         ++steps) {
                        const int oldScore = sim.score;
                        const Status oldStatus = sim.status;
                        sim.tick();
                        state.accumulator -= interval;
                        if (sim.score > oldScore) {
                            resources.sound(0);
                            state.flash = 1;
                        }
                        if (sim.status != oldStatus) {
                            if (sim.status == Status::Victory)
                                resources.sound(5);
                            else if (sim.status == Status::GameOver)
                                resources.sound(4);
                            else if (sim.status == Status::Running)
                                resources.sound(2);
                        }
                    }
                } else
                    state.accumulator = 0;
                if (state.lastSearch != sim.stats.searches) {
                    state.playback = 0;
                    state.lastSearch = sim.stats.searches;
                }
                if (state.preferences.playback == 0)
                    state.playback = static_cast<float>(sim.route.exploration.size());
                else if (state.preferences.playback == 1)
                    state.playback += dt * state.preferences.explorationSpeed;
                state.playback = std::min(state.playback, static_cast<float>(sim.route.exploration.size()));
            }
            state.flash = std::max(0.f, state.flash - dt * 2);
            ui.used = false;
            ui.blocked = state.pathChooser;
            float width = static_cast<float>(GetScreenWidth()),
                  height = static_cast<float>(GetScreenHeight());
#if defined(_WIN32)
            // Raylib 5.5 keeps its DPI drawing/input scale after resizing, but
            // changes screen dimensions to physical pixels. Match that scale.
            const Vector2 layoutScale = GetWindowScaleDPI();
            width = GetRenderWidth() / layoutScale.x;
            height = GetRenderHeight() / layoutScale.y;
#endif
            BeginDrawing();
            ClearBackground(background);
            if (state.menu)
                mainMenu(ui, state, width, height);
            else {
                ui.label("SNAKE", 24, 18, 30);
                ui.label("/ PATHFINDER", 133, 25, 18, cyan);
                ui.label("LIVE NAVIGATION LAB", 333, 28, 12, muted);
                if (ui.button({width - 126, 18, 102, 31}, "Menu")) {
                    if (sim.status == Status::Running)
                        sim.pause();
                    state.menu = true;
                }
                const float sideWidth = 330, leftWidth = width - sideWidth - 64;
                Rectangle viewport{24, 72, leftWidth, height - 300};
                board(ui, state, viewport);
                float ly = height - 210;
                const char *legend[]{"Snake", "Goal", "Path", "Expanded", "Frontier", "Cost 3 / 5"};
                const Color colors[]{
                    emerald, pink, cyan, Color{29, 92, 109, 255}, orange, Color{110, 81, 67, 255}};
                float unit = leftWidth / 6;
                for (int i = 0; i < 6; ++i) {
                    DrawRectangle(static_cast<int>(24 + i * unit), static_cast<int>(ly), 8, 8, colors[i]);
                    ui.label(legend[i], 38 + i * unit, ly - 3, 11, muted);
                }
                statistics(ui, state, {24, height - 183, leftWidth, 155});
                sidePanel(ui, state, {width - sideWidth - 24, 72, sideWidth, height - 100});
                std::string status =
                    std::string(name(sim.status)) + "  /  " + (sim.message.empty() ? "Ready" : sim.message);
                if ((sim.automatic || state.preferences.path) && !sim.route.found &&
                    !sim.route.failure.empty())
                    status += "  /  " + sim.route.failure;
                ui.label(status, 25, 54, 12, sim.status == Status::GameOver ? pink : muted);
                ui.label("WASD / ARROWS  Move     P  Path     SPACE  Pause     R  Restart     ESC  Menu     "
                         "F11  Fullscreen",
                         24, height - 19, 11, muted);
                if (state.pathChooser)
                    pathDialog(ui, state, width, height);
            }
            EndDrawing();
            if (smoke && ++frames >= smokeFrames) {
                if (!screenshot.empty()) {
                    // Raylib 5.5's convenience capture applies DPI twice on Windows.
                    // Read the actual framebuffer dimensions instead.
                    const int captureWidth = GetRenderWidth(), captureHeight = GetRenderHeight();
                    const Vector2 dpi = GetWindowScaleDPI();
                    TraceLog(LOG_INFO, "SMOKE: Screen %d x %d, framebuffer %d x %d, DPI %.2f x %.2f",
                             GetScreenWidth(), GetScreenHeight(), captureWidth, captureHeight, dpi.x, dpi.y);
                    Image capture{rlReadScreenPixels(captureWidth, captureHeight), captureWidth,
                                  captureHeight, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
                    ExportImage(capture, screenshot.c_str());
                    UnloadImage(capture);
                }
                break;
            }
        }
        state.preferences.highScore = state.simulation.stats.highScore;
        state.preferences.algorithm = static_cast<int>(state.simulation.algorithm);
        state.preferences.autoRestart = state.simulation.autoRestart;
        if (!IsWindowFullscreen() && !IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
            state.preferences.width = GetScreenWidth();
            state.preferences.height = GetScreenHeight();
#if defined(_WIN32)
            const Vector2 savedScale = GetWindowScaleDPI();
            state.preferences.width = static_cast<int>(GetRenderWidth() / savedScale.x);
            state.preferences.height = static_cast<int>(GetRenderHeight() / savedScale.y);
#endif
        }
        state.preferences.fullscreen = IsWindowFullscreen() || IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        if (!smoke)
            state.preferences.save();
    }
    CloseWindow();
    return 0;
}
} // namespace snake
