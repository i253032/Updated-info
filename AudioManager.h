#pragma once

#include "raylib.h"
#include <string>

enum SoundEffectId
{
    SFX_CLICK = 0,
    SFX_LEVEL_END = 1,
    SFX_COUNT = 2
};

enum MusicTrackId
{
    MUSIC_SELECTION = 0,
    MUSIC_ACT_01 = 1,
    MUSIC_ACT_02 = 2,
    MUSIC_ACT_03 = 3,
    MUSIC_ACT_04 = 4,
    MUSIC_ACT_05 = 5,
    MUSIC_COUNT = 6
};

class AudioManager
{
private:
    Sound* soundEffects;
    bool* soundLoaded;
    int soundCapacity;

    Music* musicTracks;
    bool* musicLoaded;
    int musicCapacity;
    int activeMusicIndex;

    float masterVolume;
    float sfxVolume;
    float musicVolume;
    bool muted;
    bool deviceReady;
    bool ownsDevice;

    AudioManager(const AudioManager& other);
    AudioManager& operator=(const AudioManager& other);

    std::string resolveSoundDirectory() const;
    void applyVolumes();

public:
    AudioManager();
    ~AudioManager();

    void initialize();
    void shutdown();
    void update();

    void loadAllAssets();
    void playSfx(SoundEffectId id);
    void playClick();
    void playLevelEnd();

    void playMusic(MusicTrackId id);
    void playSelectionMusic();
    void playActMusic(int actNumber);
    void stopMusic();

    void setMasterVolume(float volume);
    void setSfxVolume(float volume);
    void setMusicVolume(float volume);
    void setMuted(bool isMuted);

    float getMasterVolume() const;
    float getSfxVolume() const;
    float getMusicVolume() const;
    bool isMuted() const;
};