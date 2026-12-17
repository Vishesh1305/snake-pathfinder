#include "App/Resources.h"
#include <string>
namespace snake {
Resources::Resources(const std::filesystem::path &root) {
    auto file = [&](const char *path) { return (root / path).string(); };
    if (FileExists(file("Sprites/atlas.png").c_str()))
        atlas = LoadTexture(file("Sprites/atlas.png").c_str());
    if (FileExists(file("UI/menu.png").c_str()))
        artwork = LoadTexture(file("UI/menu.png").c_str());
    auto loadFont = [&](const char *path, Font &target, bool &custom) {
        if (FileExists(file(path).c_str())) {
            // LoadFontEx under-sizes the ExtraBold atlas at 96px and drops glyphs; skyline packing fits
            int bytes = 0;
            unsigned char *data = LoadFileData(file(path).c_str(), &bytes);
            if (data) {
                target = Font{};
                target.baseSize = 96;
                target.glyphCount = 95;
                target.glyphPadding = 4;
                target.glyphs = LoadFontData(data, bytes, target.baseSize, nullptr, 0, FONT_DEFAULT);
                UnloadFileData(data);
            }
            if (target.glyphs) {
                Image sheet = GenImageFontAtlas(target.glyphs, &target.recs, target.glyphCount,
                                                target.baseSize, target.glyphPadding, 1);
                target.texture = LoadTextureFromImage(sheet);
                for (int i = 0; i < target.glyphCount; ++i) {
                    UnloadImage(target.glyphs[i].image);
                    target.glyphs[i].image = ImageFromImage(sheet, target.recs[i]);
                }
                UnloadImage(sheet);
            }
            custom = target.texture.id != 0;
            if (!custom && target.glyphs)
                UnloadFont(target);
        }
        if (custom) {
            GenTextureMipmaps(&target.texture);
            SetTextureFilter(target.texture, TEXTURE_FILTER_TRILINEAR);
        } else
            target = GetFontDefault();
    };
    loadFont("Fonts/Overpass-Regular.ttf", font, customFont_);
    loadFont("Fonts/Overpass-ExtraBold.ttf", display, customDisplay_);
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
    if (customDisplay_)
        UnloadFont(display);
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
