#include "Core/Simulation.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <queue>
#include <tuple>

namespace snake {
Cell operator+(Cell a, Cell b) {
    return {a.x + b.x, a.y + b.y};
}
bool Grid::contains(Cell p) const {
    return p.x >= 0 && p.y >= 0 && p.x < width && p.y < height;
}
int Grid::index(Cell p) const {
    return p.y * width + p.x;
}
int Grid::cost(Cell p) const {
    return contains(p) && static_cast<std::size_t>(index(p)) < costs.size() ? costs[index(p)] : 0;
}
bool Grid::walkable(Cell p) const {
    return cost(p) > 0;
}
const char *name(Algorithm a) {
    switch (a) {
    case Algorithm::BFS:
        return "BFS";
    case Algorithm::DFS:
        return "DFS";
    case Algorithm::Dijkstra:
        return "Dijkstra";
    }
    return "Unknown";
}
const char *name(Status s) {
    switch (s) {
    case Status::Stopped:
        return "Stopped";
    case Status::Running:
        return "Running";
    case Status::Paused:
        return "Paused";
    case Status::GameOver:
        return "Game over";
    case Status::Victory:
        return "Victory";
    }
    return "Unknown";
}

SearchResult search(const Grid &grid, Cell start, Cell goal, Algorithm algorithm,
                    const std::vector<Cell> &blocked, std::optional<Cell> forbiddenFirst) {
    const auto begin = std::chrono::steady_clock::now();
    SearchResult result;
    result.algorithm = algorithm;
    auto finish = [&]() {
        result.visited = static_cast<int>(result.exploration.size());
        result.microseconds =
            std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count();
        return result;
    };
    if (grid.width <= 0 || grid.height <= 0 ||
        static_cast<std::uint64_t>(grid.width) * static_cast<std::uint64_t>(grid.height) !=
            grid.costs.size() ||
        grid.costs.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        result.failure = "Invalid grid dimensions or storage";
        return finish();
    }
    if (!grid.walkable(start) || !grid.walkable(goal)) {
        result.failure = "Invalid or blocked endpoint";
        return finish();
    }
    const int count = static_cast<int>(grid.costs.size());
    std::vector<bool> excluded(count, false), seen(count, false), expanded(count, false);
    for (Cell p : blocked)
        if (grid.contains(p))
            excluded[grid.index(p)] = true;
    excluded[grid.index(start)] = false;
    if (excluded[grid.index(goal)]) {
        result.failure = "Destination occupied by snake";
        return finish();
    }
    constexpr auto infinity = std::numeric_limits<std::int64_t>::max();
    std::vector<std::int64_t> distance(count, infinity);
    std::vector<int> parent(count, -1);
    std::deque<int> open;
    using Entry = std::tuple<std::int64_t, std::uint64_t, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
    std::uint64_t order = 0;
    const int origin = grid.index(start), target = grid.index(goal);
    distance[origin] = 0;
    seen[origin] = true;
    open.push_back(origin);
    heap.emplace(0, order++, origin);
    while (algorithm == Algorithm::Dijkstra ? !heap.empty() : !open.empty()) {
        int current;
        if (algorithm == Algorithm::Dijkstra) {
            const auto [distanceHere, sequence, node] = heap.top();
            heap.pop();
            (void)sequence;
            if (expanded[node] || distanceHere != distance[node])
                continue;
            current = node;
        } else if (algorithm == Algorithm::DFS) {
            current = open.back();
            open.pop_back();
        } else {
            current = open.front();
            open.pop_front();
        }
        expanded[current] = true;
        Cell cell{current % grid.width, current / grid.width};
        result.exploration.push_back(cell);
        if (current != target) {
            // push in reverse so DFS tries neighbours in the same order as BFS
            for (int n = 0; n < 4; ++n) {
                const int k = algorithm == Algorithm::DFS ? 3 - n : n;
                const Cell next = cell + directions[k];
                if (!grid.walkable(next) || (current == origin && forbiddenFirst && next == *forbiddenFirst))
                    continue;
                const int adjacent = grid.index(next);
                if (excluded[adjacent] || expanded[adjacent])
                    continue;
                const auto proposed = distance[current] + grid.cost(next);
                if (algorithm == Algorithm::Dijkstra) {
                    if (proposed >= distance[adjacent])
                        continue;
                    distance[adjacent] = proposed;
                    parent[adjacent] = current;
                    seen[adjacent] = true;
                    heap.emplace(proposed, order++, adjacent);
                } else {
                    if (seen[adjacent])
                        continue;
                    seen[adjacent] = true;
                    parent[adjacent] = current;
                    distance[adjacent] = proposed;
                    open.push_back(adjacent);
                }
            }
        }
        std::vector<Cell> frontier;
        if (algorithm == Algorithm::Dijkstra) {
            for (int i = 0; i < count; ++i)
                if (seen[i] && !expanded[i])
                    frontier.push_back({i % grid.width, i / grid.width});
        } else
            for (int node : open)
                frontier.push_back({node % grid.width, node / grid.width});
        result.frontiers.push_back(std::move(frontier));
        if (current == target) {
            result.found = true;
            for (int node = target; node != -1; node = parent[node])
                result.path.push_back({node % grid.width, node / grid.width});
            std::reverse(result.path.begin(), result.path.end());
            result.length = static_cast<int>(result.path.size()) - 1;
            result.cost =
                static_cast<int>(std::min<std::int64_t>(distance[target], std::numeric_limits<int>::max()));
            return finish();
        }
    }
    result.failure = "No route under current occupancy constraints";
    return finish();
}

namespace {
std::vector<Cell> reachable(const Grid &grid, Cell start, const std::deque<Cell> &body = {},
                            bool freeTail = true) {
    if (!grid.walkable(start))
        return {};
    std::vector<bool> visited(grid.costs.size(), false);
    for (std::size_t i = 1; i < body.size(); ++i)
        if (!freeTail || i + 1 < body.size())
            if (grid.contains(body[i]))
                visited[grid.index(body[i])] = true;
    std::vector<Cell> cells{start};
    visited[grid.index(start)] = true;
    for (std::size_t i = 0; i < cells.size(); ++i)
        for (Cell d : directions) {
            Cell next = cells[i] + d;
            if (grid.walkable(next) && !visited[grid.index(next)]) {
                visited[grid.index(next)] = true;
                cells.push_back(next);
            }
        }
    return cells;
}
} // namespace

Grid generateGrid(const Config &config) {
    const int width = std::clamp(config.width, 6, 64), height = std::clamp(config.height, 6, 64);
    Grid grid{width, height, std::vector<int>(static_cast<std::size_t>(width) * height, 1)};
    std::mt19937 random(config.seed);
    const float density = std::isfinite(config.density) ? std::clamp(config.density, 0.f, .65f) : .18f;
    const float complexity =
        std::isfinite(config.complexity) ? std::clamp(config.complexity, 0.f, 1.f) : .65f;
    std::uniform_real_distribution<float> chance(0.f, 1.f);
    if (config.environment == Environment::Obstacles) {
        for (auto &cost : grid.costs)
            if (chance(random) < density)
                cost = 0;
    } else if (config.environment == Environment::Maze) {
        std::fill(grid.costs.begin(), grid.costs.end(), 0);
        std::vector<Cell> stack{{1, 1}};
        grid.costs[grid.index(stack.back())] = 1;
        while (!stack.empty()) {
            const Cell current = stack.back();
            std::vector<Cell> candidates;
            for (Cell d : directions) {
                Cell next = current + d + d;
                if (next.x > 0 && next.y > 0 && next.x < width - 1 && next.y < height - 1 &&
                    !grid.walkable(next))
                    candidates.push_back(d);
            }
            if (candidates.empty()) {
                stack.pop_back();
                continue;
            }
            const Cell delta = candidates[random() % candidates.size()], next = current + delta + delta;
            grid.costs[grid.index(current + delta)] = 1;
            grid.costs[grid.index(next)] = 1;
            stack.push_back(next);
        }
        for (int y = 1; y < height - 1; ++y)
            for (int x = 1; x < width - 1; ++x)
                if (chance(random) < (1.f - complexity) * .45f)
                    grid.costs[grid.index({x, y})] = 1;
    } else if (config.environment == Environment::Demonstration) {
        for (int x = 5; x < width - 2; x += 4)
            for (int y = 1; y < height - 1; ++y)
                if (y != ((x / 4) % 2 ? height - 3 : 2))
                    grid.costs[grid.index({x, y})] = 0;
    }
    // keep a clear start corridor and fill unreachable pockets
    for (int y = 1; y <= 3; ++y)
        for (int x = 1; x <= 4; ++x)
            grid.costs[grid.index({x, y})] = 1;
    auto cells = reachable(grid, {3, 2});
    std::vector<bool> connected(grid.costs.size(), false);
    for (Cell p : cells)
        connected[grid.index(p)] = true;
    for (std::size_t i = 0; i < grid.costs.size(); ++i)
        if (!connected[i])
            grid.costs[i] = 0;
    if (config.weighted && !cells.empty()) {
        // keep hotzone centres off the start corridor (x 1-4, y 1-3)
        const int radius = hotzonePeak - 1;
        auto corridorDistance = [](Cell p) {
            const int dx = std::max({0, 1 - p.x, p.x - 4}), dy = std::max({0, 1 - p.y, p.y - 3});
            return dx + dy;
        };
        auto manhattan = [](Cell a, Cell b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); };
        std::vector<Cell> centers;
        const int wanted = hotzoneCount(width, height);
        for (int pass = 0; pass < 2 && static_cast<int>(centers.size()) < wanted; ++pass)
            for (int attempt = 0; attempt < 400 && static_cast<int>(centers.size()) < wanted; ++attempt) {
                const Cell center = cells[random() % cells.size()];
                if (corridorDistance(center) < radius)
                    continue;
                const int spacing = pass == 0 ? 2 * radius : radius;
                if (std::all_of(centers.begin(), centers.end(),
                                [&](Cell c) { return manhattan(c, center) >= spacing; }))
                    centers.push_back(center);
            }
        for (Cell p : cells) {
            int cost = 1;
            for (Cell c : centers)
                cost = std::max(cost, hotzonePeak - manhattan(c, p));
            grid.costs[grid.index(p)] = cost;
        }
    }
    return grid;
}
int hotzoneCount(int width, int height) {
    return std::clamp(width * height / 160, 1, 6);
}

