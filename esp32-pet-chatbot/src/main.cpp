#include <Arduino.h>
#include <WiFi.h>
#include <SPI.h>
#include <Adafruit_GC9A01A.h>
#include "config.h"
#include "pet_face.h"
#include "audio_io.h"
#include "gemini_api.h"

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
PetFace face(tft);
AudioIO audio;
GeminiAPI gemini;

bool buttonHeld() {
    return digitalRead(BTN_TALK_PIN) == LOW;
}

void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Conectando WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(300);
        Serial.print(".");
    }
    Serial.printf("\nWiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
}

void setup() {
    Serial.begin(115200);
    delay(300);

    pinMode(BTN_TALK_PIN, INPUT_PULLUP);
    if (TFT_BLK >= 0) {
        pinMode(TFT_BLK, OUTPUT);
        digitalWrite(TFT_BLK, HIGH);
    }

    SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
    tft.begin();
    tft.setRotation(0);
    face.begin();

    if (!audio.begin()) {
        Serial.println("ERROR: no se pudo inicializar I2S (revisá pines de mic/parlante)");
    }

    connectWiFi();
    face.setState(PetState::IDLE);
    Serial.println("Listo. Mantené presionado el boton para hablarle a tu mascota.");
}

void loop() {
    face.setState(PetState::IDLE);

    // Espera a que se presione el botón
    while (!buttonHeld()) {
        face.update();
        delay(30);
    }

    // --- Grabando ---
    face.setState(PetState::LISTENING);
    face.update();
    Serial.println("Grabando...");

    size_t numSamples = 0;
    int16_t* recorded = audio.recordWhileHeld(buttonHeld, MIC_SAMPLE_RATE, MAX_RECORD_SECONDS, numSamples);

    if (!recorded || numSamples < MIC_SAMPLE_RATE / 4) {
        Serial.println("Grabación muy corta, ignorando.");
        if (recorded) free(recorded);
        return;
    }

    // --- Pensando: manda audio a Gemini y espera texto ---
    face.setState(PetState::THINKING);
    face.update();
    Serial.println("Pensando...");

    String reply = gemini.chatWithAudio(recorded, numSamples, MIC_SAMPLE_RATE);
    free(recorded);

    if (reply.isEmpty()) {
        Serial.println("Sin respuesta de Gemini.");
        return;
    }
    Serial.printf("Mascota dice: %s\n", reply.c_str());

    // --- Texto a voz ---
    size_t ttsSamples = 0;
    uint32_t ttsRate = TTS_SAMPLE_RATE;
    int16_t* ttsAudio = gemini.textToSpeech(reply, ttsSamples, ttsRate);

    if (!ttsAudio) {
        Serial.println("No se pudo generar audio TTS.");
        return;
    }

    // --- Hablando: reproduce y anima la boca en sincro con la amplitud de cada chunk ---
    face.setState(PetState::TALKING);
    audio.play(ttsAudio, ttsSamples, ttsRate, [](float amp) {
        face.update(amp);
    });
    free(ttsAudio);

    face.setState(PetState::HAPPY);
    unsigned long happyUntil = millis() + 1500;
    while (millis() < happyUntil) {
        face.update();
        delay(30);
    }
}
