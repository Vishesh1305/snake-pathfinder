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
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <optional>
#include <sstream>
#include <string>

namespace snake {
namespace {
constexpr Color asphalt{43, 46, 51, 255}, shoulder{36, 39, 43, 255}, lane{66, 71, 78, 255};
constexpr Color signWhite{243, 244, 239, 255}, mutedText{168, 173, 179, 255}, ink{28, 30, 33, 255};
constexpr Color inkMuted{92, 97, 92, 255}, signGreen{0, 107, 69, 255}, shieldBlue{30, 86, 178, 255};
constexpr Color routeBlue{92, 156, 247, 255}, workOrange{242, 138, 30, 255}, laneYellow{242, 194, 48, 255};
constexpr Color stopRed{196, 18, 48, 255}, okGreen{112, 206, 152, 255}, warnRed{240, 112, 122, 255};
constexpr Color fruitRed{232, 86, 96, 255};
constexpr Color costColors[5]{
    {51, 55, 61, 255}, {86, 70, 54, 255}, {128, 88, 46, 255}, {182, 108, 38, 255}, {242, 138, 30, 255}};
Color costColor(int cost) {
    return costColors[std::clamp(cost, 1, 5) - 1];
}
// raylib roundness is relative to the short side
float roundness(Rectangle r, float px) {
    return std::min(1.f, px * 2 / std::max(1.f, std::min(r.width, r.height)));
}
unsigned freshSeed() {
    return static_cast<unsigned>(std::chrono::high_resolution_clock::now().time_since_epoch().count() %
                                 1000000000);
}
struct Interface {
    Resources &assets;
    bool blocked = false, used = false, light = false;
    Color fg() const { return light ? ink : signWhite; }
    Color quiet() const { return light ? inkMuted : mutedText; }
    float width(const std::string &v, float size, bool bold = false) const {
        return MeasureTextEx(bold ? assets.display : assets.font, v.c_str(), size, 0).x;
    }
    void label(const std::string &v, float x, float y, float size, Color c) const {
        DrawTextEx(assets.font, v.c_str(), {x, y}, size, 0, c);
    }
    void heading(const std::string &v, float x, float y, float size, Color c) const {
        DrawTextEx(assets.display, v.c_str(), {x, y}, size, 0, c);
    }
    void centred(const std::string &v, Rectangle r, float size, Color c, bool bold = false) const {
        DrawTextEx(bold ? assets.display : assets.font, v.c_str(),
                   {r.x + (r.width - width(v, size, bold)) / 2, r.y + (r.height - size) / 2 + size * .06f}, size, 0,
                   c);
    }
    std::string fit(std::string v, float size, float maxWidth, bool bold = false) const {
        if (width(v, size, bold) <= maxWidth)
            return v;
        while (!v.empty() && width(v + "...", size, bold) > maxWidth)
            v.pop_back();
        return v + "...";
    }
    float paragraph(const std::string &v, float x, float y, float size, float maxWidth, Color c,
                    float leading = 1.35f) const {
        std::istringstream words(v);
        std::string line, word;
        while (words >> word) {
            const std::string candidate = line.empty() ? word : line + " " + word;
            if (!line.empty() && width(candidate, size) > maxWidth) {
                label(line, x, y, size, c);
                y += size * leading;
                line = word;
            } else
                line = candidate;
        }
        if (!line.empty()) {
            label(line, x, y, size, c);
            y += size * leading;
        }
        return y;
    }
    bool hovered(Rectangle r) const { return !blocked && CheckCollisionPointRec(GetMousePosition(), r); }
    bool clicked(Rectangle r) {
        if (hovered(r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            used = true;
            assets.sound(1);
            return true;
        }
        return false;
    }
    bool button(Rectangle r, const std::string &title, bool selected = false, bool enabled = true) {
        const bool hover = enabled && hovered(r);
        Color fill, letter;
        if (light) {
            fill = !enabled  ? Color{234, 235, 230, 255}
                   : selected ? ink
                   : hover    ? Color{212, 215, 207, 255}
                              : Color{225, 227, 220, 255};
            letter = !enabled ? Color{166, 169, 162, 255} : selected ? signWhite : ink;
        } else {
            fill = !enabled  ? Color{50, 54, 59, 255}
                   : selected ? signGreen
                   : hover    ? Color{76, 82, 90, 255}
                              : Color{60, 65, 72, 255};
            letter = !enabled ? Color{112, 117, 123, 255} : signWhite;
        }
        DrawRectangleRounded(r, roundness(r, 6), 6, fill);
        centred(title, r, 15, letter, selected);
        return enabled && clicked(r);
    }
    int segmented(Rectangle r, const char *const *labels, int n, int selected, unsigned disabled = 0) {
        DrawRectangleRounded(r, roundness(r, 7), 6, light ? Color{225, 227, 220, 255} : Color{60, 65, 72, 255});
        int chosen = -1;
        const float w = r.width / static_cast<float>(n);
        for (int i = 0; i < n; ++i) {
            const Rectangle s{r.x + i * w + 3, r.y + 3, w - 6, r.height - 6};
            const bool enabled = !((disabled >> i) & 1u), hover = enabled && hovered(s);
            if (i == selected)
                DrawRectangleRounded(s, roundness(s, 5), 6, light ? ink : signGreen);
            else if (hover)
                DrawRectangleRounded(s, roundness(s, 5), 6, light ? Color{210, 213, 205, 255} : Color{76, 82, 90, 255});
            const Color c = i == selected ? signWhite
                            : !enabled    ? (light ? Color{166, 169, 162, 255} : Color{112, 117, 123, 255})
                                          : fg();
            centred(labels[i], s, 15, c, i == selected);
            if (enabled && i != selected && clicked(s))
                chosen = i;
        }
        return chosen;
    }
    bool toggle(Rectangle r, const std::string &title, bool &value, bool enabled = true) {
        label(title, r.x, r.y + (r.height - 15) / 2, 15, enabled ? fg() : quiet());
        const Rectangle sw{r.x + r.width - 42, r.y + (r.height - 22) / 2, 42, 22};
        DrawRectangleRounded(sw, 1, 8,
                             !enabled ? (light ? Color{220, 222, 215, 255} : Color{60, 65, 72, 255})
                             : value  ? signGreen
                             : light  ? Color{196, 199, 191, 255}
                                      : Color{76, 82, 90, 255});
        DrawCircleV({value ? sw.x + sw.width - 11 : sw.x + 11, sw.y + 11}, 8, signWhite);
        if (enabled && clicked(r)) {
            value = !value;
            return true;
        }
        return false;
    }
    void slider(float x, float y, float w, const std::string &title, const std::string &shown, float &value,
                float low, float high) {
        label(title, x, y, 15, fg());
        label(shown, x + w - width(shown, 15), y, 15, quiet());
        const Rectangle hit{x - 6, y + 20, w + 12, 24};
        if (hovered(hit) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            value = low + (high - low) * std::clamp((GetMouseX() - x) / w, 0.f, 1.f);
            used = true;
        }
        const float t = std::clamp((value - low) / (high - low), 0.f, 1.f);
        DrawRectangleRounded({x, y + 30, w, 4}, 1, 4, light ? Color{204, 207, 199, 255} : lane);
        DrawRectangleRounded({x, y + 30, w * t, 4}, 1, 4, light ? ink : routeBlue);
        DrawCircleV({x + w * t, y + 32}, 8, light ? ink : signWhite);
    }
};
void sign(Rectangle r, Color face, float radius = 8) {
    DrawRectangleRounded(r, roundness(r, radius), 8, face);
    const Rectangle inset{r.x + 4, r.y + 4, r.width - 8, r.height - 8};
    DrawRectangleRoundedLinesEx(inset, roundness(inset, radius - 3), 8, 2, signWhite);
}
void arrow(Vector2 c, float size, Cell d, Color color) {
    const float angle = std::atan2(static_cast<float>(d.y), static_cast<float>(d.x)) * RAD2DEG;
    const Vector2 dir{std::cos(angle * DEG2RAD), std::sin(angle * DEG2RAD)};
    const float shaft = size * .62f, thick = size * .2f;
    DrawRectanglePro({c.x + dir.x * size * .1f, c.y + dir.y * size * .1f, shaft, thick}, {shaft, thick / 2}, angle,
                     color);
    DrawPoly({c.x + dir.x * size * .16f, c.y + dir.y * size * .16f}, 3, size * .34f, angle, color);
}
float rotation(Cell delta) {
    return std::atan2(static_cast<float>(delta.y), static_cast<float>(delta.x)) * RAD2DEG;
}
const char *directionName(Cell d) {
    return d.x > 0 ? "right" : d.x < 0 ? "left" : d.y > 0 ? "down" : "up";
}
struct Session {
    Preferences preferences;
    Simulation simulation, demo;
    Config pending;
    bool menu = true, quit = false, seedFocus = false, demoReady = false;
    bool pathChooser = false, resumeAfterChoice = false;
    bool drawer = false, advanced = false;
    int tab = 0, menuPage = 0, menuFocus = 0;
    float accumulator = 0, demoAccumulator = 0, playback = 0, flash = 0, drawerOpen = 0;
    std::uint64_t lastSearch = 0;
    std::string seed = "42";
    std::array<SearchResult, 3> race{};
    std::uint64_t raceSearch = ~std::uint64_t{0};
    std::optional<Cell> raceTarget;
    std::optional<Cell> approachTarget;
    int approachCost = 0, approachMoves = 0;
    float modeBanner = 0;
    bool wasPowerUp = false;
    void updateRace() {
        const auto &sim = simulation;
        if (sim.stats.searches != raceSearch || sim.target != raceTarget) {
            race = sim.compareAlgorithms();
            raceSearch = sim.stats.searches;
            raceTarget = sim.target;
        }
        if (sim.target != approachTarget) {
            approachTarget = sim.target;
            approachCost = approachMoves = 0;
        }
        if (sim.route.found) {
            approachCost = std::max(approachCost, sim.route.cost);
            approachMoves = std::max(approachMoves, sim.route.length);
        }
    }
    void refresh() {
        // DFS isn't optimal, so it's autopilot only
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
        seedFocus = drawer = false;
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
        wasPowerUp = false;
        modeBanner = 0;
    }
    void newMap(bool run = true) {
        simulation.config.seed = pending.seed = freshSeed();
        seed = std::to_string(simulation.config.seed);
        simulation.reset(run);
        refresh();
        accumulator = 0;
        wasPowerUp = false;
        modeBanner = 0;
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
struct BoardLayout {
    float cell{}, x{}, y{};
    int columns{}, rows{};
    Rectangle rect(Cell p) const { return {x + p.x * cell, y + p.y * cell, cell, cell}; }
    Vector2 centre(Cell p) const { return {x + (p.x + .5f) * cell, y + (p.y + .5f) * cell}; }
    Rectangle bounds() const { return {x, y, cell * columns, cell * rows}; }
};
BoardLayout layoutBoard(const Simulation &sim, Rectangle area) {
    const float cell = std::max(
        4.f, std::floor(std::min(area.width / sim.grid.width, area.height / sim.grid.height)));
    return {cell, area.x + (area.width - cell * sim.grid.width) / 2,
            area.y + (area.height - cell * sim.grid.height) / 2, sim.grid.width, sim.grid.height};
}
void drawPowerUp(Interface &ui, Rectangle r) {
    const float pulse = .5f + .5f * static_cast<float>(std::sin(GetTime() * 6));
    const Vector2 c{r.x + r.width / 2, r.y + r.height / 2};
    DrawRing(c, r.width * (.42f + .06f * pulse), r.width * (.48f + .06f * pulse), 0, 360, 32,
             Fade(routeBlue, .3f + .4f * pulse));
    DrawPoly(c, 4, r.width * .44f, 0, signWhite);
    DrawPoly(c, 4, r.width * .36f, 0, shieldBlue);
    if (r.width >= 16) {
        const float size = std::max(9.f, r.width * .34f);
        ui.centred("AI", {c.x - r.width / 2, c.y - r.height / 2, r.width, r.height}, size, signWhite, true);
    }
}
void drawTerrain(Interface &ui, const Simulation &sim, const BoardLayout &b, bool numbers) {
    const Rectangle all = b.bounds();
    DrawRectangleRounded({all.x - 8, all.y - 8, all.width + 16, all.height + 16},
                         roundness({0, 0, all.width + 16, all.height + 16}, 10), 6, shoulder);
    for (int y = 0; y < sim.grid.height; ++y)
        for (int x = 0; x < sim.grid.width; ++x) {
            const Cell p{x, y};
            const Rectangle r = b.rect(p);
            DrawRectangleRec(r, ((x + y) & 1) ? Color{49, 53, 59, 255} : Color{52, 56, 62, 255});
            if (!sim.grid.walkable(p)) {
                const Rectangle block{r.x + 2, r.y + 2, r.width - 4, r.height - 4};
                DrawRectangleRounded(block, roundness(block, 3), 4, Color{92, 98, 106, 255});
                DrawRectangleRounded({block.x, block.y, block.width, block.height * .45f}, roundness(block, 3), 4,
                                     Color{110, 116, 124, 255});
            } else if (const int cost = sim.grid.cost(p); cost > 1) {
                DrawRectangleRec(r, costColor(cost));
                if (numbers && b.cell >= 18)
                    ui.centred(std::to_string(cost), r, b.cell * .46f,
                               cost >= 4 ? Fade(ink, .85f) : Fade(signWhite, .8f), true);
            }
            DrawRectangleLinesEx(r, 1, Fade(BLACK, .14f));
        }
}
void drawRoute(const std::vector<Cell> &path, const BoardLayout &b, Color color, bool cells) {
    if (cells)
        for (const Cell p : path) {
            const Rectangle r = b.rect(p);
            DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4}, Fade(color, .2f));
        }
    for (size_t i = 1; i < path.size(); ++i)
        DrawLineEx(b.centre(path[i - 1]), b.centre(path[i]), std::max(2.f, b.cell * .14f), color);
}
void drawDashes(const std::vector<Cell> &path, const BoardLayout &b) {
    for (size_t i = 1; i < path.size(); ++i) {
        const Vector2 a = b.centre(path[i - 1]), c = b.centre(path[i]);
        const Vector2 m{(a.x + c.x) / 2, (a.y + c.y) / 2}, d{(c.x - a.x) * .22f, (c.y - a.y) * .22f};
        DrawLineEx({m.x - d.x, m.y - d.y}, {m.x + d.x, m.y + d.y}, std::max(2.f, b.cell * .1f),
                   Fade(laneYellow, .85f));
    }
}
void drawSnake(Interface &ui, const Simulation &sim, const BoardLayout &b, Color tint) {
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
            Cell c{sim.body[i + 1].x - sim.body[i].x, sim.body[i + 1].y - sim.body[i].y};
            if (a.x != c.x && a.y != c.y) {
                tile = 2;
                // corner sprite joins left and down, rotate to fit
                if ((a.x == -1 || c.x == -1) && (a.y == 1 || c.y == 1))
                    angle = 0;
                else if ((a.x == -1 || c.x == -1) && (a.y == -1 || c.y == -1))
                    angle = 90;
                else if ((a.x == 1 || c.x == 1) && (a.y == -1 || c.y == -1))
                    angle = 180;
                else
                    angle = 270;
            } else
                angle = a.x ? 0.f : 90.f;
        }
        sprite(ui.assets, tile, b.rect(sim.body[i]), angle, tint);
    }
}
void board(Interface &ui, Session &state, Rectangle viewport) {
    const auto &sim = state.simulation;
    const BoardLayout b = layoutBoard(sim, {viewport.x + 10, viewport.y + 10, viewport.width - 20,
                                            viewport.height - 20});
    drawTerrain(ui, sim, b, true);
    const auto expanded = std::min(static_cast<size_t>(state.playback), sim.route.exploration.size());
    if (state.preferences.exploration) {
        for (size_t i = 0; i < expanded; ++i) {
            const Rectangle r = b.rect(sim.route.exploration[i]);
            DrawRectangleRec({r.x + 2, r.y + 2, r.width - 4, r.height - 4}, Fade(routeBlue, .28f));
        }
        if (expanded > 0 && expanded <= sim.route.frontiers.size())
            for (auto p : sim.route.frontiers[expanded - 1]) {
                const Rectangle r = b.rect(p);
                DrawRectangleLinesEx({r.x + 3, r.y + 3, r.width - 6, r.height - 6}, 2, laneYellow);
            }
    }
    // autopilot replans every tick, so keep the current route visible
    const bool showRoute = sim.aiControlled() || state.preferences.path;
    const auto &fewest = state.race[static_cast<int>(Algorithm::BFS)];
    if (showRoute && sim.route.found && fewest.found && fewest.path != sim.route.path)
        drawDashes(fewest.path, b);
    if (showRoute && sim.route.found)
        drawRoute(sim.route.path, b, routeBlue, true);
    if (sim.fruit)
        sprite(ui.assets, 4, b.rect(*sim.fruit), 0, WHITE);
    if (sim.powerUp)
        drawPowerUp(ui, b.rect(*sim.powerUp));
    if (showRoute && sim.route.found && sim.target) {
        const float pulse = .5f + .5f * static_cast<float>(std::sin(GetTime() * 5));
        DrawRing(b.centre(*sim.target), b.cell * (.52f + .06f * pulse), b.cell * (.6f + .06f * pulse), 0, 360, 32,
                 Fade(routeBlue, .5f + .4f * pulse));
        char tag[48];
        std::snprintf(tag, sizeof(tag), "%d moves, cost %d", sim.route.length, sim.route.cost);
        const float tw = ui.width(tag, 14) + 22;
        const Rectangle tr = b.rect(*sim.target);
        const float tx = std::clamp(tr.x + b.cell / 2 - tw / 2, viewport.x + 4, viewport.x + viewport.width - tw - 4);
        const float ty = tr.y - 30 < viewport.y + 4 ? tr.y + b.cell + 6 : tr.y - 30;
        const Rectangle tagRect{tx, ty, tw, 26};
        sign(tagRect, shieldBlue, 6);
        ui.centred(tag, tagRect, 14, signWhite);
    }
    drawSnake(ui, sim, b, sim.powerUpActive() ? Color{150, 200, 255, 255} : WHITE);
    if (!sim.body.empty() && sim.powerUpActive()) {
        const float fraction = static_cast<float>(sim.powerUpRemaining / Simulation::powerUpDuration);
        DrawRing(b.centre(sim.body.front()), b.cell * .64f, b.cell * .76f, -90, -90 + 360 * fraction, 36,
                 signWhite);
    }
    if (state.flash > 0) {
        const Rectangle all = b.bounds();
        DrawRectangleLinesEx({all.x - 3, all.y - 3, all.width + 6, all.height + 6}, 3,
                             Fade(laneYellow, state.flash));
    }
    if (state.modeBanner > 0) {
        const bool ai = sim.powerUpActive();
        const char *title = ai ? "Autopilot on for 10 seconds" : "You're steering again";
        const float alpha = std::min(1.f, state.modeBanner);
        const float w = ui.width(title, 26, true) + 56;
        const Rectangle banner{viewport.x + (viewport.width - w) / 2, viewport.y + 24, w, 58};
        DrawRectangleRounded(banner, roundness(banner, 8), 8, Fade(ai ? shieldBlue : signGreen, alpha));
        const Rectangle inset{banner.x + 4, banner.y + 4, banner.width - 8, banner.height - 8};
        DrawRectangleRoundedLinesEx(inset, roundness(inset, 5), 8, 2, Fade(signWhite, alpha));
        ui.centred(title, banner, 26, Fade(signWhite, alpha), true);
    }
    const bool inspectingRoute =
        showRoute && sim.route.found && (sim.status == Status::Stopped || sim.status == Status::Paused);
    if (sim.status == Status::Running || inspectingRoute)
        return;
    const Vector2 c{viewport.x + viewport.width / 2, viewport.y + viewport.height / 2};
    if (sim.status == Status::GameOver) {
        DrawPoly(c, 8, 74, 22.5f, signWhite);
        DrawPoly(c, 8, 68, 22.5f, stopRed);
        ui.centred("Crashed", {c.x - 70, c.y - 30, 140, 60}, 28, signWhite, true);
        const char *hint = "Space retries this map.  R builds a new one.";
        const float w = ui.width(hint, 15) + 32;
        const Rectangle pill{c.x - w / 2, c.y + 92, w, 34};
        DrawRectangleRounded(pill, 1, 8, Fade(shoulder, .95f));
        ui.centred(hint, pill, 15, signWhite);
        return;
    }
    const bool won = sim.status == Status::Victory;
    const char *title = won ? "Board cleared" : sim.status == Status::Paused ? "Paused" : "Ready";
    const char *hint = won                                ? "Space plays this map again.  R builds a new one."
                       : sim.status == Status::Paused     ? "Press Space to keep going."
                                                          : "Press Space to start.";
    const float w = std::max(ui.width(title, 30, true), ui.width(hint, 15)) + 64;
    const Rectangle panel{c.x - w / 2, c.y - 52, w, 104};
    if (won)
        sign(panel, signGreen);
    else
        DrawRectangleRounded(panel, roundness(panel, 8), 8, signWhite);
    ui.centred(title, {panel.x, panel.y + 14, panel.width, 40}, 30, won ? signWhite : ink, true);
    ui.centred(hint, {panel.x, panel.y + 60, panel.width, 26}, 15, won ? signWhite : inkMuted);
}
void audioSettings(Interface &ui, Session &state, float x, float y, float width) {
    auto percent = [](float v) { return std::to_string(static_cast<int>(std::lround(v * 100))) + "%"; };
    ui.slider(x, y, width, "Volume", percent(state.preferences.master), state.preferences.master, 0, 1);
    ui.slider(x, y + 58, width, "Music", percent(state.preferences.music), state.preferences.music, 0, 1);
    ui.slider(x, y + 116, width, "Sound effects", percent(state.preferences.effects), state.preferences.effects,
              0, 1);
    ui.toggle({x, y + 176, width, 34}, "Mute everything", state.preferences.mute);
    if (ui.button({x, y + 226, width, 38}, "Switch full screen  (F11)"))
        ToggleBorderlessWindowed();
    ui.label("Settings are saved when you quit.", x, y + 282, 14, ui.quiet());
}
float drawerHeading(Interface &ui, const char *text, float x, float y) {
    ui.label(text, x, y, 14, inkMuted);
    return y + 22;
}
void playTab(Interface &ui, Session &state, float x, float y, float w, float bottom) {
    auto &sim = state.simulation;
    auto &prefs = state.preferences;
    y = drawerHeading(ui, "Who steers", x, y);
    const char *drivers[]{"You", "Autopilot"};
    if (const int pick = ui.segmented({x, y, w, 38}, drivers, 2, sim.automatic ? 1 : 0); pick >= 0) {
        sim.automatic = pick == 1;
        state.refresh();
    }
    y += 56;
    y = drawerHeading(ui, "Route finder", x, y);
    const char *finders[]{"BFS", "DFS", "Dijkstra"};
    if (const int pick = ui.segmented({x, y, w, 38}, finders, 3, static_cast<int>(sim.algorithm),
                                      sim.automatic ? 0u : 2u);
        pick >= 0) {
        sim.algorithm = static_cast<Algorithm>(pick);
        prefs.algorithm = pick;
        state.refresh();
    }
    y += 46;
    const char *about = sim.algorithm == Algorithm::BFS ? "Fewest moves. Ignores what each cell costs."
                        : sim.algorithm == Algorithm::DFS
                            ? "Finds a route quickly, usually not the best one."
                            : "Lowest total cost. Drives around the orange zones.";
    y = ui.paragraph(about, x, y, 14, w, ink);
    if (!sim.automatic)
        y = ui.paragraph("DFS runs on autopilot only. AI power-ups always use Dijkstra.", x, y, 14, w, inkMuted);
    y += 8;
    if (sim.automatic)
        y = ui.paragraph("The autopilot always shows its route.", x, y, 14, w, inkMuted) + 6;
    else {
        bool shown = prefs.path;
        if (ui.toggle({x, y, w, 34}, "Show me the best route", shown)) {
            prefs.path = shown;
            state.refresh();
        }
        y += 46;
    }
    y = drawerHeading(ui, "Run", x, y);
    const float third = (w - 16) / 3;
    const bool running = sim.status == Status::Running, paused = sim.status == Status::Paused;
    if (ui.button({x, y, third, 38}, running ? "Pause" : paused ? "Resume" : "Start", true)) {
        if (running || paused)
            sim.pause();
        else {
            sim.start();
            state.refresh();
            ui.assets.sound(2);
        }
    }
    if (ui.button({x + third + 8, y, third, 38}, "Restart")) {
        sim.reset();
        state.refresh();
    }
    if (ui.button({x + 2 * (third + 8), y, third, 38}, "Stop", false, sim.status != Status::Stopped)) {
        sim.stop();
        ui.assets.sound(3);
    }
    y += 56;
    char speed[48];
    std::snprintf(speed, sizeof(speed), "%.0f moves a second", prefs.speed);
    ui.slider(x, y, w, "Snake speed", speed, prefs.speed, 1, 40);
    y += 60;
    ui.toggle({x, y, w, 34}, "Restart after a crash", sim.autoRestart);
    prefs.autoRestart = sim.autoRestart;
    y += 50;
    const Rectangle fold{x - 8, y - 6, w + 16, 38};
    if (ui.hovered(fold))
        DrawRectangleRounded(fold, roundness(fold, 6), 6, Color{230, 232, 225, 255});
    ui.heading("Search visualiser", x, y + 3, 17, ink);
    DrawPoly({x + w - 8, y + 13}, 3, 7, state.advanced ? 90.f : 0.f, ink);
    if (ui.clicked(fold))
        state.advanced = !state.advanced;
    y += 44;
    if (!state.advanced)
        return;
    const char *modes[]{"Instant", "Animate", "Step"};
    if (const int pick = ui.segmented({x, y, w, 36}, modes, 3, prefs.playback); pick >= 0) {
        prefs.playback = pick;
        state.playback = 0;
    }
    y += 50;
    char cells[48];
    std::snprintf(cells, sizeof(cells), "%.0f cells a second", prefs.explorationSpeed);
    ui.slider(x, y, w, "Animation speed", cells, prefs.explorationSpeed, 1, 400);
    y += 58;
    ui.toggle({x, y, w, 34}, "Show the cells it checks", prefs.exploration);
    y += 46;
    const float half = (w - 8) / 2;
    if (ui.button({x, y, half, 36}, "Check one cell", false, prefs.playback == 2 && prefs.exploration))
        state.playback += 1;
    if (ui.button({x + half + 8, y, half, 36}, "Move one step", false, paused)) {
        sim.tick(true);
        state.playback = 0;
    }
    y += 50;
    if (y + 40 > bottom)
        return;
    char line[160];
    std::snprintf(line, sizeof(line), "Last search checked %d cells: %d moves, cost %d.", sim.route.visited,
                  sim.route.length, sim.route.cost);
    y = ui.paragraph(line, x, y, 13, w, inkMuted);
    std::snprintf(line, sizeof(line), "Took %.1f us (average %.1f us). %d frames a second.", sim.route.microseconds,
                  sim.stats.searches ? sim.stats.searchMicroseconds / static_cast<double>(sim.stats.searches) : 0,
                  GetFPS());
    ui.paragraph(line, x, y, 13, w, inkMuted);
}
void mapTab(Interface &ui, Session &state, float x, float y, float w) {
    y = drawerHeading(ui, "Layout", x, y);
    const char *maps[]{"Open field", "Obstacles", "Maze", "Demo course"};
    const float half = (w - 8) / 2;
    for (int i = 0; i < 4; ++i)
        if (ui.button({x + (i % 2) * (half + 8), y + (i / 2) * 44.f, half, 38}, maps[i],
                      static_cast<int>(state.pending.environment) == i))
            state.pending.environment = static_cast<Environment>(i);
    y += 100;
    auto percent = [](float v) { return std::to_string(static_cast<int>(std::lround(v * 100))) + "% of cells"; };
    ui.slider(x, y, w, "Obstacles", percent(state.pending.density), state.pending.density, 0, .4f);
    y += 58;
    ui.slider(x, y, w, "Maze twistiness", std::to_string(static_cast<int>(std::lround(state.pending.complexity * 100))) + "%",
              state.pending.complexity, 0, 1);
    y += 60;
    ui.toggle({x, y, w, 34}, "Hotzones (cells cost 1 to 5)", state.pending.weighted);
    y += 50;
    auto stepper = [&](const char *title, int &value, int low, int high) {
        ui.label(title, x, y + 9, 15, ink);
        const Rectangle minus{x + w - 132, y, 38, 36}, plus{x + w - 38, y, 38, 36};
        if (ui.button(minus, "-"))
            value = std::max(low, value - 2);
        ui.centred(std::to_string(value), {minus.x + 38, y, 56, 36}, 17, ink, true);
        if (ui.button(plus, "+"))
            value = std::min(high, value + 2);
        y += 44;
    };
    stepper("Width in cells", state.pending.width, 12, 48);
    stepper("Height in cells", state.pending.height, 10, 36);
    y += 8;
    y = drawerHeading(ui, "Map number", x, y);
    const Rectangle input{x, y, w - 112, 38};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        state.seedFocus = ui.hovered(input);
    DrawRectangleRounded(input, roundness(input, 6), 6, WHITE);
    DrawRectangleRoundedLinesEx(input, roundness(input, 6), 6, state.seedFocus ? 2.f : 1.f,
                                state.seedFocus ? shieldBlue : Color{196, 199, 191, 255});
    ui.label(state.seed + (state.seedFocus && static_cast<int>(GetTime() * 2) % 2 ? "|" : ""), x + 12, y + 10, 17,
             ink);
    if (state.seedFocus) {
        for (int c = GetCharPressed(); c > 0; c = GetCharPressed())
            if (c >= '0' && c <= '9' && state.seed.size() < 9)
                state.seed += static_cast<char>(c);
        if (IsKeyPressed(KEY_BACKSPACE) && !state.seed.empty())
            state.seed.pop_back();
        if (IsKeyPressed(KEY_ENTER))
            state.seedFocus = false;
    }
    if (ui.button({x + w - 104, y, 104, 38}, "Shuffle"))
        state.seed = std::to_string(freshSeed() % 1000000);
    y += 54;
    if (ui.button({x, y, w, 42}, "Build this map", true)) {
        state.regenerate();
        state.seedFocus = false;
    }
    y += 52;
    ui.paragraph("Building a map restarts the run. The same map number always builds the same map.", x, y, 14, w,
                 inkMuted);
}
void settingsDrawer(Interface &ui, Session &state, float width, float height) {
    const float ease = 1 - std::pow(1 - state.drawerOpen, 3.f);
    const float w = std::min(400.f, width * .42f), sx = width - w * ease;
    DrawRectangle(0, 0, static_cast<int>(width), static_cast<int>(height), Fade(BLACK, .28f * ease));
    DrawRectangleGradientH(static_cast<int>(sx) - 18, 0, 18, static_cast<int>(height), Fade(BLACK, 0),
                           Fade(BLACK, .35f * ease));
    DrawRectangleRec({sx, 0, w, height}, signWhite);
    const bool previousLight = ui.light;
    ui.light = true;
    const float x = sx + 28, cw = w - 56;
    ui.heading("Settings", x, 24, 28, ink);
    if (ui.button({x + cw - 80, 22, 80, 36}, "Close"))
        state.drawer = false;
    const char *tabs[]{"Play", "Map", "Sound"};
    if (const int pick = ui.segmented({x, 74, cw, 40}, tabs, 3, state.tab); pick >= 0) {
        state.tab = pick;
        state.seedFocus = false;
    }
    const float y = 136;
    if (state.tab == 0)
        playTab(ui, state, x, y, cw, height - 16);
    else if (state.tab == 1)
        mapTab(ui, state, x, y, cw);
    else
        audioSettings(ui, state, x, y, cw);
    ui.light = previousLight;
}
void pathDialog(Interface &ui, Session &state, float width, float height) {
    DrawRectangle(0, 0, static_cast<int>(width), static_cast<int>(height), Fade(BLACK, .55f));
    const Rectangle area{(width - 520) / 2, (height - 318) / 2, 520, 318};
    DrawRectangleRounded(area, roundness(area, 10), 8, signWhite);
    ui.blocked = false;
    ui.light = true;
    const float x = area.x + 32, w = area.width - 64;
    float y = area.y + 28;
    ui.heading("Show a route to the fruit?", x, y, 26, ink);
    y = ui.paragraph("BFS finds the fewest moves. Dijkstra finds the lowest total cost, so it steers around "
                     "orange zones.",
                     x, y + 42, 15, w, inkMuted);
    y += 10;
    if (ui.button({x, y, w, 42}, "Fewest moves (BFS)")) {
        state.simulation.algorithm = Algorithm::BFS;
        state.preferences.algorithm = static_cast<int>(Algorithm::BFS);
        state.preferences.path = true;
        state.refresh();
        state.closePathChoice();
    }
    if (ui.button({x, y + 50, w, 42}, "Lowest cost (Dijkstra)", true)) {
        state.simulation.algorithm = Algorithm::Dijkstra;
        state.preferences.algorithm = static_cast<int>(Algorithm::Dijkstra);
        state.preferences.path = true;
        state.refresh();
        state.closePathChoice();
    }
    const float half = (w - 8) / 2;
    if (ui.button({x, y + 112, half, 38}, "Hide the route")) {
        state.preferences.path = false;
        state.closePathChoice();
    }
    if (ui.button({x + half + 8, y + 112, half, 38}, "Cancel  (Esc)") || IsKeyPressed(KEY_ESCAPE))
        state.closePathChoice();
    ui.light = false;
}
void guideSign(Interface &ui, const Session &state, Rectangle r) {
    const auto &sim = state.simulation;
    const bool showing = sim.aiControlled() || state.preferences.path;
    const bool heading = sim.route.found && sim.route.path.size() > 1 && !sim.body.empty() && sim.target;
    if (showing && !heading) {
        sign(r, workOrange);
        ui.heading("Detour", r.x + 26, r.y + 20, 28, ink);
        ui.paragraph("No route to the fruit. The snake takes the open move with the most room.", r.x + 26,
                     r.y + 60, 15, r.width - 52, ink);
        return;
    }
    sign(r, sim.aiControlled() ? shieldBlue : signGreen);
    const bool powerUp = sim.target && sim.powerUp && *sim.target == *sim.powerUp;
    const std::string where = powerUp ? "AI power-up" : "Fruit";
    if (!showing) {
        ui.heading(where, r.x + 26, r.y + 20, 30, signWhite);
        ui.paragraph("You're steering. Press P to see the best route, or U to drop an AI power-up.", r.x + 26,
                     r.y + 62, 15, r.width - 52, signWhite);
        return;
    }
    const Cell head = sim.body.front(), step = sim.route.path[1];
    const Cell d{step.x - head.x, step.y - head.y};
    arrow({r.x + 52, r.y + r.height / 2 - 6}, 52, d, signWhite);
    const float tx = r.x + 98;
    ui.heading(where, tx, r.y + 18, 30, signWhite);
    char distance[64];
    std::snprintf(distance, sizeof(distance), "%d moves, cost %d", sim.route.length, sim.route.cost);
    ui.label(distance, tx, r.y + 56, 18, signWhite);
    char next[64];
    std::snprintf(next, sizeof(next), "Next: %s onto a cost %d cell", directionName(d), sim.grid.cost(step));
    ui.label(ui.fit(next, 14, r.width - (tx - r.x) - 22), tx, r.y + 82, 14, Fade(signWhite, .8f));
    const Rectangle track{tx, r.y + r.height - 22, r.width - (tx - r.x) - 26, 5};
    DrawRectangleRounded(track, 1, 4, Fade(signWhite, .25f));
    if (state.approachCost > 0) {
        const float done = 1.f - static_cast<float>(sim.route.cost) / static_cast<float>(state.approachCost);
        DrawRectangleRounded({track.x, track.y, track.width * std::clamp(done, 0.f, 1.f), track.height}, 1, 4,
                             signWhite);
    }
}
void comparison(Interface &ui, const Session &state, Rectangle area) {
    const auto &sim = state.simulation;
    const float x = area.x, w = area.width;
    float y = area.y + 2;
    ui.heading("Same target, three route finders", x, y, 16, signWhite);
    y += 28;
    const float cols[]{0, .3f, .44f, .58f};
    const char *heads[]{"", "Cost", "Moves", "Checked"};
    for (int i = 1; i < 4; ++i)
        ui.label(heads[i], x + w * cols[i], y, 13, mutedText);
    y += 20;
    int bestCost = std::numeric_limits<int>::max(), fewestMoves = std::numeric_limits<int>::max();
    for (const auto &r : state.race)
        if (r.found) {
            bestCost = std::min(bestCost, r.cost);
            fewestMoves = std::min(fewestMoves, r.length);
        }
    for (int i = 0; i < 3; ++i) {
        const auto &r = state.race[i];
        const bool active = sim.route.algorithm == static_cast<Algorithm>(i);
        if (active)
            DrawRectangleRec({x - 12, y + 1, 4, 18}, routeBlue);
        ui.heading(name(static_cast<Algorithm>(i)), x, y, 16, active ? signWhite : mutedText);
        if (!r.found) {
            ui.label("No route", x + w * cols[1], y + 1, 15, warnRed);
        } else {
            const bool cheapest = r.cost == bestCost, shortest = r.length == fewestMoves;
            ui.label(std::to_string(r.cost), x + w * cols[1], y + 1, 15, active ? signWhite : mutedText);
            ui.label(std::to_string(r.length), x + w * cols[2], y + 1, 15, active ? signWhite : mutedText);
            ui.label(std::to_string(r.visited), x + w * cols[3], y + 1, 15, active ? signWhite : mutedText);
            const char *verdict = cheapest && shortest ? "Optimal"
                                  : cheapest           ? "Cheapest"
                                  : shortest           ? "Shortest"
                                                       : "Not optimal";
            const Color tone = cheapest ? okGreen : shortest ? laneYellow : warnRed;
            const float vx = x + w * .78f;
            ui.label(ui.fit(verdict, 14, x + w - vx), vx, y + 2, 14, tone);
        }
        y += 22;
    }
    const auto &bfs = state.race[static_cast<int>(Algorithm::BFS)];
    const auto &dij = state.race[static_cast<int>(Algorithm::Dijkstra)];
    char summary[128] = "";
    const int extra = dij.length - bfs.length;
    if (bfs.found && dij.found && dij.cost < bfs.cost && extra <= 0)
        std::snprintf(summary, sizeof(summary), "Same number of moves, but Dijkstra's route costs %d less.",
                      bfs.cost - dij.cost);
    else if (bfs.found && dij.found && dij.cost < bfs.cost)
        std::snprintf(summary, sizeof(summary), "Dijkstra pays %d less by driving %d extra %s.",
                      bfs.cost - dij.cost, extra, extra == 1 ? "move" : "moves");
    else if (bfs.found && dij.found)
        std::snprintf(summary, sizeof(summary), "Here the cheapest route is also the shortest.");
    ui.label(ui.fit(summary, 14, w), x, area.y + area.height - 18, 14, mutedText);
}
void tallies(Interface &ui, const Session &state, Rectangle area) {
    const auto &s = state.simulation;
    const std::array<std::pair<const char *, std::string>, 4> values{
        {{"Best", std::to_string(s.stats.highScore)},
         {"Length", std::to_string(s.body.size())},
         {"Fruit eaten", std::to_string(s.stats.fruits)},
         {"Runs", std::to_string(s.stats.runs)}}};
    const float col = area.width / 2;
    for (size_t i = 0; i < values.size(); ++i) {
        const float a = area.x + static_cast<float>(i % 2) * col, b = area.y + static_cast<float>(i / 2) * 62;
        ui.label(values[i].first, a, b, 13, mutedText);
        ui.heading(values[i].second, a, b + 18, 28, signWhite);
    }
}
void legend(Interface &ui, float x, float y, float width) {
    const char *labels[]{"Snake", "Fruit", "AI power-up", "Chosen route", "Fewest moves"};
    float cx = x;
    for (int i = 0; i < 5; ++i) {
        const Vector2 m{cx + 7, y + 8};
        if (i == 0)
            DrawRectangleRounded({cx, y + 1, 14, 14}, .4f, 4, Color{60, 200, 150, 255});
        else if (i == 1)
            DrawCircleV(m, 6, fruitRed);
        else if (i == 2)
            DrawPoly(m, 4, 8, 0, shieldBlue);
        else if (i == 3)
            DrawLineEx({cx, m.y}, {cx + 16, m.y}, 4, routeBlue);
        else {
            DrawLineEx({cx, m.y}, {cx + 6, m.y}, 3, laneYellow);
            DrawLineEx({cx + 10, m.y}, {cx + 16, m.y}, 3, laneYellow);
        }
        ui.label(labels[i], cx + 24, y, 14, mutedText);
        cx += 24 + ui.width(labels[i], 14) + 26;
    }
    float sx = x + width - 5 * 26;
    ui.label("Cell cost", sx - ui.width("Cell cost", 14) - 12, y, 14, mutedText);
    for (int c = 1; c <= 5; ++c) {
        const Rectangle r{sx + (c - 1) * 26.f, y - 3, 24, 22};
        DrawRectangleRounded(r, .25f, 4, costColor(c));
        if (c == 1)
            DrawRectangleRoundedLinesEx(r, .25f, 4, 1, lane);
        ui.centred(std::to_string(c), r, 14, c >= 4 ? ink : signWhite, true);
    }
}
void modeSign(Interface &ui, const Session &state, Rectangle r) {
    const auto &sim = state.simulation;
    const bool power = sim.powerUpActive(), ai = sim.aiControlled();
    sign(r, ai ? shieldBlue : signGreen);
    char title[64];
    if (power)
        std::snprintf(title, sizeof(title), "Autopilot  %.1f s", sim.powerUpRemaining);
    else
        std::snprintf(title, sizeof(title), "%s", ai ? "Autopilot" : "You're steering");
    ui.heading(title, r.x + 20, r.y + (r.height - 21) / 2 + 1, 21, signWhite);
    const std::string score = "Score " + std::to_string(sim.score);
    ui.label(score, r.x + r.width - 20 - ui.width(score, 17), r.y + (r.height - 17) / 2 + 1, 17, signWhite);
    if (power) {
        const float fraction = static_cast<float>(sim.powerUpRemaining / Simulation::powerUpDuration);
        DrawRectangleRec({r.x + 10, r.y + r.height - 11, (r.width - 20) * fraction, 3}, signWhite);
    }
}
void gameScreen(Interface &ui, Session &state, float width, float height) {
    auto &sim = state.simulation;
    ui.heading("Snake Pathfinder", 28, 18, 24, signWhite);
    std::string status = sim.message.empty() || sim.message == "Simulation started" ? name(sim.status) : sim.message;
    if (sim.status == Status::Running && !sim.automatic && !sim.powerUpActive())
        status = "Running. Map " + state.seed + ".";
    if ((sim.aiControlled() || state.preferences.path) && !sim.route.found && !sim.route.failure.empty())
        status += ". " + sim.route.failure;
    if (state.drawer && !sim.automatic && sim.status == Status::Running)
        status = "Waiting while settings are open.";
    const float signW = 330, signX = width - 28 - 96 - 10 - 120 - 24 - signW;
    ui.label(ui.fit(status, 14, signX - 52), 29, 48, 14, sim.status == Status::GameOver ? warnRed : mutedText);
    modeSign(ui, state, {signX, 14, signW, 48});
    if (ui.button({width - 28 - 96 - 10 - 120, 20, 120, 38}, "Settings", state.drawer))
        state.drawer = !state.drawer;
    if (ui.button({width - 28 - 96, 20, 96, 38}, "Menu")) {
        if (sim.status == Status::Running)
            sim.pause();
        state.menu = true;
        state.drawer = false;
    }
    const float bottomH = 150, legendH = 40;
    const Rectangle viewport{28, 74, width - 56, height - 74 - bottomH - legendH - 36};
    board(ui, state, viewport);
    legend(ui, 32, viewport.y + viewport.height + 12, width - 64);
    const float by = height - bottomH - 34;
    const float signWidth = std::min(440.f, (width - 56) * .38f);
    guideSign(ui, state, {28, by, signWidth, bottomH - 10});
    const float talliesW = width < 1200 ? 170.f : 210.f;
    const float cx = 28 + signWidth + 40;
    comparison(ui, state, {cx, by + 4, width - 28 - talliesW - 36 - cx, bottomH - 14});
    tallies(ui, state, {width - 28 - talliesW, by + 6, talliesW, bottomH});
    ui.label("Arrows or WASD steer      Space pause      P route help      U drop a power-up      R new map      "
             "Tab settings      Esc menu",
             28, height - 26, 13, mutedText);
}
Rectangle menuDemo(Interface &ui, Session &state, Rectangle area) {
    const Simulation &demo = state.demo;
    BoardLayout b = layoutBoard(demo, area);
    b.y = area.y;

    drawTerrain(ui, demo, b, false);
    if (demo.route.found)
        drawRoute(demo.route.path, b, routeBlue, false);
    if (demo.fruit)
        sprite(ui.assets, 4, b.rect(*demo.fruit), 0, WHITE);
    drawSnake(ui, demo, b, WHITE);
    return b.bounds();
}
void mainMenu(Interface &ui, Session &state, float width, float height) {
    const Rectangle tab{64, 40, 118, 34}, hero{64, 74, std::min(560.f, width * .44f), 132};
    DrawRectangleRounded({tab.x, tab.y, tab.width, tab.height + 12}, roundness(tab, 6), 6, signGreen);
    DrawRectangleRoundedLinesEx({tab.x + 4, tab.y + 4, tab.width - 8, tab.height + 4}, roundness(tab, 4), 6, 2,
                                signWhite);
    ui.centred("VGP230", {tab.x, tab.y + 2, tab.width, tab.height}, 16, signWhite, true);
    sign(hero, signGreen, 12);
    ui.heading("Snake Pathfinder", hero.x + 30, hero.y + 20, std::min(54.f, hero.width / 9.6f), signWhite);
    ui.label("Find the cheapest way to the fruit.", hero.x + 32, hero.y + 86, 20, signWhite);
    const float demoX = hero.x + hero.width + 64;
    if (width - demoX - 64 > 260) {
        const Rectangle shown = menuDemo(ui, state, {demoX, 82, width - demoX - 64, height - 82 - 170});
        ui.paragraph("Autopilot preview. It plans with Dijkstra: orange cells cost more, so it drives around "
                     "them when that is cheaper.",
                     shown.x, shown.y + shown.height + 24, 15, std::min(shown.width, 520.f), mutedText);
    }
    if (state.menuPage == 0) {
        const char *entries[]{"Play", "Watch the autopilot", "Settings", "How to play", "Credits", "Quit"};
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
            state.menuFocus = (state.menuFocus + 1) % 6;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
            state.menuFocus = (state.menuFocus + 5) % 6;
        int activated = IsKeyPressed(KEY_ENTER) ? state.menuFocus : -1;
        float y = hero.y + hero.height + 40;
        for (int i = 0; i < 6; ++i) {
            const float size = i == 0 ? 34.f : 22.f, rowH = i == 0 ? 58.f : 44.f;
            const Rectangle row{hero.x - 16, y, hero.width + 16, rowH};
            if (ui.hovered(row) && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0))
                state.menuFocus = i;
            const bool focus = state.menuFocus == i;
            if (focus) {
                DrawRectangleRec({row.x, row.y + 8, 5, rowH - 16}, laneYellow);
                const float tw = ui.width(entries[i], size, i == 0);
                arrow({hero.x + 8 + tw + 28, row.y + rowH / 2}, size * .9f, {1, 0}, laneYellow);
            }
            const Color c = focus ? signWhite : Color{206, 209, 204, 255};
            if (i == 0)
                ui.heading(entries[i], hero.x + 8, row.y + (rowH - size) / 2, size, c);
            else
                ui.label(entries[i], hero.x + 8, row.y + (rowH - size) / 2, size, c);
            if (ui.clicked(row))
                activated = i;
            y += rowH;
        }
        if (activated >= 0) {
            if (activated < 2) {
                state.simulation.automatic = activated == 1;
                state.newMap();
                state.menu = false;
                ui.assets.sound(2);
            } else if (activated == 5)
                state.quit = true;
            else
                state.menuPage = activated;
        }
    } else {
        const Rectangle sheet{hero.x, hero.y + hero.height + 28, hero.width, height - hero.y - hero.height - 92};
        DrawRectangleRounded(sheet, roundness(sheet, 10), 8, signWhite);
        ui.light = true;
        const float x = sheet.x + 30, w = sheet.width - 60;
        float y = sheet.y + 26;
        if (state.menuPage == 2) {
            ui.heading("Sound and screen", x, y, 24, ink);
            audioSettings(ui, state, x, y + 48, w);
        } else if (state.menuPage == 3) {
            ui.heading("How to play", x, y, 24, ink);
            y += 46;
            const char *rows[][2]{{"Arrows or WASD", "Steer the snake"},
                                  {"Blue AI diamond", "10 seconds of autopilot. U drops one."},
                                  {"Space", "Pause, keep going, or start"},
                                  {"P", "Show the best route to the fruit"},
                                  {"R", "New random map"},
                                  {"Tab", "Open or close settings"},
                                  {"Esc", "Pause, then back to this menu"},
                                  {"F11", "Full screen"}};
            for (const auto &row : rows) {
                ui.heading(row[0], x, y, 16, ink);
                ui.label(ui.fit(row[1], 16, w * .58f), x + w * .42f, y, 16, inkMuted);
                y += 31;
            }
        } else {
            ui.heading("Credits", x, y, 24, ink);
            y += 46;
            const char *rows[]{"Built with C++20, raylib 5.5 and Premake5.",
                               "BFS, DFS and Dijkstra written from scratch.",
                               "Original sprites, music and sound effects.",
                               "Overpass typeface by the Overpass Project Authors, SIL Open Font License.",
                               "Survival moves help the snake but cannot guarantee it survives.",
                               "Asset details are in Assets/CREDITS.md."};
            for (const char *row : rows)
                y = ui.paragraph(row, x, y, 16, w, inkMuted, 1.4f) + 6;
        }
        if (ui.button({x, sheet.y + sheet.height - 58, 150, 38}, "Back") || IsKeyPressed(KEY_ESCAPE))
            state.menuPage = 0;
        ui.light = false;
    }
    ui.label("VGP230 final project. Arrows and Enter work here too.", 64, height - 40, 14, mutedText);
}
} // namespace
int runApplication(int argc, char **argv) {
    bool smoke = false, smokeMenu = false, smokePowerUp = false, smokeDrawer = false;
    int smokeTab = 0;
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
        } else if (argument == "--smoke-power-up") {
            smokePowerUp = true;
        } else if (argument == "--smoke-drawer") {
            smokeDrawer = true;
            if (i + 1 < argc && std::string(argv[i + 1]).rfind("--", 0) != 0)
                smokeTab = std::clamp(std::atoi(argv[++i]), 0, 2);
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
    state.simulation.config.seed = freshSeed();
    state.simulation.config.environment = Environment::Obstacles;
    state.simulation.config.density = .1f; // core default is .18
    state.simulation.config.weighted = true;
    state.simulation.reset(false);
    state.seed = std::to_string(state.simulation.config.seed);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT);
    InitWindow(state.preferences.width, state.preferences.height, "Snake Pathfinder");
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
        // saved size might not fit this screen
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
        Resources resources(std::filesystem::path(GetApplicationDirectory()) / "Assets");
        Interface ui{resources};
        state.simulation.algorithm = static_cast<Algorithm>(state.preferences.algorithm);
        state.simulation.autoRestart = state.preferences.autoRestart;
        state.simulation.stats.highScore = state.preferences.highScore;
        state.pending = state.simulation.config;
        if (smoke && !smokeMenu) {
            state.menu = false;
            if (smokePowerUp)
                state.simulation.automatic = false;
            state.simulation.reset();
            if (smokePowerUp) {
                state.simulation.powerUpRemaining = Simulation::powerUpDuration;
                state.simulation.spawnPowerUp();
            }
            state.refresh();
            if (smokeDrawer) {
                state.drawer = true;
                state.drawerOpen = 1;
                state.tab = smokeTab;
                state.advanced = smokeTab == 0;
            }
        }
        int frames = 0;
        while (!WindowShouldClose() && !state.quit) {
            const float dt = std::min(GetFrameTime(), .1f);
            bool pathShortcutPressed = false;
            // IsKeyPressed can miss a tap that happens between frames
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
            if (state.menu) {
                auto &demo = state.demo;
                if (!state.demoReady) {
                    demo.config.width = 22;
                    demo.config.height = 15;
                    demo.config.seed = freshSeed();
                    demo.config.environment = Environment::Obstacles;
                    demo.config.density = .08f;
                    demo.config.weighted = true;
                    demo.automatic = true;
                    demo.autoRestart = true;
                    demo.algorithm = Algorithm::Dijkstra;
                    demo.reset(true);
                    state.demoReady = true;
                }
                state.demoAccumulator += dt;
                for (int steps = 0; state.demoAccumulator >= 1 / 9.f && steps < 4; ++steps) {
                    demo.tick();
                    state.demoAccumulator -= 1 / 9.f;
                }
            } else {
                if (!state.pathChooser && state.seedFocus &&
                    (IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_ESCAPE))) {
                    state.seedFocus = false;
                    state.drawer = false;
                }
                const bool keyboardEnabled =
                    !state.pathChooser && !state.seedFocus && !IsMouseButtonDown(MOUSE_BUTTON_LEFT);
                if (keyboardEnabled) {
                    if (IsKeyPressed(KEY_TAB))
                        state.drawer = !state.drawer;
                    if (IsKeyPressed(KEY_ESCAPE)) {
                        if (state.drawer)
                            state.drawer = false;
                        else if (sim.status == Status::Running)
                            sim.pause();
                        else
                            state.menu = true;
                    }
                    if (IsKeyPressed(KEY_SPACE)) {
                        if (sim.status == Status::Running || sim.status == Status::Paused)
                            sim.pause();
                        else {
                            sim.start();
                            state.refresh();
                            resources.sound(2);
                        }
                    }
                    if ((pathShortcutPressed || IsKeyPressed(KEY_P)) && !sim.automatic) {
                        state.choosePath();
                    }
                    if (IsKeyPressed(KEY_R))
                        state.newMap();
                    if (IsKeyPressed(KEY_U) && !sim.automatic && sim.status != Status::GameOver &&
                        sim.status != Status::Victory) {
                        sim.spawnPowerUp();
                        sim.refreshPath();
                    }
                    if (!sim.aiControlled() && sim.status == Status::Running) {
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
                const bool heldByDrawer = state.drawer && !sim.automatic;
                if (!state.pathChooser && !heldByDrawer && (sim.status == Status::Running || restarting)) {
                    if (sim.status == Status::Running) {
                        sim.stats.seconds += dt;
                        sim.elapse(dt);
                    }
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
                if (sim.powerUpActive() != state.wasPowerUp) {
                    state.wasPowerUp = sim.powerUpActive();
                    state.modeBanner = 1.8f;
                    resources.sound(state.wasPowerUp ? 2 : 3);
                }
                state.updateRace();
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
            state.modeBanner = std::max(0.f, state.modeBanner - dt);
            state.drawerOpen = std::clamp(state.drawerOpen + (state.drawer ? dt : -dt) * 6, 0.f, 1.f);
            ui.used = false;
            float width = static_cast<float>(GetScreenWidth()),
                  height = static_cast<float>(GetScreenHeight());
#if defined(_WIN32)
            // raylib 5.5 keeps the DPI scale after a resize but reports physical pixels
            const Vector2 layoutScale = GetWindowScaleDPI();
            width = GetRenderWidth() / layoutScale.x;
            height = GetRenderHeight() / layoutScale.y;
#endif
            BeginDrawing();
            ClearBackground(asphalt);
            if (state.menu) {
                ui.blocked = false;
                mainMenu(ui, state, width, height);
            } else {
                const bool drawerWasOpen = state.drawer;
                ui.blocked = state.pathChooser || drawerWasOpen;
                gameScreen(ui, state, width, height);
                if (state.drawerOpen > 0) {
                    ui.blocked = state.pathChooser || !drawerWasOpen;
                    settingsDrawer(ui, state, width, height);
                    const float sheetX = width - std::min(400.f, width * .42f);
                    if (drawerWasOpen && !state.pathChooser && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                        GetMouseX() < sheetX) {
                        state.drawer = false;
                        state.seedFocus = false;
                    }
                }
                if (state.pathChooser)
                    pathDialog(ui, state, width, height);
            }
            EndDrawing();
            if (smoke && ++frames >= smokeFrames) {
                if (!screenshot.empty()) {
                    // TakeScreenshot applies DPI twice on Windows, read the framebuffer size instead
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
