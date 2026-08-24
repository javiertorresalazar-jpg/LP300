#include "audio_io.h"
#include "config.h"
#include <math.h>

namespace {
constexpr size_t CHUNK_SAMPLES = 512;
}

bool AudioIO::begin() {
    // ---- Mic (RX) ----
    i2s_config_t micCfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = MIC_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT, // INMP441 entrega 32 bits, quedamos con los 16 altos
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
        .use_apll = false,
    };
    i2s_pin_config_t micPins = {
        .bck_io_num = MIC_SCK_PIN,
        .ws_io_num = MIC_WS_PIN,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = MIC_SD_PIN,
    };
    _micReady = (i2s_driver_install(MIC_I2S_PORT, &micCfg, 0, nullptr) == ESP_OK) &&
                (i2s_set_pin(MIC_I2S_PORT, &micPins) == ESP_OK);

    // ---- Speaker (TX) ----
    i2s_config_t spkCfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = TTS_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 4,
        .dma_buf_len = 256,
        .use_apll = false,
    };
    i2s_pin_config_t spkPins = {
        .bck_io_num = SPK_BCLK_PIN,
        .ws_io_num = SPK_LRC_PIN,
        .data_out_num = SPK_DIN_PIN,
        .data_in_num = I2S_PIN_NO_CHANGE,
    };
    _spkReady = (i2s_driver_install(SPK_I2S_PORT, &spkCfg, 0, nullptr) == ESP_OK) &&
                (i2s_set_pin(SPK_I2S_PORT, &spkPins) == ESP_OK);

    return _micReady && _spkReady;
}

int16_t* AudioIO::recordWhileHeld(bool (*isHeld)(), uint32_t sampleRate, uint32_t maxSeconds, size_t& outSamples) {
    outSamples = 0;
    if (!_micReady) return nullptr;

    size_t maxSamples = sampleRate * maxSeconds;
    auto* buffer = static_cast<int16_t*>(heap_caps_malloc(maxSamples * sizeof(int16_t), MALLOC_CAP_SPIRAM));
    if (!buffer) return nullptr;

    int32_t raw[CHUNK_SAMPLES];
    size_t written = 0;

    while (isHeld() && written < maxSamples) {
        size_t bytesRead = 0;
        i2s_read(MIC_I2S_PORT, raw, sizeof(raw), &bytesRead, portMAX_DELAY);
        size_t samplesRead = bytesRead / sizeof(int32_t);
        size_t toCopy = min(samplesRead, maxSamples - written);
        for (size_t i = 0; i < toCopy; i++) {
            buffer[written++] = static_cast<int16_t>(raw[i] >> 16); // 32b -> 16b
        }
    }

    outSamples = written;
    return buffer;
}

void AudioIO::play(const int16_t* pcm, size_t numSamples, uint32_t sampleRate,
                     void (*onChunk)(float amplitude)) {
    if (!_spkReady || !pcm) return;

    i2s_set_sample_rates(SPK_I2S_PORT, sampleRate);

    for (size_t offset = 0; offset < numSamples; offset += CHUNK_SAMPLES) {
        size_t n = min(CHUNK_SAMPLES, numSamples - offset);

        if (onChunk) {
            double sumSq = 0;
            for (size_t i = 0; i < n; i++) {
                double s = pcm[offset + i] / 32768.0;
                sumSq += s * s;
            }
            float rms = static_cast<float>(sqrt(sumSq / n));
            onChunk(min(1.0f, rms * 4.0f)); // ganancia para que se note en pantalla
        }

        size_t bytesWritten = 0;
        i2s_write(SPK_I2S_PORT, &pcm[offset], n * sizeof(int16_t), &bytesWritten, portMAX_DELAY);
    }
}