Simulation::Simulation(Config initial) : config(initial), random_(initial.seed) {
    reset(false);
}
void Simulation::reset(bool run) {
    config.width = std::clamp(config.width, 6, 64);
    config.height = std::clamp(config.height, 6, 64);
    grid = generateGrid(config);
    body = {{3, 2}, {2, 2}, {1, 2}};
    direction = {1, 0};
    pending_.reset();
    score = 0;
    regularEaten = 0;
    powerUp.reset();
    powerUpRemaining = 0;
    target.reset();
    random_.seed(config.seed + static_cast<unsigned>(stats.runs));
    status = run ? Status::Running : Status::Stopped;
    message = run ? "Simulation started" : "Ready";
    fruit.reset();
    spawnFruit();
    refreshPath();
}
void Simulation::start() {
    if (status == Status::GameOver || status == Status::Victory)
        reset(true);
    else {
        status = Status::Running;
        message = "Simulation started";
    }
}
void Simulation::stop() {
    status = Status::Stopped;
    pending_.reset();
    message = "Simulation stopped";
}
void Simulation::pause() {
    if (status == Status::Running) {
        status = Status::Paused;
        message = "Paused";
    } else if (status == Status::Paused) {
        status = Status::Running;
        message = "Resumed";
    }
}
void Simulation::requestDirection(Cell next) {
    if (status != Status::Running && status != Status::Paused)
        return;
    if (aiControlled())
        return;
    if (std::abs(next.x) + std::abs(next.y) != 1 || pending_)
        return;
    if (body.size() > 1 && next.x == -direction.x && next.y == -direction.y)
        return;
    pending_ = next;
}
bool Simulation::legal(Cell next) const {
    if (body.empty() || !grid.walkable(next))
        return false;
    const Cell delta{next.x - body.front().x, next.y - body.front().y};
    if (std::abs(delta.x) + std::abs(delta.y) != 1)
        return false;
    if (body.size() > 1 && delta.x == -direction.x && delta.y == -direction.y)
        return false;
    const bool growing = (fruit && next == *fruit) || (powerUp && next == *powerUp);
    for (std::size_t i = 0; i < body.size(); ++i)
        if (body[i] == next && (growing || i + 1 < body.size()))
            return false;
    return true;
}
bool Simulation::spawnFruit() {
    fruit.reset();
    if (body.empty())
        return false;
    auto cells = reachable(grid, body.front(), body, false);
    cells.erase(std::remove_if(cells.begin(), cells.end(),
                               [&](Cell p) {
                                   return std::find(body.begin(), body.end(), p) != body.end() ||
                                          (powerUp && p == *powerUp);
                               }),
                cells.end());
    if (cells.empty()) {
        bool any = false;
        for (int y = 0; y < grid.height; ++y)
            for (int x = 0; x < grid.width; ++x)
                if (grid.walkable({x, y}) && std::find(body.begin(), body.end(), Cell{x, y}) == body.end())
                    any = true;
        if (!any) {
            status = Status::Victory;
            message = "Board complete";
            ++stats.runs;
            return false;
        }
        for (int y = 0; y < grid.height; ++y)
            for (int x = 0; x < grid.width; ++x)
                if (grid.walkable({x, y}) && std::find(body.begin(), body.end(), Cell{x, y}) == body.end() &&
                    !(powerUp && Cell{x, y} == *powerUp))
                    cells.push_back({x, y});
        if (cells.empty())
            return false;
    }
    fruit = cells[random_() % cells.size()];
    return true;
}
bool Simulation::powerUpActive() const {
    return powerUpRemaining > 0;
}
bool Simulation::aiControlled() const {
    return automatic || powerUpActive();
}
Algorithm Simulation::activeAlgorithm() const {
    return !automatic && powerUpActive() ? Algorithm::Dijkstra : algorithm;
}
void Simulation::elapse(double seconds) {
    if (status != Status::Running || !powerUpActive() || !(seconds > 0))
        return;
    powerUpRemaining -= seconds;
    if (powerUpRemaining <= 0) {
        powerUpRemaining = 0;
        pending_.reset();
        message = automatic ? "Power-up expired" : "AI power-up expired: player control";
    }
}
bool Simulation::spawnPowerUp() {
    powerUp.reset();
    if (body.empty())
        return false;
    auto cells = reachable(grid, body.front(), body, false);
    cells.erase(std::remove_if(cells.begin(), cells.end(),
                               [&](Cell p) {
                                   return std::find(body.begin(), body.end(), p) != body.end() ||
                                          (fruit && p == *fruit);
                               }),
                cells.end());
    if (cells.empty())
        return false;
    powerUp = cells[random_() % cells.size()];
    return true;
}
std::vector<Cell> Simulation::obstacles() const {
    return body.size() > 1 ? std::vector<Cell>(body.begin() + 1, body.end()) : std::vector<Cell>{};
}
std::optional<Cell> Simulation::reverseCell() const {
    if (body.empty())
        return std::nullopt;
    return body.front() + Cell{-direction.x, -direction.y};
}
SearchResult Simulation::plan(Algorithm value, Cell goal) const {
    return search(grid, body.front(), goal, value, obstacles(), reverseCell());
}
void Simulation::refreshPath() {
    const Algorithm active = activeAlgorithm();
    target.reset();
    if (body.empty() || (!fruit && !powerUp)) {
        route = {};
        route.algorithm = active;
        route.failure = "No fruit target";
        return;
    }
    // cheapest route wins; ties go to fewer moves, then the regular fruit
    std::optional<SearchResult> best;
    std::optional<Cell> bestGoal;
    for (const auto &goal : {fruit, powerUp}) {
        if (!goal)
            continue;
        SearchResult candidate = plan(active, *goal);
        ++stats.searches;
        stats.searchMicroseconds += candidate.microseconds;
        auto key = [&](const SearchResult &r) {
            return active == Algorithm::BFS ? std::make_pair(r.length, r.cost) : std::make_pair(r.cost, r.length);
        };
        if (!best || (candidate.found && (!best->found || key(candidate) < key(*best)))) {
            best = std::move(candidate);
            bestGoal = goal;
        }
    }
    route = std::move(*best);
    target = route.found ? bestGoal : (fruit ? fruit : powerUp);
}
std::array<SearchResult, 3> Simulation::compareAlgorithms() const {
    std::array<SearchResult, 3> results{};
    for (int i = 0; i < 3; ++i) {
        results[i].algorithm = static_cast<Algorithm>(i);
        if (body.empty() || !target)
            results[i].failure = "No fruit target";
        else
            results[i] = plan(static_cast<Algorithm>(i), *target);
    }
    return results;
}
Cell Simulation::chooseMove() {
    if (body.empty())
        return {};
    const Cell head = body.front();
    std::optional<Cell> preferred;
    if (route.found && route.path.size() > 1)
        preferred = route.path[1];
    Cell best = head;
    double bestValue = -std::numeric_limits<double>::infinity();
    for (Cell delta : directions) {
        const Cell next = head + delta;
        if (!legal(next))
            continue;
        const bool eating = (fruit && next == *fruit) || (powerUp && next == *powerUp);
        auto future = body;
        future.push_front(next);
        if (!eating)
            future.pop_back();
        const auto space = reachable(grid, next, future, true);
        const bool tailConnected = std::find(space.begin(), space.end(), future.back()) != space.end();
        const bool enoughSpace = space.size() >= future.size();
        double value = static_cast<double>(space.size());
        if (tailConnected)
            value += grid.costs.size() * 2.0;
        if (enoughSpace)
            value += grid.costs.size() * 2.0;
        if (preferred && next == *preferred && (tailConnected || enoughSpace))
            value += grid.costs.size() * 5.0;
        if (eating && !tailConnected && !enoughSpace)
            value -= grid.costs.size() * 4.0;
        if (value > bestValue) {
            bestValue = value;
            best = next;
        }
    }
    return best;
}
void Simulation::tick(bool singleStep) {
    if (status == Status::GameOver || status == Status::Victory) {
        if (autoRestart && !singleStep)
            reset(true);
        return;
    }
    if (status != Status::Running && !(singleStep && status == Status::Paused))
        return;
    if (body.empty()) {
        status = Status::GameOver;
        message = "Invalid empty snake";
        ++stats.runs;
        return;
    }
    Cell next;
    if (automatic) {
        refreshPath();
        next = chooseMove();
    } else if (powerUpActive()) {
        // replan and take only the first step. no route: take the move with the most free space
        refreshPath();
        next = route.found && route.path.size() > 1 && legal(route.path[1]) ? route.path[1] : chooseMove();
    } else {
        if (pending_)
            direction = *pending_;
        next = body.front() + direction;
    }
    pending_.reset();
    if (!legal(next)) {
        status = Status::GameOver;
        powerUpRemaining = 0;
        message = automatic ? "No legal movement remains" : "Collision";
        ++stats.runs;
        return;
    }
    direction = {next.x - body.front().x, next.y - body.front().y};
    const bool eatingFruit = fruit && next == *fruit;
    const bool eatingPowerUp = powerUp && next == *powerUp;
    body.push_front(next);
    if (eatingFruit || eatingPowerUp) {
        ++score;
        ++stats.fruits;
        stats.highScore = std::max(stats.highScore, score);
        if (eatingPowerUp) {
            powerUp.reset();
            powerUpRemaining = powerUpDuration;
            message = "AI power-up: AI in control";
        }
        if (eatingFruit) {
            ++regularEaten;
            spawnFruit();
            if (!automatic && !powerUp && powerUpEvery > 0 && regularEaten % powerUpEvery == 0)
                spawnPowerUp();
        }
    } else
        body.pop_back();
    ++stats.ticks;
    refreshPath();
}
} // namespace snake
