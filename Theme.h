#pragma once

#include "raylib.h"

class Theme
{
public:
    static const int WINDOW_WIDTH = 1280;
    static const int WINDOW_HEIGHT = 720;
    static const int TARGET_FPS = 60;

    static const int FONT_TITLE = 84;
    static const int FONT_SUBTITLE = 30;
    static const int FONT_BUTTON = 28;
    static const int FONT_BODY = 22;
    static const int FONT_SMALL = 18;

    static Color background();
    static Color backgroundAlt();
    static Color panel();
    static Color panelBorder();

    static Color maroon();
    static Color goldLight();

    static Color neutral();
    static Color gold();
    static Color frontier();
    static Color visited();
    static Color accepted();
    static Color rejected();

    static Color textPrimary();
    static Color textMuted();

    static Color withAlpha(Color c, float alpha);
    static Color mix(Color a, Color b, float t);
};
