#pragma once

#include "raylib.h"
#include "Theme.h"
#include "FontManager.h"
#include <cmath>

// Small helpers shared by MissionSelect and MissionBriefing.
// All artwork is 1672 x 941; hit areas are written in those image coordinates.
namespace MissionUi
{
    const int IMAGE_WIDTH = 1672;
    const int IMAGE_HEIGHT = 941;

    struct Layout
    {
        float scale;
        float offsetX;
        float offsetY;
    };

    inline float clamp01(float value)
    {
        if (value < 0.0f) return 0.0f;
        if (value > 1.0f) return 1.0f;
        return value;
    }

    inline Layout makeLayout()
    {
        float scaleX = static_cast<float>(Theme::WINDOW_WIDTH) / static_cast<float>(IMAGE_WIDTH);
        float scaleY = static_cast<float>(Theme::WINDOW_HEIGHT) / static_cast<float>(IMAGE_HEIGHT);

        Layout layout;
        layout.scale = scaleX;

        if (scaleY > layout.scale)
        {
            layout.scale = scaleY;
        }

        layout.offsetX = (static_cast<float>(Theme::WINDOW_WIDTH) - static_cast<float>(IMAGE_WIDTH) * layout.scale) / 2.0f;
        layout.offsetY = (static_cast<float>(Theme::WINDOW_HEIGHT) - static_cast<float>(IMAGE_HEIGHT) * layout.scale) / 2.0f;

        return layout;
    }

    inline float mapX(const Layout& layout, float imageX)
    {
        return layout.offsetX + imageX * layout.scale;
    }

    inline float mapY(const Layout& layout, float imageY)
    {
        return layout.offsetY + imageY * layout.scale;
    }

    inline Rectangle mapRect(const Layout& layout, float x, float y, float w, float h)
    {
        return Rectangle{ mapX(layout, x), mapY(layout, y), w * layout.scale, h * layout.scale };
    }

    inline void drawBackdrop(const Texture2D& texture, const Layout& layout)
    {
        Rectangle source = Rectangle{ 0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height) };
        Rectangle target = Rectangle{
            layout.offsetX,
            layout.offsetY,
            static_cast<float>(IMAGE_WIDTH) * layout.scale,
            static_cast<float>(IMAGE_HEIGHT) * layout.scale };

        DrawTexturePro(texture, source, target, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
    }

    inline void drawGlow(float cx, float cy, float radius, Color color, float intensity)
    {
        int layers = 8;

        for (int i = 0; i < layers; i++)
        {
            float t = static_cast<float>(i) / static_cast<float>(layers);
            float r = radius * (1.0f - t);

            DrawCircleV(Vector2{ cx, cy }, r, Theme::withAlpha(color, intensity * 0.12f));
        }
    }

    inline void drawSweep(float cx, float top, float bottom, float width, float slant, Color color)
    {
        Vector2 topLeft = Vector2{ cx + slant - width / 2.0f, top };
        Vector2 topRight = Vector2{ cx + slant + width / 2.0f, top };
        Vector2 bottomLeft = Vector2{ cx - slant - width / 2.0f, bottom };
        Vector2 bottomRight = Vector2{ cx - slant + width / 2.0f, bottom };

        DrawTriangle(topLeft, bottomLeft, bottomRight, color);
        DrawTriangle(topLeft, bottomRight, topRight, color);
    }

    // Hexagon-ended button shape (same as the buttons in the artwork)
    inline void hexFill(Rectangle rect, float point, Color color)
    {
        float midY = rect.y + rect.height / 2.0f;

        DrawRectangle(static_cast<int>(rect.x + point), static_cast<int>(rect.y), static_cast<int>(rect.width - point * 2.0f), static_cast<int>(rect.height), color);

        DrawTriangle(
            Vector2{ rect.x + point, rect.y },
            Vector2{ rect.x, midY },
            Vector2{ rect.x + point, rect.y + rect.height },
            color);

        DrawTriangle(
            Vector2{ rect.x + rect.width - point, rect.y },
            Vector2{ rect.x + rect.width - point, rect.y + rect.height },
            Vector2{ rect.x + rect.width, midY },
            color);
    }

