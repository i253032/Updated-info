#pragma once

#include "raylib.h"
#include <string>

class FontManager
{
private:
    Font activeFont;
    bool customLoaded;
    int baseFontSize;

    FontManager(const FontManager& other);
    FontManager& operator=(const FontManager& other);

    std::string resolveFontDirectory() const;
    std::string findFirstFontInDirectory(const std::string& dirPath) const;

public:
    FontManager();
    ~FontManager();

    void loadFromAssets(const std::string& preferredFileName, int fontSize);
    void unload();

    Font getFont() const;
    bool isCustomFontLoaded() const;

    void drawText(const char* text, int x, int y, int fontSize, Color tint) const;
    void drawTextEx(const char* text, float x, float y, float fontSize, float spacing, Color tint) const;
    int measureText(const char* text, int fontSize) const;
    Vector2 measureTextEx(const char* text, float fontSize, float spacing) const;
};