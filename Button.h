#pragma once

#include "raylib.h"
#include <string>

using namespace std;

class Button
{
private:
    Rectangle bounds;
    string label;

    bool hovered;
    bool selected;
    bool pressed;

    float glow;
    float alpha;

public:
    Button();
    Button(float x, float y, float width, float height, const string& text);
    Button(const Button& other);
    ~Button();

    Button& operator=(const Button& other);

    void setBounds(float x, float y, float width, float height);
    void setLabel(const string& text);
    void setSelected(bool value);
    void setAlpha(float value);

    bool isHovered() const;
    bool isSelected() const;
    bool isPressed() const;
    string getLabel() const;
    Rectangle getBounds() const;

    bool update(float deltaTime);
    void draw() const;
};
