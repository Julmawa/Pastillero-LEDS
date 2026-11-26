// DP-PL-008 | CANDIDATA V1.8 C3 | Base exacta V1.7(1), no validada en hardware
// NOVEDADES: SoftAP probado (sin WiFiManager), TX 8.5 dBm, BT inactivo,
// portal HTTP 80 con DHCP/IP fija, RTC DS3231 UTC en GPIO6/7.
// DP-PL-009: BT LE opcional por boton en web, OFF al arrancar, anuncio BLE.
// DP-PL-010: DNS cautivo + busqueda asincrona de redes + LED global -50%.
// DP-PL-011 FIX3: LED global 32/255 y azul noche saturado; sin tocar red, RTC o BLE.
// DP-PL-012 FIX4: paleta HSL 100/38, brillo 45/80, aplicacion manual a NVS antigua.
// DP-PL-013 FIX5: boton de 3 pines VCC/OUT/GND; OUT=3.3 V al presionar (activo HIGH).
// DP-PL-014 FIX6: sin LED de anticipo; reinicio seguro para pruebas desde web.
// DP-PL-019 FIX11: seis colores RGB definidos en la web; sin mezcla de azul en verde.
// DP-PL-020 FIX12: avisos solamente al faltar 45/30/15 min hasta cierre
// (3/4/5 pitidos), cancelados al confirmar, una vez por franja y dia;
// marcas NVS compactas sin alterar cfg_v6, ack_evt ni ack_time;
// pitido largo de 500 ms al arranque si sonido activado.
// Colores antiguos en NVS intactos hasta que el usuario guarde la nueva seleccion.
// DP-PL-018 FIX10: web simplificada: horarios HH:00 (una lista por campo)
// y paleta de seis colores saturados; mantiene horarios antiguos con minutos
// y colores personalizados almacenados en NVS sin redondearlos ni sobrescribirlos.
// DP-PL-015 FIX7: fila central naranja parpadea durante conexion Wi-Fi,
// sin ocultar el LED vigente cuando el RTC permite funcionar sin red.
// DP-PL-016 FIX8: rearmado de PRUEBA de la franja vigente para repetir
// pruebas del boton, con reinicio y sin borrar confirmacion real en NVS.
// DP-PL-017 FIX9: prueba web por columnas, dos parpadeos rojos y dos azules,
// despues lunes..domingo, manana/tarde/noche, 1 segundo cada LED.
// Nota: si no existe RTC, mantiene bloqueo de avisos sin hora confiable.
/*
  PASTILLERO LEDS V1.8 C3 - CANDIDATA DE BANCO - 12/11/2026
  ESP32-C3 Mini, 21 WS2812B GPIO4 + buzzer GPIO5 + pulsador GPIO3

  - ESTADO WIFI FIX7: los siete LEDs centrales destellan naranja 600 ms
    encendidos / 600 ms apagados hasta conectar al Wi-Fi domestico.
    Si el RTC da hora confiable, la medicacion y confirmaciones siguen
    activas sin Internet; el LED vigente conserva su color aun mientras
    los otros LEDs centrales indican que falta conexion Wi-Fi.
    Sin reloj confiable, el aviso naranja ocupa la fila central y las
    confirmaciones/avisos automaticos siguen bloqueados.
  - Tres franjas semanales con horario 24 h y color independiente.
  - Un solo LED ACTIVO, correspondiente al dia y franja actual.
  - Fuera de horario, todos los casilleros quedan apagados.
    No se ilumina el casillero futuro de manana ni entre horarios.
  - Franja confirmada: destello verde y luego LED apagado, sin anticipos.
  - Web: REINICIAR PLACA preserva confirmaciones y no reactiva tomas.
  - Web: REPETIR PRUEBA DEL CASILLERO reenciende un LED ya confirmado
    en la franja vigente, conservando la confirmacion original en NVS.
    Luego reinicia para validar el arranque; al mantener GPIO3 1,8 s
    simula nuevamente la confirmacion, hace destello verde y apaga el LED.
    Este modo de pruebas puede cancelarse desde la pagina; NO sirve para
    recordar o administrar medicacion real.
  - Autoprueba de arranque: 21 LEDs blancos durante 1,8 segundos.
  - Boton web "Probar 21 LEDs": dos encendidos y apagados rojos, dos
    azules; luego lunes (manana, tarde, noche), martes, ... domingo,
    1 segundo por LED, respetando el zigzag fisico de la fila de tarde.
    No cambia horarios, colores, brillo guardado ni confirmaciones.
  - Horas y minutos elegidos con menus desplegables: 24 h.
  - Ajustes guardados en NVS; migra configuracion V1.4.2 sin borrarla.
  - Intensidad progresiva por cada franja: inicio y maximo configurables.
    Aumenta lentamente entre las horas de inicio y fin de cada franja.
  - Buzzer activo mediante transistor NPN 2N2222 en GPIO5:
    exclusivamente a 45/30/15 minutos de terminar la franja vigente
    (3/4/5 beeps cortos). NO pita al comenzar una franja.
    Si esta confirmada no hay avisos posteriores; no se vuelven a emitir
    avisos anteriores tras reiniciar (marca compacta NVS por fecha/fila).
    Beep largo de 500 ms solamente al arranque si sonido habilitado.
    Las pruebas manuales desde la web no marcan avisos automaticos.
    Avisos desactivados por defecto en nueva instalacion.
  - Modulo de boton de 3 pines: VCC -> 3.3V, OUT -> GPIO3, GND -> GND.
    OUT=HIGH al presionar y LOW al soltar. INPUT_PULLDOWN.
    Mantener 1,8 s durante una franja no confirmada: destello verde,
    guarda la confirmacion en NVS y apaga el casillero confirmado.
    No confirma horarios fuera de franja ni se repite mientras sigue pulsado.
    Al reiniciar no vuelve a marcar pendiente el casillero confirmado.
    Se registra la accion del boton, no se verifica la ingesta.

  Mapa fisico verificado (numeracion de 1 a 21):
    Manana:  1  2  3  4  5  6  7
    Tarde:  14 13 12 11 10 9  8
    Noche:  15 16 17 18 19 20 21
  Lunes a domingo, izquierda a derecha.

  Cableado LEDs: GPIO4 -> 220 ohm -> DIN primer LED.
  Buzzer activo 3V (no conectar directamente a GPIO5):
    GPIO5 -> resistencia 1k -> BASE del transistor 2N2222
    EMISOR -> GND comun, COLECTOR -> negativo del buzzer
    positivo buzzer -> fuente regulada de 3.0 V, NO 5 V
    comprobar pinout exacto del transistor antes de conectar.
    Recomendado diodo de proteccion paralelo al buzzer:
      catodo a +3V, anodo al colector (lado negativo del buzzer).
  Modulo de boton activo en alto (VCC, OUT, GND):
    VCC -> 3.3V de la ESP32-C3; OUT -> GPIO3; GND -> GND comun.
    OUT debe medir aprox. 0 V en reposo y 3.3 V al presionar.
    INPUT_PULLDOWN interno. No alimentar el modulo con 5 V.
    Sin resistencia externa en OUT. No unir OUT a masa.
    NOTA: esta FIX5 NO esta configurada para pulsador NO de 2 cables.
  Tiras alimentadas por fuente externa 5 V / >=2 A, GND comun.
  Recomendado adaptador 74AHCT125 (3,3 V a 5 V) en instalacion final.

  Biblioteca Arduino: Adafruit NeoPixel (Adafruit). RTC DS3231 con Wire.
  Placa: ESP32C3 Dev Module; Monitor Serie: 115200.
  Web: http://IP_DE_LA_ESP32:8080
  Portal Wi-Fi siempre disponible: red "Pastillero-LEDS", clave en secretos.h
    http://192.168.4.1 (red); http://192.168.4.1:8080 (horarios).

  RTC DS3231: alimentar a 3.3 V; SDA GPIO6, SCL GPIO7; GND comun.
  Se guarda la hora en UTC en DS3231; se muestra hora Argentina (UTC-3).
  Sin RTC valido ni NTP ni ajuste manual, no confirma ni anuncia horarios.
  Comprobar bateria de respaldo antes del uso. No usar como unico
  recordatorio de medicacion.
  Prototipo indicador, NO
  confirma ingesta de medicacion ni sustituye alarmas de seguridad.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <esp_arduino_version.h>
#include <cstring>
#include <Wire.h>
#include <esp_sntp.h>
#include <esp_bt.h>
// Biblioteca BLE incluida en el paquete esp32 by Espressif Systems.
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <esp_mac.h>
#include <sys/time.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "secretos.h"   // clave del portal de configuración (ver secretos_ejemplo.h)

constexpr uint8_t PIN_LEDS = 4;
constexpr uint8_t PIN_BUZZER = 5;
constexpr uint8_t PIN_BOTON = 3;
constexpr uint8_t BOTON_PRESIONADO = HIGH; // Modulo 3 pines: OUT=3.3V al presionar.
constexpr uint8_t BOTON_LIBERADO = LOW;     // OUT=0V cuando no se presiona.
constexpr int PIN_RTC_SDA = 6;
constexpr int PIN_RTC_SCL = 7;
constexpr uint8_t RTC_I2C = 0x68;
constexpr uint32_t RTC_COMPROBAR_CADA_MS = 1800000UL;
constexpr uint32_t WIFI_REINTENTO_MS = 30000UL;
constexpr uint32_t PULSACION_LARGA_MS = 1800UL;
constexpr uint32_t REBOTE_BOTON_MS = 50UL;
constexpr uint32_t DESTELLO_VERDE_MS = 950UL;
constexpr uint32_t VERDE_VISIBLE_MS = 730UL;
constexpr uint8_t INTENSIDAD_DESTELLO = 90; // 35% de 255.
constexpr uint16_t DURACION_BEEP_MS = 140;
constexpr uint16_t DURACION_BEEP_ARRANQUE_MS = 500; // Sonido distinto a los recordatorios.
constexpr uint16_t PAUSA_BEEP_MS = 200;
constexpr uint8_t BRILLO_MAX_ARRANQUE = 18; // Limita corriente de 21 LEDs blancos.
// Multiplicador global FIX3: 32/255 (la mitad que FIX2=64/255).
// Reduce el brillo fisico sin cambiar porcentajes, franjas ni NVS.
constexpr uint8_t BRILLO_GLOBAL_NEOPIXEL = 32;
// FIX7: los 7 LEDs de la fila central indican falta de conexion Wi-Fi
// con 600 ms encendidos y 600 ms apagados. El LED vigente no se tapa.
// La medicacion y sus confirmaciones siguen operativas con RTC valido.
constexpr uint32_t PARPADEO_WIFI_MS = 600UL;
constexpr uint32_t COLOR_WIFI_NARANJA = 0xFF7A00UL;
constexpr uint8_t INTENSIDAD_WIFI = 56; // ~22% de brillo RGB.
constexpr uint8_t NUM_LEDS = 21;
constexpr uint8_t DIAS = 7;
constexpr uint8_t FILAS = 3;
constexpr uint16_t PUERTO_WEB = 8080;
constexpr uint32_t FIRMA_V4 = 0x504C5634UL; // 'PLV4'
constexpr uint32_t FIRMA_V5 = 0x504C5635UL; // 'PLV5' (V1.4.2)
constexpr uint32_t FIRMA_V6 = 0x504C5636UL; // 'PLV6' (V1.5)

const char* RED_CONFIG = "Pastillero-LEDS";
const char* CLAVE_CONFIG = CLAVE_PORTAL;   // secretos.h (no se sube a GitHub)
const char* ZONA_HORARIA = "ART3"; // Argentina UTC-3, sin horario de verano.
constexpr const char* FW_VERSION = "V1.8 FIX12 REVISION SEGURA";

// Numeros fisicos 1..21; indice de NeoPixel = numero - 1.
const uint8_t MAPA_FISICO[FILAS][DIAS] = {
  { 1,  2,  3,  4,  5,  6,  7},
  {14, 13, 12, 11, 10,  9,  8},
  {15, 16, 17, 18, 19, 20, 21}
};

struct Horario {
  uint16_t desde; // Minutos desde 00:00, inclusive.
  uint16_t hasta; // Minutos desde 00:00, exclusivo.
};
struct CasilleroAnterior { // Estructura V1.1/V1.2, solo lectura en migracion.
  uint16_t desde;
  uint16_t hasta;
  uint8_t led;
  uint8_t activo;
};
struct ConfigPersistenteV4 { // Estructura anterior (solo lectura para migracion).
  uint32_t firma;
  Horario franjas[FILAS];
  uint32_t colores[FILAS];
};
struct ConfigPersistenteV5 {
  uint32_t firma;
  Horario franjas[FILAS];
  uint32_t colores[FILAS]; // RGB 0xRRGGBB
  uint32_t colorAnticipo;
  uint8_t brilloAnticipo; // 1..100 % del brillo normal
};
struct ConfigPersistenteV6 {
  uint32_t firma;
  Horario franjas[FILAS];
  uint32_t colores[FILAS];
  uint32_t colorAnticipo;
  uint8_t brilloAnticipo; // 1..100 % del brillo maximo
  uint8_t brilloInicio;   // 1..99 % del 100 % real del LED
  uint8_t brilloMaximo;  // 2..100 % del 100 % real del LED
  uint8_t avisosSonoros; // 0/1
};

Horario horarios[FILAS];
uint32_t colores[FILAS];
uint32_t colorAnticipo = 0x6C00C2UL; // Violeta calibrado: S=100%, L=38%.
uint8_t brilloAnticipo = 40; // Porcentaje relativo al brillo maximo (1..100).
uint8_t brilloInicio = 45; // FIX4: valor inicial calibrado por el usuario.
uint8_t brilloMaximo = 80; // FIX4: valor maximo calibrado por el usuario.
bool avisosSonoros = false; // Seguro: activar desde web tras verificar conexiones.

Adafruit_NeoPixel tira(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
WebServer web(PUERTO_WEB);
WebServer portalWifi(80);
DNSServer dnsCautivo;
bool dnsCautivoActivo = false;
bool escaneoRedesActivo = false;
uint32_t inicioEscaneoRedes = 0;
Preferences prefRed;
// PIN separado de la configuracion medica; no altera cfg_v6, ack_evt ni alrm_v12.
String pinAdministracion;
bool pinAdminDisponible = false;
uint8_t fallosPin = 0;
uint32_t ventanaFallosPin = 0;
uint32_t bloqueoPinHasta = 0;
String redCasa;
String claveCasa;
bool ipFija = false;
IPAddress ipCasa, puertaEnlace, mascara, dnsCasa;
bool reiniciarPendiente = false;
bool reinicioManualWeb = false; // Distingue reinicio de pruebas del cambio Wi-Fi.
uint32_t tokenPruebaWeb = 0; // Token por arranque contra solicitudes web no deseadas.
// Bluetooth LE: habilitacion manual por web y APAGADO al reiniciar.
// No cambiar la potencia Wi-Fi probada de 8,5 dBm ni liberar RAM BLE
// al desactivarlo (BLEDevice::deinit(false) permite volver a activarlo).
bool bleActivo = false;
String bleUltimoError;
constexpr size_t BLE_HEAP_MIN_ANTES = 95000;
constexpr size_t BLE_HEAP_MIN_DESPUES = 38000;
const char* BLE_NOMBRE = "Pastillero-C3-BLE";
const char* BLE_UUID_SERVICIO = "8bd612e0-00e4-44fd-b0dc-841b43862300";
const char* BLE_UUID_LECTURA = "8bd612e1-00e4-44fd-b0dc-841b43862300";
uint32_t reiniciarDesde = 0;
uint32_t ultimoReintentoWifi = 0;
bool rtcDisponible = false;
bool rtcHoraValida = false;
bool relojConfiable = false;
const char* fuenteHora = "SIN HORA";
volatile bool pendienteNTP = false;
uint32_t ultimoChequeoRTC = 0;

Preferences preferencias;
bool memoriaDisponible = false;
bool wifiConectadoAntes = false;
uint32_t ultimaRevision = 0;
int ledPrueba = -1; // -1: sin prueba web; 0: dos colores + secuencia por columnas.
uint32_t inicioPrueba = 0;
constexpr uint32_t DURACION_PRUEBA_ARRANQUE = 1800UL; // Se mantiene la autoprueba de arranque.
constexpr uint32_t PRUEBA_INTERVALO_COLOR_MS = 400UL; // Encendido y apagado duran 400 ms cada uno.
constexpr uint8_t PRUEBA_FASES_COLOR = 8; // Rojo ON/OFF x2, azul ON/OFF x2.
constexpr uint32_t DURACION_PRUEBA_COLORES = PRUEBA_INTERVALO_COLOR_MS * PRUEBA_FASES_COLOR;
constexpr uint32_t DURACION_PRUEBA_LED_MS = 1000UL; // Exactamente 1 segundo por LED.
constexpr uint32_t DURACION_PRUEBA = DURACION_PRUEBA_COLORES + NUM_LEDS * DURACION_PRUEBA_LED_MS;
constexpr uint32_t PRUEBA_ROJO = 0xC20000UL; // Saturacion total y luminosidad calibrada.
constexpr uint32_t PRUEBA_AZUL = 0x0027C2UL;

// Modo 0: LEDs apagados (sin franja, hora invalida o confirmado); 1: franja activa.
uint8_t modoActual = 0;
int ledSeleccionado = -1; // 1..21, o -1 sin hora.
int diaSeleccionado = -1; // 0 lunes ... 6 domingo.
int filaSeleccionada = -1; // 0 manana / 1 tarde / 2 noche.
int visualizacionAnterior = -9999;
int intensidadAnterior = -1;

// FIX12 revisada: tolerancia a demoras de hasta 60 s sin avisos retroactivos.
// Un reinicio o un salto NTP reinicia ultimoSegundoValido a 0.
// FIX12: avisos de cierre solo en cruce horario continuo y confiable.
// NVS 'alrm_v12' = (indice de dia local << 9) | 9 bits (3 franjas x 3 avisos).
// Una unica escritura atomica por aviso; evita repetir tras reinicios.
time_t ultimoSegundoValido = 0;
uint32_t alarmaPersistida = 0;
// Confirmacion individual por ocurrencia: AAAAMMDD * 10 + fila (0,1,2).
// Solo se guarda un evento: basta para impedir que reaparezca como pendiente
// la ultima franja confirmada tras un reinicio durante esa misma franja.
uint32_t ultimoEventoConfirmado = 0;
uint32_t ultimoInstanteConfirmado = 0; // Epoch UTC, para mostrar historial breve.
bool franjaActualConfirmada = false;
// FIX8: se guarda UNICAMENTE el codigo del evento de prueba, no el ACK real.
// Permite reencenderlo tras un reinicio para repetir el ensayo de GPIO3.
uint32_t eventoPruebaRearmado = 0; // NVS: test_arm (se limpia al finalizar).
bool franjaActualEnPrueba = false;
int ledDestelloVerde = -1;
uint32_t inicioDestelloVerde = 0;

// Antirrebote, deteccion por pulsacion larga y bloqueo hasta soltar.
bool ultimaLecturaBoton = BOTON_LIBERADO;
bool estadoEstableBoton = BOTON_LIBERADO;
bool botonHabilitado = false;
bool botonBloqueado = false;
uint32_t cambioLecturaBoton = 0;
uint32_t comienzoPulsacion = 0;

uint8_t beepsPendientes = 0;
uint8_t beepsHechos = 0;
bool buzzerEncendido = false;
uint32_t cambioBuzzer = 0;
uint16_t duracionBeepActual = DURACION_BEEP_MS;


// ============================================================================
// RTC DS3231: hora almacenada en UTC. TZ local ART3 = UTC-3.
// No se ajusta con hora de compilacion, porque podria ser incorrecta.
// OSF (status 0x0F bit7) significa que NO debe confiarse en el RTC.
// ============================================================================
static bool rtcLeerReg(uint8_t reg, uint8_t* salida, uint8_t n) {
  Wire.beginTransmission(RTC_I2C);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)RTC_I2C, (uint8_t)n) != n) return false;
  for (uint8_t i = 0; i < n; ++i) salida[i] = (uint8_t)Wire.read();
  return true;
}
static bool rtcEscribirReg(uint8_t reg, uint8_t valor) {
  Wire.beginTransmission(RTC_I2C);
  Wire.write(reg);
  Wire.write(valor);
  return Wire.endTransmission() == 0;
}
static uint8_t rtcBcdAEntero(uint8_t b) { return (uint8_t)((b >> 4) * 10 + (b & 15)); }
static uint8_t rtcEnteroABcd(uint8_t n) { return (uint8_t)(((n / 10) << 4) | (n % 10)); }
// Conversión UTC independiente de timegm(): el núcleo Arduino-ESP32
// instalado puede no declarar esa función. No aplicar TZ=ART3 al RTC.
static bool rtcConvertirCamposAUTC(const struct tm& h, time_t &utc) {
  const int anio = h.tm_year + 1900;
  const int mes = h.tm_mon; // 0..11
  if (anio < 2024 || anio > 2099 || mes < 0 || mes >= 12 ||
      h.tm_hour < 0 || h.tm_hour > 23 || h.tm_min < 0 || h.tm_min > 59 ||
      h.tm_sec < 0 || h.tm_sec > 59) return false;
  const uint8_t diasMes[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  const bool bisiesto = (anio % 4 == 0 && (anio % 100 != 0 || anio % 400 == 0));
  const int maxDia = diasMes[mes] + ((mes == 1 && bisiesto) ? 1 : 0);
  if (h.tm_mday < 1 || h.tm_mday > maxDia) return false;
  int64_t dias = 0;
  for (int y = 1970; y < anio; ++y)
    dias += 365 + ((y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 1 : 0);
  for (int m = 0; m < mes; ++m)
    dias += diasMes[m] + ((m == 1 && bisiesto) ? 1 : 0);
  dias += h.tm_mday - 1;
  const int64_t epoch = dias * 86400LL + h.tm_hour * 3600LL +
                        h.tm_min * 60LL + h.tm_sec;
  if (epoch < 1704067200LL || epoch > 4102444799LL) return false;
  utc = (time_t)epoch;
  return (int64_t)utc == epoch;
}
static bool rtcLeerUTC(time_t &resultado) {
  if (!rtcDisponible) return false;
  uint8_t estado = 0;
  if (!rtcLeerReg(0x0F, &estado, 1) || (estado & 0x80)) return false;
  uint8_t r[7] = {};
  if (!rtcLeerReg(0x00, r, 7)) return false;
  if ((r[2] & 0x40) != 0) return false; // Solo se acepta modo de 24 horas.
  struct tm h = {};
  h.tm_sec = rtcBcdAEntero(r[0] & 0x7F);
  h.tm_min = rtcBcdAEntero(r[1] & 0x7F);
  h.tm_hour = rtcBcdAEntero(r[2] & 0x3F);
  h.tm_mday = rtcBcdAEntero(r[4] & 0x3F);
  h.tm_mon = rtcBcdAEntero(r[5] & 0x1F) - 1;
  h.tm_year = 100 + rtcBcdAEntero(r[6]);
  h.tm_isdst = 0;
  if (h.tm_year < 124 || h.tm_year > 199 || h.tm_mon < 0 || h.tm_mon > 11 ||
      h.tm_mday < 1 || h.tm_mday > 31 || h.tm_hour > 23 || h.tm_min > 59 || h.tm_sec > 59)
    return false;
  // Interpretar el DS3231 como UTC, sin desplazarlo por la zona Argentina.
  time_t utc = 0;
  if (!rtcConvertirCamposAUTC(h, utc)) return false;
  struct tm vuelta = {};
  if (gmtime_r(&utc, &vuelta) == nullptr ||
      vuelta.tm_year != h.tm_year || vuelta.tm_mon != h.tm_mon || vuelta.tm_mday != h.tm_mday ||
      vuelta.tm_hour != h.tm_hour || vuelta.tm_min != h.tm_min) return false;
  resultado = utc;
  return true;
}
static bool rtcEscribirUTC(time_t utc) {
  if (!rtcDisponible || utc < 1704067200 || utc > 4102444799LL) return false;
  struct tm h = {};
  if (!gmtime_r(&utc, &h) || h.tm_year < 124 || h.tm_year > 199) return false;
  Wire.beginTransmission(RTC_I2C);
  Wire.write((uint8_t)0x00);
  Wire.write(rtcEnteroABcd((uint8_t)h.tm_sec));
  Wire.write(rtcEnteroABcd((uint8_t)h.tm_min));
  Wire.write(rtcEnteroABcd((uint8_t)h.tm_hour));
  Wire.write(rtcEnteroABcd((uint8_t)(h.tm_wday + 1)));
  Wire.write(rtcEnteroABcd((uint8_t)h.tm_mday));
  Wire.write(rtcEnteroABcd((uint8_t)(h.tm_mon + 1)));
  Wire.write(rtcEnteroABcd((uint8_t)(h.tm_year - 100)));
  if (Wire.endTransmission() != 0) return false;
  uint8_t estado = 0;
  if (!rtcLeerReg(0x0F, &estado, 1)) return false;
  if (!rtcEscribirReg(0x0F, (uint8_t)(estado & 0x7F))) return false; // Limpiar OSF.
  rtcHoraValida = true;
  return true;
}
static void relojAplicarUTC(time_t utc, const char* fuente) {
  struct timeval tv = {};
  tv.tv_sec = utc;
  tv.tv_usec = 0;
  if (settimeofday(&tv, nullptr) == 0) {
    relojConfiable = true;
    fuenteHora = fuente;
    ultimoSegundoValido = 0; // No generar pitidos por salto de hora.
    visualizacionAnterior = -9999;
    Serial.printf("[RELOJ] Hora confiable desde %s: epoch=%lld\n", fuente, (long long)utc);
  }
}
static void iniciarRTC() {
  setenv("TZ", ZONA_HORARIA, 1);
  tzset();
  if (!Wire.begin(PIN_RTC_SDA, PIN_RTC_SCL)) {
    Serial.println("[RTC] Error inicializando I2C GPIO6/GPIO7.");
    return;
  }
  Wire.setClock(100000);
  uint8_t estado = 0;
  rtcDisponible = rtcLeerReg(0x0F, &estado, 1);
  if (!rtcDisponible) {
    Serial.println("[RTC] DS3231 no detectado. El Wi-Fi seguira operativo.");
    return;
  }
  Serial.println("[RTC] DS3231 detectado en 0x68.");
  if (estado & 0x80) {
    Serial.println("[RTC] Oscilador detenido/tiempo NO confiable. Sincronizar por NTP o celular.");
    return;
  }
  time_t t = 0;
  if (rtcLeerUTC(t)) {
    rtcHoraValida = true;
    relojAplicarUTC(t, "RTC");
  } else {
    Serial.println("[RTC] Lectura invalida. Requiere sincronizacion inicial.");
  }
}
static void avisoSNTP(struct timeval *tv) { (void)tv; pendienteNTP = true; }
static void revisarSincronizacionReloj() {
  // Una escritura por notificacion NTP nueva. El callback se registra ANTES
  // de configTzTime; nunca sondear SNTP_COMPLETED dentro del loop.
  if (pendienteNTP) {
    pendienteNTP = false;
    const time_t t = time(nullptr);
    if (t >= 1704067200) {
      relojConfiable = true;
      fuenteHora = "NTP";
      ultimoSegundoValido = 0;
      if (rtcDisponible) {
        const bool ok = rtcEscribirUTC(t);
        Serial.printf("[RTC] Ajustado por Internet (UTC): %s\n", ok ? "SI" : "NO");
      }
      Serial.println("[RELOJ] NTP sincronizado.");
    }
  }
  // En cortes largos de Internet, recuperar deriva del reloj interno del DS3231.
  if (rtcDisponible && rtcHoraValida && WiFi.status() != WL_CONNECTED &&
      millis() - ultimoChequeoRTC >= RTC_COMPROBAR_CADA_MS) {
    ultimoChequeoRTC = millis();
    time_t rtcUTC = 0;
    if (rtcLeerUTC(rtcUTC)) {
      const time_t sistema = time(nullptr);
      if (!relojConfiable || llabs((long long)rtcUTC - (long long)sistema) > 2LL) {
        relojAplicarUTC(rtcUTC, "RTC");
      }
    } else {
      Serial.println("[RTC] No se pudo comprobar la hora de respaldo.");
    }
  }
}

// Colores RGB escalados por la intensidad del usuario; Adafruit_NeoPixel
// aplica luego el limite fisico BRILLO_GLOBAL_NEOPIXEL a todos los LEDs.
// Se conservan intactos los porcentajes guardados en NVS.
uint32_t escalarColor(uint32_t rgb, uint8_t intensidad) {
  const uint8_t r = (rgb >> 16) & 0xFF;
  const uint8_t g = (rgb >> 8) & 0xFF;
  const uint8_t b = rgb & 0xFF;
  return tira.Color((uint8_t)((r * (uint16_t)intensidad + 127) / 255),
                    (uint8_t)((g * (uint16_t)intensidad + 127) / 255),
                    (uint8_t)((b * (uint16_t)intensidad + 127) / 255));
}

uint8_t intensidadActiva() {
  if (modoActual != 1 || filaSeleccionada < 0 || filaSeleccionada >= FILAS)
    return 0;
  struct tm hora;
  const time_t ahora = time(nullptr);
  if (!relojConfiable || ahora < 1704067200 || localtime_r(&ahora, &hora) == nullptr) return 0;
  const uint32_t segundoActual = hora.tm_hour * 3600UL + hora.tm_min * 60UL + hora.tm_sec;
  const uint32_t desde = horarios[filaSeleccionada].desde * 60UL;
  const uint32_t duracion = (horarios[filaSeleccionada].hasta - horarios[filaSeleccionada].desde) * 60UL;
  if (duracion == 0) return 0;
  const uint32_t transcurrido = segundoActual <= desde ? 0 : (segundoActual - desde);
  const uint32_t parcial = transcurrido > duracion ? duracion : transcurrido;
  const uint32_t inicio255 = ((uint32_t)brilloInicio * 255 + 50) / 100;
  const uint32_t max255 = ((uint32_t)brilloMaximo * 255 + 50) / 100;
  return (uint8_t)(inicio255 + ((max255 - inicio255) * parcial + duracion / 2) / duracion);
}

void detenerBeep() {
  digitalWrite(PIN_BUZZER, LOW);
  beepsPendientes = 0;
  beepsHechos = 0;
  buzzerEncendido = false;
  duracionBeepActual = DURACION_BEEP_MS;
}

void iniciarBeep(uint8_t cantidad) {
  if (cantidad < 1 || cantidad > 5) return;
  detenerBeep();
  duracionBeepActual = DURACION_BEEP_MS;
  beepsPendientes = cantidad;
  beepsHechos = 1;
  buzzerEncendido = true;
  cambioBuzzer = millis();
  digitalWrite(PIN_BUZZER, HIGH); // Solo controla la BASE del transistor.
}

void iniciarBeepArranque() {
  iniciarBeep(1);
  duracionBeepActual = DURACION_BEEP_ARRANQUE_MS;
  Serial.println("[ALARMA] Arranque: beep largo de 500 ms.");
}

void actualizarBuzzer() {
  if (!beepsPendientes) return;
  const uint32_t ahora = millis();
  if (buzzerEncendido && ahora - cambioBuzzer >= duracionBeepActual) {
    digitalWrite(PIN_BUZZER, LOW);
    buzzerEncendido = false;
    cambioBuzzer = ahora;
  } else if (!buzzerEncendido && ahora - cambioBuzzer >= PAUSA_BEEP_MS) {
    if (beepsHechos >= beepsPendientes) {
      detenerBeep();
    } else {
      ++beepsHechos;
      buzzerEncendido = true;
      digitalWrite(PIN_BUZZER, HIGH);
      cambioBuzzer = ahora;
    }
  }
}

// Codigo de una ocurrencia de medicacion (misma convencion que ACK).
uint32_t codigoEvento(const struct tm& h, uint8_t fila);

// Dia local compacto (anio * 372 + mes * 31 + dia): crece con el calendario.
// La fecha empieza en 2000, dentro del rango valido del RTC en este proyecto.
uint32_t diaLocalAlarma(const struct tm& h) {
  const uint32_t anio = (uint32_t)(h.tm_year + 1900 - 2000);
  return anio * 372UL + (uint32_t)h.tm_mon * 31UL + (uint32_t)h.tm_mday;
}

// Retorna false si la marca ya existe. Almacena 9 marcas en una sola clave.
// No afecta cfg_v6, ack_evt, ack_time ni test_arm.
bool marcarAlarmaDeCierre(const struct tm& h, uint8_t fila, uint8_t tipo) {
  if (fila >= FILAS || tipo >= 3) return false;
  const uint32_t diaActual = diaLocalAlarma(h);
  const uint32_t diaPrevio = alarmaPersistida >> 9;
  const uint16_t bitsPrevios = (diaPrevio == diaActual)
    ? (uint16_t)(alarmaPersistida & 0x1FFUL) : 0;
  const uint16_t bit = (uint16_t)(1U << (fila * 3U + tipo));
  // Si el reloj retrocede a otro dia, no repetir avisos de un dia pasado.
  if (diaPrevio > diaActual || (bitsPrevios & bit)) return false;
  const uint32_t nuevo = (diaActual << 9) | (uint32_t)(bitsPrevios | bit);
  alarmaPersistida = nuevo; // No repetir dentro del mismo arranque.
  if (memoriaDisponible) {
    if (preferencias.putUInt("alrm_v12", nuevo) != sizeof(uint32_t)) {
      Serial.println("[ALARMA] ADVERTENCIA: no se guardo el aviso; revisar NVS.");
    }
  } else {
    Serial.println("[ALARMA] ADVERTENCIA: NVS no disponible; aviso solo en RAM.");
  }
  return true;
}

// Avisos solamente CUANDO FALTAN 45, 30 o 15 minutos para el FIN.
// Sin avisos al inicio ni atrasados tras un reinicio/cambio NTP.
void detectarAvisosFinDeFranja() {
  const time_t ahora = time(nullptr);
  if (!relojConfiable || ahora < 1704067200) { ultimoSegundoValido = 0; return; }
  struct tm h;
  if (localtime_r(&ahora, &h) == nullptr) { ultimoSegundoValido = 0; return; }
  if (avisosSonoros && ultimoSegundoValido > 0 && ahora > ultimoSegundoValido &&
      ahora - ultimoSegundoValido <= 60) {
    static const uint8_t minutosRestantes[3] = {45, 30, 15};
    for (uint8_t f = 0; f < FILAS; ++f) {
      // Un casillero confirmado REALMENTE nunca emite recordatorios,
      // aunque se reactive de modo visual con el boton de pruebas.
      if (ultimoEventoConfirmado == codigoEvento(h, f)) continue;
      struct tm inicio = h;
      inicio.tm_hour = horarios[f].desde / 60;
      inicio.tm_min = horarios[f].desde % 60;
      inicio.tm_sec = 0;
      const time_t comienzo = mktime(&inicio);
      struct tm fin = h;
      fin.tm_hour = horarios[f].hasta / 60;
      fin.tm_min = horarios[f].hasta % 60;
      fin.tm_sec = 0;
      const time_t cierre = mktime(&fin);
      if (comienzo >= cierre) continue;
      for (uint8_t tipo = 0; tipo < 3; ++tipo) {
        const time_t objetivo = cierre - (time_t)minutosRestantes[tipo] * 60;
        // Evitar beeps al empezar o antes de una franja demasiado corta.
        if (objetivo <= comienzo || objetivo >= cierre) continue;
        if (ultimoSegundoValido < objetivo && ahora >= objetivo &&
            marcarAlarmaDeCierre(h, f, tipo)) {
          iniciarBeep(tipo + 3); // 45m=3, 30m=4, 15m=5.
          Serial.printf("[ALARMA] Franja %u: quedan %u minutos, %u beep(s).\n",
                        (unsigned)f, (unsigned)minutosRestantes[tipo],
                        (unsigned)(tipo + 3));
        }
      }
    }
  }
  ultimoSegundoValido = ahora;
}

uint32_t codigoEvento(const struct tm& h, uint8_t fila) {
  return (((uint32_t)(h.tm_year + 1900) * 10000UL +
           (uint32_t)(h.tm_mon + 1) * 100UL + h.tm_mday) * 10UL) + fila;
}

const char PAGINA[] PROGMEM = R"HTML(
<!doctype html>
<html lang="es-AR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#193347">
<title>Pastillero LEDS V1.8 | RTC y Wi-Fi</title>
<style>
:root{font-family:system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif;background:#f3f7fa;color:#173044}
*{box-sizing:border-box}
body{margin:0;padding:0 12px 35px}
main{max-width:670px;margin:auto}
header{background:#193347;color:white;padding:22px 20px;border-radius:0 0 16px 16px;margin-bottom:18px}
h1{font-size:1.48rem;margin:0 0 6px}.sub{margin:0;color:#d3e4f0;font-size:.91rem}
.panel{background:#fff;border:1px solid #d4e0e9;border-radius:14px;padding:17px;margin:14px 0;box-shadow:0 4px 14px #18304708}
h2{font-size:1.12rem;margin:0 0 10px}
p{line-height:1.55}.note{color:#53687a;font-size:.91rem;margin:8px 0 0}
.row{display:flex;justify-content:space-between;gap:12px;align-items:center;flex-wrap:wrap}
.bloque{padding:15px;border:1px solid #d7e3ed;border-radius:12px;margin:11px 0;background:#fafcfe}
.bloque h3{margin:0 0 5px;font-size:1.08rem}.subfila{color:#53687a;font-size:.84rem;margin-bottom:12px}
.campos{display:grid;grid-template-columns:1fr 1fr 145px;gap:10px;align-items:end}
label{display:block;font-size:.87rem;font-weight:700;margin-bottom:5px}
.hora{font:inherit;border:1px solid #abc0d1;border-radius:9px;min-height:47px;width:100%;padding:7px 9px;background:white;color:#173044;font-variant-numeric:tabular-nums}
.color-palette{font:inherit;display:block;width:100%;min-height:47px;background:white;color:#173044;border:1px solid #abc0d1;border-radius:9px;padding:7px 5px;cursor:pointer}
.color-ficha{display:flex;gap:7px;align-items:center;margin-top:6px;font-size:.78rem;color:#445d6f}
.color-muestra{display:inline-block;width:22px;height:22px;border-radius:5px;border:1px solid #506273;flex-shrink:0}
select:focus-visible,input:focus-visible,button:focus-visible{outline:3px solid #69b4d7;outline-offset:2px}
button{font:inherit;font-weight:700;padding:11px 15px;border:0;border-radius:9px;color:white;background:#13779b;cursor:pointer}
button.alt{background:#eaf3f8;border:1px solid #bdd1de;color:#225775}
button.save{background:#087b65;width:100%;margin-top:7px;min-height:49px}
button:disabled{opacity:.55;cursor:wait}
#estado{font-size:.93rem;line-height:1.7;white-space:pre-line;overflow-wrap:anywhere}
#mensaje{min-height:25px;margin-top:11px;font-size:.93rem;font-weight:650;white-space:pre-wrap}
.ok{color:#087b65}.error{color:#ad313a}
.control-rango{display:flex;gap:12px;align-items:center;margin:9px 0}
.control-rango input{flex:1;min-width:0;accent-color:#13779b}
.control-rango output{min-width:49px;text-align:right;font-weight:700}
.control-sonido{display:flex;align-items:center;gap:10px;font-weight:700;margin:13px 0}
.control-sonido input{width:21px;height:21px;accent-color:#087b65;flex-shrink:0}
.botones-prueba{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
.botones-prueba button{font-size:.9rem}
.aviso-prueba{background:#fff7e7;border-left:4px solid #a86b0b;padding:11px 13px;border-radius:8px;margin:11px 0}
#terminarPrueba{display:none}

footer{color:#52677b;font-size:.83rem;line-height:1.55;margin-top:18px}
@media(max-width:430px){.panel{padding:13px}.campos{grid-template-columns:1fr 1fr;gap:9px}.campos>div:last-child{grid-column:1/-1}header{padding:18px 15px}.hora{padding:7px 6px;font-size:.95rem}}
</style>
</head>
<body>
<main>
<header><h1>Pastillero LEDS</h1><p class="sub"><span id="versionFirmware">V1.8 FIX12</span> · Wi-Fi TX 8,5 dBm + RTC DS3231</p></header>
<section class="panel">
 <div class="row"><h2>Estado actual</h2><button id="probarTodos" class="alt" type="button">Probar 21 LEDs</button></div>
 <div id="estado">Consultando la placa...</div>
 <div class="aviso-prueba"><label for="pinAdministracion"><b>PIN de administración (para guardar o probar)</b></label>
 <input id="pinAdministracion" type="password" inputmode="numeric" maxlength="6" minlength="6" pattern="[0-9]{6}" autocomplete="off" placeholder="6 dígitos" style="width:100%;max-width:220px;padding:10px;border:1px solid #94a3b8;border-radius:8px;margin:7px 0">
 <p class="note">La primera vez, consultá el PIN en el Monitor Serie (115200). Se conserva al reiniciar. Las consultas de estado no lo requieren.</p></div>
 <p class="note"><b>Sin Wi-Fi y con RTC válido:</b> los horarios y el pulsador funcionan, con destellos naranjas de 600 ms mientras falta Wi-Fi. Sin una hora confiable, la fila central titila en naranja continuamente y no admite confirmaciones.</p>
 <div class="botones-prueba"><button id="ajustarRTC" class="alt" type="button">Sincronizar RTC con este celular</button><a id="portalLink" href="/" style="padding:11px">Configurar Wi-Fi</a></div>
 <div class="botones-prueba"><button id="reiniciarPrograma" class="alt" type="button">Reiniciar placa (sin alterar confirmaciones)</button></div>
 <p class="note">El reinicio normal recupera los estados guardados y <b>no enciende una toma ya confirmada</b>.</p>
 <div class="aviso-prueba"><b>SOLO PRUEBAS, sin medicacion:</b> rearmar hace que un casillero previamente confirmado vuelva a encenderse durante su franja vigente. <b>NO significa que haya una nueva toma.</b> Conserva la confirmacion original en memoria. Al mantener GPIO3 por 1,8 s, repite el destello verde y apaga el LED. Esta funcion se retirara del firmware definitivo.</div>
 <div class="botones-prueba"><button id="rearmarPrueba" type="button" disabled>Rearmar casillero y reiniciar (SOLO PRUEBAS)</button><button id="terminarPrueba" class="alt" type="button" disabled>Terminar prueba y recuperar estado</button></div>
 <p class="note">Rearmar solamente funciona si existe una franja vigente YA confirmada; no borra horarios, colores ni el ACK original. Fuera de horario, no puede encender el LED de manana.</p>
 <p class="note">Para ajustar el RTC, verificá antes que la fecha y hora de este teléfono sean correctas. El módulo guarda hora UTC y muestra Argentina (UTC-3).</p>
</section>
<section class="panel">
 <h2>Bluetooth LE (opcional)</h2>
 <p id="estadoBLE" class="note">Consultando Bluetooth...</p>
 <button id="alternarBLE" class="alt" type="button" disabled>Consultar estado</button>
 <p class="note">Se anuncia como <b>Pastillero-C3-BLE</b> y es detectable con una app de exploración BLE. No permite configurar horarios, emparejar audio ni controlar medicamentos por Bluetooth. Se apaga al reiniciar. Si el Wi-Fi empeora, desactivalo.</p>
</section>
<section class="panel">
 <h2>Configuración semanal</h2>
 <p class="note">Los horarios y colores se aplican de lunes a domingo. En cada franja se enciende <b>únicamente el LED del día actual</b>.</p>
 <p class="note"><b>Horarios simples:</b> elegí una hora completa en cada desplegable, de 00:00 a 23:00. Si una franja antigua tenía minutos diferentes de 00, se conservará sin redondear hasta que decidas cambiarla.</p>
 <div class="bloque">
  <h3>Mañana</h3><div class="subfila">Fila 1 · LEDs 1 al 7</div>
  <div class="campos">
   <div><label for="desde0">Desde</label><select class="hora" id="desde0" aria-label="Desde mañana"></select></div>
   <div><label for="hasta0">Hasta</label><select class="hora" id="hasta0" aria-label="Hasta mañana"></select></div>
   <div><label for="color0">Color</label><select class="color-palette" id="color0" aria-label="Color de la mañana"></select><div class="color-ficha"><span class="color-muestra" id="muestra0" aria-hidden="true"></span><span id="textoColor0">Seleccioná un color</span></div></div>
  </div>
 </div>
 <div class="bloque">
  <h3>Tarde</h3><div class="subfila">Fila 2 · LEDs 14 al 8 (zigzag)</div>
  <div class="campos">
   <div><label for="desde1">Desde</label><select class="hora" id="desde1" aria-label="Desde tarde"></select></div>
   <div><label for="hasta1">Hasta</label><select class="hora" id="hasta1" aria-label="Hasta tarde"></select></div>
   <div><label for="color1">Color</label><select class="color-palette" id="color1" aria-label="Color de la tarde"></select><div class="color-ficha"><span class="color-muestra" id="muestra1" aria-hidden="true"></span><span id="textoColor1">Seleccioná un color</span></div></div>
  </div>
 </div>
 <div class="bloque">
  <h3>Noche</h3><div class="subfila">Fila 3 · LEDs 15 al 21</div>
  <div class="campos">
   <div><label for="desde2">Desde</label><select class="hora" id="desde2" aria-label="Desde noche"></select></div>
   <div><label for="hasta2">Hasta</label><select class="hora" id="hasta2" aria-label="Hasta noche"></select></div>
   <div><label for="color2">Color</label><select class="color-palette" id="color2" aria-label="Color de la noche"></select><div class="color-ficha"><span class="color-muestra" id="muestra2" aria-hidden="true"></span><span id="textoColor2">Seleccioná un color</span></div></div>
  </div>
 </div>
 <p class="note">Elegí únicamente entre seis colores definidos: rojo, verde y azul sin mezcla; amarillo, naranja y violeta con mezcla controlada. Si había colores guardados anteriormente, la página propondrá equivalentes, pero no cambiarán los LEDs hasta que pulses «Guardar todos los cambios». El brillo se ajusta debajo.</p>
 <div class="bloque">
  <h3>Luz progresiva durante cada franja</h3>
  <p class="note">El casillero empieza con el brillo inicial elegido y aumenta suavemente durante todo el período hasta el brillo máximo. Estos dos valores se aplican a mañana, tarde y noche.</p>
  <label for="brilloInicio">Brillo al comenzar</label>
  <div class="control-rango"><input type="range" id="brilloInicio" min="1" max="99" value="45"><output id="outBrilloInicio">45%</output></div>
  <label for="brilloMaximo">Brillo máximo</label>
  <div class="control-rango"><input type="range" id="brilloMaximo" min="2" max="100" value="80"><output id="outBrilloMaximo">80%</output></div>
  <p class="note">El brillo inicial debe ser menor que el máximo. Los porcentajes se calculan dentro del límite físico 32/255 que ya probamos. Se recuerdan al reiniciar cuando tocás «Guardar todos los cambios».</p>
 </div>
 <div class="bloque">
  <h3>Avisos sonoros</h3>
  <label class="control-sonido" for="avisosSonoros"><input id="avisosSonoros" type="checkbox"> Activar avisos antes de finalizar cada horario y sonido de arranque</label>
  <p class="note"><b>45 min antes del cierre:</b> 3 pitidos. <b>30 min:</b> 4 pitidos. <b>15 min:</b> 5 pitidos. No hay sonido al comenzar una franja. Si el casillero ya fue confirmado, no suenan recordatorios. Cada aviso ocurre una sola vez, aun si reiniciás la placa.</p>
  <p class="note">Al iniciar la ESP32-C3 suena un pitido largo de 500 ms, distinto a los avisos cortos, solamente si activaste esta opción. Con el RTC válido los avisos funcionan sin conexión Wi-Fi.</p>
  <div class="botones-prueba">
    <button class="alt" type="button" data-beeps="3">Probar 45 min · 3 beeps</button>
    <button class="alt" type="button" data-beeps="4">Probar 30 min · 4 beeps</button>
    <button class="alt" type="button" data-beeps="5">Probar 15 min · 5 beeps</button>
  </div>
  <p class="note">Los botones de prueba funcionan aunque los avisos estén desactivados. Usá un buzzer activo de 3 V con transistor 2N2222, nunca conectado directamente al GPIO.</p>
 </div>
 <div class="bloque">
  <h3>Confirmación con botón físico</h3>
  <p class="note">Mantené presionado el <b>módulo de botón de tres pines</b> durante <b>1,8 segundos</b>. Conexión: VCC a 3,3 V, OUT al GPIO3 y GND a masa. El casillero activo hace un destello verde y luego se apaga; el siguiente no se ilumina antes de su horario.</p>
  <p class="note">Solo confirma la franja activa; no confirma casilleros futuros. Una confirmacion real queda guardada aun al reiniciar. Si activaste el rearme de prueba, la pulsacion larga es una simulacion visual y no borra la confirmacion original.</p>
 </div>
 <button id="guardar" class="save" type="button">Guardar todos los cambios</button>
 <div id="mensaje" role="status" aria-live="polite"></div>
 <p class="note"><b>Señalización:</b> el LED solamente se ilumina durante la franja de hoy no confirmada. Fuera del horario y después de confirmar, queda apagado. La prueba web por columnas es temporal y no modifica los avisos reales.</p>
</section>
<footer>La configuración se conserva al reiniciar. Las franjas no se superponen ni cruzan medianoche. Hora Argentina UTC−3: se recupera desde RTC DS3231 o se sincroniza por NTP. Sin Wi-Fi, con RTC válido, siguen activos los horarios y el botón. Sin hora confiable, quedan bloqueados los avisos automáticos y la confirmación. Los avisos sonoros solo se emiten cuando faltan 45, 30 o 15 minutos para el cierre de una franja no confirmada; no se recuperan pitidos vencidos al reiniciar. El botón registra una acción, NO verifica la ingesta de medicación. No expongas los puertos 80 ni 8080 a Internet. El PIN se envía por HTTP local sin cifrar. Es una versión candidata, no usar como único recordatorio.</footer>
</main>
<script>
'use strict';
const NOMBRES=['Mañana','Tarde','Noche'];
const DIAS=['Lunes','Martes','Miércoles','Jueves','Viernes','Sábado','Domingo'];
const el=id=>document.getElementById(id);
const hhmm=n=>String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');
let reiniciando=false;
let tokenPruebaWeb=null;
// Paleta restringida. Rojo/verde/azul usan un solo canal; los tres
// colores secundarios solo los canales necesarios. Sin blanco agregado.
// El firmware no sustituye colores almacenados hasta pulsar Guardar.
const PALETA=[
 {nombre:'Rojo',hex:'#C00000'},
 {nombre:'Naranja',hex:'#C06000'},
 {nombre:'Amarillo',hex:'#C0C000'},
 {nombre:'Verde',hex:'#00C000'},
 {nombre:'Azul',hex:'#0000C0'},
 {nombre:'Violeta',hex:'#800080'}
];
// Equivalencias de los seis colores de FIX10 a la nueva paleta.
const COLORES_ANTERIORES={
 '#C20000':'#C00000', '#C26000':'#C06000',
 '#C28400':'#C0C000', '#00C27A':'#00C000',
 '#0027C2':'#0000C0', '#8500C2':'#800080',
 '#6C00C2':'#800080'
};
function colorDePaleta(valor){
 const exacto=PALETA.find(c=>c.hex===valor);
 if(exacto)return valor;
 if(COLORES_ANTERIORES[valor])return COLORES_ANTERIORES[valor];
 // Para un color personalizado viejo, sugerir el RGB mas cercano
 // sin perder el dato persistido: el cambio real ocurre al guardar.
 const canales=hex=>[1,3,5].map(i=>parseInt(hex.slice(i,i+2),16));
 const origen=canales(valor);
 let mejor=PALETA[0].hex,distancia=Infinity;
 for(const c of PALETA){
  const rgb=canales(c.hex);
  const d=rgb.reduce((t,canal,i)=>t+(origen[i]-canal)**2,0);
  if(d<distancia){distancia=d;mejor=c.hex;}
 }
 return mejor;
}
function crearOpciones(){
 for(const campo of ['desde','hasta'])for(let i=0;i<3;i++){
  const sel=el(campo+i);
  for(let h=0;h<24;h++){
   const op=document.createElement('option');
   op.value=String(h*60);
   op.textContent=hhmm(h*60);
   sel.appendChild(op);
  }
 }
 for(let i=0;i<3;i++){
  const sel=el('color'+i);
  for(const color of PALETA){
   const op=document.createElement('option');
   op.value=color.hex;
   op.textContent=color.nombre;
   sel.appendChild(op);
  }
  sel.addEventListener('change',()=>reflejarColor(i));
 }
}
function ponerHora(id,minutos){
 const sel=el(id);
 if(!Number.isInteger(minutos)||minutos<0||minutos>1439)throw Error('Hora inválida guardada.');
 // Conservar incluso 11:30 de una configuración anterior. Nunca redondear.
 for(const op of [...sel.options])if(op.dataset.legado==='1')op.remove();
 if(minutos%60!==0){
  const op=document.createElement('option');
  op.value=String(minutos);
  op.textContent=hhmm(minutos)+' (guardado)';
  op.dataset.legado='1';
  sel.appendChild(op);
 }
 sel.value=String(minutos);
}
function leerHora(id){
 const n=Number(el(id).value);
 if(!Number.isInteger(n)||n<0||n>1439)throw Error('Hora inválida.');
 return n;
}
function ponerColor(i,hex){
 const sel=el('color'+i);
 const valor='#'+hex.replace(/^#/,'').toUpperCase();
 const propuesto=colorDePaleta(valor);
 sel.value=propuesto;
 reflejarColor(i);
 return valor!==propuesto;
}
function reflejarColor(i){
 const sel=el('color'+i);
 const color=sel.value;
 el('muestra'+i).style.backgroundColor=color;
 const nombre=sel.selectedOptions.length?sel.selectedOptions[0].textContent:'Sin color';
 el('textoColor'+i).textContent=nombre;
}
function mensaje(txt,bien){el('mensaje').className=bien?'ok':'error';el('mensaje').textContent=txt;}
async function api(ruta,datos){
 let opc={cache:'no-store'};
 if(datos!==undefined){
  const pin=el('pinAdministracion').value.trim();
  if(!/^\d{6}$/.test(pin))throw Error('Ingresá el PIN de administración de 6 dígitos (Monitor Serie).');
  opc={method:'POST',cache:'no-store',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams({...datos,pin})};
 }
 const r=await fetch(ruta,opc);
 let j;
 try{j=await r.json();}
 catch(e){throw Error('Respuesta inesperada de la placa (HTTP '+r.status+').');}
 if(!r.ok||j.ok===false)throw Error(j.message||'Error HTTP '+r.status+' del pastillero.');
 return j;
}
async function cargar(){
 try{
  const c=await api('/api/config');
  if(!Array.isArray(c.rows)||c.rows.length!==3)throw Error('Configuración incompleta.');
  let coloresAntiguos=0;
  for(let i=0;i<3;i++){
   ponerHora('desde'+i,c.rows[i].start);
   ponerHora('hasta'+i,c.rows[i].end);
   if(ponerColor(i,c.rows[i].color))coloresAntiguos++;
  }
  el('brilloInicio').value=String(c.startBrightness);
  el('brilloMaximo').value=String(c.maxBrightness);
  el('avisosSonoros').checked=!!c.soundEnabled;
  reflejarBrillo();
  if(coloresAntiguos){
   mensaje('Se encontraron '+coloresAntiguos+' colores guardados de una version anterior. Se muestran los equivalentes de la nueva paleta; los LEDs conservan sus colores originales hasta tocar «Guardar todos los cambios».',true);
  }else{
   mensaje('Horarios, colores y avisos recuperados de la placa.',true);
  }
 }catch(e){mensaje('No se pudo cargar la configuración: '+e.message,false);}
}
async function guardar(){
 const boton=el('guardar');boton.disabled=true;
 try{
  const filas=[],pinturas=[];
  for(let i=0;i<3;i++){
   const desde=leerHora('desde'+i);
   const hasta=leerHora('hasta'+i);
   if(desde>=hasta)throw Error(NOMBRES[i]+': la hora final debe ser posterior a la inicial.');
   const color=el('color'+i).value;
   if(!/^#[0-9a-fA-F]{6}$/.test(color)||color.toLowerCase()==='#000000')
    throw Error(NOMBRES[i]+': elegí un color distinto del negro.');
   filas.push({desde,hasta});pinturas.push(color.slice(1).toUpperCase());
  }
  for(let i=0;i<3;i++)for(let j=i+1;j<3;j++){
   if(filas[i].desde<filas[j].hasta&&filas[j].desde<filas[i].hasta)
    throw Error('Se superponen '+NOMBRES[i]+' y '+NOMBRES[j]+'.');
  }
  const rows=filas.map(f=>f.desde+','+f.hasta).join(';');
  const colors=pinturas.join(',');
  const startBrightness=Number(el('brilloInicio').value);
  const maxBrightness=Number(el('brilloMaximo').value);
  if(!Number.isInteger(startBrightness)||!Number.isInteger(maxBrightness)||startBrightness<1||maxBrightness>100||startBrightness>=maxBrightness)
   throw Error('El brillo inicial debe ser menor que el máximo (1–100%).');
  const r=await api('/api/save',{rows,colors,startBrightness:String(startBrightness),maxBrightness:String(maxBrightness),soundEnabled:el('avisosSonoros').checked?'1':'0'});
  mensaje(r.message||'Horarios y colores guardados.',true);
  await actualizarEstado();
 }catch(e){mensaje(e.message,false);}
 finally{boton.disabled=false;}
}
async function actualizarEstado(){
 if(reiniciando)return;
 try{
  const s=await api('/api/state');
  if(s.firmwareVersion)el('versionFirmware').textContent=s.firmwareVersion;
  tokenPruebaWeb=s.testNonce;
  const rearmar=el('rearmarPrueba'), terminar=el('terminarPrueba');
  rearmar.disabled=!(s.timeValid&&s.confirmedCurrent&&!s.testRearmed);
  terminar.disabled=!s.testRearmed;
  terminar.style.display=s.testRearmed?'inline-block':'none';
  const red=s.wifi?'Conectado a la red doméstica':'Sin Wi-Fi doméstico';
  const reloj=s.timeValid?s.time+' (fuente: '+s.clockSource+')':'Reloj sin sincronizar (requiere RTC, Internet o ajuste manual)';
  let casillero=s.confirmedCurrent?'Franja actual confirmada: LEDs apagados':'Fuera del horario de hoy: LEDs apagados';
  if(s.mode==='active'&&s.led>0&&s.day>=0&&s.row>=0){
   casillero='Franja activa: '+DIAS[s.day]+' · '+NOMBRES[s.row]+' · LED '+s.led;
  }
  if(s.testRearmed)casillero='SOLO PRUEBA: franja ya confirmada, LED rearmado temporalmente. NO TOMAR MEDICACION.';
  if(s.testing)casillero='SOLO PRUEBA: colores rojo/azul y recorrido por días (mañana, tarde, noche).';
  if(!s.wifi&&!s.timeValid)casillero='Sin Wi-Fi ni hora válida: naranja intermitente, avisos suspendidos.';
  const luz=s.mode==='active'?'\nBrillo actual: '+s.currentBrightness+'%':'';
  const sonido='\nAvisos sonoros: '+(s.soundEnabled?'activados':'desactivados');
  const confirmado=s.testRearmed?'\nModo de ensayo activo; ACK original conservado en NVS.':s.confirmedCurrent?'\nEstado: casillero atendido con el pulsador; no se anticipa otro.':'';
  const ultima=s.lastAckTime?'\nÚltima confirmación: '+s.lastAckTime+' · '+NOMBRES[s.lastAckRow]:'\nÚltima confirmación: ninguna';
  el('estado').textContent='Conexión: '+red+'\nRTC: '+(s.rtcPresent?(s.rtcValid?'válido':'requiere ajuste'):'no detectado')+'\nHora: '+reloj+'\nCasillero: '+casillero+luz+confirmado+ultima+sonido;
  el('estadoBLE').textContent=s.bleEnabled?'Bluetooth LE: ACTIVADO · anuncio Pastillero-C3-BLE':'Bluetooth LE: APAGADO (recomendado para máxima estabilidad Wi-Fi)';
  const botBLE=el('alternarBLE');botBLE.disabled=false;
  botBLE.textContent=s.bleEnabled?'Desactivar Bluetooth LE':'Activar Bluetooth LE';
 }catch(e){el('estado').textContent='Sin respuesta de la placa. Revisá el Wi-Fi.';}
}
function reflejarBrillo(){
 el('outBrilloInicio').textContent=el('brilloInicio').value+'%';
 el('outBrilloMaximo').textContent=el('brilloMaximo').value+'%';
}
for(const id of ['brilloInicio','brilloMaximo'])el(id).addEventListener('input',reflejarBrillo);
for(const boton of document.querySelectorAll('[data-beeps]')){
 boton.addEventListener('click',async()=>{
  try{await api('/api/beep',{count:boton.dataset.beeps});mensaje('Probando '+boton.dataset.beeps+' pitido(s).',true);}
  catch(e){mensaje('No se pudo probar el buzzer: '+e.message,false);}
 });
}
el('rearmarPrueba').addEventListener('click',async()=>{
 if(reiniciando)return;
 if(!confirm('SOLO PRUEBAS, SIN TOMAR MEDICACION. ¿Volver a encender el casillero YA CONFIRMADO de esta franja y reiniciar? El registro original de confirmacion se conserva. La pulsacion fisica sera un ensayo.'))return;
 const b=el('rearmarPrueba');b.disabled=true;reiniciando=true;
 try{
  await api('/api/test-rearm',{confirm:'REARMAR_PRUEBA',nonce:String(tokenPruebaWeb)});
  mensaje('Modo de prueba guardado. Reiniciando para volver a mostrar el LED vigente...',true);
  await new Promise(res=>setTimeout(res,4000));
  for(let i=0;i<24;i++){
   try{
    const estado=await api('/api/state');
    if(estado.ok){
     reiniciando=false;
     await actualizarEstado();
     mensaje('Rearmado de prueba activo: LED vigente encendido. No tomar medicacion. Ahora mantené GPIO3 1,8 s para ensayar otra confirmacion.',true);
     return;
    }
   }catch(e){}
   await new Promise(res=>setTimeout(res,2000));
  }
  mensaje('Se solicito el reinicio, pero la placa aun no responde. Revisá su IP y el Monitor Serie.',false);
 }catch(e){mensaje('No se pudo rearmar el ensayo: '+e.message,false);}
 finally{reiniciando=false;b.disabled=false;await actualizarEstado();}
});
el('terminarPrueba').addEventListener('click',async()=>{
 if(!confirm('¿Terminar el ensayo visual y recuperar el estado de confirmacion original?'))return;
 const b=el('terminarPrueba');b.disabled=true;
 try{
  const r=await api('/api/test-rearm-cancel',{confirm:'CANCELAR_PRUEBA',nonce:String(tokenPruebaWeb)});
  mensaje(r.message||'Modo de prueba desactivado.',true);
 }catch(e){mensaje('No se pudo terminar el ensayo: '+e.message,false);}
 finally{await actualizarEstado();}
});
el('reiniciarPrograma').addEventListener('click',async()=>{
 if(reiniciando)return;
 if(!confirm('¿Reiniciar el pastillero? No se borran los horarios ni las confirmaciones. Solo se encenderá un LED si hay una franja actual sin confirmar.'))return;
 const b=el('reiniciarPrograma'); b.disabled=true; reiniciando=true;
 try{
  await api('/api/restart',{confirm:'1'});
  mensaje('Reinicio solicitado. Reconectando con el pastillero...',true);
  // Esperar a que se produzca el reinicio antes de consultar de nuevo.
  await new Promise(res=>setTimeout(res,4000));
  for(let i=0;i<24;i++){
   try{
    const s=await api('/api/state');
    if(s.ok){
     reiniciando=false;
     await cargar();
     await actualizarEstado();
     mensaje('Reinicio completado. LED activo solo si corresponde al horario actual no confirmado.',true);
     return;
    }
   }catch(e){}
   await new Promise(res=>setTimeout(res,2000));
  }
  mensaje('La placa recibió el reinicio, pero aún no responde. Si cambió su IP, volvé a abrir la página.',false);
 }catch(e){mensaje('No se pudo solicitar el reinicio: '+e.message,false);}
 finally{reiniciando=false;b.disabled=false;}
});
el('guardar').addEventListener('click',guardar);
el('probarTodos').addEventListener('click',async()=>{
 try{await api('/api/test',{led:'0'});mensaje('Prueba iniciada: rojo x2, azul x2 y 21 LEDs por columnas (1 segundo por LED, 24,2 segundos en total).',true);await actualizarEstado();}
 catch(e){mensaje('No se pudo probar: '+e.message,false);}
});
el('alternarBLE').addEventListener('click',async()=>{
 const b=el('alternarBLE');
 const encender=b.textContent.startsWith('Activar');
 b.disabled=true;
 try{
  const r=await api('/api/ble',{enable:encender?'1':'0'});
  mensaje(r.message||'Estado Bluetooth actualizado.',true);
 }catch(e){mensaje('Bluetooth: '+e.message,false);}
 finally{await actualizarEstado();}
});
el('portalLink').href='http://'+location.hostname+'/';
el('ajustarRTC').addEventListener('click',async()=>{
 if(!confirm('¿La fecha y hora de este teléfono son correctas? Se ajustará el RTC del pastillero.'))return;
 try{const r=await api('/api/rtc-sync',{epoch:String(Math.floor(Date.now()/1000))});mensaje(r.message||'RTC ajustado.',true);await actualizarEstado();}
 catch(e){mensaje('Error ajustando RTC: '+e.message,false);}
});
crearOpciones();reflejarBrillo();cargar();actualizarEstado();setInterval(actualizarEstado,5000);
</script>
</body>
</html>
)HTML";

void valoresIniciales() {
  horarios[0] = {480, 660};  // 08:00 a 11:00.
  horarios[1] = {660, 780};  // 11:00 a 13:00.
  horarios[2] = {780, 1080}; // 13:00 a 18:00.
  // Paleta FIX11 sin componentes RGB innecesarios para equipos nuevos.
  // Los colores existentes siguen guardados en NVS hasta cambio manual.
  colores[0] = 0xC0C000UL; // Amarillo, R+G sin azul.
  colores[1] = 0x00C000UL; // Verde puro, sin azul.
  colores[2] = 0x0000C0UL; // Azul puro, sin rojo ni verde.
  colorAnticipo = 0x6C00C2UL; // Violeta; H ~= 273 grados.
  brilloAnticipo = 40;
  brilloMaximo = 80;
  brilloInicio = 45;
  avisosSonoros = false;
}

bool validarHorarios(const Horario (&h)[FILAS]) {
  for (uint8_t f = 0; f < FILAS; ++f)
    if (h[f].desde >= h[f].hasta || h[f].hasta > 1439) return false;
  for (uint8_t a = 0; a < FILAS; ++a)
    for (uint8_t b = a + 1; b < FILAS; ++b)
      if (h[a].desde < h[b].hasta && h[b].desde < h[a].hasta) return false;
  return true;
}

bool validarColores(const uint32_t (&c)[FILAS]) {
  for (uint8_t i = 0; i < FILAS; ++i)
    if (c[i] == 0 || c[i] > 0xFFFFFFUL) return false;
  return true;
}

bool validarAnticipo(uint32_t color, uint8_t porcentaje) {
  return color != 0 && color <= 0xFFFFFFUL && porcentaje >= 1 && porcentaje <= 100;
}

bool validarBrillos(uint8_t inicio, uint8_t maximo) {
  return inicio >= 1 && maximo >= 2 && maximo <= 100 && inicio < maximo;
}

// Nueva clave NVS: NO se borra cfg_v5 de V1.4.2.
bool guardarV6(const Horario (&h)[FILAS], const uint32_t (&c)[FILAS],
               uint32_t proximoColor, uint8_t proximoBrillo,
               uint8_t inicial, uint8_t maximo, bool sonido) {
  if (!memoriaDisponible) return false;
  ConfigPersistenteV6 cfg = {};
  cfg.firma = FIRMA_V6;
  memcpy(cfg.franjas, h, sizeof(cfg.franjas));
  memcpy(cfg.colores, c, sizeof(cfg.colores));
  cfg.colorAnticipo = proximoColor;
  cfg.brilloAnticipo = proximoBrillo;
  cfg.brilloInicio = inicial;
  cfg.brilloMaximo = maximo;
  cfg.avisosSonoros = sonido ? 1 : 0;
  return preferencias.putBytes("cfg_v6", &cfg, sizeof(cfg)) == sizeof(cfg);
}

void cargarConfiguracion() {
  valoresIniciales();
  memoriaDisponible = preferencias.begin("pastillero", false);
  if (!memoriaDisponible) {
    Serial.println("ADVERTENCIA: memoria NVS no disponible. Se usan los valores iniciales.");
    return;
  }
  // Conservar brillo base del prototipo anterior si existia.
  const uint8_t brilloViejo = preferencias.getUChar("brillo", 0); // 0 = sin dato antiguo: respetar FIX4.
  if (brilloViejo >= 15 && brilloViejo <= 100) {
    brilloMaximo = (uint8_t)(((uint32_t)brilloViejo * 100UL + 127UL) / 255UL);
    if (brilloMaximo < 2) brilloMaximo = 2;
    brilloInicio = (uint8_t)(brilloMaximo / 2);
    if (brilloInicio < 1) brilloInicio = 1;
  }

  const size_t longitudCfgV6 = preferencias.getBytesLength("cfg_v6");
  bool cfgV6Corrupta = false;
  bool respaldoCfgV6 = false;
  if (longitudCfgV6 == sizeof(ConfigPersistenteV6)) {
    ConfigPersistenteV6 c = {};
    if (preferencias.getBytes("cfg_v6", &c, sizeof(c)) == sizeof(c) &&
        c.firma == FIRMA_V6 && validarHorarios(c.franjas) &&
        validarColores(c.colores) && validarAnticipo(c.colorAnticipo, c.brilloAnticipo) &&
        validarBrillos(c.brilloInicio, c.brilloMaximo) && c.avisosSonoros <= 1) {
      memcpy(horarios, c.franjas, sizeof(horarios));
      memcpy(colores, c.colores, sizeof(colores));
      colorAnticipo = c.colorAnticipo;
      brilloAnticipo = c.brilloAnticipo;
      brilloInicio = c.brilloInicio;
      brilloMaximo = c.brilloMaximo;
      avisosSonoros = c.avisosSonoros != 0;
      Serial.println("V1.6: configuracion V1.5 recuperada y conservada.");
      return;
    }
    Serial.println("Configuracion V1.5 invalida: buscando respaldo anterior.");
  }
  if (longitudCfgV6 != 0) {
    // Solamente se llega aqui si cfg_v6 existe pero NO paso las validaciones.
    cfgV6Corrupta = true;
    // Guardar el bloque ORIGINAL sin interpretarlo. No reemplazar otro backup.
    if (preferencias.getBytesLength("cfg_bad") > 0) {
      respaldoCfgV6 = true;
      Serial.println("[NVS] cfg_bad ya existe: se conserva el respaldo anterior.");
    } else if (longitudCfgV6 <= 256) {
      uint8_t bytesOriginales[256] = {};
      if (preferencias.getBytes("cfg_v6", bytesOriginales, longitudCfgV6) == longitudCfgV6 &&
          preferencias.putBytes("cfg_bad", bytesOriginales, longitudCfgV6) == longitudCfgV6) {
        respaldoCfgV6 = true;
        Serial.printf("[NVS] cfg_v6 invalida resguardada en cfg_bad (%u bytes).\n", (unsigned)longitudCfgV6);
      }
    }
    if (!respaldoCfgV6) Serial.println("[NVS] ERROR: no se pudo resguardar cfg_v6. NO se sobrescribira automaticamente.");
  }

  bool migracion = false;
  if (preferencias.getBytesLength("cfg_v5") == sizeof(ConfigPersistenteV5)) {
    ConfigPersistenteV5 c = {};
    if (preferencias.getBytes("cfg_v5", &c, sizeof(c)) == sizeof(c) &&
        c.firma == FIRMA_V5 && validarHorarios(c.franjas) &&
        validarColores(c.colores) && validarAnticipo(c.colorAnticipo, c.brilloAnticipo)) {
      memcpy(horarios, c.franjas, sizeof(horarios));
      memcpy(colores, c.colores, sizeof(colores));
      colorAnticipo = c.colorAnticipo;
      brilloAnticipo = c.brilloAnticipo;
      migracion = true;
      Serial.println("V1.4.2 -> V1.5: horarios, colores y anticipo conservados.");
    }
  }
  if (!migracion && preferencias.getBytesLength("cfg_v4") == sizeof(ConfigPersistenteV4)) {
    ConfigPersistenteV4 c = {};
    if (preferencias.getBytes("cfg_v4", &c, sizeof(c)) == sizeof(c) &&
        c.firma == FIRMA_V4 && validarHorarios(c.franjas) && validarColores(c.colores)) {
      memcpy(horarios, c.franjas, sizeof(horarios));
      memcpy(colores, c.colores, sizeof(colores));
      migracion = true;
    }
  }
  if (!migracion) {
    const uint8_t version = preferencias.getUChar("version", 0);
    if (version == 3 && preferencias.getBytesLength("franjas") == sizeof(horarios)) {
      Horario anteriores[FILAS];
      if (preferencias.getBytes("franjas", anteriores, sizeof(anteriores)) == sizeof(anteriores) &&
          validarHorarios(anteriores)) memcpy(horarios, anteriores, sizeof(horarios));
    } else if ((version == 1 || version == 2) &&
               preferencias.getBytesLength("horarios") == sizeof(CasilleroAnterior) * NUM_LEDS) {
      CasilleroAnterior anteriores[NUM_LEDS];
      if (preferencias.getBytes("horarios", anteriores, sizeof(anteriores)) == sizeof(anteriores)) {
        Horario anterioresLunes[FILAS];
        for (uint8_t f = 0; f < FILAS; ++f)
          anterioresLunes[f] = {anteriores[f].desde, anteriores[f].hasta};
        if (validarHorarios(anterioresLunes)) memcpy(horarios, anterioresLunes, sizeof(horarios));
      }
    }
  }
  if (cfgV6Corrupta && !respaldoCfgV6) {
    Serial.println("[NVS] Se usa configuracion recuperada solo en RAM para preservar cfg_v6 original.");
  } else if (guardarV6(horarios, colores, colorAnticipo, brilloAnticipo, brilloInicio, brilloMaximo, avisosSonoros)) {
    Serial.println("Configuracion V1.5 guardada; configuracion vieja permanece como respaldo.");
  } else {
    Serial.println("ADVERTENCIA: no se pudo guardar la migracion V1.5.");
  }
}

void cargarConfirmacion() {
  if (!memoriaDisponible) return;
  ultimoEventoConfirmado = preferencias.getUInt("ack_evt", 0);
  ultimoInstanteConfirmado = preferencias.getUInt("ack_time", 0);
  eventoPruebaRearmado = preferencias.getUInt("test_arm", 0);
  if (eventoPruebaRearmado)
    Serial.printf("[PRUEBA] Ensayo visual pendiente: evento %lu. ACK original preservado.\n",
                  (unsigned long)eventoPruebaRearmado);
  if (ultimoEventoConfirmado)
    Serial.printf("Confirmacion recuperada: evento %lu.\n", (unsigned long)ultimoEventoConfirmado);
  alarmaPersistida = preferencias.getUInt("alrm_v12", 0);
  if (alarmaPersistida)
    Serial.printf("[ALARMA] Marcas de avisos restauradas: dia=%lu bits=0x%03lx.\n",
                  (unsigned long)(alarmaPersistida >> 9),
                  (unsigned long)(alarmaPersistida & 0x1FFUL));
}

void responderJSON(int codigo, const String& json) {
  web.sendHeader("Cache-Control", "no-store");
  web.send(codigo, "application/json; charset=utf-8", json);
}
void responderError(const String& mensaje, int codigo = 400) {
  String s = mensaje;
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  responderJSON(codigo, String("{\"ok\":false,\"message\":\"") + s + "\"}");
}

// Autenticacion de cambios: PIN individual de 6 digitos en NVS 'pl_admin'.
// Lectura publica sin PIN; todas las operaciones que modifican estado lo exigen.
// IMPORTANTE: HTTP no cifra el PIN; usar solo LAN/AP, nunca exponer a Internet.
static void iniciarPinAdministracion() {
  Preferences p;
  if (!p.begin("pl_admin", false)) {
    Serial.println("[SEGURIDAD] ERROR NVS pl_admin: acciones web bloqueadas.");
    return;
  }
  String pin = p.getString("pin", "");
  bool valido = pin.length() == 6;
  for (size_t i = 0; i < pin.length(); ++i) if (pin[i] < '0' || pin[i] > '9') valido = false;
  if (!valido) {
    const uint32_t numero = 100000UL + (esp_random() % 900000UL);
    pin = String(numero);
    if (p.putString("pin", pin) != pin.length()) {
      Serial.println("[SEGURIDAD] ERROR guardando PIN: acciones web bloqueadas.");
      p.end();
      return;
    }
    Serial.println("[SEGURIDAD] PIN nuevo generado. Guardalo fuera del dispositivo.");
  }
  p.end();
  pinAdministracion = pin;
  pinAdminDisponible = true;
  Serial.printf("[SEGURIDAD] PIN de administracion: %s (no exponer ni publicar).\n", pin.c_str());
}
static bool comprobarPin(const String& recibido) {
  if (!pinAdminDisponible || recibido.length() != 6) return false;
  const uint32_t ahora = millis();
  if (bloqueoPinHasta && (int32_t)(ahora - bloqueoPinHasta) < 0) return false;
  if (ahora - ventanaFallosPin > 60000UL) { fallosPin = 0; ventanaFallosPin = ahora; bloqueoPinHasta = 0; }
  // Comparacion de longitud constante; seis cifras solamente.
  uint8_t diferencia = 0;
  for (uint8_t i=0;i<6;i++) diferencia |= (uint8_t)(recibido[i] ^ pinAdministracion[i]);
  if (diferencia == 0) { fallosPin = 0; bloqueoPinHasta = 0; return true; }
  if (++fallosPin >= 5) { bloqueoPinHasta = ahora + 60000UL; fallosPin = 0; }
  return false;
}
static bool autorizarCambioWeb() {
  if (!pinAdminDisponible) { responderError("PIN de administracion no disponible en NVS.", 503); return false; }
  if (!web.hasArg("pin") || !comprobarPin(web.arg("pin"))) {
    responderError("PIN incorrecto o acceso temporalmente bloqueado. Revisar Monitor Serie.", 403);
    return false;
  }
  return true;
}
static bool autorizarCambioPortal() {
  if (!pinAdminDisponible || !portalWifi.hasArg("pin") || !comprobarPin(portalWifi.arg("pin"))) {
    portalWifi.send(403, "text/plain; charset=utf-8", "PIN de administracion incorrecto o temporalmente bloqueado. Consultar Monitor Serie.");
    return false;
  }
  return true;
}
void buscarCasilleroActual();
static void apiSincronizarRTC() {
  if (!autorizarCambioWeb()) return;
  if (!rtcDisponible) { responderError("No se detecto el DS3231. Revisar SDA, SCL y 3.3V.", 503); return; }
  if (!web.hasArg("epoch")) { responderError("Falta la hora UTC del celular."); return; }
  const String raw = web.arg("epoch");
  if (raw.length() < 10 || raw.length() > 11) { responderError("Hora invalida."); return; }
  for (size_t i = 0; i < raw.length(); ++i) if (!isdigit((unsigned char)raw[i])) {
    responderError("Hora invalida."); return;
  }
  const unsigned long long numero = strtoull(raw.c_str(), nullptr, 10);
  if (numero < 1704067200ULL || numero > 4102444799ULL) {
    responderError("Fecha fuera del rango admitido."); return;
  }
  const time_t utc = (time_t)numero;
  if (!rtcEscribirUTC(utc)) { responderError("No se pudo escribir el RTC.", 500); return; }
  relojAplicarUTC(utc, "CELULAR");
  buscarCasilleroActual();
  responderJSON(200, "{\"ok\":true,\"message\":\"RTC ajustado desde este dispositivo.\"}");
}


bool parsearHorarios(const String& texto, Horario (&r)[FILAS]) {
  if (texto.length() < 11 || texto.length() > 45) return false;
  int pos = 0;
  for (uint8_t f = 0; f < FILAS; f++) {
    const int sep = texto.indexOf(';', pos);
    if ((f < FILAS - 1 && sep < 0) || (f == FILAS - 1 && sep >= 0)) return false;
    const String trozo = texto.substring(pos, sep >= 0 ? sep : texto.length());
    int desde = -1, hasta = -1;
    char sobra = 0;
    if (sscanf(trozo.c_str(), "%d,%d%c", &desde, &hasta, &sobra) != 2) return false;
    if (desde < 0 || desde > 1439 || hasta < 1 || hasta > 1439) return false;
    r[f] = {(uint16_t)desde, (uint16_t)hasta};
    if (sep >= 0) pos = sep + 1;
  }
  return validarHorarios(r);
}

bool parsearColores(const String& texto, uint32_t (&r)[FILAS]) {
  // Tres codigos RRGGBB separados por coma: FFC13B,2AC38A,6485FF
  if (texto.length() != 20 || texto[6] != ',' || texto[13] != ',') return false;
  for (uint8_t f = 0; f < FILAS; f++) {
    String valor = texto.substring(f * 7, f * 7 + 6);
    for (uint8_t i = 0; i < 6; i++)
      if (!isxdigit((unsigned char)valor[i])) return false;
    r[f] = (uint32_t)strtoul(valor.c_str(), nullptr, 16);
  }
  return validarColores(r);
}

void apiConfiguracion() {
  String s = "{\"ok\":true,\"rows\":[";
  for (uint8_t f = 0; f < FILAS; f++) {
    if (f) s += ',';
    char codigo[7];
    snprintf(codigo, sizeof(codigo), "%06lX", (unsigned long)(colores[f] & 0xFFFFFFUL));
    s += "{\"start\":";
    s += horarios[f].desde;
    s += ",\"end\":";
    s += horarios[f].hasta;
    s += ",\"color\":\"";
    s += codigo;
    s += "\"}";
  }
  char codigo[7];
  snprintf(codigo, sizeof(codigo), "%06lX", (unsigned long)(colorAnticipo & 0xFFFFFFUL));
  s += "],\"previewColor\":\"";
  s += codigo;
  s += "\",\"previewBrightness\":";
  s += brilloAnticipo;
  s += ",\"startBrightness\":";
  s += brilloInicio;
  s += ",\"maxBrightness\":";
  s += brilloMaximo;
  s += ",\"soundEnabled\":";
  s += avisosSonoros ? "true" : "false";
  s += '}';
  responderJSON(200, s);
}

bool obtenerHora(struct tm& hora) {
  const time_t t = time(nullptr);
  if (!relojConfiable || t < 1704067200) return false;
  return localtime_r(&t, &hora) != nullptr;
}

void buscarCasilleroActual() {
  modoActual = 0;
  ledSeleccionado = -1;
  diaSeleccionado = -1;
  filaSeleccionada = -1;
  franjaActualConfirmada = false;
  franjaActualEnPrueba = false;
  struct tm hora;
  if (!obtenerHora(hora)) return;

  const int hoy = (hora.tm_wday + 6) % 7; // Domingo 0 -> lunes 0.
  const int minuto = hora.tm_hour * 60 + hora.tm_min;

  // Primero buscar franja activa (luminosidad normal, color seleccionado).
  for (uint8_t f = 0; f < FILAS; f++) {
    if (minuto >= horarios[f].desde && minuto < horarios[f].hasta) {
      const uint32_t evento = codigoEvento(hora, f);
      if (ultimoEventoConfirmado == evento && eventoPruebaRearmado != evento) {
        // Ya atendida: permanece APAGADA, incluso despues de reiniciar.
        franjaActualConfirmada = true;
      } else {
        // FIX8: rearmado visual de prueba NO cambia la confirmacion NVS.
        franjaActualEnPrueba = (ultimoEventoConfirmado == evento && eventoPruebaRearmado == evento);
        modoActual = 1;
        filaSeleccionada = f;
        diaSeleccionado = hoy;
        ledSeleccionado = MAPA_FISICO[f][hoy];
      }
      return;
    }
  }

  // FIX6: fuera del horario todos los LEDs quedan apagados.
  // No se adelantan las tomas de manana ni intervalos entre franjas.
}

void apiEstado() {
  struct tm hora;
  const bool correcta = obtenerHora(hora);
  char fecha[34] = "";
  if (correcta) strftime(fecha, sizeof(fecha), "%d/%m/%Y %H:%M:%S", &hora);
  const bool conexion = WiFi.status() == WL_CONNECTED;
  const bool pruebaActiva = ledPrueba >= 0 && millis() - inicioPrueba < DURACION_PRUEBA;
  String s = "{\"ok\":true,\"firmwareVersion\":\"";
  s += FW_VERSION;
  s += "\",\"wifi\":";
  s += conexion ? "true" : "false";
  s += ",\"bleEnabled\":";
  s += bleActivo ? "true" : "false";
  s += ",\"wifiWarning\":";
  s += conexion ? "false" : "true";
  s += ",\"ip\":\"";
  s += conexion ? WiFi.localIP().toString() : "192.168.4.1";
  s += "\",\"timeValid\":";
  s += correcta ? "true" : "false";
  s += ",\"rtcPresent\":";
  s += rtcDisponible ? "true" : "false";
  s += ",\"rtcValid\":";
  s += rtcHoraValida ? "true" : "false";
  s += ",\"clockSource\":\"";
  s += fuenteHora;
  s += "\"";
  s += ",\"time\":\"";
  s += fecha;
  s += "\",\"led\":";
  s += ledSeleccionado;
  s += ",\"day\":";
  s += diaSeleccionado;
  s += ",\"row\":";
  s += filaSeleccionada;
  s += ",\"mode\":\"";
  s += modoActual == 1 ? "active" : "off";
  s += "\",\"testing\":";
  s += pruebaActiva ? "true" : "false";
  s += ",\"testMode\":\"";
  s += pruebaActiva ? "columns" : "none";
  s += "\",\"currentBrightness\":";
  s += modoActual == 1 ? (int)((intensidadActiva() * 100U + 127U) / 255U) : 0;
  s += ",\"soundEnabled\":";
  s += avisosSonoros ? "true" : "false";
  s += ",\"confirmedCurrent\":";
  s += franjaActualConfirmada ? "true" : "false";
  s += ",\"testRearmed\":";
  s += franjaActualEnPrueba ? "true" : "false";
  s += ",\"testNonce\":";
  s += tokenPruebaWeb;
  char ultima[34] = "";
  if (ultimoInstanteConfirmado > 1704067200UL) {
    const time_t t = (time_t)ultimoInstanteConfirmado;
    struct tm h;
    if (localtime_r(&t, &h)) strftime(ultima, sizeof(ultima), "%d/%m/%Y %H:%M:%S", &h);
  }
  s += ",\"lastAckTime\":\"";
  s += ultima;
  s += "\",\"lastAckRow\":";
  s += (int)(ultimoEventoConfirmado % 10UL);
  s += '}';
  responderJSON(200, s);
}

bool parsearBrilloAnticipo(const String& texto, uint8_t& porcentaje) {
  if (texto.length() == 0 || texto.length() > 3) return false;
  for (size_t i = 0; i < texto.length(); ++i)
    if (!isdigit((unsigned char)texto[i])) return false;
  const int n = atoi(texto.c_str());
  if (n < 1 || n > 100) return false;
  porcentaje = (uint8_t)n;
  return true;
}

void apiGuardar() {
  if (!autorizarCambioWeb()) return;
  if (!web.hasArg("rows") || !web.hasArg("colors") ||
      !web.hasArg("startBrightness") || !web.hasArg("maxBrightness") ||
      !web.hasArg("soundEnabled")) {
    responderError("Faltan datos de horarios, colores, brillo o sonido."); return;
  }
  Horario nuevosHorarios[FILAS];
  uint32_t nuevosColores[FILAS];
  // Compatibilidad: conservar los campos de anticipo ya guardados sin usarlos.
  // No alterar el formato cfg_v6 ni las confirmaciones en NVS.
  const uint32_t nuevoAnticipo = colorAnticipo;
  const uint8_t nuevoBrillo = brilloAnticipo;
  uint8_t nuevoInicio = 0, nuevoMaximo = 0;
  const String estadoSonido = web.arg("soundEnabled");
  const bool nuevoSonido = estadoSonido == "1";
  if (!parsearHorarios(web.arg("rows"), nuevosHorarios) ||
      !parsearColores(web.arg("colors"), nuevosColores) ||
      !parsearBrilloAnticipo(web.arg("startBrightness"), nuevoInicio) ||
      !parsearBrilloAnticipo(web.arg("maxBrightness"), nuevoMaximo) ||
      !validarBrillos(nuevoInicio, nuevoMaximo) ||
      (estadoSonido != "0" && estadoSonido != "1")) {
    responderError("Revisa los horarios, colores, brillos (inicio menor al maximo) y sonido.");
    return;
  }
  if (!guardarV6(nuevosHorarios, nuevosColores, nuevoAnticipo, nuevoBrillo,
                 nuevoInicio, nuevoMaximo, nuevoSonido)) {
    responderError("No se pudo guardar la configuracion en memoria.", 500);
    return;
  }
  memcpy(horarios, nuevosHorarios, sizeof(horarios));
  memcpy(colores, nuevosColores, sizeof(colores));
  colorAnticipo = nuevoAnticipo;
  brilloAnticipo = nuevoBrillo;
  brilloInicio = nuevoInicio;
  brilloMaximo = nuevoMaximo;
  avisosSonoros = nuevoSonido;
  if (!avisosSonoros) detenerBeep();
  ultimoSegundoValido = 0; // Guardar horarios no produce avisos retroactivos.
  buscarCasilleroActual();
  visualizacionAnterior = -9999;
  intensidadAnterior = -1;
  Serial.println("V1.5: horarios, colores, brillo progresivo y sonido guardados en NVS.");
  responderJSON(200, "{\"ok\":true,\"message\":\"Horarios, colores, brillo progresivo y avisos guardados correctamente.\"}");
}

bool confirmarCasilleroActivo() {
  if (!relojConfiable) {
    Serial.println("Boton: sin hora confiable, no se confirma.");
    return false;
  }
  // Leer nuevamente el reloj para impedir confirmar una franja ya vencida.
  struct tm h;
  if (!obtenerHora(h)) {
    Serial.println("Boton: sin reloj valido; no se confirma.");
    return false;
  }
  const int dia = (h.tm_wday + 6) % 7;
  const int minuto = h.tm_hour * 60 + h.tm_min;
  int fila = -1;
  for (uint8_t f = 0; f < FILAS; ++f)
    if (minuto >= horarios[f].desde && minuto < horarios[f].hasta) {
      fila = f; break;
    }
  if (fila < 0) {
    Serial.println("Boton: no hay franja activa; confirmacion ignorada.");
    return false;
  }
  const uint32_t evento = codigoEvento(h, (uint8_t)fila);
  if (evento == ultimoEventoConfirmado) {
    if (eventoPruebaRearmado != evento) {
      Serial.println("Boton: esta franja ya estaba confirmada.");
      return false;
    }
    // FIX8: ensayo de boton, NO modifica ack_evt ni ack_time.
    // El registro real continua indicando que esta franja fue atendida.
    if (!memoriaDisponible || !preferencias.remove("test_arm")) {
      Serial.println("[PRUEBA] ERROR: no se pudo terminar el ensayo en NVS.");
      return false;
    }
    eventoPruebaRearmado = 0;
    detenerBeep();
    ledDestelloVerde = MAPA_FISICO[fila][dia];
    inicioDestelloVerde = millis();
    ledPrueba = -1;
    buscarCasilleroActual();
    visualizacionAnterior = -9999;
    intensidadAnterior = -1;
    Serial.printf("[PRUEBA] GPIO3 confirmado en ensayo, casillero %d APAGADO. ACK original intacto.\n",
                  ledDestelloVerde);
    return true;
  }
  if (!memoriaDisponible || preferencias.putUInt("ack_evt", evento) != sizeof(uint32_t)) {
    Serial.println("ERROR: no se pudo guardar confirmacion; no se avanza.");
    return false;
  }
  const uint32_t instante = (uint32_t)time(nullptr);
  preferencias.putUInt("ack_time", instante); // dato auxiliar; el evento ya esta guardado.
  ultimoEventoConfirmado = evento;
  ultimoInstanteConfirmado = instante;
  detenerBeep(); // Si confirma durante un aviso, callarlo inmediatamente.
  ledDestelloVerde = MAPA_FISICO[fila][dia];
  inicioDestelloVerde = millis();
  ledPrueba = -1; // Prioridad a la confirmacion fisica frente a prueba manual.
  buscarCasilleroActual(); // Casillero confirmado: se apaga sin anticipos.
  visualizacionAnterior = -9999;
  intensidadAnterior = -1;
  Serial.printf("Casillero %d marcado como atendido: dia=%d, fila=%d.\n",
                ledDestelloVerde, dia, fila);
  return true;
}

void procesarBoton() {
  const bool lectura = digitalRead(PIN_BOTON);
  const uint32_t ahora = millis();
  // Sin hora confiable, impedir confirmaciones ambiguas. Con RTC valido
  // la confirmacion funciona tambien sin Internet.
  if (!relojConfiable) {
    ultimaLecturaBoton = lectura;
    estadoEstableBoton = lectura;
    cambioLecturaBoton = ahora;
    botonHabilitado = false;
    botonBloqueado = true;
    return;
  }
  // El boton tiene que estar liberado para rearmarse al reconectar.
  if (!botonHabilitado && lectura == BOTON_LIBERADO && estadoEstableBoton == BOTON_LIBERADO) {
    botonHabilitado = true;
    botonBloqueado = false;
  }
  if (lectura != ultimaLecturaBoton) {
    ultimaLecturaBoton = lectura;
    cambioLecturaBoton = ahora;
  }
  if (ahora - cambioLecturaBoton >= REBOTE_BOTON_MS && lectura != estadoEstableBoton) {
    estadoEstableBoton = lectura;
    if (lectura == BOTON_LIBERADO) {
      botonHabilitado = true; // Requiere liberacion inicial despues del encendido.
      botonBloqueado = false;
      Serial.println("[BOTON] Liberado (OUT=0). Listo para confirmar.");
    } else if (lectura == BOTON_PRESIONADO && botonHabilitado) {
      comienzoPulsacion = ahora;
      Serial.println("[BOTON] Presionado (OUT=3.3V). Mantener 1.8 segundos.");
    }
  }
  if (botonHabilitado && estadoEstableBoton == BOTON_PRESIONADO && !botonBloqueado &&
      ahora - comienzoPulsacion >= PULSACION_LARGA_MS) {
    botonBloqueado = true; // Solo una confirmacion por pulsacion, hasta soltar.
    confirmarCasilleroActivo();
  }
}

void apiTest() {
  if (!autorizarCambioWeb()) return;
  if (!web.hasArg("led")) {
    responderError("Falta indicar tipo de prueba."); return;
  }
  const String opcion = web.arg("led");
  if (opcion == "0") {
    ledPrueba = 0;  // Dos colores ON/OFF x2, luego 21 LEDs por columnas.
  } else {
    responderError("Tipo de prueba inexistente."); return;
  }
  inicioPrueba = millis();
  visualizacionAnterior = -9999;
  intensidadAnterior = -1;
  Serial.println("[TEST LEDS] Rojo ON/OFF x2, azul ON/OFF x2, luego lunes..domingo (manana/tarde/noche, 1 s por LED).");
  responderJSON(200, "{\"ok\":true}");
}

void apiBeep() {
  if (!autorizarCambioWeb()) return;
  if (!web.hasArg("count")) { responderError("Falta cantidad de pitidos."); return; }
  const String c = web.arg("count");
  if (c != "3" && c != "4" && c != "5") {
    responderError("Usa 3, 4 o 5 pitidos."); return;
  }
  iniciarBeep((uint8_t)c.toInt());
  responderJSON(200, "{\"ok\":true,\"message\":\"Prueba sonora iniciada.\"}");
}

// BLE no se inicia automaticamente. La solicitud desde las dos paginas usa
// un unico estado y no altera ninguna estructura ni clave NVS existente.
static bool activarBluetoothLE() {
  if (bleActivo) return true;
  bleUltimoError = "";
  const size_t libreAntes = ESP.getFreeHeap();
  if (libreAntes < BLE_HEAP_MIN_ANTES) {
    bleUltimoError = "Memoria insuficiente para iniciar BLE sin arriesgar la web Wi-Fi.";
    Serial.printf("[BT] Rechazado, heap=%u\n", (unsigned)libreAntes);
    return false;
  }
  Serial.printf("[BT] Iniciando BLE (heap antes=%u)\n", (unsigned)libreAntes);
  if (!BLEDevice::init(BLE_NOMBRE)) {
    bleUltimoError = "No fue posible iniciar la pila Bluetooth LE.";
    Serial.println("[BT] BLEDevice::init devolvio false");
    return false;
  }
  BLEServer* servidor = BLEDevice::createServer();
  if (!servidor) {
    bleUltimoError = "No fue posible crear el servidor BLE.";
    BLEDevice::deinit(false);
    return false;
  }
  BLEService* servicio = servidor->createService(BLE_UUID_SERVICIO);
  if (!servicio) {
    bleUltimoError = "No fue posible crear el servicio BLE.";
    BLEDevice::deinit(false);
    return false;
  }
  BLECharacteristic* lectura = servicio->createCharacteristic(
      BLE_UUID_LECTURA, BLECharacteristic::PROPERTY_READ);
  if (!lectura) {
    bleUltimoError = "No fue posible crear la caracteristica BLE.";
    BLEDevice::deinit(false);
    return false;
  }
  lectura->setValue("Bluetooth LE de diagnostico; sin control del pastillero");
  servicio->start();
  BLEAdvertising* anuncio = BLEDevice::getAdvertising();
  if (!anuncio) {
    bleUltimoError = "No fue posible crear el anuncio Bluetooth LE.";
    BLEDevice::deinit(false);
    return false;
  }
  anuncio->addServiceUUID(BLE_UUID_SERVICIO);
  anuncio->setScanResponse(true);
  BLEDevice::startAdvertising();
  delay(80);
  const size_t libreDespues = ESP.getFreeHeap();
  if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_ENABLED ||
      libreDespues < BLE_HEAP_MIN_DESPUES) {
    bleUltimoError = "Bluetooth no confirmado o memoria demasiado baja; se apago para proteger el sistema.";
    BLEDevice::deinit(false);
    Serial.printf("[BT] Fallo BLE, heap despues=%u\n", (unsigned)libreDespues);
    return false;
  }
  bleActivo = true;
  Serial.printf("[BT] BLE ACTIVADO, anunciando=%s heap=%u (Wi-Fi TX sigue a 8.5 dBm)\n",
                BLE_NOMBRE, (unsigned)libreDespues);
  return true;
}

static void desactivarBluetoothLE() {
  if (bleActivo) {
    BLEDevice::stopAdvertising();
    BLEDevice::deinit(false); // false: permite activarlo de nuevo sin reiniciar
  }
  bleActivo = false;
  bleUltimoError = "";
  Serial.printf("[BT] BLE APAGADO, heap=%u\n", (unsigned)ESP.getFreeHeap());
}

static bool aplicarEstadoBLE(const String& estado) {
  if (estado == "1") return activarBluetoothLE();
  if (estado == "0") { desactivarBluetoothLE(); return true; }
  bleUltimoError = "Solicitud desconocida; usar 1 para activar o 0 para desactivar.";
  return false;
}

static void apiBluetoothLE() {
  if (!autorizarCambioWeb()) return;
  if (!web.hasArg("enable") ||
      (web.arg("enable") != "0" && web.arg("enable") != "1")) {
    responderError("Solicitud Bluetooth invalida.");
    return;
  }
  const bool ok = aplicarEstadoBLE(web.arg("enable"));
  if (!ok) { responderError(bleUltimoError, 503); return; }
  responderJSON(200, String("{\"ok\":true,\"bleEnabled\":") +
      (bleActivo ? "true" : "false") +
      String(",\"message\":\"") + (bleActivo ? "Bluetooth LE activado." : "Bluetooth LE desactivado.") + "\"}");
}

// FIX8: cambio visual EXCLUSIVAMENTE de prueba para la franja vigente.
// La confirmacion real (ack_evt/ack_time) nunca se borra ni sobrescribe.
static bool comprobarTokenPrueba() {
  return web.hasArg("nonce") && web.arg("nonce") == String(tokenPruebaWeb);
}
void apiRearmarCasilleroPrueba() {
  if (!autorizarCambioWeb()) return;
  if (!web.hasArg("confirm") || web.arg("confirm") != "REARMAR_PRUEBA" || !comprobarTokenPrueba()) {
    responderError("Falta confirmacion y token valido para ensayo.", 403); return;
  }
  if (reiniciarPendiente) { responderError("Reinicio ya programado.", 409); return; }
  struct tm h;
  if (!obtenerHora(h)) { responderError("No hay hora confiable; no se rearma.", 409); return; }
  int fActual = -1;
  const int minuto = h.tm_hour * 60 + h.tm_min;
  for (uint8_t f=0; f<FILAS; ++f) {
    if (minuto >= horarios[f].desde && minuto < horarios[f].hasta) { fActual=f; break; }
  }
  if (fActual < 0) { responderError("Fuera de horario: no hay LED para rearmar.", 409); return; }
  const uint32_t evento = codigoEvento(h, (uint8_t)fActual);
  if (evento != ultimoEventoConfirmado) {
    responderError("Esa franja no esta confirmada; el reinicio normal ya permite encenderla.", 409); return;
  }
  if (!memoriaDisponible || preferencias.putUInt("test_arm", evento) != sizeof(uint32_t)) {
    responderError("No se pudo guardar el modo de prueba.", 500); return;
  }
  eventoPruebaRearmado = evento;
  buscarCasilleroActual();
  visualizacionAnterior=-9999;
  intensidadAnterior=-1;
  reinicioManualWeb = true;
  reiniciarPendiente = true;
  reiniciarDesde = millis();
  Serial.printf("[PRUEBA] Rearmado VISUAL evento %lu. Reinicio solicitado. ACK original intacto.\n",
                (unsigned long)evento);
  responderJSON(200, "{\"ok\":true,\"message\":\"Ensayo visual rearmado. Reiniciando. ACK conservado.\"}");
}
void apiCancelarCasilleroPrueba() {
  if (!autorizarCambioWeb()) return;
  if (!web.hasArg("confirm") || web.arg("confirm") != "CANCELAR_PRUEBA" || !comprobarTokenPrueba()) {
    responderError("Falta confirmacion y token valido.", 403); return;
  }
  if (reiniciarPendiente) { responderError("Reinicio pendiente.", 409); return; }
  if (eventoPruebaRearmado != 0) {
    if (!memoriaDisponible || !preferencias.remove("test_arm")) {
      responderError("No se pudo desactivar el ensayo en NVS.", 500); return;
    }
    eventoPruebaRearmado = 0;
  }
  buscarCasilleroActual();
  visualizacionAnterior=-9999;
  intensidadAnterior=-1;
  Serial.println("[PRUEBA] Ensayo terminado; estado real recuperado, ACK original intacto.");
  responderJSON(200, "{\"ok\":true,\"message\":\"Ensayo terminado. Confirmacion original conservada.\"}");
}

// FIX6: reinicio seguro desde pagina 8080, solo prueba; NO modifica NVS.
// El loop reinicia despues de devolver la respuesta HTTP al navegador.
void apiReiniciarPrograma() {
  if (!autorizarCambioWeb()) return;
  if (reiniciarPendiente) {
    responderError("Ya hay un reinicio programado.", 409);
    return;
  }
  if (!web.hasArg("confirm") || web.arg("confirm") != "1") {
    responderError("Se requiere confirmacion explicita del reinicio.", 400);
    return;
  }
  reinicioManualWeb = true;
  reiniciarPendiente = true;
  reiniciarDesde = millis();
  Serial.println("[PRUEBA] Reinicio solicitado desde web. NVS y confirmaciones intactas.");
  responderJSON(200, "{\"ok\":true,\"message\":\"Reinicio solicitado sin borrar datos.\"}");
}

void configurarWeb() {
  web.on("/", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-store");
    web.send_P(200, PSTR("text/html; charset=utf-8"), PAGINA);
  });
  web.on("/api/config", HTTP_GET, apiConfiguracion);
  web.on("/api/state", HTTP_GET, apiEstado);
  web.on("/api/rtc-sync", HTTP_POST, apiSincronizarRTC);
  web.on("/api/save", HTTP_POST, apiGuardar);
  web.on("/api/test", HTTP_POST, apiTest);
  web.on("/api/beep", HTTP_POST, apiBeep);
  web.on("/api/ble", HTTP_POST, apiBluetoothLE);
  web.on("/api/restart", HTTP_POST, apiReiniciarPrograma);
  web.on("/api/test-rearm", HTTP_POST, apiRearmarCasilleroPrueba);
  web.on("/api/test-rearm-cancel", HTTP_POST, apiCancelarCasilleroPrueba);
  web.onNotFound([]() { responderError("Ruta inexistente.", 404); });
  web.begin();
  Serial.printf("[WEB] Pastillero %s en puerto 8080.\n", FW_VERSION);
}

void pintarLuces() {
  const uint32_t ahora = millis();
  const bool sinWifi = WiFi.status() != WL_CONNECTED;
  const bool sinHora = !relojConfiable || time(nullptr) < 1704067200;
  const bool naranjaEncendido = sinWifi && ((ahora / PARPADEO_WIFI_MS) % 2UL) == 0UL;
  const uint32_t transcurridoPrueba = ahora - inicioPrueba; // Diferencia segura ante overflow de millis().
  const bool pruebaActiva = ledPrueba == 0 && transcurridoPrueba < DURACION_PRUEBA;
  if (!pruebaActiva && ledPrueba >= 0) ledPrueba = -1;

  // Mantener la prueba manual disponible incluso sin Wi-Fi y sin hora valida;
  // no modifica el calculo de medicamentos, buzzer, NVS ni ACK.
  if (sinWifi && sinHora && !pruebaActiva) {
    const int estadoWifi = naranjaEncendido ? 3001 : 3000;
    if (visualizacionAnterior != estadoWifi) {
      tira.clear();
      if (naranjaEncendido) {
        const uint32_t naranja = escalarColor(COLOR_WIFI_NARANJA, INTENSIDAD_WIFI);
        for (uint8_t i = 7; i <= 13; ++i) tira.setPixelColor(i, naranja);
      }
      tira.show();
      visualizacionAnterior = estadoWifi;
      intensidadAnterior = -1;
    }
    return;
  }

  const bool destelloActivo = ledDestelloVerde >= 1 &&
                              ahora - inicioDestelloVerde < DESTELLO_VERDE_MS;
  if (!destelloActivo && ledDestelloVerde >= 1) ledDestelloVerde = -1;
  const uint8_t faseDestello = destelloActivo ?
      (ahora - inicioDestelloVerde < VERDE_VISIBLE_MS ? 1 : 2) : 0;

  // Estado diferenciado por cada fase: evita la cache visual del antiguo
  // encendido global de 1,8 s y actualiza cada paso sin bloquear el loop().
  int estadoBase;
  if (destelloActivo) {
    estadoBase = 2000 + faseDestello; // Confirmacion fisica tiene prioridad.
  } else if (pruebaActiva) {
    const uint32_t paso = transcurridoPrueba < DURACION_PRUEBA_COLORES
      ? transcurridoPrueba / PRUEBA_INTERVALO_COLOR_MS
      : PRUEBA_FASES_COLOR +
        (transcurridoPrueba - DURACION_PRUEBA_COLORES) / DURACION_PRUEBA_LED_MS;
    estadoBase = 4000 + (int)paso;
  } else {
    estadoBase = (int)modoActual * 32 + ledSeleccionado;
  }
  const int estado = estadoBase + (sinWifi ? (naranjaEncendido ? 10000 : 20000) : 0);
  const uint8_t intensidad = destelloActivo ? INTENSIDAD_DESTELLO :
      (pruebaActiva ? (uint8_t)((uint32_t)brilloMaximo * 255UL / 100UL) :
       (modoActual == 1 ? intensidadActiva() : 0));
  if (estado == visualizacionAnterior && intensidadAnterior == (int)intensidad) return;

  tira.clear();
  if (destelloActivo) {
    if (faseDestello == 1) {
      tira.setPixelColor(ledDestelloVerde - 1,
                         escalarColor(0x00FF00UL, INTENSIDAD_DESTELLO));
    }
  } else if (pruebaActiva) {
    if (transcurridoPrueba < DURACION_PRUEBA_COLORES) {
      const uint8_t fase = (uint8_t)(transcurridoPrueba / PRUEBA_INTERVALO_COLOR_MS);
      if ((fase % 2U) == 0U) { // 400 ms encendido; los otros 400 ms apagado.
        const uint32_t color = fase < 4 ? PRUEBA_ROJO : PRUEBA_AZUL;
        tira.fill(escalarColor(color, intensidad));
      }
    } else {
      const uint8_t paso = (uint8_t)((transcurridoPrueba - DURACION_PRUEBA_COLORES) /
                                     DURACION_PRUEBA_LED_MS); // 0..20
      if (paso < NUM_LEDS) {
        const uint8_t dia = paso / FILAS;  // Lunes a domingo.
        const uint8_t fila = paso % FILAS; // Manana, tarde, noche.
        const uint8_t ledFisico = MAPA_FISICO[fila][dia];
        // Se usa el color calibrado de cada fila, respetando las preferencias.
        tira.setPixelColor(ledFisico - 1, escalarColor(colores[fila], intensidad));
        static const char* const dias[] =
          {"Lunes", "Martes", "Miercoles", "Jueves", "Viernes", "Sabado", "Domingo"};
        static const char* const franjas[] = {"manana", "tarde", "noche"};
        Serial.printf("[TEST LEDS] %s %s: LED fisico %u (1 s).\n",
                      dias[dia], franjas[fila], (unsigned)ledFisico);
      }
    }
  } else {
    if (modoActual == 1 && filaSeleccionada >= 0 && filaSeleccionada < FILAS &&
        ledSeleccionado >= 1 && ledSeleccionado <= NUM_LEDS) {
      tira.setPixelColor(ledSeleccionado - 1,
                         escalarColor(colores[filaSeleccionada], intensidad));
    }
    if (naranjaEncendido) {
      const uint32_t naranja = escalarColor(COLOR_WIFI_NARANJA, INTENSIDAD_WIFI);
      for (uint8_t i = 7; i <= 13; ++i) {
        if (modoActual == 1 && (int)i == ledSeleccionado - 1) continue;
        tira.setPixelColor(i, naranja);
      }
    }
  }
  tira.show();
  visualizacionAnterior = estado;
  intensidadAnterior = intensidad;
}

static void eventoWiFi(WiFiEvent_t evento) {
  const char* nombre = nullptr;
  switch (evento) {
    case ARDUINO_EVENT_WIFI_AP_START: nombre = "AP_START"; break;
    case ARDUINO_EVENT_WIFI_AP_STOP: nombre = "AP_STOP"; break;
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED: nombre = "AP_CLIENTE_ENTRA"; break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: nombre = "AP_CLIENTE_SALE"; break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP: nombre = "STA_GOT_IP"; break;
    case ARDUINO_EVENT_WIFI_STA_STOP: nombre = "STA_STOP"; break;
    default: return;
  }
  Serial.printf("[WIFI %lu ms] %s\n", millis(), nombre);
}

static void estadoAP(const char* etapa, const char* ssidEsperado) {
  wifi_mode_t modo = WIFI_MODE_NULL;
  wifi_config_t config = {};
  uint8_t canal = 0;
  wifi_second_chan_t secundario = WIFI_SECOND_CHAN_NONE;
  const esp_err_t errorModo = esp_wifi_get_mode(&modo);
  const esp_err_t errorConfig = esp_wifi_get_config(WIFI_IF_AP, &config);
  const esp_err_t errorCanal = esp_wifi_get_channel(&canal, &secundario);
  const bool tieneAP = errorModo == ESP_OK && (modo == WIFI_MODE_AP || modo == WIFI_MODE_APSTA);
  const char* nombreModo = "NULL";
  if (modo == WIFI_MODE_STA) nombreModo = "STA";
  if (modo == WIFI_MODE_AP) nombreModo = "AP";
  if (modo == WIFI_MODE_APSTA) nombreModo = "APSTA";
  Serial.printf("[WIFI %lu ms] %s modo=%s (%s) interfaz_AP=%d config=%s canal_radio=%u (%s) STA_status=%d\n",
                millis(), etapa, nombreModo, esp_err_to_name(errorModo), (int)tieneAP,
                esp_err_to_name(errorConfig), (unsigned)canal, esp_err_to_name(errorCanal),
                (int)WiFi.status());
  if (errorConfig == ESP_OK) {
    const char* ssid = reinterpret_cast<const char*>(config.ap.ssid);
    const size_t longitud = strnlen(ssid, sizeof(config.ap.ssid));
    const bool coincide = strlen(ssidEsperado) == longitud &&
                          memcmp(ssid, ssidEsperado, longitud) == 0;
    Serial.printf("[WIFI] SSID=%.*s coincide=%d oculto=%u canal_config=%u auth=%d beacon_TU=%u\n",
                  (int)longitud, ssid, (int)coincide, (unsigned)config.ap.ssid_hidden,
                  (unsigned)config.ap.channel, (int)config.ap.authmode,
                  (unsigned)config.ap.beacon_interval);
  }
  if (tieneAP) {
    const String ip = WiFi.softAPIP().toString();
    Serial.printf("[WIFI] IP_AP=%s clientes=%u\n", ip.c_str(), (unsigned)WiFi.softAPgetStationNum());
  }
}


static String htmlSeguro(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("\"", "&quot;");
  s.replace("'", "&#39;");
  return s;
}

static void cargarConfiguracionRouter() {
  if (!prefRed.begin("pl_c3_diag", true)) {
    Serial.println("[CFG] Sin acceso a prefRed; continua solo el AP.");
    return;
  }
  redCasa = prefRed.getString("ssid", "");
  claveCasa = prefRed.getString("pass", "");
  ipFija = prefRed.getBool("ipfija", false);
  ipCasa.fromString(prefRed.getString("ip", ""));
  puertaEnlace.fromString(prefRed.getString("gateway", ""));
  mascara.fromString(prefRed.getString("mask", ""));
  dnsCasa.fromString(prefRed.getString("dns", ""));
  prefRed.end();
}

static void paginaPrincipal() {
  const bool conectado = WiFi.status() == WL_CONNECTED;
  String html;
  html.reserve(5000);
  html += F("<!doctype html><html lang='es'><head><meta charset='utf-8'>");
  html += F("<meta name='viewport' content='width=device-width,initial-scale=1'>");
  html += F("<title>ESP32-C3 - WiFi de prueba</title>");
  html += F("<style>body{font:16px Arial,sans-serif;max-width:600px;margin:25px auto;padding:0 16px;color:#1e293b}");
  html += F("h2{color:#164e63}label{display:block;margin-top:13px;font-weight:bold}");
  html += F("input,select,button{width:100%;box-sizing:border-box;padding:11px;margin-top:5px;border:1px solid #94a3b8;border-radius:7px;font-size:16px}");
  html += F("button{background:#0369a1;color:white;border:0;margin-top:20px;font-weight:bold}");
  html += F(".info{background:#f1f5f9;padding:14px;border-radius:9px}</style></head><body>");
  html += F("<h2>Pastillero LEDS ");
  html += FW_VERSION;
  html += F(" - Configuracion Wi-Fi</h2>");
  html += F("<div class='info'><strong>Red de configuracion:</strong> Pastillero-LEDS<br>");
  html += F("<strong>IP del portal:</strong> 192.168.4.1<br><strong>Wi-Fi domestico:</strong> ");
  html += conectado ? F("CONECTADO") : F("SIN CONEXION");
  if (conectado) {
    html += F("<br><strong>IP en el router:</strong> ");
    html += WiFi.localIP().toString();
    html += F("<br><strong>Puerta de enlace:</strong> ");
    html += WiFi.gatewayIP().toString();
  }
  html += F("</div><p>Elegí la red de tu casa. Por defecto el router asigna la IP automáticamente (DHCP).</p>");
  // Escaneo a pedido: no escanear de forma continua para no interferir con el AP.
  html += F("<div class='info' style='margin:16px 0'><strong>Buscar redes Wi-Fi de 2,4 GHz</strong>");
  html += F("<button type='button' id='buscarRedes' style='margin-top:9px'>Buscar redes disponibles</button>");
  html += F("<label for='redesEncontradas'>Seleccionar red</label>");
  html += F("<select id='redesEncontradas' disabled><option>Primero toca Buscar redes disponibles</option></select>");
  html += F("<small id='estadoBusqueda' aria-live='polite'>Tambien podes escribir el nombre manualmente.</small></div>");
  html += F("<form action='/guardar' method='post'>");
  html += F("<label>PIN de administracion (Monitor Serie)</label><input type='password' name='pin' inputmode='numeric' minlength='6' maxlength='6' pattern='[0-9]{6}' required autocomplete='off'>");
  html += F("<label>Nombre de tu Wi-Fi (SSID)</label><input name='ssid' maxlength='32' required value=\"");
  html += htmlSeguro(redCasa);
  html += F("\">");
  html += F("<label>Clave de tu Wi-Fi</label><input name='pass' type='password' maxlength='63' placeholder='Dejar vacia para conservar la clave anterior'>");
  html += F("<label>Asignacion de IP en la red domestica</label><select name='modo'>");
  html += ipFija ? F("<option value='dhcp'>Automatica (DHCP)</option><option value='fija' selected>IP fija</option>")
                 : F("<option value='dhcp' selected>Automatica (DHCP)</option><option value='fija'>IP fija</option>");
  html += F("</select><p>Completar los siguientes campos solo si elegís IP fija.</p>");
  html += F("<label>Direccion IP fija</label><input name='ip' placeholder='192.168.0.210' value='");
  if (ipFija) html += ipCasa.toString();
  html += F("'><label>Puerta de enlace (router)</label><input name='gateway' placeholder='192.168.0.1' value='");
  if (ipFija) html += puertaEnlace.toString();
  html += F("'><label>Mascara de red</label><input name='mask' placeholder='255.255.255.0' value='");
  if (ipFija) html += mascara.toString();
  html += F("'><label>DNS (opcional)</label><input name='dns' placeholder='192.168.0.1' value='");
  if (ipFija && dnsCasa != IPAddress(0,0,0,0)) html += dnsCasa.toString();
  html += F("'><button type='submit'>Guardar y conectar</button></form>");
  html += F("<div class='info' style='margin-top:20px'><h3>Bluetooth LE (opcional)</h3>");
  html += F("<p><strong>Estado:</strong> ");
  html += bleActivo ? F("ACTIVADO") : F("APAGADO");
  html += F(". Anuncio: Pastillero-C3-BLE. No empareja audio ni permite controlar la medicacion.</p>");
  html += F("<form action='/bluetooth' method='post'><label>PIN de administracion</label><input type='password' name='pin' inputmode='numeric' minlength='6' maxlength='6' pattern='[0-9]{6}' required autocomplete='off'><input type='hidden' name='enable' value='");
  html += bleActivo ? F("0") : F("1");
  html += F("'><button type='submit'>");
  html += bleActivo ? F("Desactivar Bluetooth LE") : F("Activar Bluetooth LE");
  html += F("</button></form><small>Bluetooth se apaga al reiniciar. Si afecta al Wi-Fi, desactivarlo.</small></div>");
  html += F("<p><small>PIN requerido para cambiar Wi-Fi o Bluetooth. Wi-Fi 8,5 dBm. Horarios: puerto 8080.</small></p>");
  html += R"PJS(<script>
(function(){
 const b=document.getElementById('buscarRedes');
 const select=document.getElementById('redesEncontradas');
 const estado=document.getElementById('estadoBusqueda');
 const campo=document.querySelector('input[name="ssid"]');
 let intentos=0;
 select.addEventListener('change',function(){
   if(this.value){campo.value=this.value;campo.focus();}
 });
 async function consultar(){
   try{
     const r=await fetch('/resultado-redes',{cache:'no-store'});
     if(!r.ok)throw Error('Error HTTP '+r.status);
     const datos=await r.json();
     if(datos.estado==='buscando'){
       if(++intentos>25)throw Error('La busqueda tardo demasiado. Volve a intentar.');
       setTimeout(consultar,800);return;
     }
     if(datos.estado!=='listo')throw Error(datos.mensaje||'No se pudieron buscar redes.');
     select.replaceChildren();
     const inicial=document.createElement('option');
     inicial.textContent='Selecciona tu Wi-Fi...';inicial.value='';select.appendChild(inicial);
     const vistos=new Set();
     for(const r of datos.redes||[]){
       if(!r.ssid||vistos.has(r.ssid))continue;
       vistos.add(r.ssid);
       const op=document.createElement('option');op.value=r.ssid;
       op.textContent=r.ssid+' ('+r.rssi+' dBm'+(r.segura?', con clave':', abierta')+')';
       select.appendChild(op);
     }
     select.disabled=vistos.size===0;
     estado.textContent=vistos.size?vistos.size+' redes encontradas. Elegi la tuya y coloca su clave.':'No se encontraron redes. Podes escribir el SSID manualmente.';
   }catch(e){estado.textContent=String(e.message||e);}finally{
     if(estado.textContent.indexOf('Buscando')!==0)b.disabled=false;
   }
 }
 b.addEventListener('click',async function(){
   b.disabled=true;intentos=0;select.disabled=true;estado.textContent='Buscando redes...';
   try{
     const r=await fetch('/buscar-redes',{method:'POST',cache:'no-store'});
     const datos=await r.json();
     if(!r.ok||!datos.ok)throw Error(datos.mensaje||'No pudo comenzar la busqueda');
     consultar();
   }catch(e){estado.textContent=String(e.message||e);b.disabled=false;}
 });
})();
</script></body></html>)PJS";
  portalWifi.send(200, "text/html; charset=utf-8", html);
}

// Escape para JSON de SSID. No mostrar ni registrar contrasenas.
static String jsonTextoSeguro(const String& texto) {
  String salida;
  salida.reserve(texto.length() + 8);
  for (size_t i = 0; i < texto.length(); ++i) {
    const char c = texto[i];
    if (c == '"' || c == '\\') { salida += '\\'; salida += c; }
    else if ((uint8_t)c >= 32) salida += c;
    else salida += ' ';
  }
  return salida;
}

static void comenzarEscaneoRedes() {
  if (escaneoRedesActivo) {
    portalWifi.send(200, "application/json; charset=utf-8", "{\"ok\":true,\"mensaje\":\"Busqueda en curso\"}");
    return;
  }
  // La radio puede compartir AP y STA; nunca apagar el AP que ya funciona.
  if (!WiFi.mode(WIFI_AP_STA)) {
    portalWifi.send(503, "application/json; charset=utf-8", "{\"ok\":false,\"mensaje\":\"No se pudo habilitar STA para buscar redes\"}");
    return;
  }
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  WiFi.scanDelete();
  const int16_t estado = WiFi.scanNetworks(true, false); // asincrono
  if (estado == WIFI_SCAN_FAILED) {
    portalWifi.send(503, "application/json; charset=utf-8", "{\"ok\":false,\"mensaje\":\"No pudo iniciarse el escaneo\"}");
    return;
  }
  escaneoRedesActivo = true;
  inicioEscaneoRedes = millis();
  Serial.println("[PORTAL] Busqueda asincrona de redes iniciada.");
  portalWifi.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

static void resultadoEscaneoRedes() {
  if (!escaneoRedesActivo) {
    portalWifi.send(200, "application/json; charset=utf-8", "{\"estado\":\"error\",\"mensaje\":\"Toca Buscar redes disponibles\"}");
    return;
  }
  const int16_t n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING && millis() - inicioEscaneoRedes < 20000UL) {
    portalWifi.send(200, "application/json; charset=utf-8", "{\"estado\":\"buscando\"}");
    return;
  }
  escaneoRedesActivo = false;
  if (n < 0) {
    WiFi.scanDelete();
    portalWifi.send(503, "application/json; charset=utf-8", "{\"estado\":\"error\",\"mensaje\":\"Busqueda fallida o agotada\"}");
    return;
  }
  String json = "{\"estado\":\"listo\",\"redes\":[";
  const int limite = n > 70 ? 70 : n; // limitar respuesta y uso de memoria
  bool primero = true;
  for (int i = 0; i < limite; ++i) {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    if (!primero) json += ',';
    primero = false;
    json += "{\"ssid\":\"";
    json += jsonTextoSeguro(ssid);
    json += "\",\"rssi\":";
    json += String(WiFi.RSSI(i));
    json += ",\"segura\":";
    json += (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true");
    json += '}';
  }
  json += "]}";
  WiFi.scanDelete();
  Serial.printf("[PORTAL] Escaneo completado: %d redes.\n", (int)n);
  portalWifi.send(200, "application/json; charset=utf-8", json);
}

static void guardarConfiguracionRouter() {
  if (!autorizarCambioPortal()) return;
  String nuevoSSID = portalWifi.arg("ssid");
  String nuevaClave = portalWifi.arg("pass");
  nuevoSSID.trim();
  if (nuevoSSID.length() < 1 || nuevoSSID.length() > 32 || nuevaClave.length() > 63) {
    portalWifi.send(400, "text/plain; charset=utf-8", "Revisar nombre y clave de Wi-Fi.");
    return;
  }
  // Si no se escribio una clave nueva y el SSID es el mismo, mantenerla.
  if (nuevaClave.isEmpty() && nuevoSSID == redCasa) nuevaClave = claveCasa;
  bool nuevaIPFija = portalWifi.arg("modo") == "fija";
  IPAddress nuevaIP(0,0,0,0), nuevaPuerta(0,0,0,0), nuevaMascara(0,0,0,0), nuevoDNS(0,0,0,0);
  if (nuevaIPFija) {
    const bool ipValida = nuevaIP.fromString(portalWifi.arg("ip"));
    const bool gatewayValido = nuevaPuerta.fromString(portalWifi.arg("gateway"));
    const bool mascaraValida = nuevaMascara.fromString(portalWifi.arg("mask"));
    const String textoDNS = portalWifi.arg("dns");
    const bool dnsValido = textoDNS.isEmpty() || nuevoDNS.fromString(textoDNS);
    if (!ipValida || !gatewayValido || !mascaraValida || !dnsValido ||
        nuevaIP == IPAddress(0,0,0,0) || nuevaPuerta == IPAddress(0,0,0,0)) {
      portalWifi.send(400, "text/plain; charset=utf-8", "IP fija invalida: revisar IP, gateway, mascara y DNS.");
      return;
    }
    if (nuevoDNS == IPAddress(0,0,0,0)) nuevoDNS = nuevaPuerta;
  }
  if (!prefRed.begin("pl_c3_diag", false)) {
    portalWifi.send(500, "text/plain; charset=utf-8", "No fue posible abrir la memoria NVS.");
    return;
  }
  prefRed.putString("ssid", nuevoSSID);
  prefRed.putString("pass", nuevaClave);
  prefRed.putBool("ipfija", nuevaIPFija);
  prefRed.putString("ip", nuevaIP.toString());
  prefRed.putString("gateway", nuevaPuerta.toString());
  prefRed.putString("mask", nuevaMascara.toString());
  prefRed.putString("dns", nuevoDNS.toString());
  prefRed.end();
  Serial.printf("[CFG] WiFi guardado: SSID=%s, IP=%s (clave no mostrada)\n",
                nuevoSSID.c_str(), nuevaIPFija ? "FIJA" : "DHCP");
  portalWifi.send(200, "text/html; charset=utf-8",
      "<!doctype html><html lang='es'><meta name='viewport' content='width=device-width, initial-scale=1'>"
      "<body style='font:18px Arial;padding:25px'><h2>Datos guardados</h2>"
      "<p>La placa se reiniciara e intentara conectarse al Wi-Fi domestico.</p>"
      "<p>El portal seguira disponible en <b>http://192.168.4.1</b> al conectarte a Pastillero-LEDS.</p>"
      "</body></html>");
  reinicioManualWeb = false;
  reiniciarPendiente = true;
  reiniciarDesde = millis();
}

static void procesarBluetoothEnPortal() {
  if (!autorizarCambioPortal()) return;
  if (!portalWifi.hasArg("enable") ||
      (portalWifi.arg("enable") != "1" && portalWifi.arg("enable") != "0")) {
    portalWifi.send(400, "text/plain; charset=utf-8", "Accion Bluetooth invalida.");
    return;
  }
  if (!aplicarEstadoBLE(portalWifi.arg("enable"))) {
    portalWifi.send(503, "text/plain; charset=utf-8", bleUltimoError);
    return;
  }
  portalWifi.sendHeader("Location", "/", true);
  portalWifi.send(303, "text/plain; charset=utf-8", "Estado Bluetooth actualizado.");
}

static void conectarRouterSiConfigurado() {
  if (redCasa.isEmpty()) {
    Serial.println("[STA] Sin red domestica configurada. Abrir http://192.168.4.1");
    return;
  }
  WiFi.mode(WIFI_AP_STA);
  // Limitar potencia de transmision tanto del AP como de la STA.
  const bool potenciaOK = WiFi.setTxPower(WIFI_POWER_8_5dBm);
  Serial.printf("[WIFI] TX limitado en AP+STA: %s\n", potenciaOK ? "SI" : "NO");
  if (ipFija) {
    const bool configOK = WiFi.config(ipCasa, puertaEnlace, mascara, dnsCasa);
    Serial.printf("[STA] Configuracion de IP fija: %s\n", configOK ? "SI" : "NO");
    if (!configOK) return;
  }
  Serial.printf("[STA] Intentando conectar al router: %s\n", redCasa.c_str());
  WiFi.begin(redCasa.c_str(), claveCasa.c_str());
}


static void informarMAC() {
  uint8_t sta[6] = {0};
  uint8_t ap[6] = {0};
  const esp_err_t errorSTA = esp_read_mac(sta, ESP_MAC_WIFI_STA);
  const esp_err_t errorAP = esp_read_mac(ap, ESP_MAC_WIFI_SOFTAP);
  if (errorSTA == ESP_OK) {
    Serial.printf("[ID] MAC WiFi STA: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  sta[0], sta[1], sta[2], sta[3], sta[4], sta[5]);
  } else {
    Serial.printf("[ID] Error leyendo MAC STA: %s\n", esp_err_to_name(errorSTA));
  }
  if (errorAP == ESP_OK) {
    Serial.printf("[ID] MAC WiFi AP:  %02X:%02X:%02X:%02X:%02X:%02X\n",
                  ap[0], ap[1], ap[2], ap[3], ap[4], ap[5]);
  } else {
    Serial.printf("[ID] Error leyendo MAC AP: %s\n", esp_err_to_name(errorAP));
  }
}

static void comprobarBluetooth() {
  esp_bt_controller_status_t estado = esp_bt_controller_get_status();
  if (estado == ESP_BT_CONTROLLER_STATUS_ENABLED) {
    // Solo apagar si estuviera activo: evitar ESP_ERR_INVALID_STATE.
    esp_err_t resultado = esp_bt_controller_disable();
    Serial.printf("[BT] Se encontro activo; desactivar: %s\n", esp_err_to_name(resultado));
  } else if (estado == ESP_BT_CONTROLLER_STATUS_INITED) {
    Serial.println("[BT] Inicializado pero DESACTIVADO: no hay transmision BLE.");
  } else {
    Serial.println("[BT] NO INICIALIZADO: Bluetooth ya esta apagado.");
  }
  Serial.printf("[BT] Estado final=%d (0=IDLE, 1=INITED, 2=ENABLED)\n",
                (int)esp_bt_controller_get_status());
}

static void informarPotencia() {
  int8_t potencia = 0;
  esp_err_t resultado = esp_wifi_get_max_tx_power(&potencia);
  if (resultado == ESP_OK) {
    Serial.printf("[WIFI] Max TX informado: %.2f dBm (valor bruto=%d)\n",
                  (double)potencia / 4.0, (int)potencia);
  } else {
    Serial.printf("[WIFI] No se pudo leer max TX: %s\n", esp_err_to_name(resultado));
  }
}



static void revisarWiFi() {
  const bool conectado = WiFi.status() == WL_CONNECTED;
  if (conectado && !wifiConectadoAntes) {
    Serial.println("[LEDS] Wi-Fi domestico conectado: se apaga parpadeo naranja central.");
    Serial.printf("[STA] CONECTADO IP=%s gateway=%s RSSI=%d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.gatewayIP().toString().c_str(), WiFi.RSSI());
    // NTP complementa al RTC; cuando sincroniza, escribe la hora UTC en DS3231.
    esp_sntp_set_time_sync_notification_cb(avisoSNTP);
    configTzTime(ZONA_HORARIA, "ar.pool.ntp.org", "pool.ntp.org", "time.google.com");
    ultimoReintentoWifi = millis();
  }
  if (!conectado && wifiConectadoAntes) {
    Serial.println("[STA] Wi-Fi interrumpido. Con hora confiable la medicacion continua.");
    Serial.println("[LEDS] Sin Wi-Fi: fila central naranja parpadeando cada 600 ms.");
    if (!relojConfiable) {
      detenerBeep();
      ledPrueba = -1;
      ledDestelloVerde = -1;
    }
    visualizacionAnterior = -9999;
  }
  wifiConectadoAntes = conectado;
}
static void reintentarRouterSinBloquear() {
  if (redCasa.isEmpty() || WiFi.status() == WL_CONNECTED || escaneoRedesActivo) return;
  if (millis() - ultimoReintentoWifi < WIFI_REINTENTO_MS) return;
  ultimoReintentoWifi = millis();
  WiFi.reconnect();
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  Serial.println("[STA] Reintentando conexion al router (sin detener AP).");
}


void setup() {
  tokenPruebaWeb = 100000UL + (esp_random() % 900000UL);
  Serial.begin(115200);
  delay(900);
  Serial.printf("\n=== PASTILLERO LEDS %s | core %s | IDF %s ===\n",
                FW_VERSION, ESP_ARDUINO_VERSION_STR, esp_get_idf_version());
  Serial.println("GPIO4=21 LEDs, GPIO5=buzzer activo, GPIO3=boton 3 pines activo HIGH; RTC SDA6 SCL7.");
  iniciarPinAdministracion();
  pinMode(PIN_BUZZER, OUTPUT);
  detenerBeep();
  pinMode(PIN_BOTON, INPUT_PULLDOWN); // OUT=HIGH presionado; LOW liberado.
  ultimaLecturaBoton = (bool)digitalRead(PIN_BOTON);
  estadoEstableBoton = ultimaLecturaBoton;
  cambioLecturaBoton = millis();
  botonHabilitado = (estadoEstableBoton == BOTON_LIBERADO);
  Serial.printf("[BOTON] GPIO3 entrada PULLDOWN, OUT inicial=%d, armado=%d, confirmar>=1800 ms.\n",
                (int)estadoEstableBoton, (int)botonHabilitado);
  cargarConfiguracion(); // MISMO namespace y estructura que V1.7.
  // FIX4: no sustituir ningun color recuperado de NVS, ni siquiera el azul antiguo.
  // Toda personalizacion del usuario se respeta hasta que la cambie y guarde.
  cargarConfirmacion();
  iniciarRTC();

  tira.begin();
  tira.setBrightness(BRILLO_GLOBAL_NEOPIXEL);
  Serial.printf("[LEDS] Multiplicador fisico global: %u/255 (FIX2: 64/255).\n",
                (unsigned)BRILLO_GLOBAL_NEOPIXEL);
  tira.clear();
  tira.show();
  Serial.println("Autoprueba: 21 LEDs blancos 1,8 s.");
  tira.fill(escalarColor(0xFFFFFFUL,
      (uint8_t)((uint32_t)min((int)brilloMaximo, (int)BRILLO_MAX_ARRANQUE) * 255UL / 100UL)));
  tira.show();
  delay(DURACION_PRUEBA_ARRANQUE);
  tira.clear();
  tira.show();

  Serial.printf("[WIFI] chip=%s CPU=%u MHz flash=%lu bytes\n", ESP.getChipModel(),
                (unsigned)ESP.getCpuFreqMHz(), (unsigned long)ESP.getFlashChipSize());
  informarMAC();
  comprobarBluetooth(); // BLE queda APAGADO por defecto al arrancar.
  cargarConfiguracionRouter(); // IMPORTA los datos de la prueba en pl_c3_diag.
  WiFi.onEvent(eventoWiFi);
  WiFi.persistent(false);
  const bool modoOK = WiFi.mode(WIFI_AP);
  Serial.printf("[WIFI] WiFi.mode(WIFI_AP)=%d\n", (int)modoOK);
  if (modoOK) {
    const bool potenciaOK = WiFi.setTxPower(WIFI_POWER_8_5dBm);
    Serial.printf("[WIFI] Limitar TX a 8.5 dBm: %s\n", potenciaOK ? "SI" : "NO");
    informarPotencia();
    const esp_err_t almacenamiento = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    Serial.printf("[WIFI] WIFI_STORAGE_RAM=%s\n", esp_err_to_name(almacenamiento));
    if (almacenamiento == ESP_OK) {
      const bool apOK = WiFi.softAP(RED_CONFIG, CLAVE_CONFIG, 1, 0, 4);
      Serial.printf("[WIFI] softAP=%d SSID=%s\n", (int)apOK, RED_CONFIG);
      informarPotencia();
    }
  }
  if (WiFi.softAPIP() != IPAddress(0,0,0,0)) {
    portalWifi.on("/", HTTP_GET, paginaPrincipal);
    portalWifi.on("/guardar", HTTP_POST, guardarConfiguracionRouter);
    portalWifi.on("/buscar-redes", HTTP_POST, comenzarEscaneoRedes);
    portalWifi.on("/resultado-redes", HTTP_GET, resultadoEscaneoRedes);
    // Rutas habituales de deteccion de portal en iOS, Android y Windows.
    portalWifi.on("/hotspot-detect.html", HTTP_GET, paginaPrincipal);
    portalWifi.on("/library/test/success.html", HTTP_GET, paginaPrincipal);
    portalWifi.on("/generate_204", HTTP_GET, paginaPrincipal);
    portalWifi.on("/gen_204", HTTP_GET, paginaPrincipal);
    portalWifi.on("/connecttest.txt", HTTP_GET, paginaPrincipal);
    portalWifi.on("/ncsi.txt", HTTP_GET, paginaPrincipal);
    portalWifi.on("/fwlink", HTTP_GET, paginaPrincipal);
    portalWifi.on("/bluetooth", HTTP_POST, procesarBluetoothEnPortal);
    portalWifi.onNotFound(paginaPrincipal);
    portalWifi.begin();
    // DNS redirige los dominios consultados desde clientes del SoftAP.
    // Mejora la deteccion de portal cautivo sin crear un segundo AP.
    dnsCautivo.setErrorReplyCode(DNSReplyCode::NoError);
    dnsCautivoActivo = dnsCautivo.start(53, "*", WiFi.softAPIP());
    Serial.printf("[PORTAL] DNS cautivo %s.\n", dnsCautivoActivo ? "ACTIVO" : "ERROR");
    Serial.println("[WEB] Configuracion Wi-Fi en http://192.168.4.1/");
  } else {
    Serial.println("[WIFI] ERROR: AP no obtuvo IP; revisar alimentacion/configuracion.");
  }
  // Intentar siempre la conexion a la casa, aun si el AP no inicia bien.
  conectarRouterSiConfigurado();
  configurarWeb(); // Pagina de medicacion en :8080, accesible tambien desde AP.
  revisarWiFi();
  if (WiFi.status() != WL_CONNECTED)
    Serial.println("[LEDS] Esperando Wi-Fi domestico: fila central naranja 600 ms ON / 600 ms OFF.");
  buscarCasilleroActual();
  pintarLuces();
  estadoAP("despues de iniciar", RED_CONFIG);
  // Sin delay: a partir de aqui el loop mantiene 500 ms del beep de arranque.
  if (avisosSonoros) iniciarBeepArranque();
}

void loop() {
  if (dnsCautivoActivo) dnsCautivo.processNextRequest();
  portalWifi.handleClient();
  web.handleClient();
  if (reiniciarPendiente && millis() - reiniciarDesde > 1800UL) {
    Serial.println(reinicioManualWeb
      ? "[PRUEBA] Reiniciando programa; NVS/ACK original conservado."
      : "[CFG] Reiniciando para aplicar nueva configuracion Wi-Fi.");
    Serial.flush();
    ESP.restart();
  }
  revisarWiFi();
  revisarSincronizacionReloj();
  reintentarRouterSinBloquear();
  actualizarBuzzer();
  procesarBoton();
  if (millis() - ultimaRevision >= 250UL) {
    ultimaRevision = millis();
    buscarCasilleroActual();
    detectarAvisosFinDeFranja();
  }
  pintarLuces();
  static unsigned long ultimoRegistro = millis();
  if (millis() - ultimoRegistro >= 15000UL) {
    ultimoRegistro = millis();
    estadoAP("seguimiento", RED_CONFIG);
    Serial.printf("[RELOJ] rtc=%d rtc_valido=%d hora_confiable=%d fuente=%s epoch=%lld\n",
                  (int)rtcDisponible, (int)rtcHoraValida, (int)relojConfiable,
                  fuenteHora, (long long)time(nullptr));
    if (WiFi.status() == WL_CONNECTED)
      Serial.printf("[STA] CONECTADO IP=%s RSSI=%d dBm\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
  }
  delay(2);
}
