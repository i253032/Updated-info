#include "FontManager.h"

FontManager::FontManager()
{
    activeFont = GetFontDefault();
    customLoaded = false;
    baseFontSize = 36;
}

FontManager::~FontManager()
{
    unload();
}

std::string FontManager::resolveFontDirectory() const
{
    const char* candidates[4] =
    {
        "assets/Fonts/",
        "../assets/Fonts/",
        "../../assets/Fonts/",
        "../../../assets/Fonts/"
    };

    for (int i = 0; i < 4; i++)
    {
        if (DirectoryExists(candidates[i]))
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
            if (DirectoryExists(candidateDir.c_str()))
            {
                return candidateDir;
            }
        }
    }

    return "";
}

std::string FontManager::findFirstFontInDirectory(const std::string& dirPath) const
{
    if (dirPath.empty() || !DirectoryExists(dirPath.c_str()))
    {
        return "";
    }

    FilePathList files = LoadDirectoryFiles(dirPath.c_str());
    std::string foundPath = "";

    for (unsigned int i = 0; i < files.count; i++)
    {
        if (files.paths[i] != nullptr)
        {
            if (IsFileExtension(files.paths[i], ".ttf") || IsFileExtension(files.paths[i], ".otf"))
            {
                foundPath = std::string(files.paths[i]);
                break;
            }
        }
    }

    UnloadDirectoryFiles(files);
    return foundPath;
}

void FontManager::loadFromAssets(const std::string& preferredFileName, int fontSize)
{
    unload();

    if (fontSize > 0)
    {
        baseFontSize = fontSize;
    }

    std::string fontDir = resolveFontDirectory();
    std::string targetPath = "";

    if (!fontDir.empty())
    {
        if (!preferredFileName.empty())
        {
            std::string preferredPath = fontDir + preferredFileName;
            if (FileExists(preferredPath.c_str()))
            {
                targetPath = preferredPath;
            }
        }

        if (targetPath.empty())
        {
            targetPath = findFirstFontInDirectory(fontDir);
        }
    }

    if (!targetPath.empty() && FileExists(targetPath.c_str()))
    {
        Font loaded = LoadFontEx(targetPath.c_str(), baseFontSize, nullptr, 0);
        if (loaded.texture.id > 0 && loaded.glyphCount > 0)
        {
            GenTextureMipmaps(&loaded.texture);
            SetTextureFilter(loaded.texture, TEXTURE_FILTER_TRILINEAR);
            activeFont = loaded;
            customLoaded = true;
            TraceLog(LOG_INFO, "FONT MANAGER: Loaded custom level font %s", targetPath.c_str());
            return;
        }
    }

    activeFont = GetFontDefault();
    customLoaded = false;
    TraceLog(LOG_WARNING, "FONT MANAGER: No valid custom font in assets/Fonts/. Using default Raylib font.");
}

void FontManager::unload()
{
    if (customLoaded)
    {
        UnloadFont(activeFont);
        customLoaded = false;
    }
    activeFont = GetFontDefault();
}

Font FontManager::getFont() const
{
    return activeFont;
}

bool FontManager::isCustomFontLoaded() const
{
    return customLoaded;
}

void FontManager::drawText(const char* text, int x, int y, int fontSize, Color tint) const
{
    if (text == nullptr)
    {
        return;
    }

    float spacing = static_cast<float>(fontSize) * 0.05f;
    if (spacing < 1.0f)
    {
        spacing = 1.0f;
    }

    Vector2 pos;
    pos.x = static_cast<float>(x);
    pos.y = static_cast<float>(y);

    DrawTextEx(activeFont, text, pos, static_cast<float>(fontSize), spacing, tint);
}

void FontManager::drawTextEx(const char* text, float x, float y, float fontSize, float spacing, Color tint) const
{
    if (text == nullptr)
    {
        return;
    }

    Vector2 pos;
    pos.x = x;
    pos.y = y;

    DrawTextEx(activeFont, text, pos, fontSize, spacing, tint);
}

int FontManager::measureText(const char* text, int fontSize) const
{
    if (text == nullptr)
    {
        return 0;
    }

    float spacing = static_cast<float>(fontSize) * 0.05f;
    if (spacing < 1.0f)
    {
        spacing = 1.0f;
    }

    Vector2 size = MeasureTextEx(activeFont, text, static_cast<float>(fontSize), spacing);
    return static_cast<int>(size.x);
}

Vector2 FontManager::measureTextEx(const char* text, float fontSize, float spacing) const
{
    if (text == nullptr)
    {
        Vector2 zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        return zero;
    }

    return MeasureTextEx(activeFont, text, fontSize, spacing);
}