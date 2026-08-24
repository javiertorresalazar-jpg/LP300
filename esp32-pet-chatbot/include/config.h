#pragma once

// ---------- Pantalla GC9A01 (redonda, SPI) ----------
// Ajustá estos pines a como quedaron cableados en tu protoboard.
#define TFT_CS    10
#define TFT_DC    9
#define TFT_RST   8
#define TFT_SCLK  12
#define TFT_MOSI  11
#define TFT_BLK   13   // backlight (opcional, podés atarlo directo a 3V3)

// ---------- Micrófono I2S (INMP441) - A AGREGAR ----------
#define MIC_I2S_PORT   I2S_NUM_0
#define MIC_WS_PIN     4   // L/R clock (WS)
#define MIC_SCK_PIN    5   // bit clock (SCK)
#define MIC_SD_PIN     6   // data out del mic -> data in del ESP32

// ---------- Parlante I2S (MAX98357A) - A AGREGAR ----------
#define SPK_I2S_PORT   I2S_NUM_1
#define SPK_BCLK_PIN   15
#define SPK_LRC_PIN    16
#define SPK_DIN_PIN    17

// ---------- Botón de "hablar" (push-to-talk) ----------
#define BTN_TALK_PIN   1   // a GND con pull-up interno

// ---------- Audio ----------
#define MIC_SAMPLE_RATE   16000   // Hz, lo que espera Gemini para el input
#define TTS_SAMPLE_RATE   24000   // Hz, lo que devuelve Gemini TTS
#define MAX_RECORD_SECONDS 8

// ---------- WiFi / Gemini ----------
// No subas secrets.h con tus credenciales reales al repo.
#include "secrets.h"

#define GEMINI_MODEL_CHAT "gemini-2.5-flash"
#define GEMINI_MODEL_TTS  "gemini-2.5-flash-preview-tts"
