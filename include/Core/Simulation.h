#pragma once
#include <cstdint>
#include <deque>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace snake {
struct Cell {
    int x{}, y{};
    bool operator==(const Cell &) const = default;
};
inline constexpr Cell directions[]{{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
Cell operator+(Cell a, Cell b);
enum class Algorithm { BFS, DFS, Dijkstra };
enum class Environment { Empty, Obstacles, Maze, Demonstration };
enum class Status { Stopped, Running, Paused, GameOver, Victory };
struct Config {
    int width = 24, height = 20;
    unsigned seed = 42;
    float density = .18f;
    float complexity = .65f;
    Environment environment = Environment::Empty;
    bool weighted = false;
};
struct Grid {
    int width{}, height{};
    std::vector<int> costs;
    bool contains(Cell p) const;
    int index(Cell p) const;
    int cost(Cell p) const;
    bool walkable(Cell p) const;
};
struct SearchResult {
    Algorithm algorithm = Algorithm::BFS;
    bool found = false;
    std::vector<Cell> path, exploration;
    // Frontier state immediately after each expansion, for truthful playback.
    std::vector<std::vector<Cell>> frontiers;
    int visited = 0, length = 0, cost = 0;
    double microseconds = 0;
    std::string failure;
};
SearchResult search(const Grid &grid, Cell start, Cell goal, Algorithm algorithm,
                    const std::vector<Cell> &blocked = {}, std::optional<Cell> forbiddenFirst = std::nullopt);
Grid generateGrid(const Config &config);
struct Statistics {
    int highScore = 0, runs = 0, fruits = 0;
    std::uint64_t ticks = 0, searches = 0;
    double searchMicroseconds = 0, seconds = 0;
};
class Simulation {
  public:
    Config config;
    Grid grid;
    std::deque<Cell> body;
    Cell direction{1, 0};
    std::optional<Cell> fruit;
    Status status = Status::Stopped;
    Algorithm algorithm = Algorithm::BFS;
    bool automatic = true, autoRestart = false;
    int score = 0;
    Statistics stats;
    SearchResult route;
    std::string message;
    explicit Simulation(Config initial = {});
    void reset(bool start = true);
    void start();
    void stop();
    void pause();
    void requestDirection(Cell next);
    void tick(bool singleStep = false);
    void refreshPath();
    bool legal(Cell next) const;
    bool spawnFruit();
    Cell chooseMove();

  private:
    std::mt19937 random_;
    std::optional<Cell> pending_;
};
const char *name(Algorithm value);
const char *name(Status value);
} // namespace snake
