#pragma once

#include <string>
#include "LevelData.h"

class LevelManager
{
private:
    ActData acts[5];
    int actCount;
    int totalLevelCount;
    bool dataLoaded;
    int lastPlayedAct;
    int lastPlayedLevel;
    bool hasSavedProgress;

    int FindKeyPosition(const char* json, const char* key, int startPosition);
    int FindMatchingCharacter(const char* json, int startPosition, char openChar, char closeChar);
    std::string ReadStringValue(const char* json, int startPosition, int& nextPosition);
    int ReadIntegerValue(const char* json, int startPosition, int& nextPosition);
    float ReadFloatValue(const char* json, int startPosition, int& nextPosition);
    bool ReadBooleanValue(const char* json, int startPosition, int& nextPosition);
    int SkipWhitespace(const char* json, int position);
    bool ParseLevel(const char* json, int objectStart, int objectEnd, int actIndex, int levelIndex);
    bool ParseGraph(const char* json, int graphStart, int graphEnd, LevelGraphData& graph);

public:
    LevelManager();

    bool LoadFromFile(const char* filePath);
    bool LoadFromJsonText(const char* jsonText);

    bool IsLoaded() const;
    int GetActCount() const;
    int GetTotalLevelCount() const;
    int GetLevelCountInAct(int actIndex) const;

    ActData* GetAct(int actIndex);
    LevelData* GetLevel(int actIndex, int levelIndex);

    bool SetLevelUnlocked(int actIndex, int levelIndex, bool unlocked);
    bool SetLevelCompleted(int actIndex, int levelIndex, int stars);

    void ResetProgress();
    bool SaveProgress(const char* filePath = "data/save_progress.json") const;
    bool LoadProgress(const char* filePath = "data/save_progress.json");
    void SetLastPlayed(int actNumber, int levelNumber);
    int GetLastPlayedAct() const;
    int GetLastPlayedLevel() const;
    bool HasSavedProgress() const;
    bool IsActUnlocked(int actIndex) const;
    bool IsLevelUnlocked(int actIndex, int levelIndex) const;
};