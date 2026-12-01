#include "Core/Simulation.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
int checks = 0;
void require(bool condition, const std::string &text) {
    ++checks;
    if (!condition)
        throw std::runtime_error(text);
}
snake::Grid arena(int width = 8, int height = 6) {
    return {width, height, std::vector<int>(static_cast<std::size_t>(width) * height, 1)};
}
void validPath(const snake::Grid &grid, const snake::SearchResult &result, snake::Cell start,
               snake::Cell goal) {
    require(result.found, "expected a route");
    require(result.path.front() == start && result.path.back() == goal, "route endpoints");
    int cost = 0;
    for (std::size_t i = 1; i < result.path.size(); ++i) {
        auto a = result.path[i - 1], b = result.path[i];
        require(std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1 && grid.walkable(b),
                "route adjacency and occupancy");
        cost += grid.cost(b);
    }
    require(result.length == static_cast<int>(result.path.size()) - 1 && result.cost == cost,
            "edge and cost metrics");
    require(result.visited == static_cast<int>(result.exploration.size()), "visited metric");
    require(result.frontiers.size() == result.exploration.size(), "frontier playback snapshots");
}
void searches() {
    using namespace snake;
    auto grid = arena();
    for (auto algorithm : {Algorithm::BFS, Algorithm::DFS, Algorithm::Dijkstra}) {
        auto result = search(grid, {0, 0}, {7, 5}, algorithm);
        validPath(grid, result, {0, 0}, {7, 5});
        auto again = search(grid, {0, 0}, {7, 5}, algorithm);
        require(result.path == again.path && result.exploration == again.exploration, "deterministic search");
        require(!search(grid, {-1, 0}, {7, 5}, algorithm).found, "invalid start");
        require(!search(grid, {0, 0}, {8, 5}, algorithm).found, "invalid goal");
        auto same = search(grid, {2, 2}, {2, 2}, algorithm);
        require(same.found && same.length == 0 && same.cost == 0, "same start goal");
        require(!search(grid, {0, 0}, {7, 5}, algorithm, {{7, 5}}).found, "blocked goal");
    }
    require(search(grid, {0, 0}, {7, 5}, Algorithm::BFS).length == 12, "BFS known shortest path");
    // DFS Detour fixture: first explore east, although the goal lies directly south.
    const auto dfsDetour = search(grid, {0, 0}, {0, 5}, Algorithm::DFS);
    validPath(grid, dfsDetour, {0, 0}, {0, 5});
    require(dfsDetour.length > search(grid, {0, 0}, {0, 5}, Algorithm::BFS).length,
            "DFS discovered route is not necessarily shortest");
    for (int y = 0; y < 6; ++y)
        grid.costs[grid.index({4, y})] = 0;
    require(!search(grid, {0, 0}, {7, 5}, Algorithm::DFS).found, "unreachable partition");
    grid.costs[grid.index({4, 4})] = 1;
    auto bfs = search(grid, {0, 0}, {7, 0}, Algorithm::BFS),
         dijkstra = search(grid, {0, 0}, {7, 0}, Algorithm::Dijkstra);
    require(bfs.length == 15 && bfs.length == dijkstra.length, "BFS Dijkstra uniform detour");
    validPath(grid, bfs, {0, 0}, {7, 0});
    grid = arena(5, 3);
    for (int x = 1; x < 4; ++x)
        grid.costs[grid.index({x, 1})] = 5;
    bfs = search(grid, {0, 1}, {4, 1}, Algorithm::BFS);
    dijkstra = search(grid, {0, 1}, {4, 1}, Algorithm::Dijkstra);
    require(bfs.length == 4 && bfs.cost == 16, "BFS minimizes moves");
    require(dijkstra.length == 6 && dijkstra.cost == 6, "Dijkstra minimizes terrain cost");
    validPath(grid, dijkstra, {0, 1}, {4, 1});
    grid = arena(3, 3);
    auto forbidden = search(grid, {1, 1}, {0, 1}, Algorithm::BFS, {}, Cell{0, 1});
    require(forbidden.length == 3 && forbidden.path[1] != Cell{0, 1}, "first-step reversal constraint");
    require(search(Grid{}, Cell{}, Cell{}, Algorithm::BFS).found == false, "empty grid rejected");
    require(!search(Grid{4, 4, {1}}, Cell{}, Cell{}, Algorithm::BFS).found,
            "malformed grid rejected before indexing");
    auto occupiedOrigin = search(grid, {1, 1}, {1, 1}, Algorithm::BFS, {{1, 1}});
    require(occupiedOrigin.found && occupiedOrigin.length == 0, "head origin permitted in blocked list");
    // Narrow Corridor fixture: only one possible route through a wall gap.
    auto corridor = arena(7, 5);
    std::fill(corridor.costs.begin(), corridor.costs.end(), 0);
    for (int x = 0; x < 7; ++x)
        corridor.costs[corridor.index({x, 2})] = 1;
    const auto corridorRoute = search(corridor, {0, 2}, {6, 2}, Algorithm::Dijkstra);
    validPath(corridor, corridorRoute, {0, 2}, {6, 2});
    require(corridorRoute.length == 6, "narrow corridor fixed length");
}
void gameplay() {
    using namespace snake;
    Simulation sim;
    sim.automatic = false;
    sim.reset();
    require(sim.body.size() == 3 && sim.status == Status::Running, "initial snake");
    sim.fruit = Cell{4, 2};
    sim.tick();
    require(sim.score == 1 && sim.body.size() == 4 && sim.stats.fruits == 1 && sim.stats.highScore == 1,
            "fruit growth score");
    require(sim.fruit && std::find(sim.body.begin(), sim.body.end(), *sim.fruit) == sim.body.end(),
            "fruit outside snake");
    sim.requestDirection({0, -1});
    sim.requestDirection({-1, 0});
    sim.tick();
    require(sim.direction == Cell{0, -1}, "one buffered turn prevents rapid reverse");
    sim.requestDirection({0, 1});
    sim.tick();
    require(sim.direction == Cell{0, -1}, "direct reversal rejected");
    sim.reset();
    sim.pause();
    auto paused = sim.body;
    sim.tick();
    require(sim.body == paused, "pause freezes movement");
    sim.tick(true);
    require(sim.body != paused && sim.status == Status::Paused, "paused single step");
    sim.stop();
    paused = sim.body;
    sim.tick(true);
    require(sim.body == paused && sim.status == Status::Stopped, "stop disables single step");
    sim.reset();
    sim.body = {{0, 0}, {1, 0}, {2, 0}};
    sim.direction = {-1, 0};
    sim.fruit = Cell{5, 5};
    sim.tick();
    require(sim.status == Status::GameOver && sim.stats.runs == 1, "wall collision records run");
    sim.tick();
    require(sim.stats.runs == 1, "terminal run counted once");
    sim.autoRestart = true;
    sim.tick();
    require(sim.status == Status::Running && sim.score == 0 && sim.stats.highScore == 1,
            "auto restart preserves aggregate");
    sim.autoRestart = false;
    sim.reset();
    sim.grid.costs[sim.grid.index({4, 2})] = 0;
    sim.tick();
    require(sim.status == Status::GameOver, "obstacle collision");
    sim.reset();
    sim.body = {{2, 2}, {2, 3}, {3, 3}, {3, 2}};
    sim.direction = {0, -1};
    sim.fruit = Cell{5, 5};
    require(sim.legal({3, 2}), "moving tail released");
    sim.fruit = Cell{3, 2};
    require(!sim.legal({3, 2}), "growth keeps tail occupied");
    sim.fruit = Cell{5, 5};
    require(!sim.legal({2, 3}), "neck collision and reversal");
    sim.body = {{2, 2}, {1, 2}, {1, 3}, {2, 3}, {3, 3}, {3, 2}, {3, 1}, {2, 1}};
    sim.direction = {1, 0};
    require(!sim.legal({3, 2}), "non-tail self collision");
    sim.grid = {2, 2, {1, 1, 1, 1}};
    sim.body = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    require(!sim.spawnFruit() && sim.status == Status::Victory && !sim.fruit,
            "full board victory terminates fruit placement");
    sim.grid = arena(5, 3);
    for (int y = 0; y < 3; ++y)
        sim.grid.costs[sim.grid.index({2, y})] = 0;
    sim.body = {{0, 1}, {0, 2}};
    sim.direction = {1, 0};
    for (int i = 0; i < 40; ++i) {
        require(sim.spawnFruit(), "reachable fruit exists");
        require(sim.fruit->x < 2, "reachable fruit preferred over isolated region");
    }
    sim.reset();
    sim.algorithm = Algorithm::DFS;
    sim.refreshPath();
    require(sim.route.algorithm == Algorithm::DFS, "algorithm switch invalidates route");
}
void environments() {
    using namespace snake;
    for (auto environment :
         {Environment::Empty, Environment::Obstacles, Environment::Maze, Environment::Demonstration})
        for (unsigned seed = 0; seed < 8; ++seed) {
            Config config;
            config.seed = seed;
            config.environment = environment;
            config.weighted = true;
            auto first = generateGrid(config), second = generateGrid(config);
            require(first.costs == second.costs, "seeded environment determinism");
            Simulation sim(config);
            require(sim.fruit && sim.legal({4, 2}), "safe spawn and initial move");
            require(search(sim.grid, sim.body.front(), *sim.fruit, Algorithm::BFS).found,
                    "initial fruit accessible");
            for (auto cell : sim.body)
                require(sim.grid.walkable(cell), "snake has valid terrain");
        }
    Config invalid;
    invalid.width = -4;
    invalid.height = 10000;
    auto bounded = generateGrid(invalid);
    require(bounded.width == 6 && bounded.height == 64, "invalid dimensions safely clamped");
}
void simulations() {
    using namespace snake;
    std::uint64_t totalTicks = 0;
    for (auto algorithm : {Algorithm::BFS, Algorithm::DFS, Algorithm::Dijkstra})
        for (unsigned seed = 1; seed <= 4; ++seed) {
            Config config;
            config.width = 12;
            config.height = 10;
            config.seed = seed;
            config.environment = seed % 2 ? Environment::Obstacles : Environment::Maze;
            config.weighted = seed % 2 != 0;
            Simulation first(config), replay(config);
            first.algorithm = replay.algorithm = algorithm;
            first.autoRestart = replay.autoRestart = true;
            first.start();
            replay.start();
            for (int tick = 0; tick < 1500; ++tick) {
                if (tick == 500) {
                    first.algorithm = replay.algorithm = Algorithm::Dijkstra;
                }
                first.tick();
                replay.tick();
                require(first.body == replay.body && first.fruit == replay.fruit &&
                            first.status == replay.status,
                        "deterministic simulation replay");
                require(!first.body.empty() && first.body.size() <= first.grid.costs.size(),
                        "bounded snake storage");
                for (std::size_t i = 0; i < first.body.size(); ++i) {
                    require(first.grid.walkable(first.body[i]), "executed AI move avoids obstacles");
                    require(std::find(first.body.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                                      first.body.end(), first.body[i]) == first.body.end(),
                            "executed AI move avoids self collision");
                }
            }
            totalTicks += first.stats.ticks;
            require(first.stats.searches > 0 && first.stats.searchMicroseconds >= 0, "real search metrics");
        }
    Simulation trapped;
    trapped.start();
    trapped.body = {{2, 2}, {1, 2}, {1, 3}};
    trapped.direction = {1, 0};
    for (Cell d : directions)
        trapped.grid.costs[trapped.grid.index(trapped.body.front() + d)] = 0;
    trapped.tick();
    require(trapped.status == Status::GameOver, "no legal fallback terminates gracefully");
    Simulation fallback;
    fallback.start();
    fallback.body = {{2, 2}, {1, 2}, {1, 3}};
    fallback.direction = {1, 0};
    fallback.fruit = Cell{20, 18};
    for (Cell d : directions)
        fallback.grid.costs[fallback.grid.index(*fallback.fruit + d)] = 0;
    fallback.refreshPath();
    require(!fallback.route.found, "unreachable fruit route");
    require(fallback.legal(fallback.chooseMove()), "legal survival fallback when fruit unreachable");
    std::cout << "Bounded replay executed " << totalTicks
              << " movement ticks across 12 deterministic scenarios.\n";
}
} // namespace
int main() {
    try {
        searches();
        gameplay();
        environments();
        simulations();
        std::cout << "PASS: " << checks << " checks\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
