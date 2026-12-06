#include "MainMenu.h"
#include "Theme.h"
#include <cmath>
#include <cstdlib>

float MainMenu::randomRange(float low, float high)
{
    return low + (high - low) * ((float)rand() / (float)RAND_MAX);
}

string MainMenu::backgroundPath()
{
    return "assets/menu_background.png";
}

MainMenu::MainMenu()
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;

    selectedButton = 0;
    pressedButton = -1;
    showInstructions = false;
    instructionsAnim = 0.0f;
    elapsed = 0.0f;
    introFade = 0.0f;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    computeLayout();
    buildLayoutData();
    buildHelpText();
    resetAnimationState();

    backButton = Button(
        Theme::WINDOW_WIDTH / 2.0f - 110.0f,
        600.0f,
        220.0f,
        54.0f,
        "BACK");
}

MainMenu::MainMenu(const MainMenu& other)
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;

    selectedButton = other.selectedButton;
    pressedButton = -1;
    showInstructions = other.showInstructions;
    instructionsAnim = other.instructionsAnim;
    elapsed = other.elapsed;
    introFade = other.introFade;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    computeLayout();
    buildLayoutData();
    buildHelpText();
    resetAnimationState();

    backButton = other.backButton;
}

MainMenu::~MainMenu()
{
    unloadBackground();
}

MainMenu& MainMenu::operator=(const MainMenu& other)
{
    if (this != &other)
    {
        selectedButton = other.selectedButton;
        pressedButton = -1;
        showInstructions = other.showInstructions;
        instructionsAnim = other.instructionsAnim;
        elapsed = other.elapsed;
        introFade = other.introFade;
        backButton = other.backButton;
    }

    return *this;
}

void MainMenu::loadBackground()
{
    if (!IsWindowReady())
    {
        return;
    }

    string path = backgroundPath();

    if (!FileExists(path.c_str()))
    {
        return;
    }

    Image image = LoadImage(path.c_str());

    if (image.data == 0)
    {
        return;
    }

    // Repaint only the golden / orange pixels red; every other colour is kept.
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color* pixels = (Color*)image.data;

    for (int i = 0; i < image.width * image.height; i++)
    {
        Vector3 hsv = ColorToHSV(pixels[i]);

        if (hsv.x < 12.0f || hsv.x > 65.0f || hsv.y <= 0.15f)
        {
            continue;
        }

        // weakly coloured pixels are blended, so edges stay smooth
        float amount = (hsv.y - 0.15f) / 0.20f;

        if (amount > 1.0f)
        {
            amount = 1.0f;
        }

        float saturation = hsv.y * 1.2f;

        if (saturation > 1.0f)
        {
            saturation = 1.0f;
        }

        Color red = ColorFromHSV(356.0f, saturation, hsv.z);

        pixels[i].r = (unsigned char)(pixels[i].r + (red.r - pixels[i].r) * amount);
        pixels[i].g = (unsigned char)(pixels[i].g + (red.g - pixels[i].g) * amount);
        pixels[i].b = (unsigned char)(pixels[i].b + (red.b - pixels[i].b) * amount);
    }

    background = LoadTextureFromImage(image);
    UnloadImage(image);

    if (background.id == 0)
    {
        return;
    }

    GenTextureMipmaps(&background);
    SetTextureFilter(background, TEXTURE_FILTER_TRILINEAR);

    textureLoaded = true;
}

void MainMenu::unloadBackground()
{
    if (textureLoaded && IsWindowReady())
    {
        UnloadTexture(background);
    }

    textureLoaded = false;
}

void MainMenu::computeLayout()
{
    float scaleX = (float)Theme::WINDOW_WIDTH / (float)IMAGE_WIDTH;
    float scaleY = (float)Theme::WINDOW_HEIGHT / (float)IMAGE_HEIGHT;

    scale = scaleX;

    if (scaleY > scale)
    {
        scale = scaleY;
    }

    offsetX = ((float)Theme::WINDOW_WIDTH - (float)IMAGE_WIDTH * scale) / 2.0f;
    offsetY = ((float)Theme::WINDOW_HEIGHT - (float)IMAGE_HEIGHT * scale) / 2.0f;
}

