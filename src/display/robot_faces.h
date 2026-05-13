#pragma once
#include <U8g2lib.h>

// ─── Layout ───────────────────────────────────────────────────────────────────
// All faces are 48x48, centered on 128x64 screen.
// Call any face function between clearBuffer() and sendBuffer().

static const uint8_t FACE_X = 40; // (128 - 48) / 2
static const uint8_t FACE_Y = 8;  // (64  - 48) / 2

// ─── Internal helpers ─────────────────────────────────────────────────────────

static void inline _drawFaceBase(U8G2 &u8g2, uint8_t x, uint8_t y)
{
    u8g2.drawRFrame(x, y, 48, 48, 8);
    u8g2.drawDisc(x, y + 16, 3);      // left ear
    u8g2.drawDisc(x + 48, y + 16, 3); // right ear
    u8g2.drawVLine(x + 24, y - 6, 6);
    u8g2.drawDisc(x + 24, y - 7, 2);
}

// eyeOffX/eyeOffY: pixel offset for idle/look direction (-3..3 range)
static void inline _drawEyes(U8G2 &u8g2, uint8_t x, uint8_t y,
                             bool leftSquint, bool rightSquint,
                             int8_t eyeOffX = 0, int8_t eyeOffY = 0)
{
    if (!leftSquint)
    {
        u8g2.drawDisc(x + 15 + eyeOffX, y + 17 + eyeOffY, 5);
        u8g2.drawPixel(x + 13 + eyeOffX, y + 15 + eyeOffY);
    }
    else
    {
        u8g2.drawHLine(x + 10, y + 17, 10);
        u8g2.drawHLine(x + 10, y + 18, 10);
    }
    if (!rightSquint)
    {
        u8g2.drawDisc(x + 33 + eyeOffX, y + 17 + eyeOffY, 5);
        u8g2.drawPixel(x + 31 + eyeOffX, y + 15 + eyeOffY);
    }
    else
    {
        u8g2.drawHLine(x + 28, y + 17, 10);
        u8g2.drawHLine(x + 28, y + 18, 10);
    }
}

static void inline _drawWideEyes(U8G2 &u8g2, uint8_t x, uint8_t y,
                                 int8_t eyeOffX = 0, int8_t eyeOffY = 0)
{
    u8g2.drawCircle(x + 15 + eyeOffX, y + 17 + eyeOffY, 6);
    u8g2.drawDisc(x + 15 + eyeOffX, y + 17 + eyeOffY, 4);
    u8g2.drawPixel(x + 13 + eyeOffX, y + 15 + eyeOffY);
    u8g2.drawCircle(x + 33 + eyeOffX, y + 17 + eyeOffY, 6);
    u8g2.drawDisc(x + 33 + eyeOffX, y + 17 + eyeOffY, 4);
    u8g2.drawPixel(x + 31 + eyeOffX, y + 15 + eyeOffY);
}

// Closed eyelid — drawn as two thin filled bars over the eye area
static void inline _drawBlinkEyes(U8G2 &u8g2, uint8_t x, uint8_t y)
{
    u8g2.drawBox(x + 10, y + 15, 10, 4); // left lid
    u8g2.drawBox(x + 28, y + 15, 10, 4); // right lid
}