    inline void hexOutline(Rectangle rect, float point, float thickness, Color color)
    {
        float midY = rect.y + rect.height / 2.0f;
        float right = rect.x + rect.width;
        float bottom = rect.y + rect.height;

        Vector2 p0 = Vector2{ rect.x + point, rect.y };
        Vector2 p1 = Vector2{ right - point, rect.y };
        Vector2 p2 = Vector2{ right, midY };
        Vector2 p3 = Vector2{ right - point, bottom };
        Vector2 p4 = Vector2{ rect.x + point, bottom };
        Vector2 p5 = Vector2{ rect.x, midY };

        DrawLineEx(p0, p1, thickness, color);
        DrawLineEx(p1, p2, thickness, color);
        DrawLineEx(p2, p3, thickness, color);
        DrawLineEx(p3, p4, thickness, color);
        DrawLineEx(p4, p5, thickness, color);
        DrawLineEx(p5, p0, thickness, color);
    }

    // Hover / press effect drawn on top of a button that is baked into the artwork
    inline void drawButtonFx(Rectangle rect, float point, float amount, bool pressed, float elapsed, float scale)
    {
        if (amount < 0.01f)
        {
            return;
        }

        float pulse = 0.5f + 0.5f * std::sin(elapsed * 4.0f);

        BeginBlendMode(BLEND_ADDITIVE);
        hexFill(rect, point, Theme::withAlpha(Theme::gold(), amount * (0.10f + 0.10f * pulse)));
        EndBlendMode();

        float phase = std::fmod(elapsed * 0.9f, 1.6f);

        if (phase <= 1.0f)
        {
            float cx = rect.x - 60.0f * scale + phase * (rect.width + 120.0f * scale);

            BeginScissorMode(static_cast<int>(rect.x), static_cast<int>(rect.y), static_cast<int>(rect.width), static_cast<int>(rect.height));
            BeginBlendMode(BLEND_ADDITIVE);

            drawSweep(cx, rect.y, rect.y + rect.height, 60.0f * scale, 14.0f * scale, Theme::withAlpha(Theme::goldLight(), amount * 0.10f));
            drawSweep(cx, rect.y, rect.y + rect.height, 22.0f * scale, 14.0f * scale, Theme::withAlpha(WHITE, amount * 0.20f));

            EndBlendMode();
            EndScissorMode();
        }

        Rectangle inner = Rectangle{ rect.x + 2.0f, rect.y + 2.0f, rect.width - 4.0f, rect.height - 4.0f };
        hexOutline(inner, point, 2.5f, Theme::withAlpha(Theme::goldLight(), amount));

        if (pressed)
        {
            hexFill(rect, point, Theme::withAlpha(BLACK, 0.25f));
        }

        float bob = 4.0f * std::sin(elapsed * 5.0f);
        float midY = rect.y + rect.height / 2.0f;
        float leftX = rect.x - 16.0f + bob;
        float rightX = rect.x + rect.width + 16.0f - bob;

        Color marker = Theme::withAlpha(Theme::gold(), amount);

        DrawTriangle(
            Vector2{ leftX - 6.0f, midY - 9.0f },
            Vector2{ leftX - 6.0f, midY + 9.0f },
            Vector2{ leftX + 6.0f, midY },
            marker);

        DrawTriangle(
            Vector2{ rightX - 6.0f, midY },
            Vector2{ rightX + 6.0f, midY + 9.0f },
            Vector2{ rightX + 6.0f, midY - 9.0f },
            marker);
    }

    // Used only when the artwork file is missing
    inline void drawFallbackButton(Rectangle rect, float point, const char* label, const FontManager* fm)
    {
        hexFill(rect, point, Theme::maroon());
        hexOutline(rect, point, 2.0f, Theme::panelBorder());

        int fontSize = Theme::FONT_BUTTON - 2;
        int width = (fm != nullptr) ? fm->measureText(label, fontSize) : MeasureText(label, fontSize);
        int textX = static_cast<int>(rect.x + (rect.width - static_cast<float>(width)) / 2.0f);
        int textY = static_cast<int>(rect.y + (rect.height - static_cast<float>(fontSize)) / 2.0f);

        if (fm != nullptr)
        {
            fm->drawText(label, textX, textY, fontSize, Theme::goldLight());
        }
        else
        {
            DrawText(label, textX, textY, fontSize, Theme::goldLight());
        }
    }

    inline void drawFallbackButton(Rectangle rect, float point, const char* label)
    {
        drawFallbackButton(rect, point, label, nullptr);
    }
}