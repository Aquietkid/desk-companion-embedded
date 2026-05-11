#pragma once
#include <U8g2lib.h>

// All faces are 48x48, centered on 128x64 screen.
// Call any face function between clearBuffer() and sendBuffer().
// Origin (x, y) is the top-left corner of the 48x48 face box.

static const uint8_t FACE_X = 40; // (128 - 48) / 2
static const uint8_t FACE_Y = 8;  // (64  - 48) / 2

// ─── Internal helpers ────────────────────────────────────────────────────────

static void inline _drawFaceBase(U8G2 &u8g2, uint8_t x, uint8_t y)
{
    // Outer head — rounded square
    u8g2.drawRFrame(x, y, 48, 48, 8);
    // Ear bolts
    u8g2.drawDisc(x, y + 16, 3);      // left ear
    u8g2.drawDisc(x + 48, y + 16, 3); // right ear
    // Antenna
    u8g2.drawVLine(x + 24, y - 6, 6);
    u8g2.drawDisc(x + 24, y - 7, 2);
}

static void inline _drawEyes(U8G2 &u8g2, uint8_t x, uint8_t y,
                             bool leftSquint, bool rightSquint)
{
    // Standard circular eyes
    if (!leftSquint)
    {
        u8g2.drawDisc(x + 15, y + 17, 5);
        u8g2.drawPixel(x + 13, y + 15); // glint
    }
    else
    {
        // Squinted — draw as a horizontal line
        u8g2.drawHLine(x + 10, y + 17, 10);
        u8g2.drawHLine(x + 10, y + 18, 10);
    }
    if (!rightSquint)
    {
        u8g2.drawDisc(x + 33, y + 17, 5);
        u8g2.drawPixel(x + 31, y + 15); // glint
    }
    else
    {
        u8g2.drawHLine(x + 28, y + 17, 10);
        u8g2.drawHLine(x + 28, y + 18, 10);
    }
}

static void inline _drawWideEyes(U8G2 &u8g2, uint8_t x, uint8_t y)
{
    u8g2.drawCircle(x + 15, y + 17, 6);
    u8g2.drawDisc(x + 15, y + 17, 4);
    u8g2.drawPixel(x + 13, y + 15);
    u8g2.drawCircle(x + 33, y + 17, 6);
    u8g2.drawDisc(x + 33, y + 17, 4);
    u8g2.drawPixel(x + 31, y + 15);
}

inline void drawFrown(U8G2 &u8g2, uint8_t x, uint8_t y)
{
    for (int8_t i = -10; i <= 10; i++)
    {
        uint8_t py = y + 34 + (i * i) / 14;
        u8g2.drawPixel(x + 24 + i, py);
    }
}

inline void drawSmile(U8G2 &u8g2, uint8_t x, uint8_t y)
{
    for (int8_t i = -10; i <= 10; i++)
    {
        uint8_t py = y + 38 - (i * i) / 14;
        u8g2.drawPixel(x + 24 + i, py);
    }
}

// ─── Faces ───────────────────────────────────────────────────────────────────

// 😊 Happy — wide eyes, big arc smile
inline void drawFaceHappy(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    drawSmile(u8g2, x, y);
}

// 😢 Sad — droopy eyes, frown
inline void drawFaceSad(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    // Tear drops
    u8g2.drawVLine(x + 15, y + 23, 4);
    u8g2.drawDisc(x + 15, y + 27, 2);
    drawFrown(u8g2, x, y);
}

// 😟 Worried — raised inner brows, wavy mouth
inline void drawFaceWorried(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    // Worried brows — angled inward upward
    u8g2.drawLine(x + 10, y + 10, x + 18, y + 8);
    u8g2.drawLine(x + 38, y + 10, x + 30, y + 8);
    // Wavy mouth
    for (int8_t i = -10; i <= 10; i++)
    {
        uint8_t py = y + 37 + (i % 4 == 0 || i % 4 == 1 ? 1 : 0);
        u8g2.drawPixel(x + 24 + i, py);
        u8g2.drawPixel(x + 24 + i, py + 1);
    }
}

// 😇 Blessed — squinting happy eyes, halo, big smile
inline void drawFaceBlessed(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    // Halo above antenna
    u8g2.drawEllipse(x + 24, y - 10, 10, 3);
    _drawEyes(u8g2, x, y, true, true); // both squinting (happy squint)
    // Big wide smile
    for (int8_t i = -12; i <= 12; i++)
    {
        uint8_t py = y + 33 + (i * i) / 10;
        u8g2.drawPixel(x + 24 + i, py);
        u8g2.drawPixel(x + 24 + i, py + 1);
    }
    // Rosy cheeks (small filled circles)
    u8g2.drawDisc(x + 9, y + 26, 3);
    u8g2.drawDisc(x + 39, y + 26, 3);
}

// 😠 Angry — furrowed brows, tight flat mouth
inline void drawFaceAngry(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    // Angry brows — angled downward inward
    u8g2.drawLine(x + 10, y + 8, x + 18, y + 12);
    u8g2.drawLine(x + 38, y + 8, x + 30, y + 12);
    u8g2.drawLine(x + 10, y + 9, x + 18, y + 13);
    u8g2.drawLine(x + 38, y + 9, x + 30, y + 13);
    // Tight flat mouth
    u8g2.drawHLine(x + 14, y + 37, 20);
    u8g2.drawHLine(x + 14, y + 38, 20);
}

// 😲 Surprised — wide eyes, open mouth circle
inline void drawFaceSurprised(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawWideEyes(u8g2, x, y);
    // Raised brows
    u8g2.drawHLine(x + 10, y + 8, 10);
    u8g2.drawHLine(x + 28, y + 8, 10);
    // Open mouth — small oval
    u8g2.drawEllipse(x + 24, y + 37, 5, 4);
}

// 😴 Sleepy — half-closed eyes, Zs
inline void drawFaceSleepy(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    // Half-closed eyes — bottom half of circle only
    u8g2.drawDisc(x + 15, y + 17, 5);
    u8g2.drawBox(x + 10, y + 12, 10, 6); // erase top half with black box
    u8g2.drawDisc(x + 33, y + 17, 5);
    u8g2.drawBox(x + 28, y + 12, 10, 6);
    // Flat sleepy mouth
    u8g2.drawHLine(x + 16, y + 36, 16);
    // Z Z z
    u8g2.drawStr(x + 34, y + 10, "z");
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(x + 40, y + 5, "z");
}

// 🤔 Thinking — one eye normal, one squinted, mouth sideways
inline void drawFaceThinking(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, true); // right eye squinted
    // One raised brow
    u8g2.drawLine(x + 28, y + 9, x + 38, y + 11);
    // Sideways mouth (shifted right)
    u8g2.drawHLine(x + 20, y + 37, 14);
    u8g2.drawHLine(x + 20, y + 38, 14);
    u8g2.drawPixel(x + 20, y + 36);
    u8g2.drawPixel(x + 34, y + 39);
}

// 😎 Cool — sunglasses, smirk
inline void drawFaceCool(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    // Sunglasses — two filled rects connected by a bridge
    u8g2.drawRBox(x + 8, y + 13, 13, 9, 2);
    u8g2.drawRBox(x + 27, y + 13, 13, 9, 2);
    u8g2.drawHLine(x + 21, y + 16, 6); // bridge
    // Smirk — asymmetric
    for (int8_t i = -4; i <= 8; i++)
    {
        uint8_t py = y + 36 + (i > 0 ? (i * i) / 12 : 0);
        u8g2.drawPixel(x + 20 + i, py);
        u8g2.drawPixel(x + 20 + i, py + 1);
    }
}