# 🎤 Karaoke OLED — "Coqueta" de Grupo Frontera
## ESP32 + SH1106 OLED 1.3" I2C — ESP-IDF

---

## Conexión del display

```
OLED SH1106 1.3"     ESP32
─────────────────    ─────────────
VCC              →   3.3V
GND              →   GND
SDA              →   GPIO 21
SCL              →   GPIO 22
```

> ⚠️ El display SH1106 en 1.3" opera a 3.3V. No uses 5V directo.
> Los pines SDA/SCL ya tienen pull-ups internos habilitados en el código.
> Si tu módulo no tiene resistencias pull-up, agrega 4.7kΩ entre SDA→3.3V y SCL→3.3V.

---

## Estructura del proyecto

```
karaoke_oled/
├── CMakeLists.txt
├── sdkconfig.defaults
└── main/
    ├── CMakeLists.txt
    ├── main.c          ← Entrada, inicialización I2C
    ├── sh1106.h/.c     ← Driver display (framebuffer + flush)
    ├── font_custom.h/.c← Fuente pixel 8×12 orgánica, UTF-8
    ├── karaoke.h/.c    ← Motor karaoke + animación carita
    └── README.md
```

---

## Cómo funciona

### Efecto visual
- La pantalla se llena completamente de pixels **encendidos** (fondo blanco/gris brillante)
- Las **letras** son pixels **apagados** → letras negras sobre fondo blanco
- La **carita** se dibuja igual: contorno y detalles en pixels apagados

### Layout
```
┌────────────────────────────┬────────────┐
│  Texto karaoke (cols 0-92) │  Carita    │
│                            │  (cols     │
│  Línea 1: "Coqueta,"       │  96-127)   │
│  Línea 2: (vacío)          │    (◕‿◕)   │
│  Línea 3: (vacío)          │    ♪ ♫     │
└────────────────────────────┴────────────┘
```

### Carita animada (4 frames)
- Frame 0: boca cerrada (🙂)
- Frame 1: boca semi abierta (canto suave)
- Frame 2: boca muy abierta (canto fuerte 🎤)  
- Frame 3: boca semi (volviendo)
- ♪ notas musicales que se mueven

### Fuente custom
- 8×12 px por carácter, diseñada pixel a pixel
- Soporta: a-z, A-Z, á é í ó ú ñ y puntuación básica
- Kerning de 1px entre caracteres

---

## Compilar y flashear

```bash
# 1. Activar ESP-IDF (ajusta tu ruta)
. ~/esp/esp-idf/export.sh

# 2. Ir al directorio del proyecto
cd karaoke_oled

# 3. Compilar
idf.py build

# 4. Flashear (ajusta el puerto)
idf.py -p /dev/ttyUSB0 flash monitor
```

---

## Personalización

### Cambiar la canción
En `karaoke.c`, edita el array `lyrics[]`:
```c
static const LyricScreen lyrics[] = {
    { {"texto línea 1", "línea 2", NULL}, delay_ms, char_delay_ms },
    ...
};
```
- `delay_before_ms`: pausa antes de mostrar esta pantalla
- `char_delay_ms`: velocidad de aparición (80ms = rápido, 150ms = lento)

### Cambiar velocidad de carita
En `karaoke.c`, ajusta:
```c
if (face_tick >= 5) {   // ← más bajo = animación más rápida
```

### Cambiar pines I2C
En `main.c`:
```c
#define I2C_MASTER_SCL_IO    22  // ← tu pin SCL
#define I2C_MASTER_SDA_IO    21  // ← tu pin SDA
```

### Si tu display es SSD1306 (no SH1106)
En `sh1106.c`, cambia el offset de columna:
```c
sh1106_cmd(0x00);  // Lower col addr sin offset (era 0x02)
```

---

## Notas técnicas

- **Framebuffer**: 128×8 páginas en RAM → se construye en memoria y se manda todo de una
- **I2C a 400kHz** (fast mode) para refresh suave
- **FreeRTOS task** dedicada al karaoke (8KB stack)
- El SH1106 tiene un offset de 2 columnas vs SSD1306; el driver lo maneja automáticamente
