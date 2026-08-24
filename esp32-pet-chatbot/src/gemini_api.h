#pragma once
#include <Arduino.h>

class GeminiAPI {
public:
    // Envía audio PCM16 mono (16kHz) grabado del usuario y devuelve la respuesta en texto,
    // generada con la personalidad de mascota definida en el system prompt.
    String chatWithAudio(const int16_t* pcm, size_t numSamples, uint32_t sampleRate);

    // Convierte texto a voz. Devuelve un buffer PCM16 mono en PSRAM (dueño: el caller, usar free()),
    // o nullptr si falla. outSamples y outSampleRate quedan completados.
    int16_t* textToSpeech(const String& text, size_t& outSamples, uint32_t& outSampleRate);

private:
    String _postJson(const String& url, const String& body);
};