void MainMenu::buildLayoutData()
{
    labels[BUTTON_START] = "START CAMPAIGN";
    labels[BUTTON_MAP] = "CAMPAIGN MAP";
    labels[BUTTON_INSTRUCTIONS] = "INSTRUCTIONS";
    labels[BUTTON_SETTINGS] = "SETTINGS";
    labels[BUTTON_EXIT] = "EXIT";

    // Measured from menu_background.png (1672 x 941)
    float xs[BUTTON_COUNT] = { 672.0f, 672.0f, 672.0f, 672.0f, 672.0f };
    float ys[BUTTON_COUNT] = { 373.0f, 457.0f, 541.0f, 625.0f, 709.0f };
    float ws[BUTTON_COUNT] = { 528.0f, 528.0f, 528.0f, 528.0f, 528.0f };
    float hs[BUTTON_COUNT] = { 72.0f, 72.0f, 72.0f, 72.0f, 72.0f };

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        baseX[i] = xs[i];
        baseY[i] = ys[i];
        baseW[i] = ws[i];
        baseH[i] = hs[i];
    }

    // Light source 0 = window blinds (left), light source 1 = golden key (right)
    torchX[0] = 65.0f;
    torchY[0] = 140.0f;
    torchX[1] = 1276.0f;
    torchY[1] = 394.0f;

    // Network nodes: bank, agents, laptop, server
    float nx[NODE_COUNT] = { 482.0f, 606.0f, 483.0f, 717.0f, 1232.0f, 1147.0f, 1417.0f, 1361.0f };
    float ny[NODE_COUNT] = { 85.0f, 240.0f, 222.0f, 312.0f,  241.0f,  318.0f,  288.0f,   85.0f };

    for (int i = 0; i < NODE_COUNT; i++)
    {
        nodeX[i] = nx[i];
        nodeY[i] = ny[i];
    }
}

void MainMenu::buildHelpText()
{
    helpLines[0] = "MISSION";
    helpLines[1] = "The alarm is on. Escape from the Vault District to the Airfield.";
    helpLines[2] = "Districts are vertices, streets are edges, weights are travel costs.";
    helpLines[3] = "HOW TO PLAY";
    helpLines[4] = "Each level gives a small graph, an objective and an algorithm.";
    helpLines[5] = "Click vertices or edges, or use Step and Run to trace the algorithm.";
    helpLines[6] = "Mistakes raise Heat. Clear a level correctly to earn up to 3 stars.";
    helpLines[7] = "VISUAL KEY";
}

void MainMenu::resetAnimationState()
{
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        hover[i] = 0.0f;
    }

    hover[selectedButton] = 1.0f;

    for (int i = 0; i < EMBER_COUNT; i++)
    {
        spawnEmber(i, true);
    }
}

void MainMenu::spawnEmber(int i, bool randomLife)
{
    int torch = -1;

    if (i < 16)
    {
        torch = 0;
    }
    else
    {
        if (i < 32)
        {
            torch = 1;
        }
    }

    if (torch >= 0)
    {
        float spreadX = (torch == 0) ? 55.0f : 10.0f;
        float spreadY = (torch == 0) ? 90.0f : 10.0f;

        emberX[i] = toX(torchX[torch]) + randomRange(-spreadX, spreadX) * scale;
        emberY[i] = toY(torchY[torch]) + randomRange(-spreadY, spreadY) * scale;
        emberSpeed[i] = randomRange(26.0f, 58.0f);
        emberSway[i] = randomRange(5.0f, 15.0f);
        emberSize[i] = randomRange(1.0f, 2.4f);
        emberMaxLife[i] = randomRange(2.0f, 4.2f);
    }
    else
    {
        emberX[i] = randomRange(0.0f, (float)Theme::WINDOW_WIDTH);
        emberY[i] = randomRange((float)Theme::WINDOW_HEIGHT * 0.55f, (float)Theme::WINDOW_HEIGHT);
        emberSpeed[i] = randomRange(10.0f, 30.0f);
        emberSway[i] = randomRange(8.0f, 22.0f);
        emberSize[i] = randomRange(0.9f, 2.0f);
        emberMaxLife[i] = randomRange(5.0f, 10.0f);
    }

    emberLife[i] = 0.0f;

    if (randomLife)
    {
        emberLife[i] = randomRange(0.0f, emberMaxLife[i]);
    }
}

