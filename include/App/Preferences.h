#pragma once
#include <filesystem>
namespace snake {
struct Preferences {
    float master = .7f,
    music = .35f,
    effects = .65f,
    speed = 8,
    explorationSpeed = 70;

    int width = 1280,
    height = 840,
    algorithm = 0,
    playback = 1,
    highScore = 0;

    bool path = false,
    exploration = false,
    autoRestart = false,
    mute = false,
    fullscreen = false;

    static std::filesystem::path location();
    void load();
    void save() const;
};
}
