#include "App/Preferences.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace snake {
std::filesystem::path Preferences::location() {
    const char *base = nullptr;
#ifdef _WIN32
    base = std::getenv("APPDATA");
    if (base)
        return std::filesystem::path(base) / "SnakePathfinder" / "settings.ini";
#elif defined(__APPLE__)
    base = std::getenv("HOME");
    if (base)
        return std::filesystem::path(base) / "Library" / "Application Support" / "SnakePathfinder" /
               "settings.ini";
#else
    base = std::getenv("XDG_CONFIG_HOME");
    if (base)
        return std::filesystem::path(base) / "snake-pathfinder" / "settings.ini";
    base = std::getenv("HOME");
    if (base)
        return std::filesystem::path(base) / ".config" / "snake-pathfinder" / "settings.ini";
#endif
    // Without a user profile, remain usable without writing into the installation.
    return {};
}
void Preferences::load() {
    std::ifstream input(location());
    std::string line;
    while (std::getline(input, line)) {
        auto separator = line.find('=');
        if (separator == std::string::npos)
            continue;
        const auto key = line.substr(0, separator);
        std::istringstream value(line.substr(separator + 1));
        float number = 0;
        if (!(value >> number) || !std::isfinite(number))
            continue;
        if (key == "master")
            master = std::clamp(number, 0.f, 1.f);
        else if (key == "music")
            music = std::clamp(number, 0.f, 1.f);
        else if (key == "effects")
            effects = std::clamp(number, 0.f, 1.f);
        else if (key == "speed")
            speed = std::clamp(number, 1.f, 40.f);
        else if (key == "exploration_speed")
            explorationSpeed = std::clamp(number, 1.f, 400.f);
        else if (key == "width")
            width = static_cast<int>(std::clamp(number, 1060.f, 3840.f));
        else if (key == "height")
            height = static_cast<int>(std::clamp(number, 760.f, 2160.f));
        else if (key == "algorithm")
            algorithm = static_cast<int>(std::clamp(number, 0.f, 2.f));
        else if (key == "playback")
            playback = static_cast<int>(std::clamp(number, 0.f, 2.f));
        else if (key == "high_score")
            highScore = static_cast<int>(std::clamp(number, 0.f, 100000000.f));
        else if (key == "path")
            path = number != 0;
        else if (key == "auto_restart")
            autoRestart = number != 0;
        else if (key == "mute")
            mute = number != 0;
        else if (key == "fullscreen")
            fullscreen = number != 0;
    }
    // Exploration animation is an explicit opt-in for this session, never a
    // surprise restored from an older settings file.
    exploration = false;
}
void Preferences::save() const {
    auto file = location();
    if (file.empty())
        return;
    std::error_code error;
    std::filesystem::create_directories(file.parent_path(), error);
    if (error)
        return;
    std::ofstream out(file);
    out << "version=1\nmaster=" << master << "\nmusic=" << music << "\neffects=" << effects
        << "\nspeed=" << speed << "\nexploration_speed=" << explorationSpeed << "\nwidth=" << width
        << "\nheight=" << height << "\nalgorithm=" << algorithm << "\nplayback=" << playback
        << "\nhigh_score=" << highScore << "\npath=" << path << "\nexploration=" << exploration
        << "\nauto_restart=" << autoRestart << "\nmute=" << mute << "\nfullscreen=" << fullscreen << '\n';
}
} // namespace snake