// Animated sweat drop (position drifts downward via phase)
static void inline _drawSweatDrop(U8G2 &u8g2, uint8_t x, uint8_t y, uint8_t phase)
{
    uint8_t dy = phase % 12;
    uint8_t sx = x + 42, sy = y + 2 + dy;
    u8g2.drawDisc(sx, sy + 4, 3);
    u8g2.drawTriangle(sx - 2, sy + 4, sx + 2, sy + 4, sx, sy);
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

// ─── Static face functions (unchanged API) ────────────────────────────────────

inline void drawFaceHappy(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    drawSmile(u8g2, x, y);
}

inline void drawFaceSad(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    u8g2.drawVLine(x + 15, y + 23, 4);
    u8g2.drawDisc(x + 15, y + 27, 2);
    drawFrown(u8g2, x, y);
}

inline void drawFaceWorried(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    u8g2.drawLine(x + 10, y + 10, x + 18, y + 8);
    u8g2.drawLine(x + 38, y + 10, x + 30, y + 8);
    for (int8_t i = -10; i <= 10; i++)
    {
        uint8_t py = y + 37 + (i % 4 == 0 || i % 4 == 1 ? 1 : 0);
        u8g2.drawPixel(x + 24 + i, py);
        u8g2.drawPixel(x + 24 + i, py + 1);
    }
}

inline void drawFaceBlessed(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    u8g2.drawEllipse(x + 24, y - 10, 10, 3);
    _drawEyes(u8g2, x, y, true, true);
    for (int8_t i = -12; i <= 12; i++)
    {
        uint8_t py = y + 33 + (i * i) / 10;
        u8g2.drawPixel(x + 24 + i, py);
        u8g2.drawPixel(x + 24 + i, py + 1);
    }
    u8g2.drawDisc(x + 9, y + 26, 3);
    u8g2.drawDisc(x + 39, y + 26, 3);
}

inline void drawFaceAngry(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, false);
    u8g2.drawLine(x + 10, y + 8, x + 18, y + 12);
    u8g2.drawLine(x + 38, y + 8, x + 30, y + 12);
    u8g2.drawLine(x + 10, y + 9, x + 18, y + 13);
    u8g2.drawLine(x + 38, y + 9, x + 30, y + 13);
    u8g2.drawHLine(x + 14, y + 37, 20);
    u8g2.drawHLine(x + 14, y + 38, 20);
}

inline void drawFaceSurprised(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawWideEyes(u8g2, x, y);
    u8g2.drawHLine(x + 10, y + 8, 10);
    u8g2.drawHLine(x + 28, y + 8, 10);
    u8g2.drawEllipse(x + 24, y + 37, 5, 4);
}

inline void drawFaceSleepy(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    u8g2.drawDisc(x + 15, y + 17, 5);
    u8g2.drawBox(x + 10, y + 12, 10, 6);
    u8g2.drawDisc(x + 33, y + 17, 5);
    u8g2.drawBox(x + 28, y + 12, 10, 6);
    u8g2.drawHLine(x + 16, y + 36, 16);
    u8g2.drawStr(x + 34, y + 10, "z");
    u8g2.setFont(u8g2_font_4x6_tr);
    u8g2.drawStr(x + 40, y + 5, "z");
}

inline void drawFaceThinking(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    _drawEyes(u8g2, x, y, false, true);
    u8g2.drawLine(x + 28, y + 9, x + 38, y + 11);
    u8g2.drawHLine(x + 20, y + 37, 14);
    u8g2.drawHLine(x + 20, y + 38, 14);
    u8g2.drawPixel(x + 20, y + 36);
    u8g2.drawPixel(x + 34, y + 39);
}

inline void drawFaceCool(U8G2 &u8g2, uint8_t x = FACE_X, uint8_t y = FACE_Y)
{
    _drawFaceBase(u8g2, x, y);
    u8g2.drawRBox(x + 8, y + 13, 13, 9, 2);
    u8g2.drawRBox(x + 27, y + 13, 13, 9, 2);
    u8g2.drawHLine(x + 21, y + 16, 6);
    for (int8_t i = -4; i <= 8; i++)
    {
        uint8_t py = y + 36 + (i > 0 ? (i * i) / 12 : 0);
        u8g2.drawPixel(x + 20 + i, py);
        u8g2.drawPixel(x + 20 + i, py + 1);
    }
}

// ─── FaceAnimator ─────────────────────────────────────────────────────────────
//
// Drop-in animator. Usage in loop():
//
//   static FaceAnimator anim(u8g2);
//   anim.setEmotion("HAPPY");
//   anim.setTemperature(22.5f);   // drives shiver/sweat effects
//   anim.setIdle(true);           // enables random eye wander
//   anim.update();                // call once per loop — handles clear+send
//
// Emotions: "HAPPY" "SAD" "WORRIED" "BLESSED" "ANGRY"
//           "SURPRISED" "SLEEPY" "THINKING" "COOL" "ALERT"

class FaceAnimator
{
public:
    explicit FaceAnimator(U8G2 &u8g2,
                          uint8_t x = FACE_X,
                          uint8_t y = FACE_Y)
        : _u8g2(u8g2), _x(x), _y(y) {}

    // ── Public controls ───────────────────────────────────────────────────────

    void setEmotion(const String &e, bool permanent = false)
    {
        if (e == _emotion)
            return;
        _emotion = e;
        _emotionSetAt = millis();
        _revertAfterMs = permanent ? 0 : 15000;
        _eyeOffX = 0;
        _eyeOffY = 0;
    }

