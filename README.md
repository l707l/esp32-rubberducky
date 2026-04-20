# ESP32-S3 Rubberducky 🎯

Firmware para **ESP32-S3 Pocket Board** — un USB Rubberducky con pantalla TFT a color 0.96" (ST7735 80×160).

Inyecta payloads DuckyScript en cualquier PC con USB. La pantalla muestra qué se ejecuta en tiempo real.

---

## Hardware

- **Placa**: ESP32-S3 Pocket Board (o cualquier ESP32-S3 DevKit)
- **Pantalla**: TFT 0.96" ST7735 IPS 80×160 (SPI)
- **Botones**: 4 (Up, Down, OK, Back)
- **Almacenamiento**: SPIFFS interno (~1MB)

---

## Conexiones

| TFT      | ESP32-S3 |
|----------|----------|
| CS       | GPIO 10  |
| DC       | GPIO 9   |
| RST      | GPIO 8   |
| MOSI     | GPIO 11  |
| SCK      | GPIO 12  |
| BL       | GPIO 38  |
| 3.3V     | 3.3V     |
| GND      | GND      |

**Botones:**
| Botón   | GPIO |
|---------|------|
| Up      | 0 (Boot) |
| Down    | 47  |
| OK      | 48  |
| Back    | 45  |

> ⚠️ Ajusta los pines en `src/Config.h` si tu cableado es diferente.

---

## Instalación

### 1. Requisitos

- [PlatformIO Core](https://docs.platformio.org/en/latest/core/) o **VS Code + PlatformIO Extension**

### 2. Compilar y subir

```bash
cd esp32-rubberducky
pio run --target upload
```

### 3. Subir payloads a SPIFFS

```bash
# Crear carpeta payloads/
mkdir -p payloads
# Copiar tus scripts .txt o .ducky ahí

# Subir a SPIFFS
pio run --target uploadfs
```

### 4. Monitor serie

```bash
pio device monitor
```

---

## Uso

```
[Splash] → [Menu] ←→ [Payload Info]
                ↓
            [Settings]
                ↓
            [Running] → [Finished] → [Menu]

Menu:
  [^]  Subir selección
  [v]  Bajar selección
  [OK] Ejecutar payload
  [<-] Ajustes

Running:
  [OK/<-] Cancelar ejecución
```

---

## Formato de Payloads (DuckyScript)

Compatible con DuckyScript estándar:

```duckyscript
REM Abrir bloc de notas
DELAY 2000
GUI r
DELAY 500
STRING notepad
ENTER
DELAY 1500
STRING Hola desde ESP32-S3!
ENTER
STRING --by Rubberducky
```

### Comandos soportados

**Teclado:**
- `STRING <texto>` — escribir texto
- `STRINGLN <texto>` — escribir + Enter
- `ENTER`, `TAB`, `ESCAPE`, `BACKSPACE`, `DELETE`
- `UP`, `DOWN`, `LEFT`, `RIGHT`
- `CAPSLOCK`, `PRINTSCREEN`
- `F1` ... `F12`

**Modificadores:**
- `CTRL <tecla>` — Ctrl+tecla
- `ALT <tecla>` — Alt+tecla
- `SHIFT` — mantener Shift
- `GUI <tecla>` — Tecla Windows/Meta (ej: `GUI r`)

**Flujo:**
- `DELAY <ms>` — esperar ms
- `REM <texto>` — comentario
- `REPLAY <n>` — repetir última orden n veces

---

## Demo Payloads (incluidos)

El firmware crea 4 payloads demo automáticamente:

1. **notepad** — abre Bloc de notas y escribe mensaje
2. **browser** — abre navegador a ducktool.org
3. **WiFi** — muestra script para extraer perfiles WiFi
4. **sysinfo** — obtiene info del sistema via CMD

---

## Estructura del proyecto

```
esp32-rubberducky/
├── platformio.ini
├── TFT_eSPI_User_Config.h   # Configuración TFT
├── README.md
└── src/
    ├── main.cpp              # loop + state machine
    ├── Config.h              # pines, constantes
    ├── DuckyParser.h/.cpp    # parser DuckyScript
    ├── HidEmulator.h/.cpp    # emulación HID keyboard
    ├── PayloadStore.h/.cpp   # gestión de payloads SPIFFS
    ├── DisplayUI.h/.cpp      # UI TFT
    └── ButtonManager.h/.cpp  # botones
```

---

## Bibliotecas

| Biblioteca | Versión | Uso |
|-----------|---------|-----|
| TFT_eSPI  | ^2.5.43 | Pantalla ST7735 |
| TinyUSB   | builtin | HID keyboard via USB |

---

## Solución de problemas

**La pantalla no muestra nada:**
- Verifica conexiones SPI (CS, MOSI, SCK)
- Comprueba que TFT_RST y TFT_DC estén en los pines correctos
- Ajusta `TFT_ROTATION` en `TFT_eSPI_User_Config.h`

**El PC no reconoce el dispositivo USB:**
- Asegúrate de que `ARDUINO_USB_CDC_ON_BOOT=1` esté en `platformio.ini`
- Verifica que el cable USB soporte datos (no solo carga)

**Los payloads no se ejecutan:**
- Verifica que el archivo .txt esté en `/payloads/` (SPIFFS)
- Asegúrate de haber ejecutado `pio run --target uploadfs`
- Revisa el monitor serie para errores

**La inyección es muy rápida/lenta:**
- Ajusta `injectSpeed` en el menú Settings (1-20 ms)
