#include "AudioManager.h"

AudioManager::AudioManager()
{
    soundCapacity = SFX_COUNT;
    musicCapacity = MUSIC_COUNT;

    soundEffects = new Sound[soundCapacity];
    soundLoaded = new bool[soundCapacity];

    musicTracks = new Music[musicCapacity];
    musicLoaded = new bool[musicCapacity];

    for (int i = 0; i < soundCapacity; i++)
    {
        soundLoaded[i] = false;
    }

    for (int i = 0; i < musicCapacity; i++)
    {
        musicLoaded[i] = false;
    }

    activeMusicIndex = -1;
    masterVolume = 1.0f;
    sfxVolume = 0.85f;
    musicVolume = 0.60f;
    muted = false;
    deviceReady = false;
    ownsDevice = false;
}

AudioManager::~AudioManager()
{
    shutdown();

    delete[] soundEffects;
    soundEffects = nullptr;

    delete[] soundLoaded;
    soundLoaded = nullptr;

    delete[] musicTracks;
    musicTracks = nullptr;

    delete[] musicLoaded;
    musicLoaded = nullptr;
}

std::string AudioManager::resolveSoundDirectory() const
{
    const char* candidates[4] =
    {
        "assets/sounds/",
        "../assets/sounds/",
        "../../assets/sounds/",
        "../../../assets/sounds/"
    };

    for (int i = 0; i < 4; i++)
    {
        std::string probe = std::string(candidates[i]) + "Click.wav";
        if (FileExists(probe.c_str()))
        {
            return std::string(candidates[i]);
        }
    }

    const char* appDir = GetApplicationDirectory();
    if (appDir != nullptr)
    {
        std::string baseDir(appDir);
        for (int i = 0; i < 4; i++)
        {
            std::string candidateDir = baseDir + candidates[i];
            std::string probe = candidateDir + "Click.wav";
            if (FileExists(probe.c_str()))
            {
                return candidateDir;
            }
        }
    }

    return "assets/sounds/";
}

void AudioManager::initialize()
{
    if (!IsAudioDeviceReady())
    {
        InitAudioDevice();
        ownsDevice = IsAudioDeviceReady();
    }

    deviceReady = IsAudioDeviceReady();

    if (deviceReady)
    {
        loadAllAssets();
        applyVolumes();
    }
}

void AudioManager::shutdown()
{
    if (!deviceReady)
    {
        return;
    }

    stopMusic();

    for (int i = 0; i < soundCapacity; i++)
    {
        if (soundLoaded[i])
        {
            UnloadSound(soundEffects[i]);
            soundLoaded[i] = false;
        }
    }

    for (int i = 0; i < musicCapacity; i++)
    {
        if (musicLoaded[i])
        {
            UnloadMusicStream(musicTracks[i]);
            musicLoaded[i] = false;
        }
    }

    if (ownsDevice && IsAudioDeviceReady())
    {
        CloseAudioDevice();
    }

    ownsDevice = false;
    deviceReady = false;
}

void AudioManager::loadAllAssets()
{
    if (!deviceReady)
    {
        return;
    }

    std::string soundDir = resolveSoundDirectory();

    std::string sfxPaths[SFX_COUNT];
    sfxPaths[SFX_CLICK] = soundDir + "Click.wav";
    sfxPaths[SFX_LEVEL_END] = soundDir + "level_end.ogg";

    for (int i = 0; i < soundCapacity; i++)
    {
        if (FileExists(sfxPaths[i].c_str()))
        {
            TraceLog(LOG_INFO, "AUDIO MANAGER: Loading SFX %s", sfxPaths[i].c_str());
            soundEffects[i] = LoadSound(sfxPaths[i].c_str());
            soundLoaded[i] = (soundEffects[i].frameCount > 0);
        }
    }

    std::string musicPaths[MUSIC_COUNT];
    musicPaths[MUSIC_SELECTION] = soundDir + "Selection.mp3";
    musicPaths[MUSIC_ACT_01] = soundDir + "Act01.mp3";
    musicPaths[MUSIC_ACT_02] = soundDir + "act02.mp3";
    musicPaths[MUSIC_ACT_03] = soundDir + "Act03.mp3";
    musicPaths[MUSIC_ACT_04] = soundDir + "Act04.mp3";
    musicPaths[MUSIC_ACT_05] = soundDir + "Act05.mp3";

    for (int i = 0; i < musicCapacity; i++)
    {
        if (FileExists(musicPaths[i].c_str()))
        {
            TraceLog(LOG_INFO, "AUDIO MANAGER: Loading Music %s", musicPaths[i].c_str());
            musicTracks[i] = LoadMusicStream(musicPaths[i].c_str());
            if (musicTracks[i].ctxData != nullptr && musicTracks[i].frameCount > 0)
            {
                musicTracks[i].looping = true;
                musicLoaded[i] = true;
            }
            else
            {
                TraceLog(LOG_WARNING, "AUDIO MANAGER: Invalid music stream %s", musicPaths[i].c_str());
            }
        }
    }
}

