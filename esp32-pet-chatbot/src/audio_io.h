#pragma once
#include <Arduino.h>
#include <driver/i2s.h>

// Maneja el micrófono INMP441 (entrada) y el ampli MAX98357A (salida), ambos I2S.
class AudioIO {
public:
    bool begin();

    // Graba mientras isHeld() devuelva true, hasta maxSeconds. Devuelve PCM 16-bit mono.
    // El buffer se aloja en PSRAM y el caller es dueño de liberarlo con free().
    int16_t* recordWhileHeld(bool (*isHeld)(), uint32_t sampleRate, uint32_t maxSeconds, size_t& outSamples);

    // Reproduce PCM 16-bit mono. onChunk se llama con la amplitud (0-1) de cada bloque,
    // útil para animar la boca de la mascota en sincro con el audio.
    void play(const int16_t* pcm, size_t numSamples, uint32_t sampleRate,
               void (*onChunk)(float amplitude) = nullptr);

private:
    bool _micReady = false;
    bool _spkReady = false;
};