void MainMenu::updateEmbers(float deltaTime)
{
    for (int i = 0; i < EMBER_COUNT; i++)
    {
        emberLife[i] = emberLife[i] + deltaTime;
        emberY[i] = emberY[i] - emberSpeed[i] * deltaTime;

        if (emberLife[i] >= emberMaxLife[i])
        {
            spawnEmber(i, false);
        }
    }
}

int MainMenu::activate(int index)
{
    if (index == BUTTON_START)
    {
        return ACTION_START;
    }

    if (index == BUTTON_MAP)
    {
        return ACTION_MAP;
    }

    if (index == BUTTON_INSTRUCTIONS)
    {
        showInstructions = true;
        instructionsAnim = 0.0f;
        backButton.setSelected(true);
        return ACTION_NONE;
    }

    if (index == BUTTON_SETTINGS)
    {
        return ACTION_SETTINGS;
    }

    if (index == BUTTON_EXIT)
    {
        return ACTION_EXIT;
    }

    return ACTION_NONE;
}

void MainMenu::moveSelection(int step)
{
    selectedButton = selectedButton + step;

    if (selectedButton < 0)
    {
        selectedButton = BUTTON_COUNT - 1;
    }

    if (selectedButton >= BUTTON_COUNT)
    {
        selectedButton = 0;
    }
}

float MainMenu::toX(float imageX) const
{
    return offsetX + imageX * scale;
}

float MainMenu::toY(float imageY) const
{
    return offsetY + imageY * scale;
}

Rectangle MainMenu::buttonRect(int index) const
{
    return Rectangle{
        toX(baseX[index]),
        toY(baseY[index]),
        baseW[index] * scale,
        baseH[index] * scale };
}

int MainMenu::update(float deltaTime)
{
    elapsed = elapsed + deltaTime;

    introFade = elapsed / 1.2f;

    if (introFade > 1.0f)
    {
        introFade = 1.0f;
    }

    updateEmbers(deltaTime);

    if (showInstructions)
    {
        instructionsAnim = instructionsAnim + deltaTime * 4.5f;

        if (instructionsAnim > 1.0f)
        {
            instructionsAnim = 1.0f;
        }

        backButton.setAlpha(instructionsAnim);

        bool clicked = backButton.update(deltaTime);

        if (clicked || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_BACKSPACE))
        {
            showInstructions = false;
            instructionsAnim = 0.0f;
        }

        return ACTION_NONE;
    }

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
    {
        moveSelection(1);
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
    {
        moveSelection(-1);
    }

    Vector2 mouse = GetMousePosition();
    Vector2 delta = GetMouseDelta();

    int overButton = -1;

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, buttonRect(i)))
        {
            overButton = i;
        }
    }

    if (overButton >= 0 && (delta.x != 0.0f || delta.y != 0.0f))
    {
        selectedButton = overButton;
    }

    pressedButton = -1;

    if (overButton >= 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        pressedButton = overButton;
    }

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        float target = 0.0f;

        if (i == selectedButton)
        {
            target = 1.0f;
        }

        hover[i] = hover[i] + (target - hover[i]) * 10.0f * deltaTime;

        if (hover[i] < 0.0f)
        {
            hover[i] = 0.0f;
        }

        if (hover[i] > 1.0f)
        {
            hover[i] = 1.0f;
        }
    }

    int action = ACTION_NONE;

    if (overButton >= 0 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        selectedButton = overButton;
        action = activate(overButton);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        action = activate(selectedButton);
    }

    return action;
}

void MainMenu::reset()
{
    selectedButton = 0;
    pressedButton = -1;
    showInstructions = false;
    instructionsAnim = 0.0f;
    elapsed = 0.0f;
    introFade = 0.0f;

    resetAnimationState();
}

bool MainMenu::isShowingInstructions() const
{
    return showInstructions;
}

bool MainMenu::isBackgroundLoaded() const
{
    return textureLoaded;
}

int MainMenu::getSelectedButton() const
{
    return selectedButton;
}

void MainMenu::drawGlow(float cx, float cy, float radius, Color color, float intensity) const
{
    int layers = 8;

    for (int i = 0; i < layers; i++)
    {
        float t = (float)i / (float)layers;
        float r = radius * (1.0f - t);

        DrawCircleV(Vector2{ cx, cy }, r, Theme::withAlpha(color, intensity * 0.12f));
    }
}