void AudioManager::update()
{
    if (!deviceReady)
    {
        return;
    }

    if (activeMusicIndex >= 0 && activeMusicIndex < musicCapacity)
    {
        if (musicLoaded[activeMusicIndex])
        {
            UpdateMusicStream(musicTracks[activeMusicIndex]);
        }
    }
}

void AudioManager::playSfx(SoundEffectId id)
{
    if (!deviceReady || muted)
    {
        return;
    }

    int index = static_cast<int>(id);
    if (index >= 0 && index < soundCapacity && soundLoaded[index])
    {
        PlaySound(soundEffects[index]);
    }
}

void AudioManager::playClick()
{
    playSfx(SFX_CLICK);
}

void AudioManager::playLevelEnd()
{
    playSfx(SFX_LEVEL_END);
}

void AudioManager::playMusic(MusicTrackId id)
{
    if (!deviceReady)
    {
        return;
    }

    int index = static_cast<int>(id);
    if (index < 0 || index >= musicCapacity || !musicLoaded[index])
    {
        return;
    }

    if (activeMusicIndex == index && IsMusicStreamPlaying(musicTracks[index]))
    {
        return;
    }

    stopMusic();
    activeMusicIndex = index;
    PlayMusicStream(musicTracks[activeMusicIndex]);
    applyVolumes();
}

void AudioManager::playSelectionMusic()
{
    playMusic(MUSIC_SELECTION);
}

void AudioManager::playActMusic(int actNumber)
{
    MusicTrackId targetTrack = MUSIC_ACT_01;

    if (actNumber == 1)
    {
        targetTrack = MUSIC_ACT_01;
    }
    else if (actNumber == 2)
    {
        targetTrack = MUSIC_ACT_02;
    }
    else if (actNumber == 3)
    {
        targetTrack = musicLoaded[MUSIC_ACT_03] ? MUSIC_ACT_03 : MUSIC_ACT_02;
    }
    else if (actNumber == 4)
    {
        targetTrack = musicLoaded[MUSIC_ACT_04] ? MUSIC_ACT_04 : MUSIC_ACT_02;
    }
    else if (actNumber >= 5)
    {
        targetTrack = musicLoaded[MUSIC_ACT_05] ? MUSIC_ACT_05 : MUSIC_ACT_02;
    }

    playMusic(targetTrack);
}

void AudioManager::stopMusic()
{
    if (!deviceReady)
    {
        return;
    }

    if (activeMusicIndex >= 0 && activeMusicIndex < musicCapacity)
    {
        if (musicLoaded[activeMusicIndex])
        {
            StopMusicStream(musicTracks[activeMusicIndex]);
        }
    }
    activeMusicIndex = -1;
}

void AudioManager::applyVolumes()
{
    if (!deviceReady)
    {
        return;
    }

    float effectiveMaster = muted ? 0.0f : masterVolume;
    SetMasterVolume(effectiveMaster);

    for (int i = 0; i < soundCapacity; i++)
    {
        if (soundLoaded[i])
        {
            SetSoundVolume(soundEffects[i], sfxVolume);
        }
    }

    for (int i = 0; i < musicCapacity; i++)
    {
        if (musicLoaded[i])
        {
            SetMusicVolume(musicTracks[i], musicVolume);
        }
    }
}

void AudioManager::setMasterVolume(float volume)
{
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }
    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    masterVolume = volume;
    applyVolumes();
}

void AudioManager::setSfxVolume(float volume)
{
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }
    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    sfxVolume = volume;
    applyVolumes();
}

void AudioManager::setMusicVolume(float volume)
{
    if (volume < 0.0f)
    {
        volume = 0.0f;
    }
    if (volume > 1.0f)
    {
        volume = 1.0f;
    }
    musicVolume = volume;
    applyVolumes();
}

void AudioManager::setMuted(bool isMuted)
{
    muted = isMuted;
    applyVolumes();
}

float AudioManager::getMasterVolume() const
{
    return masterVolume;
}

float AudioManager::getSfxVolume() const
{
    return sfxVolume;
}

float AudioManager::getMusicVolume() const
{
    return musicVolume;
}

bool AudioManager::isMuted() const
{
    return muted;
}