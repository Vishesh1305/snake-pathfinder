#include "App/Resources.h"
#include <string>
namespace snake {
Resources::Resources(const std::filesystem::path &root) {
    auto file = [&](const char *path) { return (root / path).string(); };
    if (FileExists(file("Sprites/atlas.png").c_str()))
        atlas = LoadTexture(file("Sprites/atlas.png").c_str());
    if (FileExists(file("UI/menu.png").c_str()))
        artwork = LoadTexture(file("UI/menu.png").c_str());
    if (FileExists(file("Fonts/arcade.ttf").c_str())) {
        font = LoadFontEx(file("Fonts/arcade.ttf").c_str(), 48, nullptr, 0);
        customFont_ = font.texture.id != 0;
    }
    if (!customFont_)
        font = GetFontDefault();
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    if (atlas.id)
        SetTextureFilter(atlas, TEXTURE_FILTER_POINT);
    InitAudioDevice();
    audioReady_ = IsAudioDeviceReady();
    if (!audioReady_)
        return;
    const char *tracks[]{"Audio/Music/menu.wav", "Audio/Music/gameplay.wav", "Audio/Music/simulation.wav"};
    const char *effects[]{"Audio/SFX/eat.wav",  "Audio/SFX/click.wav", "Audio/SFX/start.wav",
                          "Audio/SFX/stop.wav", "Audio/SFX/lose.wav",  "Audio/SFX/win.wav"};
    for (int i = 0; i < 3; ++i)
        if (FileExists(file(tracks[i]).c_str())) {
            music_[i] = LoadMusicStream(file(tracks[i]).c_str());
            music_[i].looping = true;
        }
    for (int i = 0; i < 6; ++i)
        if (FileExists(file(effects[i]).c_str()))
            sounds_[i] = LoadSound(file(effects[i]).c_str());
}
Resources::~Resources() {
    if (audioReady_) {
        for (auto &value : music_)
            if (value.ctxData)
                UnloadMusicStream(value);
        for (auto &value : sounds_)
            if (value.frameCount)
                UnloadSound(value);
        CloseAudioDevice();
    }
    if (atlas.id)
        UnloadTexture(atlas);
    if (artwork.id)
        UnloadTexture(artwork);
    if (customFont_)
        UnloadFont(font);
}
void Resources::audio(int track, float master, float musicVolume, float effectVolume) {
    if (!audioReady_)
        return;
    SetMasterVolume(master);
    effectVolume_ = effectVolume;
    if (track != track_) {
        if (track_ >= 0 && music_[track_].ctxData)
            StopMusicStream(music_[track_]);
        track_ = track;
        if (music_[track_].ctxData)
            PlayMusicStream(music_[track_]);
    }
    if (music_[track_].ctxData) {
        SetMusicVolume(music_[track_], musicVolume);
        UpdateMusicStream(music_[track_]);
    }
}
void Resources::sound(int index) {
    if (!audioReady_ || index < 0 || index >= 6 || GetTime() - lastSound_ < .045)
        return;
    if (sounds_[index].frameCount) {
        SetSoundVolume(sounds_[index], effectVolume_);
        PlaySound(sounds_[index]);
        lastSound_ = GetTime();
    }
}
} // namespace snake