void MainMenu::drawButtonShape(Rectangle rect, float point, Color color) const
{
    float midY = rect.y + rect.height / 2.0f;

    DrawRectangle(
        (int)(rect.x + point),
        (int)rect.y,
        (int)(rect.width - point * 2.0f),
        (int)rect.height,
        color);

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

void MainMenu::drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const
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

void MainMenu::drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const
{
    Vector2 topLeft = Vector2{ cx + slant - width / 2.0f, top };
    Vector2 topRight = Vector2{ cx + slant + width / 2.0f, top };
    Vector2 bottomLeft = Vector2{ cx - slant - width / 2.0f, bottom };
    Vector2 bottomRight = Vector2{ cx - slant + width / 2.0f, bottom };

    DrawTriangle(topLeft, bottomLeft, bottomRight, color);
    DrawTriangle(topLeft, bottomRight, topRight, color);
}

void MainMenu::drawBackgroundImage() const
{
    Rectangle source = Rectangle{ 0.0f, 0.0f, (float)background.width, (float)background.height };
    Rectangle target = Rectangle{
        offsetX,
        offsetY,
        (float)IMAGE_WIDTH * scale,
        (float)IMAGE_HEIGHT * scale };

    DrawTexturePro(background, source, target, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
}

void MainMenu::drawFallbackBackground() const
{
    DrawRectangleGradientV(
        0,
        0,
        Theme::WINDOW_WIDTH,
        Theme::WINDOW_HEIGHT,
        Color{ 22, 18, 22, 255 },
        Color{ 7, 7, 9, 255 });

    DrawText("VAULT HEIST", 380, 90, Theme::FONT_TITLE, Color{ 255, 42, 52, 255 });
    DrawText("THE ESCAPE NETWORK", 400, 190, Theme::FONT_SUBTITLE + 4, Color{ 255, 198, 198, 255 });
    DrawText("Missing asset: assets/menu_background.png", 410, 252, Theme::FONT_SMALL, Color{ 255, 158, 36, 255 });
}

void MainMenu::drawFallbackButtons() const
{
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        Rectangle rect = buttonRect(i);
        float point = 28.0f * scale;

        drawButtonShape(rect, point, Color{ 30, 16, 20, 255 });
        drawButtonOutline(rect, point, 2.0f, Color{ 122, 124, 136, 255 });

        int fontSize = Theme::FONT_BUTTON - 2;
        int textWidth = MeasureText(labels[i].c_str(), fontSize);

        DrawText(
            labels[i].c_str(),
            (int)(rect.x + (rect.width - (float)textWidth) / 2.0f),
            (int)(rect.y + (rect.height - (float)fontSize) / 2.0f),
            fontSize,
            Color{ 255, 198, 198, 255 });
    }
}

void MainMenu::drawVaultGlow() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 1.6f);

    drawGlow(
        toX(925.0f),
        toY(297.0f),
        120.0f * scale,
        Color{ 255, 40, 50, 255 },
        0.22f + 0.18f * pulse);
}

void MainMenu::drawTorchGlow() const
{
    for (int i = 0; i < TORCH_COUNT; i++)
    {
        float phase = (float)i * 1.9f;

        float flicker = 0.65f
            + 0.20f * sinf(elapsed * 13.0f + phase)
            + 0.15f * sinf(elapsed * 23.7f + phase * 2.3f);

        Color glow = (i == 0) ? Color{ 255, 35, 45, 255 } : Color{ 255, 75, 65, 255 };
        float size = (i == 0) ? 95.0f : 40.0f;
        drawGlow(toX(torchX[i]), toY(torchY[i]), size * scale, glow, 0.20f * flicker);
        drawGlow(toX(torchX[i]), toY(torchY[i]), size * 0.3f * scale, glow, 0.40f * flicker);
    }
}

