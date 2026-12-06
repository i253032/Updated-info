#include "Theme.h"

Color Theme::background()
{
    return Color{ 12, 8, 6, 255 };
}

Color Theme::backgroundAlt()
{
    return Color{ 34, 20, 16, 255 };
}

Color Theme::panel()
{
    return Color{ 52, 22, 20, 248 };
}

Color Theme::panelBorder()
{
    return Color{ 160, 118, 52, 255 };
}

Color Theme::maroon()
{
    return Color{ 96, 28, 24, 255 };
}

Color Theme::goldLight()
{
    return Color{ 255, 226, 140, 255 };
}

Color Theme::neutral()
{
    return Color{ 120, 128, 146, 255 };
}

Color Theme::gold()
{
    return Color{ 245, 196, 66, 255 };
}

Color Theme::frontier()
{
    return Color{ 74, 144, 226, 255 };
}

Color Theme::visited()
{
    return Color{ 56, 160, 160, 255 };
}

Color Theme::accepted()
{
    return Color{ 76, 187, 110, 255 };
}

Color Theme::rejected()
{
    return Color{ 226, 80, 80, 255 };
}

Color Theme::textPrimary()
{
    return Color{ 244, 232, 208, 255 };
}

Color Theme::textMuted()
{
    return Color{ 184, 164, 140, 255 };
}

Color Theme::withAlpha(Color c, float alpha)
{
    if (alpha < 0.0f)
    {
        alpha = 0.0f;
    }

    if (alpha > 1.0f)
    {
        alpha = 1.0f;
    }

    c.a = (unsigned char)(alpha * 255.0f);

    return c;
}

Color Theme::mix(Color a, Color b, float t)
{
    if (t < 0.0f)
    {
        t = 0.0f;
    }

    if (t > 1.0f)
    {
        t = 1.0f;
    }

    Color result;

    result.r = (unsigned char)(a.r + (b.r - a.r) * t);
    result.g = (unsigned char)(a.g + (b.g - a.g) * t);
    result.b = (unsigned char)(a.b + (b.b - a.b) * t);
    result.a = (unsigned char)(a.a + (b.a - a.a) * t);

    return result;
}
