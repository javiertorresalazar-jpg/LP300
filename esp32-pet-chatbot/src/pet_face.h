#pragma once
#include <Adafruit_GC9A01A.h>

enum class PetState {
    IDLE,
    LISTENING,
    THINKING,
    TALKING,
    HAPPY
};

class PetFace {
public:
    explicit PetFace(Adafruit_GC9A01A& tft);
    void begin();
    void setState(PetState state);
    // amplitude: 0.0-1.0, usado en TALKING para mover la boca (lip-sync simple)
    void update(float amplitude = 0.0f);

private:
    Adafruit_GC9A01A& _tft;
    PetState _state = PetState::IDLE;
    unsigned long _lastBlink = 0;
    unsigned long _nextBlinkDelay = 3000;
    bool _eyesClosed = false;
    float _mouthOpen = 0.0f;

    void drawBase();
    void drawEyes(bool closed);
    void drawMouth(float openAmount);
    void drawThinkingDots();
};