void MainMenu::drawNodePulses() const
{
    Color cyan = Color{ 255, 70, 70, 255 };

    for (int i = 0; i < NODE_COUNT; i++)
    {
        float phase = (float)i * 0.37f;
        float cycle = fmodf(elapsed * 0.8f + phase, 1.0f);
        float beat = 0.5f + 0.5f * sinf(elapsed * 3.0f + phase * 6.0f);

        float cx = toX(nodeX[i]);
        float cy = toY(nodeY[i]);

        drawGlow(cx, cy, 20.0f * scale, cyan, 0.25f + 0.20f * beat);

        float ringRadius = (8.0f + 34.0f * cycle) * scale;

        DrawCircleLinesV(Vector2{ cx, cy }, ringRadius, Theme::withAlpha(cyan, (1.0f - cycle) * 0.6f));
    }
}

void MainMenu::drawEmbers() const
{
    for (int i = 0; i < EMBER_COUNT; i++)
    {
        float life = emberLife[i] / emberMaxLife[i];
        float alpha = sinf(PI * life);

        if (alpha < 0.0f)
        {
            alpha = 0.0f;
        }

        float x = emberX[i] + sinf(emberLife[i] * 1.7f + (float)i) * emberSway[i];
        float y = emberY[i];

        DrawCircleV(Vector2{ x, y }, emberSize[i] * 2.2f, Theme::withAlpha(Color{ 255, 30, 40, 255 }, alpha * 0.22f));
        DrawCircleV(Vector2{ x, y }, emberSize[i], Theme::withAlpha(Color{ 255, 150, 145, 255 }, alpha * 0.9f));
    }
}

void MainMenu::drawTitleShimmer() const
{
    float period = 7.0f;
    float duration = 1.7f;

    float progress = fmodf(elapsed, period) / duration;

    if (progress > 1.0f)
    {
        return;
    }

    float left = toX(615.0f);
    float top = toY(88.0f);
    float width = 630.0f * scale;
    float height = 130.0f * scale;

    float cx = left - 60.0f * scale + progress * (width + 120.0f * scale);

    BeginScissorMode((int)left, (int)top, (int)width, (int)height);
    BeginBlendMode(BLEND_ADDITIVE);

    float slant = 30.0f * scale;

    drawSweep(cx, top, top + height, 90.0f * scale, slant, Theme::withAlpha(Color{ 255, 198, 198, 255 }, 0.07f));
    drawSweep(cx, top, top + height, 54.0f * scale, slant, Theme::withAlpha(Color{ 255, 198, 198, 255 }, 0.10f));
    drawSweep(cx, top, top + height, 22.0f * scale, slant, Theme::withAlpha(WHITE, 0.16f));

    EndBlendMode();
    EndScissorMode();
}

void MainMenu::drawVignette() const
{
    Color dark = Theme::withAlpha(BLACK, 0.30f);
    Color clear = Theme::withAlpha(BLACK, 0.0f);

    DrawRectangleGradientH(0, 0, 180, Theme::WINDOW_HEIGHT, dark, clear);
    DrawRectangleGradientH(Theme::WINDOW_WIDTH - 180, 0, 180, Theme::WINDOW_HEIGHT, clear, dark);
    DrawRectangleGradientV(0, 0, Theme::WINDOW_WIDTH, 100, dark, clear);
    DrawRectangleGradientV(0, Theme::WINDOW_HEIGHT - 120, Theme::WINDOW_WIDTH, 120, clear, dark);
}

