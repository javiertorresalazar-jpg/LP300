# Mascota Chatbot con ESP32-S3

Mascota virtual en una pantalla redonda que escucha lo que le decís (botón
para hablar), te responde con voz usando Gemini, y anima ojos/boca acorde al
estado (dormida, escuchando, pensando, hablando, feliz).

## Hardware

| Componente                          | Ya lo tenés | Notas |
|--------------------------------------|:-----------:|-------|
| ESP32-S3 (N16R8, 16MB flash/8MB PSRAM) | ✅ | necesita PSRAM habilitada, ya está en `platformio.ini` |
| Pantalla redonda GC9A01 1.28" SPI    | ✅ | |
| Micrófono I2S **INMP441**            | ❌ agregar | ~$3, mono, digital |
| Ampli I2S **MAX98357A** + parlante 4-8Ω 3W | ❌ agregar | mono, clase D |
| Pulsador (push-to-talk)              | ❌ agregar | a GND, con pull-up interno |

### Wiring pantalla GC9A01 (ajustá si tu cableado ya es distinto)

| Pantalla | ESP32-S3 |
|----------|----------|
| VCC      | 3V3      |
| GND      | GND      |
| SCL      | GPIO 12  |
| SDA      | GPIO 11  |
| RES      | GPIO 8   |
| DC       | GPIO 9   |
| CS       | GPIO 10  |
| BLK      | GPIO 13  |

### Wiring micrófono INMP441

| INMP441 | ESP32-S3 |
|---------|----------|
| VDD     | 3V3      |
| GND     | GND      |
| L/R     | GND (canal izquierdo) |
| WS      | GPIO 4   |
| SCK     | GPIO 5   |
| SD      | GPIO 6   |

### Wiring ampli MAX98357A

| MAX98357A | ESP32-S3 |
|-----------|----------|
| VIN       | 5V (o 3V3, revisá tu módulo) |
| GND       | GND      |
| BCLK      | GPIO 15  |
| LRC       | GPIO 16  |
| DIN       | GPIO 17  |
| Salida +/-| al parlante |

### Botón

Un pin a GND (GPIO 1), configurado con `INPUT_PULLUP` — no necesita resistencia externa.

Todos los pines se pueden cambiar en `include/config.h`.

## Software

1. Instalá [PlatformIO](https://platformio.org/) (extensión de VS Code o CLI).
2. Copiá `include/secrets_example.h` a `include/secrets.h` y completá:
   - `WIFI_SSID` / `WIFI_PASSWORD`
   - `GEMINI_API_KEY` (generala gratis en https://aistudio.google.com/apikey)
3. Conectá el ESP32-S3 por USB y compilá/subí:
   ```bash
   pio run -t upload
   pio device monitor
   ```

## Cómo funciona

1. Mantenés presionado el botón → la mascota "escucha" y graba tu voz (I2S mic, 16kHz).
2. Al soltar, el audio se manda directo a Gemini (`gemini-2.5-flash`, entiende audio)
   con un system prompt que le da personalidad de mascota tierna.
3. La respuesta en texto se convierte a voz con el modelo de TTS nativo de Gemini
   (`gemini-2.5-flash-preview-tts`).
4. El audio se reproduce por el parlante y la boca se anima en sincro según la
   amplitud de cada bloque de audio (lip-sync simple).

Todo el flujo es "push-to-talk": no hay wake word ni escucha continua, así
evitás falsos positivos y consumo de datos innecesario.

## Notas de producción

- `WiFiClientSecure::setInsecure()` se usa para simplificar el prototipo (no
  valida el certificado del servidor). Para un proyecto que no sea solo para
  vos, lo correcto es fijar (pin) el certificado raíz de Google.
- Las claves van en `secrets.h`, que está en `.gitignore` — nunca las subas
  al repo.
- Cada interacción hace 2 llamadas a la API de Gemini (chat + TTS); revisá
  cuotas/costos en https://ai.google.dev/pricing si lo vas a usar seguido.

## Roadmap / ideas

- Reemplazar push-to-talk por detección de voz (VAD) para manos libres.
- Guardar "estado de ánimo" persistente (batería de cariño, hambre, etc.) en
  NVS para que la mascota tenga continuidad entre sesiones.
- Agregar acelerómetro/touch para que reaccione si la "tocás".
