#include "gemini_api.h"
#include "config.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <mbedtls/base64.h>
#include <vector>

namespace {

const char* PET_PERSONALITY =
    "Sos una mascota virtual tierna y juguetona que vive en una pantalla redonda. "
    "Respondé siempre en espanol, en 1 o 2 oraciones cortas, con tono carinoso y "
    "un poco infantil, como si fueras un cachorro robot. Nunca respondas con listas ni markdown.";

// Extrae el valor de un campo string simple dentro de un JSON grande sin parsearlo entero.
// Útil para "data" (base64 de audio), que puede pesar cientos de KB.
String extractJsonStringField(const String& json, const char* key) {
    String needle = String("\"") + key + "\":\"";
    int start = json.indexOf(needle);
    if (start < 0) return "";
    start += needle.length();
    int end = json.indexOf('"', start);
    if (end < 0) return "";
    return json.substring(start, end);
}

String base64Encode(const uint8_t* data, size_t len) {
    size_t outLen = 0;
    mbedtls_base64_encode(nullptr, 0, &outLen, data, len);
    String out;
    out.reserve(outLen);
    std::vector<unsigned char> buf(outLen);
    size_t written = 0;
    mbedtls_base64_encode(buf.data(), outLen, &written, data, len);
    out.concat(reinterpret_cast<char*>(buf.data()), written);
    return out;
}

} // namespace

String GeminiAPI::_postJson(const String& url, const String& body) {
    WiFiClientSecure client;
    client.setInsecure(); // prototipo: sin pinning de certificado. Ver README para producción.

    HTTPClient https;
    if (!https.begin(client, url)) return "";
    https.addHeader("Content-Type", "application/json");
    https.setTimeout(20000);

    int code = https.POST(body);
    String response;
    if (code == HTTP_CODE_OK) {
        response = https.getString();
    } else {
        Serial.printf("[Gemini] HTTP error %d: %s\n", code, https.getString().c_str());
    }
    https.end();
    return response;
}

String GeminiAPI::chatWithAudio(const int16_t* pcm, size_t numSamples, uint32_t sampleRate) {
    String audioB64 = base64Encode(reinterpret_cast<const uint8_t*>(pcm), numSamples * sizeof(int16_t));

    String url = String("https://generativelanguage.googleapis.com/v1beta/models/") +
                 GEMINI_MODEL_CHAT + ":generateContent?key=" + GEMINI_API_KEY;

    String body;
    body.reserve(audioB64.length() + 512);
    body += "{\"system_instruction\":{\"parts\":[{\"text\":\"";
    body += PET_PERSONALITY;
    body += "\"}]},\"contents\":[{\"parts\":[{\"inline_data\":{\"mime_type\":\"audio/pcm;rate=";
    body += String(sampleRate);
    body += "\",\"data\":\"";
    body += audioB64;
    body += "\"}}]}],\"generationConfig\":{\"maxOutputTokens\":120}}";

    String response = _postJson(url, body);
    if (response.isEmpty()) return "";

    // La respuesta de texto es chica: sí conviene parsearla con ArduinoJson.
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, response);
    if (err) {
        Serial.printf("[Gemini] JSON parse error: %s\n", err.c_str());
        return "";
    }
    const char* text = doc["candidates"][0]["content"]["parts"][0]["text"] | "";
    return String(text);
}

int16_t* GeminiAPI::textToSpeech(const String& text, size_t& outSamples, uint32_t& outSampleRate) {
    outSamples = 0;
    outSampleRate = TTS_SAMPLE_RATE;

    String url = String("https://generativelanguage.googleapis.com/v1beta/models/") +
                 GEMINI_MODEL_TTS + ":generateContent?key=" + GEMINI_API_KEY;

    String escaped = text;
    escaped.replace("\"", "\\\"");

    String body = "{\"contents\":[{\"parts\":[{\"text\":\"" + escaped + "\"}]}],";
    body += "\"generationConfig\":{\"responseModalities\":[\"AUDIO\"],";
    body += "\"speechConfig\":{\"voiceConfig\":{\"prebuiltVoiceConfig\":{\"voiceName\":\"Kore\"}}}}}";

    String response = _postJson(url, body);
    if (response.isEmpty()) return nullptr;

    String audioB64 = extractJsonStringField(response, "data");
    if (audioB64.isEmpty()) {
        Serial.println("[Gemini] TTS: no vino audio en la respuesta");
        return nullptr;
    }

    size_t decodedLen = 0;
    mbedtls_base64_decode(nullptr, 0, &decodedLen,
                           reinterpret_cast<const unsigned char*>(audioB64.c_str()), audioB64.length());

    auto* pcm = static_cast<int16_t*>(heap_caps_malloc(decodedLen, MALLOC_CAP_SPIRAM));
    if (!pcm) return nullptr;

    size_t written = 0;
    int rc = mbedtls_base64_decode(reinterpret_cast<unsigned char*>(pcm), decodedLen, &written,
                                    reinterpret_cast<const unsigned char*>(audioB64.c_str()), audioB64.length());
    if (rc != 0) {
        free(pcm);
        return nullptr;
    }

    outSamples = written / sizeof(int16_t);
    return pcm;
}