void MainMenu::drawButtonEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);

    Color goldDeep = Color{ 220, 20, 35, 255 };
    Color goldMid = Color{ 255, 60, 60, 255 };
    Color goldBright = Color{ 255, 215, 215, 255 };

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        if (hover[i] < 0.01f)
        {
            continue;
        }

        Rectangle rect = buttonRect(i);
        float point = 28.0f * scale;
        float amount = hover[i];

        // Warm fill + soft outer halo
        BeginBlendMode(BLEND_ADDITIVE);

        drawButtonShape(rect, point, Theme::withAlpha(goldDeep, amount * (0.07f + 0.06f * pulse)));

        Rectangle halo = Rectangle{ rect.x - 3.0f * scale, rect.y - 3.0f * scale, rect.width + 6.0f * scale, rect.height + 6.0f * scale };
        drawButtonOutline(halo, point + 3.0f * scale, 6.0f * scale, Theme::withAlpha(goldDeep, amount * (0.10f + 0.08f * pulse)));

        EndBlendMode();

        // Light sweep clipped to the button
        float phase = fmodf(elapsed * 0.9f, 1.6f);

        if (phase <= 1.0f)
        {
            float cx = rect.x - 60.0f * scale + phase * (rect.width + 120.0f * scale);

            BeginScissorMode((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height);
            BeginBlendMode(BLEND_ADDITIVE);

            drawSweep(cx, rect.y, rect.y + rect.height, 60.0f * scale, 12.0f * scale, Theme::withAlpha(goldMid, amount * 0.09f));
            drawSweep(cx, rect.y, rect.y + rect.height, 20.0f * scale, 12.0f * scale, Theme::withAlpha(goldBright, amount * 0.20f));

            EndBlendMode();
            EndScissorMode();
        }

        // Gold outline following the image's own button border
        float inset = 3.0f * scale;
        Rectangle inner = Rectangle{ rect.x + inset, rect.y + inset, rect.width - inset * 2.0f, rect.height - inset * 2.0f };

        drawButtonOutline(inner, point - inset * 0.5f, 2.5f * scale + 0.5f, Theme::withAlpha(goldMid, amount));

        if (pressedButton == i)
        {
            drawButtonShape(rect, point, Theme::withAlpha(BLACK, 0.28f));
        }

        // Side arrow markers just outside the chamfered tips
        float bob = 4.0f * scale * sinf(elapsed * 5.0f);
        float midY = rect.y + rect.height / 2.0f;
        float leftX = rect.x - 16.0f * scale + bob;
        float rightX = rect.x + rect.width + 16.0f * scale - bob;
        float s = 7.0f * scale;

        Color marker = Theme::withAlpha(goldMid, amount);

        DrawTriangle(
            Vector2{ leftX - s, midY - s * 1.4f },
            Vector2{ leftX - s, midY + s * 1.4f },
            Vector2{ leftX + s, midY },
            marker);

        DrawTriangle(
            Vector2{ rightX - s, midY },
            Vector2{ rightX + s, midY + s * 1.4f },
            Vector2{ rightX + s, midY - s * 1.4f },
            marker);
    }
}

void MainMenu::drawFooter() const
{
    const char* text = "UP / DOWN: choose    ENTER: confirm    MOUSE: click";

    int width = MeasureText(text, Theme::FONT_SMALL - 2);
    int x = (Theme::WINDOW_WIDTH - width) / 2;
    int y = Theme::WINDOW_HEIGHT - 26;

    DrawText(text, x + 1, y + 1, Theme::FONT_SMALL - 2, Theme::withAlpha(BLACK, 0.8f));
    DrawText(text, x, y, Theme::FONT_SMALL - 2, Color{ 152, 152, 162, 255 });
}

void MainMenu::drawIntroFade() const
{
    if (introFade < 1.0f)
    {
        DrawRectangle(
            0,
            0,
            Theme::WINDOW_WIDTH,
            Theme::WINDOW_HEIGHT,
            Theme::withAlpha(BLACK, 1.0f - introFade));
    }
}

void MainMenu::drawLegendItem(int x, int y, int kind, const string& text, float alpha) const
{
    Vector2 c = Vector2{ (float)x + 14.0f, (float)y + 12.0f };
    Color dark = Theme::withAlpha(Color{ 7, 7, 9, 255 }, alpha);

    if (kind == LEGEND_CURRENT)
    {
        DrawCircleV(c, 11.0f, Theme::withAlpha(Color{ 255, 42, 52, 255 }, alpha));
        DrawCircleLinesV(c, 14.0f, Theme::withAlpha(Color{ 255, 42, 52, 255 }, alpha));
    }

    if (kind == LEGEND_FRONTIER)
    {
        DrawCircleV(c, 11.0f, Theme::withAlpha(Color{ 122, 124, 136, 255 }, alpha));
        DrawCircleLinesV(c, 14.0f, Theme::withAlpha(Color{ 240, 240, 244, 255 }, alpha));
    }

    if (kind == LEGEND_VISITED)
    {
        DrawCircleV(c, 11.0f, Theme::withAlpha(Color{ 255, 198, 198, 255 }, alpha));
    }

    if (kind == LEGEND_ACCEPTED)
    {
        DrawCircleV(c, 11.0f, Theme::withAlpha(Color{ 116, 236, 82, 255 }, alpha));
        DrawLineEx(Vector2{ c.x - 5.0f, c.y }, Vector2{ c.x - 1.0f, c.y + 5.0f }, 3.0f, dark);
        DrawLineEx(Vector2{ c.x - 1.0f, c.y + 5.0f }, Vector2{ c.x + 6.0f, c.y - 5.0f }, 3.0f, dark);
    }

    if (kind == LEGEND_REJECTED)
    {
        DrawCircleV(c, 11.0f, Theme::withAlpha(Color{ 255, 158, 36, 255 }, alpha));
        DrawLineEx(Vector2{ c.x - 5.0f, c.y - 5.0f }, Vector2{ c.x + 5.0f, c.y + 5.0f }, 3.0f, dark);
        DrawLineEx(Vector2{ c.x + 5.0f, c.y - 5.0f }, Vector2{ c.x - 5.0f, c.y + 5.0f }, 3.0f, dark);
    }

    DrawText(text.c_str(), x + 40, y + 2, Theme::FONT_BODY - 2, Theme::withAlpha(Color{ 240, 240, 244, 255 }, alpha));
}

