#pragma once
#include "raylib.h"
#include <array>
#include <filesystem>
namespace snake {
class Resources {
  public:
    Texture2D atlas{}, artwork{};
    Font font{}, display{};
    explicit Resources(const std::filesystem::path &root);
    ~Resources();
    Resources(const Resources &) = delete;
    Resources &operator=(const Resources &) = delete;
    void audio(int track, float master, float musicVolume, float effectVolume);
    void sound(int index);

  private:
    bool audioReady_ = false, customFont_ = false, customDisplay_ = false;
    int track_ = -1;
    double lastSound_ = -1;
    float effectVolume_ = .5f;
    std::array<Music, 3> music_{};
    std::array<Sound, 6> sounds_{};
};
} // namespace snake
