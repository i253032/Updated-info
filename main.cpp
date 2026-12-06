#include "raylib.h"
#include "Theme.h"
#include "MainMenu.h"
#include "CampaignSelect.h"
#include "CampaignMap.h"
#include "MissionSelect.h"
#include "MissionBriefing.h"
#include "MissionScreen.h"
#include "LevelManager.h"
#include "Settngs.h"
#include "AudioManager.h"
#include "FontManager.h"
#include <ctime>
#include <string>

int main()
{
    const int screenMenu = 0;
    const int screenCampaign = 1;
    const int screenMap = 2;
    const int screenSettings = 3;
    const int screenSelect = 4;
    const int screenMissionSelect = 5;
    const int screenBriefing = 6;

    InitWindow(Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT, "Vault Heist: The Escape Network");
    SetExitKey(KEY_NULL);
    SetTargetFPS(Theme::TARGET_FPS);

    RenderTexture2D gameTarget = LoadRenderTexture(Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT);
    SetTextureFilter(gameTarget.texture, TEXTURE_FILTER_BILINEAR);

    {
        MainMenu menu;
        CampaignSelect campaignSelect;
        CampaignMap campaignMap;
        MissionSelect missionSelect;
        MissionBriefing missionBriefing;
        MissionScreen missionScreen;
        LevelManager levelManager;
        SettingsScreen settings;
        AudioManager audio;
        FontManager levelFont;

        settings.applySaved();
        audio.initialize();
        audio.playSelectionMusic();

        levelFont.loadFromAssets("", 64);
        missionScreen.setFontManager(&levelFont);

        std::string levelsPath = "";
        const char* workingDirectory = GetWorkingDirectory();
        const char* applicationDirectory = GetApplicationDirectory();

        const char* candidates[4] =
        {
            "data/levels.json",
            "../data/levels.json",
            "../../data/levels.json",
            "../../../data/levels.json"
        };

        bool levelDataReady = false;
        bool currentLevelMarkedComplete = false;
        bool currentLevelFailureHandled = false;

        for (int i = 0; i < 4 && !levelDataReady; ++i)
        {
            if (FileExists(candidates[i]))
            {
                levelsPath = candidates[i];
                levelDataReady = levelManager.LoadFromFile(levelsPath.c_str());
            }
        }

        if (!levelDataReady && applicationDirectory != nullptr)
        {
            std::string appBase(applicationDirectory);
            for (int i = 0; i < 4 && !levelDataReady; ++i)
            {
                std::string candidatePath = appBase + candidates[i];
                if (FileExists(candidatePath.c_str()))
                {
                    levelsPath = candidatePath;
                    levelDataReady = levelManager.LoadFromFile(levelsPath.c_str());
                }
            }
        }

        TraceLog(LOG_INFO, "LEVEL JSON PATH: %s",
            !levelsPath.empty() ? levelsPath.c_str() : "NOT FOUND");
        TraceLog(LOG_INFO, "LEVEL DATA READY: %s",
            levelDataReady ? "YES" : "NO");
        TraceLog(LOG_INFO, "WORKING DIRECTORY: %s",
            workingDirectory != nullptr ? workingDirectory : "UNKNOWN");
        TraceLog(LOG_INFO, "APPLICATION DIRECTORY: %s",
            applicationDirectory != nullptr ? applicationDirectory : "UNKNOWN");

        if (levelDataReady)
        {
            for (int actIndex = 0; actIndex < 5; ++actIndex)
            {
                TraceLog(LOG_INFO, "ACT %d LEVEL COUNT: %d",
                    actIndex + 1,
                    levelManager.GetLevelCountInAct(actIndex));
            }
        }
        else
        {
            TraceLog(LOG_ERROR,
                "Could not load data/levels.json. Check that the data folder is copied beside the project or executable.");
        }

        if (levelDataReady)
        {
            if (!levelManager.LoadProgress())
            {
                levelManager.ResetProgress();
            }
        }
        campaignMap.setLevelManager(levelDataReady ? &levelManager : nullptr);

        int currentScreen = screenMenu;
        int chosenAct = 0;
        int chosenLevel = 0;
        bool running = true;

        while (running && !WindowShouldClose())
        {
            float deltaTime = GetFrameTime();
            audio.update();

            float windowW = static_cast<float>(GetScreenWidth());
            float windowH = static_cast<float>(GetScreenHeight());
            float fitX = windowW / static_cast<float>(Theme::WINDOW_WIDTH);
            float fitY = windowH / static_cast<float>(Theme::WINDOW_HEIGHT);
            float fit = fitX;

            if (fitY < fit)
            {
                fit = fitY;
            }

            float drawW = static_cast<float>(Theme::WINDOW_WIDTH) * fit;
            float drawH = static_cast<float>(Theme::WINDOW_HEIGHT) * fit;
            float drawX = (windowW - drawW) / 2.0f;
            float drawY = (windowH - drawH) / 2.0f;

            SetMouseOffset(-static_cast<int>(drawX), -static_cast<int>(drawY));
            SetMouseScale(1.0f / fit, 1.0f / fit);

            bool takeScreenshot = false;

            if (!settings.isCapturingKey())
            {
                if (IsKeyPressed(settings.getKeyFullscreen()))
                {
                    settings.toggleFullscreenHotkey();
                }

                if (IsKeyPressed(settings.getKeyShowFps()))
                {
                    settings.toggleShowFpsHotkey();
                }

                if (IsKeyPressed(settings.getKeyScreenshot()))
                {
                    takeScreenshot = true;
                }
            }

            if (currentScreen == screenMenu)
            {
                int action = menu.update(deltaTime);

                if (action == MainMenu::ACTION_START)
                {
                    audio.playClick();
                    campaignSelect.reset();
                    currentScreen = screenSelect;
                }

                if (action == MainMenu::ACTION_MAP)
                {
                    audio.playClick();
                    campaignMap.setLevelManager(levelDataReady ? &levelManager : nullptr);
                    campaignMap.reset();
                    currentScreen = screenMap;
                }

                if (action == MainMenu::ACTION_SETTINGS)
                {
                    audio.playClick();
                    settings.reset();
                    currentScreen = screenSettings;
                }

                if (action == MainMenu::ACTION_EXIT)
                {
                    audio.playClick();
                    running = false;
                }
            }
            else
            {
                if (currentScreen == screenSelect)
                {
                    int selectAction = campaignSelect.update(deltaTime);

                    if (selectAction == CampaignSelect::ACTION_BACK)
                    {
                        audio.playClick();
                        menu.reset();
                        currentScreen = screenMenu;
                    }

                    if (selectAction == CampaignSelect::ACTION_NEW_GAME)
                    {
                        audio.playClick();
                        chosenAct = 0;
                        chosenLevel = 0;
                        currentLevelMarkedComplete = false;
                        currentLevelFailureHandled = false;
                        if (levelDataReady)
                        {
                            levelManager.ResetProgress();
                            levelManager.SetLastPlayed(1, 1);
                            levelManager.SaveProgress();
                        }
                        campaignMap.setLevelManager(levelDataReady ? &levelManager : nullptr);
                        campaignMap.reset();
                        currentScreen = screenMap;
                    }

                    if (selectAction == CampaignSelect::ACTION_CONTINUE)
                    {
                        audio.playClick();
                        if (levelDataReady)
                        {
                            if (levelManager.HasSavedProgress())
                            {
                                chosenAct = levelManager.GetLastPlayedAct();
                                chosenLevel = levelManager.GetLastPlayedLevel();
                            }
                            else
                            {
                                levelManager.ResetProgress();
                                levelManager.SetLastPlayed(1, 1);
                                levelManager.SaveProgress();
                                chosenAct = 1;
                                chosenLevel = 1;
                            }
                            currentLevelMarkedComplete = false;
                            currentLevelFailureHandled = false;
                            campaignMap.setLevelManager(&levelManager);
                            missionBriefing.open(chosenAct, chosenLevel, &levelManager);
                            currentScreen = screenBriefing;
                        }
                    }
                }
                else if (currentScreen == screenMap)
                {
                    int mapAction = campaignMap.update(deltaTime);

                    if (mapAction == CampaignMap::ACTION_BACK)
                    {
                        audio.playClick();
                        menu.reset();
                        currentScreen = screenMenu;
                    }

                    if (mapAction == CampaignMap::ACTION_SELECT)
                    {
                        audio.playClick();
                        chosenAct = campaignMap.getSelectedAct();
                        missionSelect.open(chosenAct, levelDataReady ? &levelManager : nullptr);
                        currentScreen = screenMissionSelect;
                    }
                }
                else if (currentScreen == screenMissionSelect)
                {
                    int missionAction = missionSelect.update(deltaTime);

                    if (missionAction == MissionSelect::ACTION_BACK)
                    {
                        audio.playClick();
                        campaignMap.setLevelManager(levelDataReady ? &levelManager : nullptr);
                        currentScreen = screenMap;
                    }

                    if (missionAction == MissionSelect::ACTION_PLAY)
                    {
                        audio.playClick();
                        chosenLevel = missionSelect.getSelectedLevel();
                        missionBriefing.open(chosenAct, chosenLevel, levelDataReady ? &levelManager : nullptr);
                        currentScreen = screenBriefing;
                    }
                }
                else if (currentScreen == screenBriefing)
                {
                    int briefingAction = missionBriefing.update(deltaTime);

                    if (briefingAction == MissionBriefing::ACTION_BACK)
                    {
                        audio.playClick();
                        missionSelect.open(chosenAct, levelDataReady ? &levelManager : nullptr);
                        currentScreen = screenMissionSelect;
                    }

                    if (briefingAction == MissionBriefing::ACTION_BEGIN)
                    {
                        audio.playClick();
                        if (levelDataReady)
                        {
                            levelManager.SetLastPlayed(chosenAct, chosenLevel);
                            levelManager.SaveProgress();
                        }
                        currentLevelMarkedComplete = false;
                        currentLevelFailureHandled = false;
                        missionScreen.open(chosenAct, chosenLevel, levelDataReady ? &levelManager : nullptr);
                        audio.playActMusic(chosenAct);
                        currentScreen = screenCampaign;
                    }
                }
                else if (currentScreen == screenSettings)
                {
                    int settingsAction = settings.update(deltaTime);

                    if (settingsAction == SettingsScreen::ACTION_BACK)
                    {
                        audio.playClick();
                        menu.reset();
                        currentScreen = screenMenu;
                    }
                }
                else if (currentScreen == screenCampaign)
                {
                    int missionScreenAction = missionScreen.update(deltaTime);

                    if (!missionScreen.isMissionPassed() && !missionScreen.isMissionFailed())
                    {
                        currentLevelMarkedComplete = false;
                        currentLevelFailureHandled = false;
                    }

                    if (missionScreen.isMissionPassed() && !currentLevelMarkedComplete && levelDataReady)
                    {
                        int earnedStars = missionScreen.getEarnedStars();
                        if (earnedStars < 1)
                        {
                            earnedStars = 1;
                        }
                        if (earnedStars > 3)
                        {
                            earnedStars = 3;
                        }

                        levelManager.SetLevelCompleted(chosenAct - 1, chosenLevel - 1, earnedStars);
                        if (chosenLevel < 2)
                        {
                            levelManager.SetLastPlayed(chosenAct, chosenLevel + 1);
                        }
                        else if (chosenAct < 5)
                        {
                            levelManager.SetLastPlayed(chosenAct + 1, 1);
                        }
                        else
                        {
                            levelManager.SetLastPlayed(chosenAct, chosenLevel);
                        }
                        levelManager.SaveProgress();
                        currentLevelMarkedComplete = true;

                        audio.stopMusic();
                        audio.playLevelEnd();
                    }
                    else if (missionScreen.isMissionFailed() && !currentLevelFailureHandled)
                    {
                        currentLevelFailureHandled = true;
                        audio.stopMusic();
                    }

                    if (missionScreenAction == MissionScreen::ACTION_BACK)
                    {
                        audio.playClick();
                        if (levelDataReady)
                        {
                            levelManager.SaveProgress();
                        }
                        audio.playSelectionMusic();
                        missionBriefing.open(chosenAct, chosenLevel, levelDataReady ? &levelManager : nullptr);
                        currentScreen = screenBriefing;
                    }
                    else if (missionScreenAction == MissionScreen::ACTION_NEXT && missionScreen.isMissionPassed())
                    {
                        audio.playClick();
                        audio.playSelectionMusic();
                        currentLevelMarkedComplete = false;
                        currentLevelFailureHandled = false;
                        if (chosenLevel < 2)
                        {
                            chosenLevel++;
                            if (levelDataReady)
                            {
                                levelManager.SetLastPlayed(chosenAct, chosenLevel);
                                levelManager.SaveProgress();
                            }
                            missionBriefing.open(chosenAct, chosenLevel, levelDataReady ? &levelManager : nullptr);
                            currentScreen = screenBriefing;
                        }
                        else if (chosenAct < 5)
                        {
                            chosenAct++;
                            chosenLevel = 1;
                            if (levelDataReady)
                            {
                                levelManager.SetLastPlayed(chosenAct, chosenLevel);
                                levelManager.SaveProgress();
                            }
                            missionBriefing.open(chosenAct, chosenLevel, levelDataReady ? &levelManager : nullptr);
                            currentScreen = screenBriefing;
                        }
                        else
                        {
                            if (levelDataReady)
                            {
                                levelManager.SaveProgress();
                            }
                            campaignMap.setLevelManager(levelDataReady ? &levelManager : nullptr);
                            campaignMap.reset();
                            currentScreen = screenMap;
                        }
                    }
                }
                else
                {
                    if (IsKeyPressed(KEY_ESCAPE))
                    {
                        if (currentScreen == screenCampaign && chosenAct > 0 && chosenLevel > 0)
                        {
                            audio.playSelectionMusic();
                            currentScreen = screenBriefing;
                        }
                        else
                        {
                            audio.playSelectionMusic();
                            menu.reset();
                            currentScreen = screenMenu;
                        }
                    }
                }
            }

            BeginTextureMode(gameTarget);
            ClearBackground(Theme::background());

            if (currentScreen == screenMenu)
            {
                menu.draw();
            }
            else
            {
                if (currentScreen == screenSelect)
                {
                    campaignSelect.draw();
                }
                else if (currentScreen == screenMap)
                {
                    campaignMap.draw();
                }
                else if (currentScreen == screenMissionSelect)
                {
                    missionSelect.draw();
                }
                else if (currentScreen == screenBriefing)
                {
                    missionBriefing.draw();
                }
                else if (currentScreen == screenSettings)
                {
                    settings.draw();
                }
                else
                {
                    if (currentScreen == screenCampaign)
                    {
                        missionScreen.draw();
                    }
                    else
                    {
                        const char* title = "CAMPAIGN";
                        levelFont.drawText(title, 90, 90, Theme::FONT_SUBTITLE + 6, Theme::gold());
                        levelFont.drawText("Next screen goes here.  ESC: back", 90, 150, Theme::FONT_BODY, Theme::textMuted());
                    }
                }
            }

            EndTextureMode();

            int brightness = settings.getBrightness();
            int shade = 255;

            if (brightness < 100)
            {
                shade = brightness * 255 / 100;
            }

            BeginDrawing();
            ClearBackground(BLACK);

            DrawTexturePro(
                gameTarget.texture,
                Rectangle{ 0.0f, 0.0f, static_cast<float>(Theme::WINDOW_WIDTH), -static_cast<float>(Theme::WINDOW_HEIGHT) },
                Rectangle{ drawX, drawY, drawW, drawH },
                Vector2{ 0.0f, 0.0f },
                0.0f,
                Color{ static_cast<unsigned char>(shade), static_cast<unsigned char>(shade), static_cast<unsigned char>(shade), 255 });

            if (brightness > 100)
            {
                BeginBlendMode(BLEND_ADDITIVE);
                DrawRectangle(static_cast<int>(drawX), static_cast<int>(drawY), static_cast<int>(drawW), static_cast<int>(drawH), Theme::withAlpha(WHITE, static_cast<float>(brightness - 100) / 100.0f * 0.35f));
                EndBlendMode();
            }

            if (settings.isShowFps())
            {
                DrawFPS(10, 10);
            }

            EndDrawing();

            if (takeScreenshot)
            {
                TakeScreenshot(TextFormat("screenshot_%d.png", static_cast<int>(std::time(nullptr))));
            }
        }

        levelFont.unload();
        audio.shutdown();
    }

    UnloadRenderTexture(gameTarget);
    CloseWindow();

    return 0;
}