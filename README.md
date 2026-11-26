# Pastillero LEDS

Pastillero semanal inteligente con **ESP32-C3**: 21 casilleros (lunes a domingo × mañana, tarde y noche), cada uno con un LED que se enciende cuando toca tomar esa dosis. Es parte del proyecto **[XiaoZhi Care](https://github.com/Julmawa/XiaoZhi-Care)**, un asistente de voz para acompañar a una persona mayor que vive sola.

> ⚠️ **Es un prototipo.** Indica qué casillero corresponde, pero **no verifica que la medicación se haya tomado** y no reemplaza la supervisión de un familiar o profesional. No usarlo como único recordatorio.

## Qué hace

- **Un solo LED encendido:** el del día y la franja que corresponde ahora. Fuera de horario, todo apagado.
- **Tres franjas configurables** (mañana, tarde, noche), cada una con su horario y su color.
- **Brillo progresivo:** el LED se va encendiendo más a medida que avanza la franja.
- **Confirmación con botón:** al mantener el pulsador 1,8 segundos, el casillero hace un destello verde, se apaga y queda registrado.
- **Avisos sonoros** (opcionales) a los 45, 30 y 15 minutos del cierre de una franja sin confirmar.
- **Reloj DS3231:** mantiene la hora aunque no haya Internet.
- **Página web** para configurar horarios, colores, brillo y sonido, protegida con un PIN de 6 dígitos.
- **Portal de configuración WiFi** propio (red `Pastillero-LEDS`).
- **Bluetooth LE** opcional, desactivado al arrancar.

## Hardware

| Componente | Conexión |
|---|---|
| ESP32-C3 Mini (ESP32C3 Dev Module) | — |
| 21 LEDs WS2812B | GPIO4 → resistencia 220 Ω → DIN |
| Pulsador de 3 pines (activo en alto) | VCC → 3,3 V · OUT → GPIO3 · GND → GND |
| Buzzer activo 3 V con transistor 2N2222 | GPIO5 → 1 kΩ → base |
| RTC DS3231 | SDA → GPIO6 · SCL → GPIO7 · 3,3 V |
| Fuente 5 V / 2 A o más para los LEDs | GND común con la placa |

Orden físico de los LEDs (la fila de la tarde va en zigzag):

```
Mañana:  1  2  3  4  5  6  7
Tarde:  14 13 12 11 10  9  8
Noche:  15 16 17 18 19 20 21
        Lun ................ Dom
```

## Cómo compilarlo

1. Instalá el **Arduino IDE** y el paquete de placas **esp32 by Espressif Systems**.
2. Instalá la biblioteca **Adafruit NeoPixel**.
3. Abrí `Pastillero_LEDS/Pastillero_LEDS.ino`.
4. **Copiá `secretos_ejemplo.h` como `secretos.h`** (en la misma carpeta) y poné tu clave para el portal WiFi.
5. Placa: **ESP32C3 Dev Module** · Monitor serie: **115200**.
6. Compilá y subí.

## Primer uso

1. Conectate a la red WiFi **`Pastillero-LEDS`** (con la clave que pusiste en `secretos.h`).
2. Entrá a **http://192.168.4.1** y elegí el WiFi de la casa.
3. Después, desde la misma red, entrá a **http://IP_DEL_PASTILLERO:8080** para cargar horarios y colores.

## Conexión con XiaoZhi Care

El asistente de voz XiaoZhi consulta al pastillero por la red de la casa para saber qué casillero toca y si ya se confirmó, y así recordarlo por voz *("Yoli, abrí el casillero del viernes a la noche, que tiene 2 pastillas")*. Esta integración está en desarrollo.

## Seguridad

- `secretos.h` **no se sube** a GitHub (está en `.gitignore`).
- Para que Git frene cualquier intento de subir claves, instalá el guardia una vez:
  ```
  Copy-Item -Force herramientas\pre-commit .git\hooks\pre-commit
  ```
- La página web usa HTTP sin cifrar: usarla sólo dentro de la red de la casa. **No abrir los puertos 80 ni 8080 a Internet.**