    // Drives temperature-based effects (shiver < 5°C, sweat > 35°C)
    void setTemperature(float t) { _temperature = t; }

    // When idle=true the eyes wander randomly every few seconds
    void setIdle(bool idle) { _idle = idle; }

    void _tickRevert(uint32_t now)
    {
        if (_revertAfterMs == 0)
            return;
        if (_emotion == _defaultEmotion)
            return;
        if ((now - _emotionSetAt) >= _revertAfterMs)
            setEmotion(_defaultEmotion, true); // permanent=true so it doesn't revert again
    }

    // Call once per loop() — handles clearBuffer/sendBuffer internally
    void update()
    {

        uint32_t now = millis();
        _tickRevert(now);
        _tickBlink(now);
        _tickIdleGaze(now);
        _tickShiver(now);
        _tickSweat(now);

        _u8g2.clearBuffer();
        _u8g2.setFont(u8g2_font_6x10_tr);
        _render();
        _u8g2.sendBuffer();
    }

    void setDefaultEmotion(const String &e) { _defaultEmotion = e; }

private:
    U8G2 &_u8g2;
    uint8_t _x, _y;

    // Emotions
    uint32_t _emotionSetAt = 0;
    uint32_t _revertAfterMs = 15000; // 0 = never revert
    String _defaultEmotion = "HAPPY";
    String _emotion = "HAPPY";
    float _temperature = 22.0f;
    bool _idle = false;

    // Blink state
    bool _blinking = false;
    uint32_t _blinkStart = 0;
    uint32_t _lastBlink = 0;
    uint32_t _nextBlinkInterval = 3000;
    static const uint16_t BLINK_HOLD_MS = 90;

    // Idle gaze
    int8_t _eyeOffX = 0;
    int8_t _eyeOffY = 0;
    int8_t _eyeTargetX = 0;
    int8_t _eyeTargetY = 0;
    uint32_t _lastGaze = 0;
    uint32_t _nextGazeMove = 3000;

    // Shiver (cold)
    int8_t _shiverOff = 0;
    uint32_t _lastShiver = 0;

    // Sweat
    uint8_t _sweatPhase = 0;
    uint32_t _lastSweat = 0;

    // ── Tick helpers ──────────────────────────────────────────────────────────

    void _tickBlink(uint32_t now)
    {
        if (!_blinking && (now - _lastBlink) >= _nextBlinkInterval)
        {
            _blinking = true;
            _blinkStart = now;
        }
        if (_blinking && (now - _blinkStart) >= BLINK_HOLD_MS)
        {
            _blinking = false;
            _lastBlink = now;
            _nextBlinkInterval = 2500 + _rand(3500);
        }
    }

    void _tickIdleGaze(uint32_t now)
    {
        if (!_idle)
            return;
        if ((now - _lastGaze) >= _nextGazeMove)
        {
            _lastGaze = now;
            _nextGazeMove = 2000 + _rand(4000);
            // Pick a new target: center, or a nudge in one of 8 directions
            const int8_t dirs[] = {-3, 0, 3};
            _eyeTargetX = dirs[_rand(3)];
            _eyeTargetY = dirs[_rand(3)];
        }
        // Smoothly step toward target (1 px per update, ~50 ms cadence)
        if (_eyeOffX < _eyeTargetX)
            _eyeOffX++;
        else if (_eyeOffX > _eyeTargetX)
            _eyeOffX--;
        if (_eyeOffY < _eyeTargetY)
            _eyeOffY++;
        else if (_eyeOffY > _eyeTargetY)
            _eyeOffY--;
    }

    void _tickShiver(uint32_t now)
    {
        if (_temperature >= 5.0f)
        {
            _shiverOff = 0;
            return;
        }
        if ((now - _lastShiver) >= 80) // fast alternation
        {
            _lastShiver = now;
            _shiverOff = (_shiverOff == 0) ? ((_rand(2) ? 1 : -1)) : 0;
        }
    }

    void _tickSweat(uint32_t now)
    {
        if (_temperature <= 35.0f)
            return;
        if ((now - _lastSweat) >= 120)
        {
            _lastSweat = now;
            _sweatPhase++;
        }
    }

    // ── Render ────────────────────────────────────────────────────────────────

