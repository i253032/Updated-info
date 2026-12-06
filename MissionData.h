#pragma once

// Level list of every act. Edit this file when you add more levels/acts.
// NOTE: the Mission Select artwork has room for 2 level cards per act.
namespace MissionData
{
    // Show the loaded image file name in the corner of the screen
    // (handy while adding assets). Set to false for the final build.
    const bool SHOW_ASSET_PATH = true;

    // Briefing artwork of every level: one image per level.
    // Change a path here to use any file name you like.
    inline const char* briefingImage(int act, int level)
    {
        static const char* paths[5][2] = {
            { "assets/mission1.1.png", "assets/mission1.2.png" },
            { "assets/Mission2_1.png", "assets/Mission2_2.png" },
            { "assets/Mission3_1.png", "assets/Mission3_2.png" },
            { "assets/Mission4_1.png", "assets/Mission4_2.png" },
            { "assets/Mission5_1.png", "assets/Mission5_2.png" }
        };

        if (act < 1 || act > 5 || level < 1 || level > 2)
        {
            return "assets/Mission_Missing.png";
        }

        return paths[act - 1][level - 1];
    }

    // "Select Level" artwork of every act.
    inline const char* selectImage(int act)
    {
        static const char* paths[5] = {
            "assets/Mission_Selection.png",
            "assets/Mission_Selection_Act2.png",
            "assets/Mission_Selection_Act3.png",
            "assets/Mission_Selection_Act4.png",
            "assets/Mission_Selection_Act5.png"
        };

        if (act < 1 || act > 5)
        {
            return "assets/Mission_Selection_Missing.png";
        }

        return paths[act - 1];
    }

    inline int levelCount(int act)
    {
        (void)act;
        return 2;
    }

    inline const char* actTitle(int act)
    {
        static const char* titles[5] = {
            "ACT I - THE CITY NETWORK",
            "ACT II",
            "ACT III",
            "ACT IV",
            "ACT V"
        };

        if (act < 1 || act > 5)
        {
            return "ACT";
        }

        return titles[act - 1];
    }

    inline const char* levelTitle(int act, int level)
    {
        static const char* titles[5][2] = {
            { "Map the City", "Scout the Districts" },
            { "Level 2.1", "Level 2.2" },
            { "Level 3.1", "Level 3.2" },
            { "Level 4.1", "Level 4.2" },
            { "Level 5.1", "Level 5.2" }
        };

        if (act < 1 || act > 5 || level < 1 || level > 2)
        {
            return "Level";
        }

        return titles[act - 1][level - 1];
    }
}