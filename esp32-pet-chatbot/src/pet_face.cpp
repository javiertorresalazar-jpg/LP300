#include "pet_face.h"

namespace {
constexpr int16_t SCREEN_W = 240;
constexpr int16_t SCREEN_H = 240;
constexpr int16_t CX = SCREEN_W / 2;
constexpr int16_t CY = SCREEN_H / 2 - 10;
constexpr int16_t EYE_DX = 45;
constexpr int16_t EYE_R = 20;
constexpr int16_t PUPIL_R = 9;
constexpr uint16_t COL_BG = GC9A01A_BLACK;
constexpr uint16_t COL_EYE = GC9A01A_WHITE;
constexpr uint16_t COL_PUPIL = 0x03BF; // celeste
constexpr uint16_t COL_MOUTH = 0xFA69; // rosado
}

PetFace::PetFace(Adafruit_GC9A01A& tft) : _tft(tft) {}

void PetFace::begin() {
    _tft.fillScreen(COL_BG);
    drawBase();
}

void PetFace::setState(PetState state) {
    _state = state;
    if (state == PetState::HAPPY) {
        _eyesClosed = false;
    }
}

void PetFace::drawBase() {
    _tft.fillScreen(COL_BG);
    drawEyes(false);
    drawMouth(0.0f);
}

void PetFace::drawEyes(bool closed) {
    // Borra la zona de ojos antes de redibujar
    _tft.fillRect(CX - EYE_DX - EYE_R - 4, CY - EYE_R - 4, 2 * (EYE_DX + EYE_R + 4), 2 * EYE_R + 8, COL_BG);

    for (int side = -1; side <= 1; side += 2) {
        int16_t ex = CX + side * EYE_DX;
        if (closed) {
            _tft.fillRoundRect(ex - EYE_R, CY - 3, 2 * EYE_R, 6, 3, COL_EYE);
        } else {
            _tft.fillCircle(ex, CY, EYE_R, COL_EYE);
            _tft.fillCircle(ex, CY, PUPIL_R, COL_PUPIL);
            _tft.fillCircle(ex - 3, CY - 3, 3, COL_EYE); // brillo
        }
    }
}

void PetFace::drawMouth(float openAmount) {
    int16_t w = 60;
    int16_t hMax = 30;
    int16_t h = 6 + static_cast<int16_t>(openAmount * hMax);
    int16_t y = CY + 55;

    _tft.fillRect(CX - w / 2 - 4, y - hMax / 2 - 4, w + 8, hMax + 8, COL_BG);
    _tft.fillRoundRect(CX - w / 2, y - h / 2, w, h, h / 3, COL_MOUTH);
}

void PetFace::drawThinkingDots() {
    static uint8_t frame = 0;
    frame = (frame + 1) % 3;
    int16_t y = CY + 60;
    _tft.fillRect(CX - 40, y - 6, 80, 12, COL_BG);
    for (uint8_t i = 0; i < 3; i++) {
        uint16_t c = (i == frame) ? COL_MOUTH : 0x39C7; // gris
        _tft.fillCircle(CX - 20 + i * 20, y, 5, c);
    }
}

void PetFace::update(float amplitude) {
    unsigned long now = millis();

    switch (_state) {
        case PetState::IDLE:
        case PetState::LISTENING:
        case PetState::HAPPY:
            if (now - _lastBlink > _nextBlinkDelay) {
                _eyesClosed = !_eyesClosed;
                drawEyes(_eyesClosed);
                _lastBlink = now;
                _nextBlinkDelay = _eyesClosed ? 150 : (2000 + random(3000));
            }
            drawMouth(_state == PetState::HAPPY ? 0.6f : 0.0f);
            break;

        case PetState::THINKING:
            drawEyes(false);
            drawThinkingDots();
            break;

        case PetState::TALKING:
            drawEyes(false);
            // suaviza el movimiento de boca según la amplitud del audio que se reproduce
            _mouthOpen = _mouthOpen * 0.5f + amplitude * 0.5f;
            drawMouth(_mouthOpen);
            break;
    }
}