void MainMenu::drawInstructions() const
{
    float alpha = instructionsAnim;

    DrawRectangle(0, 0, Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT, Theme::withAlpha(BLACK, 0.72f * alpha));

    Rectangle panel = Rectangle{ 190.0f, 70.0f, 900.0f, 600.0f };

    DrawRectangleRec(panel, Theme::withAlpha(Color{ 22, 18, 22, 255 }, alpha));
    DrawRectangleLinesEx(panel, 3.0f, Theme::withAlpha(Color{ 122, 124, 136, 255 }, alpha));
    DrawRectangleLinesEx(
        Rectangle{ panel.x + 8.0f, panel.y + 8.0f, panel.width - 16.0f, panel.height - 16.0f },
        1.0f,
        Theme::withAlpha(Color{ 255, 42, 52, 255 }, alpha * 0.5f));
    DrawRectangle((int)panel.x, (int)panel.y, (int)panel.width, 6, Theme::withAlpha(Color{ 255, 42, 52, 255 }, alpha));

    DrawText("INSTRUCTIONS", (int)panel.x + 40, (int)panel.y + 30, Theme::FONT_SUBTITLE + 6, Theme::withAlpha(Color{ 255, 42, 52, 255 }, alpha));

    int x = (int)panel.x + 40;
    int y = (int)panel.y + 90;

    for (int i = 0; i < HELP_LINE_COUNT; i++)
    {
        bool heading = (i == 0 || i == 3 || i == 7);

        if (heading)
        {
            if (i != 0)
            {
                y = y + 12;
            }

            DrawText(helpLines[i].c_str(), x, y, Theme::FONT_BODY, Theme::withAlpha(Color{ 255, 198, 198, 255 }, alpha));
            y = y + 32;
        }
        else
        {
            DrawText(helpLines[i].c_str(), x, y, Theme::FONT_BODY, Theme::withAlpha(Color{ 240, 240, 244, 255 }, alpha));
            y = y + 30;
        }
    }

    int colTwo = x + 420;
    int legendY = y + 6;

    drawLegendItem(x, legendY, LEGEND_CURRENT, "Current vertex or edge", alpha);
    drawLegendItem(x, legendY + 36, LEGEND_FRONTIER, "Frontier or candidate", alpha);
    drawLegendItem(x, legendY + 72, LEGEND_VISITED, "Visited or processed", alpha);
    drawLegendItem(colTwo, legendY, LEGEND_ACCEPTED, "Accepted path or MST edge", alpha);
    drawLegendItem(colTwo, legendY + 36, LEGEND_REJECTED, "Rejected or invalid choice", alpha);

    backButton.draw();
}

void MainMenu::draw() const
{
    if (textureLoaded)
    {
        drawBackgroundImage();
    }
    else
    {
        drawFallbackBackground();
    }

    BeginBlendMode(BLEND_ADDITIVE);

    drawVaultGlow();
    drawTorchGlow();
    drawNodePulses();
    drawEmbers();

    EndBlendMode();

    drawTitleShimmer();
    drawVignette();

    if (!textureLoaded)
    {
        drawFallbackButtons();
    }

    drawButtonEffects();
    if (!textureLoaded)
    {
        drawFooter();
    }

    if (showInstructions)
    {
        drawInstructions();
    }

    drawIntroFade();
}