#include "Button.h"
#include "Theme.h"

Button::Button()
{
    bounds = Rectangle{ 0.0f, 0.0f, 0.0f, 0.0f };
    label = "";
    hovered = false;
    selected = false;
    pressed = false;
    glow = 0.0f;
    alpha = 1.0f;
}

Button::Button(float x, float y, float width, float height, const string& text)
{
    bounds = Rectangle{ x, y, width, height };
    label = text;
    hovered = false;
    selected = false;
    pressed = false;
    glow = 0.0f;
    alpha = 1.0f;
}

Button::Button(const Button& other)
{
    bounds = other.bounds;
    label = other.label;
    hovered = other.hovered;
    selected = other.selected;
    pressed = other.pressed;
    glow = other.glow;
    alpha = other.alpha;
}

Button::~Button()
{
}

Button& Button::operator=(const Button& other)
{
    if (this != &other)
    {
        bounds = other.bounds;
        label = other.label;
        hovered = other.hovered;
        selected = other.selected;
        pressed = other.pressed;
        glow = other.glow;
        alpha = other.alpha;
    }

    return *this;
}

void Button::setBounds(float x, float y, float width, float height)
{
    bounds = Rectangle{ x, y, width, height };
}

void Button::setLabel(const string& text)
{
    label = text;
}

void Button::setSelected(bool value)
{
    selected = value;
}

void Button::setAlpha(float value)
{
    if (value < 0.0f)
    {
        value = 0.0f;
    }

    if (value > 1.0f)
    {
        value = 1.0f;
    }

    alpha = value;
}

bool Button::isHovered() const
{
    return hovered;
}

bool Button::isSelected() const
{
    return selected;
}

bool Button::isPressed() const
{
    return pressed;
}

string Button::getLabel() const
{
    return label;
}

Rectangle Button::getBounds() const
{
    return bounds;
}

bool Button::update(float deltaTime)
{
    Vector2 mouse = GetMousePosition();

    hovered = CheckCollisionPointRec(mouse, bounds);
    pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    float target = 0.0f;

    if (hovered || selected)
    {
        target = 1.0f;
    }

    glow = glow + (target - glow) * 12.0f * deltaTime;

    if (glow < 0.0f)
    {
        glow = 0.0f;
    }

    if (glow > 1.0f)
    {
        glow = 1.0f;
    }

    if (hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        return true;
    }

    return false;
}

void Button::draw() const
{
    bool active = hovered || selected;

    Color fill = Theme::mix(Theme::backgroundAlt(), Theme::panel(), glow);
    Color border = Theme::mix(Theme::panelBorder(), Theme::gold(), glow);
    Color textColor = Theme::mix(Theme::textMuted(), Theme::textPrimary(), glow);

    fill.a = (unsigned char)(fill.a * alpha);
    border.a = (unsigned char)(border.a * alpha);
    textColor.a = (unsigned char)(textColor.a * alpha);

    Color accent = Theme::withAlpha(Theme::gold(), alpha);

    Rectangle drawRect = bounds;

    if (pressed)
    {
        drawRect.y = drawRect.y + 2.0f;
    }

    DrawRectangleRec(drawRect, fill);

    if (active)
    {
        DrawRectangleRec(Rectangle{ drawRect.x, drawRect.y, 6.0f, drawRect.height }, accent);
    }

    float thickness = 2.0f;

    if (active)
    {
        thickness = 3.0f;
    }

    DrawRectangleLinesEx(drawRect, thickness, border);

    int textX = (int)(drawRect.x + 34.0f);
    int textY = (int)(drawRect.y + (drawRect.height - Theme::FONT_BUTTON) / 2.0f);

    if (active)
    {
        float cx = drawRect.x + 20.0f;
        float cy = drawRect.y + drawRect.height / 2.0f;

        DrawTriangle(
            Vector2{ cx - 5.0f, cy - 7.0f },
            Vector2{ cx - 5.0f, cy + 7.0f },
            Vector2{ cx + 6.0f, cy },
            accent);

        textX = textX + 6;
    }

    DrawText(label.c_str(), textX, textY, Theme::FONT_BUTTON, textColor);
}
