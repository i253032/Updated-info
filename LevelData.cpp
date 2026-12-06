#include "LevelData.h"
#include "LevelManager.h"

void ClearLevelData(LevelData& data)
{
    data = LevelData();
}

bool LoadLevelData(const char* jsonFilePath, int actNumber, int levelNumber, LevelData& output)
{
    ClearLevelData(output);

    if (jsonFilePath == 0 || actNumber < 1 || actNumber > 5 ||
        levelNumber < 1 || levelNumber > 2)
    {
        return false;
    }

    LevelManager manager;
    if (!manager.LoadFromFile(jsonFilePath))
        return false;

    LevelData* loadedLevel = manager.GetLevel(actNumber - 1, levelNumber - 1);
    if (loadedLevel == 0)
        return false;

    output = *loadedLevel;
    return true;
}