    void _render()
    {
        // Horizontal shiver offset applied to whole face x position
        uint8_t rx = _x + _shiverOff;

        if (_blinking)
        {
            // Draw face base + mouth only, replace eyes with closed lids
            _drawBase(rx);
            _drawMouth(rx);

            if (_blinking)
            {
                _drawBase(rx);
                _drawMouth(rx);
                // SAD: keep tear during blink
                if (_emotion == "SAD")
                {
                    _u8g2.drawVLine(rx + 15, _y + 23, 4);
                    _u8g2.drawDisc(rx + 15, _y + 27, 2);
                }
                // THINKING: keep the raised brow visible
                if (_emotion == "THINKING")
                    _u8g2.drawLine(rx + 28, _y + 9, rx + 38, _y + 11);
                // WORRIED: keep brows
                if (_emotion == "WORRIED")
                {
                    _u8g2.drawLine(rx + 10, _y + 10, rx + 18, _y + 8);
                    _u8g2.drawLine(rx + 38, _y + 10, rx + 30, _y + 8);
                }
                // ANGRY/ALERT: keep brows
                if (_emotion == "ANGRY" || _emotion == "ALERT")
                {
                    _u8g2.drawLine(rx + 10, _y + 8, rx + 18, _y + 12);
                    _u8g2.drawLine(rx + 38, _y + 8, rx + 30, _y + 12);
                    _u8g2.drawLine(rx + 10, _y + 9, rx + 18, _y + 13);
                    _u8g2.drawLine(rx + 38, _y + 9, rx + 30, _y + 13);
                }
                _drawBlinkEyes(_u8g2, rx, _y);
            }
        }
        else if (_emotion == "HAPPY")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _drawEyes(_u8g2, rx, _y, false, false, _eyeOffX, _eyeOffY);
            drawSmile(_u8g2, rx, _y);
        }
        else if (_emotion == "SAD")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _drawEyes(_u8g2, rx, _y, false, false, _eyeOffX, _eyeOffY);
            _u8g2.drawVLine(rx + 15, _y + 23, 4);
            _u8g2.drawDisc(rx + 15, _y + 27, 2);
            drawFrown(_u8g2, rx, _y);
        }
        else if (_emotion == "WORRIED")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _drawEyes(_u8g2, rx, _y, false, false, _eyeOffX, _eyeOffY);
            _u8g2.drawLine(rx + 10, _y + 10, rx + 18, _y + 8);
            _u8g2.drawLine(rx + 38, _y + 10, rx + 30, _y + 8);
            for (int8_t i = -10; i <= 10; i++)
            {
                uint8_t py = _y + 37 + (i % 4 == 0 || i % 4 == 1 ? 1 : 0);
                _u8g2.drawPixel(rx + 24 + i, py);
                _u8g2.drawPixel(rx + 24 + i, py + 1);
            }
        }
        else if (_emotion == "BLESSED")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _u8g2.drawEllipse(rx + 24, _y - 10, 10, 3);
            _drawEyes(_u8g2, rx, _y, true, true, 0, 0);
            for (int8_t i = -12; i <= 12; i++)
            {
                uint8_t py = _y + 33 + (i * i) / 10;
                _u8g2.drawPixel(rx + 24 + i, py);
                _u8g2.drawPixel(rx + 24 + i, py + 1);
            }
            _u8g2.drawDisc(rx + 9, _y + 26, 3);
            _u8g2.drawDisc(rx + 39, _y + 26, 3);
        }
        else if (_emotion == "ANGRY" || _emotion == "ALERT")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _drawEyes(_u8g2, rx, _y, false, false, _eyeOffX, _eyeOffY);
            _u8g2.drawLine(rx + 10, _y + 8, rx + 18, _y + 12);
            _u8g2.drawLine(rx + 38, _y + 8, rx + 30, _y + 12);
            _u8g2.drawLine(rx + 10, _y + 9, rx + 18, _y + 13);
            _u8g2.drawLine(rx + 38, _y + 9, rx + 30, _y + 13);
            _u8g2.drawHLine(rx + 14, _y + 37, 20);
            _u8g2.drawHLine(rx + 14, _y + 38, 20);
            // ALERT: extra exclamation mark in top-right of face
            if (_emotion == "ALERT")
            {
                _u8g2.drawVLine(rx + 43, _y + 6, 6);
                _u8g2.drawPixel(rx + 43, _y + 14);
            }
        }
        else if (_emotion == "SURPRISED")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _drawWideEyes(_u8g2, rx, _y, _eyeOffX, _eyeOffY);
            _u8g2.drawHLine(rx + 10, _y + 8, 10);
            _u8g2.drawHLine(rx + 28, _y + 8, 10);
            _u8g2.drawEllipse(rx + 24, _y + 37, 5, 4);
        }
        else if (_emotion == "SLEEPY")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _u8g2.drawDisc(rx + 15, _y + 17, 5);
            _u8g2.drawBox(rx + 10, _y + 12, 10, 6);
            _u8g2.drawDisc(rx + 33, _y + 17, 5);
            _u8g2.drawBox(rx + 28, _y + 12, 10, 6);
            _u8g2.drawHLine(rx + 16, _y + 36, 16);
            _u8g2.drawStr(rx + 34, _y + 10, "z");
            _u8g2.setFont(u8g2_font_4x6_tr);
            _u8g2.drawStr(rx + 40, _y + 5, "z");
            _u8g2.setFont(u8g2_font_6x10_tr);
        }
        else if (_emotion == "THINKING")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _drawEyes(_u8g2, rx, _y, false, true, _eyeOffX, _eyeOffY);
            _u8g2.drawLine(rx + 28, _y + 9, rx + 38, _y + 11);
            _u8g2.drawHLine(rx + 20, _y + 37, 14);
            _u8g2.drawHLine(rx + 20, _y + 38, 14);
            _u8g2.drawPixel(rx + 20, _y + 36);
            _u8g2.drawPixel(rx + 34, _y + 39);
        }
        else if (_emotion == "COOL")
        {
            _drawFaceBase(_u8g2, rx, _y);
            _u8g2.drawRBox(rx + 8, _y + 13, 13, 9, 2);
            _u8g2.drawRBox(rx + 27, _y + 13, 13, 9, 2);
            _u8g2.drawHLine(rx + 21, _y + 16, 6);
            for (int8_t i = -4; i <= 8; i++)
            {
                uint8_t py = _y + 36 + (i > 0 ? (i * i) / 12 : 0);
                _u8g2.drawPixel(rx + 20 + i, py);
                _u8g2.drawPixel(rx + 20 + i, py + 1);
            }
        }

        // Sweat overlay — drawn on top regardless of emotion
        if (_temperature > 35.0f)
            _drawSweatDrop(_u8g2, rx, _y, _sweatPhase);
    }

    // Thin wrappers so blink path can reuse base+mouth without full face
    void _drawBase(uint8_t rx) { _drawFaceBase(_u8g2, rx, _y); }

    void _drawMouth(uint8_t rx)
    {
        if (_emotion == "HAPPY" || _emotion == "BLESSED")
            drawSmile(_u8g2, rx, _y);
        else if (_emotion == "SAD")
            drawFrown(_u8g2, rx, _y);
        else if (_emotion == "WORRIED")
            for (int8_t i = -10; i <= 10; i++)
            {
                uint8_t py = _y + 37 + (i % 4 == 0 || i % 4 == 1 ? 1 : 0);
                _u8g2.drawPixel(rx + 24 + i, py);
                _u8g2.drawPixel(rx + 24 + i, py + 1);
            }
        else if (_emotion == "THINKING")
        {
            _u8g2.drawHLine(rx + 20, _y + 37, 14);
            _u8g2.drawHLine(rx + 20, _y + 38, 14);
            _u8g2.drawPixel(rx + 20, _y + 36);
            _u8g2.drawPixel(rx + 34, _y + 39);
        }
        else if (_emotion == "COOL")
            for (int8_t i = -4; i <= 8; i++)
            {
                uint8_t py = _y + 36 + (i > 0 ? (i * i) / 12 : 0);
                _u8g2.drawPixel(rx + 20 + i, py);
                _u8g2.drawPixel(rx + 20 + i, py + 1);
            }
        else if (_emotion == "SURPRISED")
            _u8g2.drawEllipse(rx + 24, _y + 37, 5, 4);
        else // ANGRY, ALERT, SLEEPY, neutral fallback
        {
            _u8g2.drawHLine(rx + 14, _y + 37, 20);
            _u8g2.drawHLine(rx + 14, _y + 38, 20);
        }
    }

    // Simple deterministic pseudo-random (no seed needed, good enough for UI)
    static uint32_t _rand(uint32_t n)
    {
        static uint32_t s = 0xDEADBEEF;
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s % n;
    }
};