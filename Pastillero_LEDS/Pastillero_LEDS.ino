// Pastillero LEDS V2.0 - ESP32-C3

//  Mapa fisico verificado (numeracion de 1 a 21):
//    Manana:  1  2  3  4  5  6  7
//    Tarde:  14 13 12 11 10 9  8
//    Noche:  15 16 17 18 19 20 21
//  Lunes a domingo, izquierda a derecha.

//  Cableado LEDs: GPIO4 -> 220 ohm -> DIN primer LED.
//  Buzzer activo 3V (no conectar directamente a GPIO5):
//    GPIO5 -> resistencia 1k -> BASE del transistor 2N2222
//    EMISOR -> GND comun, COLECTOR -> negativo del buzzer
//    positivo buzzer -> fuente regulada de 3.0 V, NO 5 V
//    comprobar pinout exacto del transistor antes de conectar.
//    Recomendado diodo de proteccion paralelo al buzzer:
//      catodo a +3V, anodo al colector (lado negativo del buzzer).
//  Modulo de boton activo en alto (VCC, OUT, GND):
//    VCC -> 3.3V de la ESP32-C3; OUT -> GPIO3; GND -> GND comun.
//    OUT debe medir aprox. 0 V en reposo y 3.3 V al presionar.
//    INPUT_PULLDOWN interno. No alimentar el modulo con 5 V.
//    Sin resistencia externa en OUT. No unir OUT a masa.
//    No sirve para un pulsador simple de 2 cables.
//  Tiras alimentadas por fuente externa 5 V / >=2 A, GND comun.
//  Recomendado adaptador 74AHCT125 (3,3 V a 5 V) en instalacion final.

// Biblioteca Arduino: Adafruit NeoPixel (Adafruit). RTC DS3231 con Wire.
//  Placa: ESP32C3 Dev Module; Monitor Serie: 115200.
//  Web: http://IP_DE_LA_ESP32:8080
//  Portal Wi-Fi siempre disponible: red abierta Pastillero-LEDS (sin clave)
//    http://192.168.4.1 (red); http://192.168.4.1:8080 (horarios).

//  RTC DS3231: alimentar a 3.3 V; SDA GPIO6, SCL GPIO7; GND comun.
//  Se guarda la hora en UTC en DS3231; se muestra hora Argentina (UTC-3).
//  Sin RTC valido ni NTP ni ajuste manual, no confirma ni anuncia horarios.
//  Comprobar bateria de respaldo antes del uso. No usar como unico
//  recordatorio de medicacion.
//  El boton NO confirma la ingesta de medicacion.


#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <esp_arduino_version.h>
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
// Limite fisico global de NeoPixel (32/255); los porcentajes de la web se aplican dentro.
constexpr uint8_t BRILLO_GLOBAL_NEOPIXEL = 32;
// Sin Wi-Fi, la fila central parpadea en naranja (600 ms) sin tapar el LED vigente.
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
const char* ZONA_HORARIA = "ART3"; // Argentina UTC-3, sin horario de verano.
constexpr const char* FW_VERSION = "V2.0";
// Fechas validas: 2024-01-01 .. 2099-12-31 (UTC).
constexpr int64_t EPOCH_MINIMO = 1704067200LL;
constexpr int64_t EPOCH_MAXIMO = 4102444799LL;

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
uint8_t brilloInicio = 45; // Valor calibrado.
uint8_t brilloMaximo = 80; // Valor calibrado.
bool avisosSonoros = false; // Seguro: activar desde web tras verificar conexiones.

Adafruit_NeoPixel tira(NUM_LEDS, PIN_LEDS, NEO_GRB + NEO_KHZ800);
WebServer web(PUERTO_WEB);
WebServer portalWifi(80);
DNSServer dnsCautivo;
bool dnsCautivoActivo = false;
bool escaneoRedesActivo = false;
uint32_t inicioEscaneoRedes = 0;
Preferences prefRed;
// PIN elegido por el usuario (4 a 8 numeros) en NVS 'pl_admin'. Si no existe,
// la web muestra primero la pantalla para crearlo.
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
bool reinicioManualWeb = false; // Distingue reinicio pedido del cambio Wi-Fi.
// Bluetooth LE: se activa o desactiva desde la web y la eleccion se guarda
// en NVS 'pl_ble'. BLEDevice::deinit(false) permite volver a activarlo.
bool bleActivo = false;
String bleUltimoError;
constexpr size_t BLE_HEAP_MIN_ANTES = 95000;
constexpr size_t BLE_HEAP_MIN_DESPUES = 38000;
const char* BLE_NOMBRE = "Pastillero-C3-BLE";
const char* BLE_UUID_SERVICIO = "8bd612e0-00e4-44fd-b0dc-841b43862300";
const char* BLE_UUID_LECTURA   = "8bd612e1-00e4-44fd-b0dc-841b43862300"; // READ: version
const char* BLE_UUID_ESTADO    = "8bd612e2-00e4-44fd-b0dc-841b43862300"; // READ: JSON de estado
const char* BLE_UUID_CONFIG    = "8bd612e3-00e4-44fd-b0dc-841b43862300"; // READ: JSON de configuracion
const char* BLE_UUID_COMANDO   = "8bd612e4-00e4-44fd-b0dc-841b43862300"; // WRITE: comando
const char* BLE_UUID_RESPUESTA = "8bd612e5-00e4-44fd-b0dc-841b43862300"; // READ + NOTIFY: resultado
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

// Avisos de cierre solo en cruce horario continuo (huecos <= 60 s); un reinicio
// o un salto de hora pone ultimoSegundoValido en 0 y evita avisos retroactivos.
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

String jsonMensaje(bool ok, const String& mensaje);
// Las acciones que modifican el pastillero se escriben una sola vez y las usan
// la web (puerto 8080) y la app por Bluetooth LE, con el mismo PIN.
struct Respuesta {
  int codigo = 200;
  String json;
  void ok(const String& mensaje) { codigo = 200; json = jsonMensaje(true, mensaje); }
  void error(const String& mensaje, int c = 400) { codigo = c; json = jsonMensaje(false, mensaje); }
};
class Solicitud {
 public:
  virtual ~Solicitud() {}
  virtual bool tiene(const char* nombre) const = 0;
  virtual String valor(const char* nombre) const = 0;
};
class SolicitudWeb : public Solicitud {
 public:
  bool tiene(const char* nombre) const override { return web.hasArg(nombre); }
  String valor(const char* nombre) const override { return web.arg(nombre); }
};
// Texto "clave=valor&clave=valor" sin codificacion %, igual al cuerpo que envia la web.
class SolicitudTexto : public Solicitud {
 public:
  explicit SolicitudTexto(const String& texto) : texto_("&" + texto + "&") {}
  bool tiene(const char* nombre) const override { return texto_.indexOf(clave(nombre)) >= 0; }
  String valor(const char* nombre) const override {
    const String c = clave(nombre);
    const int i = texto_.indexOf(c);
    if (i < 0) return "";
    const int desde = i + c.length();
    return texto_.substring(desde, texto_.indexOf('&', desde));
  }
 private:
  static String clave(const char* nombre) { return String("&") + nombre + "="; }
  String texto_;
};
typedef void (*Accion)(const Solicitud&, Respuesta&);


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
  if (epoch < EPOCH_MINIMO || epoch > EPOCH_MAXIMO) return false;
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
  if (!rtcDisponible || utc < EPOCH_MINIMO || utc > EPOCH_MAXIMO) return false;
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
// Hora local solo si el reloj es confiable.
bool obtenerHora(struct tm& hora) {
  const time_t t = time(nullptr);
  if (!relojConfiable || t < EPOCH_MINIMO) return false;
  return localtime_r(&t, &hora) != nullptr;
}

// Fuerza a pintarLuces() a redibujar en el proximo ciclo.
void forzarRedibujo() {
  visualizacionAnterior = -9999;
  intensidadAnterior = -1;
}

// Fila (0..2) cuya franja contiene el minuto dado, o -1.
int filaActiva(int minuto) {
  for (uint8_t f = 0; f < FILAS; ++f)
    if (minuto >= horarios[f].desde && minuto < horarios[f].hasta) return f;
  return -1;
}

// Codigo de una ocurrencia de medicacion: AAAAMMDD * 10 + fila.
uint32_t codigoEvento(const struct tm& h, uint8_t fila) {
  return (((uint32_t)(h.tm_year + 1900) * 10000UL +
           (uint32_t)(h.tm_mon + 1) * 100UL + h.tm_mday) * 10UL) + fila;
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
// Pide la hora a Internet; al responder, avisoSNTP la aplica y la guarda en el RTC.
static void iniciarNTP() {
  esp_sntp_set_time_sync_notification_cb(avisoSNTP);
  configTzTime(ZONA_HORARIA, "ar.pool.ntp.org", "pool.ntp.org", "time.google.com");
}
static void revisarSincronizacionReloj() {
  // Una escritura por notificacion NTP nueva. El callback se registra ANTES
  // de configTzTime; nunca sondear SNTP_COMPLETED dentro del loop.
  if (pendienteNTP) {
    pendienteNTP = false;
    const time_t t = time(nullptr);
    if (t >= EPOCH_MINIMO) {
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
  if (!obtenerHora(hora)) return 0;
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

// Dia local compacto (anio * 372 + mes * 31 + dia): crece con el calendario.
// La fecha empieza en 2000, dentro del rango valido del RTC en este proyecto.
uint32_t diaLocalAlarma(const struct tm& h) {
  const uint32_t anio = (uint32_t)(h.tm_year + 1900 - 2000);
  return anio * 372UL + (uint32_t)h.tm_mon * 31UL + (uint32_t)h.tm_mday;
}

// Retorna false si la marca ya existe. Almacena 9 marcas en una sola clave.
// No afecta cfg_v6, ack_evt ni ack_time.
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
  struct tm h;
  if (!obtenerHora(h)) { ultimoSegundoValido = 0; return; }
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

const char PAGINA[] PROGMEM = R"HTML(
<!doctype html>
<html lang="es-AR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#193347">
<title>Pastillero LEDS</title>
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
.campo-pin{width:100%;max-width:220px;padding:10px;border:1px solid #94a3b8;border-radius:8px;margin:7px 0;display:block}
.sin-pin main>section:not(#crearPin){display:none}
.aviso-prueba{background:#fff7e7;border-left:4px solid #a86b0b;padding:11px 13px;border-radius:8px;margin:11px 0}

footer{color:#52677b;font-size:.83rem;line-height:1.55;margin-top:18px}
@media(max-width:430px){.panel{padding:13px}.campos{grid-template-columns:1fr 1fr;gap:9px}.campos>div:last-child{grid-column:1/-1}header{padding:18px 15px}.hora{padding:7px 6px;font-size:.95rem}}
</style>
</head>
<body>
<main>
<header><h1>Pastillero LEDS</h1><p class="sub">Versión <span id="versionFirmware">V2.0</span></p></header>
<section id="crearPin" class="panel" hidden>
 <h2>Creá tu PIN</h2>
 <p>Antes de empezar, elegí un PIN de 4 a 8 números que puedas recordar. Se pide para guardar cambios en el pastillero.</p>
 <label for="pinNuevo"><b>PIN nuevo</b></label>
 <input id="pinNuevo" class="campo-pin" type="password" inputmode="numeric" maxlength="8" pattern="[0-9]{4,8}" autocomplete="new-password" placeholder="4 a 8 números">
 <label for="pinRepetido"><b>Repetí el PIN</b></label>
 <input id="pinRepetido" class="campo-pin" type="password" inputmode="numeric" maxlength="8" pattern="[0-9]{4,8}" autocomplete="new-password" placeholder="4 a 8 números">
 <div class="botones-prueba"><button id="guardarPin" type="button">Guardar PIN y continuar</button></div>
 <p id="mensajePin" class="note" role="status" aria-live="polite"></p>
</section>
<section class="panel">
 <div class="row"><h2>Estado actual</h2><button id="probarTodos" class="alt" type="button">Probar 21 LEDs</button></div>
 <div id="estado">Consultando la placa...</div>
 <div class="aviso-prueba"><label for="pinAdministracion"><b>PIN de administración (para guardar o probar)</b></label>
 <input id="pinAdministracion" class="campo-pin" type="password" inputmode="numeric" maxlength="8" pattern="[0-9]{4,8}" autocomplete="off" placeholder="4 a 8 números">
 <button id="cambiarPin" class="alt" type="button">Cambiar PIN</button>
 <p class="note">¿Lo olvidaste? Desenchufá el pastillero, mantené apretado su botón y volvé a enchufarlo sin soltarlo durante 10 segundos, hasta el pitido largo. Al abrir esta página vas a poder crear uno nuevo.</p></div>
 <div class="botones-prueba"><a id="portalLink" href="/" style="padding:11px">Configurar Wi-Fi</a></div>
 <div class="botones-prueba"><button id="reiniciarHorarios" class="alt" type="button">Reiniciar horarios</button></div>
 <p class="note">Vuelve al horario normal si se confirmó la toma del medicamento.</p>
</section>
<section class="panel">
 <h2>Bluetooth LE (opcional)</h2>
 <p id="estadoBLE" class="note">Consultando Bluetooth...</p>
 <button id="alternarBLE" class="alt" type="button" disabled>Consultar estado</button>
 <p class="note">Se anuncia como <b>Pastillero-C3-BLE</b> y permite usar la app del pastillero. La elección se recuerda al reiniciar. Si el Wi-Fi empeora, desactivalo.</p>
</section>
<section class="panel">
 <h2>Configuración semanal</h2>
 <p class="note">Los horarios y colores se aplican de lunes a domingo. En cada franja se enciende <b>únicamente el LED del día actual</b>.</p>
 <div class="bloque">
  <h3>Mañana</h3><div class="subfila">Fila superior</div>
  <div class="campos">
   <div><label for="desde0">Desde</label><select class="hora" id="desde0" aria-label="Desde mañana"></select></div>
   <div><label for="hasta0">Hasta</label><select class="hora" id="hasta0" aria-label="Hasta mañana"></select></div>
   <div><label for="color0">Color</label><select class="color-palette" id="color0" aria-label="Color de la mañana"></select><div class="color-ficha"><span class="color-muestra" id="muestra0" aria-hidden="true"></span><span id="textoColor0">Seleccioná un color</span></div></div>
  </div>
 </div>
 <div class="bloque">
  <h3>Tarde</h3><div class="subfila">Fila central</div>
  <div class="campos">
   <div><label for="desde1">Desde</label><select class="hora" id="desde1" aria-label="Desde tarde"></select></div>
   <div><label for="hasta1">Hasta</label><select class="hora" id="hasta1" aria-label="Hasta tarde"></select></div>
   <div><label for="color1">Color</label><select class="color-palette" id="color1" aria-label="Color de la tarde"></select><div class="color-ficha"><span class="color-muestra" id="muestra1" aria-hidden="true"></span><span id="textoColor1">Seleccioná un color</span></div></div>
  </div>
 </div>
 <div class="bloque">
  <h3>Noche</h3><div class="subfila">Fila inferior</div>
  <div class="campos">
   <div><label for="desde2">Desde</label><select class="hora" id="desde2" aria-label="Desde noche"></select></div>
   <div><label for="hasta2">Hasta</label><select class="hora" id="hasta2" aria-label="Hasta noche"></select></div>
   <div><label for="color2">Color</label><select class="color-palette" id="color2" aria-label="Color de la noche"></select><div class="color-ficha"><span class="color-muestra" id="muestra2" aria-hidden="true"></span><span id="textoColor2">Seleccioná un color</span></div></div>
  </div>
 </div>
 <div class="bloque">
  <h3>Luz progresiva durante cada franja</h3>
  <p class="note">El casillero empieza con el brillo inicial y aumenta suavemente hasta el máximo al final de la franja.</p>
  <label for="brilloInicio">Brillo al comenzar</label>
  <div class="control-rango"><input type="range" id="brilloInicio" min="1" max="99" value="45"><output id="outBrilloInicio">45%</output></div>
  <label for="brilloMaximo">Brillo máximo</label>
  <div class="control-rango"><input type="range" id="brilloMaximo" min="2" max="100" value="80"><output id="outBrilloMaximo">80%</output></div>
  <p class="note">El brillo inicial debe ser menor que el máximo.</p>
 </div>
 <div class="bloque">
  <h3>Avisos sonoros</h3>
  <label class="control-sonido" for="avisosSonoros"><input id="avisosSonoros" type="checkbox"> Activar avisos antes de finalizar cada horario y sonido de arranque</label>
  <p class="note">Faltando <b>45 min</b> para el cierre: 3 pitidos; <b>30 min</b>: 4; <b>15 min</b>: 5. Si el casillero ya fue confirmado no suenan. Al encender la placa suena un pitido largo.</p>
  <div class="botones-prueba">
    <button class="alt" type="button" data-beeps="3">Probar 45 min · 3 beeps</button>
    <button class="alt" type="button" data-beeps="4">Probar 30 min · 4 beeps</button>
    <button class="alt" type="button" data-beeps="5">Probar 15 min · 5 beeps</button>
  </div>
 </div>
 <div class="bloque">
  <h3>Confirmación con botón físico</h3>
  <p class="note">Mantené presionado el botón <b>1,8 segundos</b>: el casillero activo hace un destello verde y se apaga. Solo confirma la franja actual.</p>
 </div>
 <button id="guardar" class="save" type="button">Guardar todos los cambios</button>
 <div id="mensaje" role="status" aria-live="polite"></div>
</section>
<footer>Hora Argentina (UTC−3). Las franjas no pueden superponerse ni cruzar la medianoche. El botón registra una acción, no verifica la toma de la medicación: no lo uses como único recordatorio. No expongas los puertos 80 ni 8080 a Internet.</footer>
</main>
<script>
'use strict';
const NOMBRES=['Mañana','Tarde','Noche'];
const DIAS=['Lunes','Martes','Miércoles','Jueves','Viernes','Sábado','Domingo'];
const el=id=>document.getElementById(id);
const hhmm=n=>String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');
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
// Equivalencias de colores guardados que no estan en la paleta.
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
  if(pin&&!/^\d{4,8}$/.test(pin))throw Error('El PIN tiene de 4 a 8 números.');
  if(!pin&&ruta!=='/api/pin')throw Error('Ingresá el PIN de administración.');
  opc={method:'POST',cache:'no-store',headers:{'Content-Type':'application/x-www-form-urlencoded;charset=UTF-8'},body:new URLSearchParams(pin?{...datos,pin}:datos)};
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
   mensaje(coloresAntiguos+' color(es) guardado(s) no están en la paleta: se muestra el más parecido y se aplicará al guardar.',true);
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
 try{
  const s=await api('/api/state');
  const faltaPin=s.pinSet===false;
  el('crearPin').hidden=!faltaPin;
  document.body.classList.toggle('sin-pin',faltaPin);
  if(s.firmwareVersion)el('versionFirmware').textContent=s.firmwareVersion;
  const red=s.wifi?'Conectado a la red doméstica':'Sin Wi-Fi doméstico';
  const reloj=s.timeValid?s.time+' ('+s.clockSource+')':'Sin sincronizar';
  let casillero=s.confirmedCurrent?'Franja actual confirmada: LEDs apagados':'Fuera del horario de hoy: LEDs apagados';
  if(s.mode==='active'&&s.led>0&&s.day>=0&&s.row>=0){
   casillero='Franja activa: '+DIAS[s.day]+' · '+NOMBRES[s.row]+' · LED '+s.led;
  }
  if(s.testing)casillero='Probando los LEDs...';
  if(!s.wifi&&!s.timeValid)casillero='Sin Wi-Fi ni hora válida: avisos suspendidos.';
  const luz=s.mode==='active'?'\nBrillo actual: '+s.currentBrightness+'%':'';
  const sonido='\nAvisos sonoros: '+(s.soundEnabled?'activados':'desactivados');
   const ultima=s.lastAckTime?'\nÚltima confirmación: '+s.lastAckTime+' · '+NOMBRES[s.lastAckRow]:'\nÚltima confirmación: ninguna';
  el('estado').textContent='Conexión: '+red+'\nRTC: '+(s.rtcPresent?(s.rtcValid?'válido':'requiere ajuste'):'no detectado')+'\nHora: '+reloj+'\nCasillero: '+casillero+luz+ultima+sonido;
  el('estadoBLE').textContent=s.bleEnabled?'Bluetooth LE: activado':'Bluetooth LE: apagado';
  const botBLE=el('alternarBLE');botBLE.disabled=false;
  botBLE.textContent=s.bleEnabled?'Desactivar Bluetooth LE':'Activar Bluetooth LE';
 }catch(e){el('estado').textContent='Sin respuesta de la placa. Revisá el Wi-Fi.';}
}
// Espera a que la placa vuelva a responder tras un reinicio (hasta ~52 s).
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
el('guardarPin').addEventListener('click',async()=>{
 const n=el('pinNuevo').value.trim(),n2=el('pinRepetido').value.trim(),m=el('mensajePin');
 if(!/^\d{4,8}$/.test(n)){m.textContent='El PIN debe tener de 4 a 8 números.';return;}
 if(n!==n2){m.textContent='Los dos PIN no coinciden.';return;}
 const b=el('guardarPin');b.disabled=true;
 try{
  el('pinAdministracion').value='';
  await api('/api/pin',{nuevo:n});
  el('pinAdministracion').value=n;
  el('crearPin').hidden=true;document.body.classList.remove('sin-pin');
  mensaje('PIN creado. Anotalo en un lugar seguro.',true);
  await cargar();await actualizarEstado();
 }catch(e){m.textContent='No se pudo guardar el PIN: '+e.message;}
 finally{b.disabled=false;}
});
el('cambiarPin').addEventListener('click',async()=>{
 const n=prompt('PIN nuevo (4 a 8 números):');if(n===null)return;
 const n2=prompt('Repetí el PIN nuevo:');if(n2===null)return;
 if(!/^\d{4,8}$/.test(n.trim()))return mensaje('El PIN debe tener de 4 a 8 números.',false);
 if(n.trim()!==n2.trim())return mensaje('Los dos PIN no coinciden.',false);
 try{await api('/api/pin',{nuevo:n.trim()});el('pinAdministracion').value=n.trim();mensaje('PIN cambiado.',true);}
 catch(e){mensaje('No se pudo cambiar el PIN (escribí primero el PIN actual): '+e.message,false);}
});
el('reiniciarHorarios').addEventListener('click',async()=>{
 if(!confirm('¿Reiniciar horarios? Si se confirmó la toma de la franja actual, su casillero vuelve a encenderse.'))return;
 const b=el('reiniciarHorarios');b.disabled=true;
 try{const r=await api('/api/reset-ack',{});mensaje(r.message||'Horarios reiniciados.',true);}
 catch(e){mensaje('No se pudieron reiniciar los horarios: '+e.message,false);}
 finally{b.disabled=false;await actualizarEstado();}
});
el('guardar').addEventListener('click',guardar);
el('probarTodos').addEventListener('click',async()=>{
 try{await api('/api/test',{led:'0'});mensaje('Prueba de LEDs iniciada (unos 25 segundos).',true);await actualizarEstado();}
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
crearOpciones();reflejarBrillo();cargar();actualizarEstado();setInterval(actualizarEstado,5000);
</script>
</body>
</html>
)HTML";

void valoresIniciales() {
  horarios[0] = {480, 660};  // 08:00 a 11:00.
  horarios[1] = {660, 780};  // 11:00 a 13:00.
  horarios[2] = {780, 1080}; // 13:00 a 18:00.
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
  const uint8_t brilloViejo = preferencias.getUChar("brillo", 0); // 0 = sin dato antiguo.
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
      Serial.println("[NVS] Configuracion recuperada.");
      return;
    }
    Serial.println("[NVS] cfg_v6 invalida: buscando respaldo anterior.");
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
      Serial.println("[NVS] Migrada configuracion cfg_v5.");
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
    Serial.println("[NVS] Configuracion guardada en cfg_v6.");
  } else {
    Serial.println("[NVS] ADVERTENCIA: no se pudo guardar cfg_v6.");
  }
}

void cargarConfirmacion() {
  if (!memoriaDisponible) return;
  ultimoEventoConfirmado = preferencias.getUInt("ack_evt", 0);
  ultimoInstanteConfirmado = preferencias.getUInt("ack_time", 0);
  if (preferencias.isKey("test_arm")) preferencias.remove("test_arm"); // resto de versiones anteriores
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
String jsonMensaje(bool ok, const String& mensaje) {
  String m = mensaje;
  m.replace("\\", "\\\\");
  m.replace("\"", "\\\"");
  return String("{\"ok\":") + (ok ? "true" : "false") + ",\"message\":\"" + m + "\"}";
}
void responderError(const String& mensaje, int codigo = 400) {
  responderJSON(codigo, jsonMensaje(false, mensaje));
}

static void ejecutarWeb(Accion accion) {
  SolicitudWeb q;
  Respuesta r;
  accion(q, r);
  responderJSON(r.codigo, r.json);
}

// Autenticacion de cambios: PIN de 4 a 8 numeros elegido por el usuario.
// Lectura publica sin PIN; las operaciones que modifican estado lo exigen,
// salvo la configuracion Wi-Fi del portal (la red del pastillero es abierta).
// IMPORTANTE: HTTP no cifra el PIN; usar solo LAN/AP, nunca exponer a Internet.
static bool pinFormatoValido(const String& pin) {
  if (pin.length() < 4 || pin.length() > 8) return false;
  for (size_t i = 0; i < pin.length(); ++i) if (pin[i] < '0' || pin[i] > '9') return false;
  return true;
}
static void iniciarPinAdministracion() {
  Preferences p;
  if (!p.begin("pl_admin", false)) {
    Serial.println("[SEGURIDAD] ERROR NVS pl_admin: acciones web bloqueadas.");
    return;
  }
  const String pin = p.getString("pin", "");
  p.end();
  if (!pinFormatoValido(pin)) {
    Serial.println("[SEGURIDAD] Sin PIN: la web pedira crearlo al abrirla.");
    return;
  }
  pinAdministracion = pin;
  pinAdminDisponible = true;
  Serial.printf("[SEGURIDAD] PIN de administracion: %s (no exponer ni publicar).\n", pin.c_str());
}
// PIN olvidado: mantener apretado el boton al enchufar la placa durante 10 s.
// Suena un pitido corto al detectarlo y uno largo al borrar el PIN.
static void comprobarBorradoPin() {
  if (digitalRead(PIN_BOTON) != BOTON_PRESIONADO) return;
  Serial.println("[SEGURIDAD] Boton apretado al arrancar: mantener 10 s para borrar el PIN.");
  digitalWrite(PIN_BUZZER, HIGH);
  delay(150);
  digitalWrite(PIN_BUZZER, LOW);
  const uint32_t inicio = millis();
  uint32_t ultimoApretado = inicio;
  while (millis() - inicio < 10000UL) {
    if (digitalRead(PIN_BOTON) == BOTON_PRESIONADO) ultimoApretado = millis();
    else if (millis() - ultimoApretado > 300UL) {  // tolera rebotes breves
      Serial.println("[SEGURIDAD] Boton soltado antes de tiempo: PIN conservado.");
      return;
    }
    delay(20);
  }
  Preferences p;
  if (p.begin("pl_admin", false)) {
    p.remove("pin");
    p.end();
  }
  Serial.println("[SEGURIDAD] PIN borrado: crear uno nuevo desde la web.");
  digitalWrite(PIN_BUZZER, HIGH);
  delay(1500);
  digitalWrite(PIN_BUZZER, LOW);
}
static bool comprobarPin(const String& recibido) {
  if (!pinAdminDisponible) return false;
  const uint32_t ahora = millis();
  if (bloqueoPinHasta && (int32_t)(ahora - bloqueoPinHasta) < 0) return false;
  if (ahora - ventanaFallosPin > 60000UL) { fallosPin = 0; ventanaFallosPin = ahora; bloqueoPinHasta = 0; }
  // Recorre siempre el PIN guardado completo.
  uint8_t diferencia = recibido.length() == pinAdministracion.length() ? 0 : 1;
  for (size_t i = 0; i < pinAdministracion.length(); ++i)
    diferencia |= (uint8_t)((i < recibido.length() ? recibido[i] : 0) ^ pinAdministracion[i]);
  if (diferencia == 0) { fallosPin = 0; bloqueoPinHasta = 0; return true; }
  if (++fallosPin >= 5) { bloqueoPinHasta = ahora + 60000UL; fallosPin = 0; }
  return false;
}
static bool autorizar(const Solicitud& q, Respuesta& r) {
  if (!pinAdminDisponible) { r.error("Primero hay que crear el PIN de administracion.", 503); return false; }
  if (!q.tiene("pin") || !comprobarPin(q.valor("pin"))) {
    r.error("PIN incorrecto. Tras 5 errores hay que esperar 1 minuto.", 403);
    return false;
  }
  return true;
}
static bool autorizarCambioWeb() {
  SolicitudWeb q;
  Respuesta r;
  if (autorizar(q, r)) return true;
  responderJSON(r.codigo, r.json);
  return false;
}
static bool autorizarCambioPortal() {
  if (!pinAdminDisponible) {
    portalWifi.send(403, "text/plain; charset=utf-8", "Primero crea el PIN en la pagina del pastillero (puerto 8080).");
    return false;
  }
  if (!portalWifi.hasArg("pin") || !comprobarPin(portalWifi.arg("pin"))) {
    portalWifi.send(403, "text/plain; charset=utf-8", "PIN incorrecto. Tras 5 errores hay que esperar 1 minuto.");
    return false;
  }
  return true;
}
// Crear el PIN (si todavia no existe) o cambiarlo (exige el PIN actual).
static void accionDefinirPin(const Solicitud& q, Respuesta& r) {
  if (pinAdminDisponible && !autorizar(q, r)) return;
  const String nuevo = q.valor("nuevo");
  if (!pinFormatoValido(nuevo)) {
    r.error("El PIN debe tener de 4 a 8 numeros.");
    return;
  }
  Preferences p;
  if (!p.begin("pl_admin", false)) {
    r.error("No se pudo abrir la memoria NVS.", 500);
    return;
  }
  const bool guardado = p.putString("pin", nuevo) == nuevo.length();
  p.end();
  if (!guardado) {
    r.error("No se pudo guardar el PIN.", 500);
    return;
  }
  const bool cambio = pinAdminDisponible;
  pinAdministracion = nuevo;
  pinAdminDisponible = true;
  fallosPin = 0;
  bloqueoPinHasta = 0;
  Serial.println(cambio ? "[SEGURIDAD] PIN cambiado por el usuario." : "[SEGURIDAD] PIN creado por el usuario.");
  r.ok(cambio ? "PIN cambiado." : "PIN creado.");
}
void buscarCasilleroActual();
// Ajuste con la hora del celular (lo usa la app por Bluetooth).
static void accionSincronizarRTC(const Solicitud& q, Respuesta& r) {
  if (!autorizar(q, r)) return;
  if (!rtcDisponible) { r.error("No se detecto el DS3231. Revisar SDA, SCL y 3.3V.", 503); return; }
  if (!q.tiene("epoch")) { r.error("Falta la hora UTC del celular."); return; }
  const String raw = q.valor("epoch");
  if (raw.length() < 10 || raw.length() > 11) { r.error("Hora invalida."); return; }
  for (size_t i = 0; i < raw.length(); ++i) if (!isdigit((unsigned char)raw[i])) {
    r.error("Hora invalida."); return;
  }
  const unsigned long long numero = strtoull(raw.c_str(), nullptr, 10);
  if (numero < (unsigned long long)EPOCH_MINIMO || numero > (unsigned long long)EPOCH_MAXIMO) {
    r.error("Fecha fuera del rango admitido."); return;
  }
  const time_t utc = (time_t)numero;
  if (!rtcEscribirUTC(utc)) { r.error("No se pudo escribir el RTC.", 500); return; }
  relojAplicarUTC(utc, "CELULAR");
  buscarCasilleroActual();
  r.ok("RTC ajustado desde este dispositivo.");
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

String jsonConfiguracion() {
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
  s += "],\"startBrightness\":";
  s += brilloInicio;
  s += ",\"maxBrightness\":";
  s += brilloMaximo;
  s += ",\"soundEnabled\":";
  s += avisosSonoros ? "true" : "false";
  s += '}';
  return s;
}
void apiConfiguracion() { responderJSON(200, jsonConfiguracion()); }

void buscarCasilleroActual() {
  modoActual = 0;
  ledSeleccionado = -1;
  diaSeleccionado = -1;
  filaSeleccionada = -1;
  franjaActualConfirmada = false;
  struct tm hora;
  if (!obtenerHora(hora)) return;

  const int hoy = (hora.tm_wday + 6) % 7; // Domingo 0 -> lunes 0.
  const int minuto = hora.tm_hour * 60 + hora.tm_min;

  // Fuera de franja todos los LEDs quedan apagados.
  const int f = filaActiva(minuto);
  if (f < 0) return;
  const uint32_t evento = codigoEvento(hora, (uint8_t)f);
  if (ultimoEventoConfirmado == evento) {
    franjaActualConfirmada = true; // Ya atendida: apagada, incluso tras reiniciar.
    return;
  }
  modoActual = 1;
  filaSeleccionada = f;
  diaSeleccionado = hoy;
  ledSeleccionado = MAPA_FISICO[f][hoy];
}

String jsonEstado() {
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
  s += ",\"timeValid\":";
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
  s += ",\"currentBrightness\":";
  s += modoActual == 1 ? (int)((intensidadActiva() * 100U + 127U) / 255U) : 0;
  s += ",\"soundEnabled\":";
  s += avisosSonoros ? "true" : "false";
  s += ",\"pinSet\":";
  s += pinAdminDisponible ? "true" : "false";
  s += ",\"confirmedCurrent\":";
  s += franjaActualConfirmada ? "true" : "false";
  char ultima[34] = "";
  if ((int64_t)ultimoInstanteConfirmado > EPOCH_MINIMO) {
    const time_t t = (time_t)ultimoInstanteConfirmado;
    struct tm h;
    if (localtime_r(&t, &h)) strftime(ultima, sizeof(ultima), "%d/%m/%Y %H:%M:%S", &h);
  }
  s += ",\"lastAckTime\":\"";
  s += ultima;
  s += "\",\"lastAckRow\":";
  s += (int)(ultimoEventoConfirmado % 10UL);
  s += '}';
  return s;
}
void apiEstado() { responderJSON(200, jsonEstado()); }

bool parsearPorcentaje(const String& texto, uint8_t& porcentaje) {
  if (texto.length() == 0 || texto.length() > 3) return false;
  for (size_t i = 0; i < texto.length(); ++i)
    if (!isdigit((unsigned char)texto[i])) return false;
  const int n = atoi(texto.c_str());
  if (n < 1 || n > 100) return false;
  porcentaje = (uint8_t)n;
  return true;
}

static void accionGuardar(const Solicitud& q, Respuesta& r) {
  if (!autorizar(q, r)) return;
  if (!q.tiene("rows") || !q.tiene("colors") ||
      !q.tiene("startBrightness") || !q.tiene("maxBrightness") ||
      !q.tiene("soundEnabled")) {
    r.error("Faltan datos de horarios, colores, brillo o sonido."); return;
  }
  Horario nuevosHorarios[FILAS];
  uint32_t nuevosColores[FILAS];
  // Compatibilidad: conservar los campos de anticipo ya guardados sin usarlos.
  // No alterar el formato cfg_v6 ni las confirmaciones en NVS.
  const uint32_t nuevoAnticipo = colorAnticipo;
  const uint8_t nuevoBrillo = brilloAnticipo;
  uint8_t nuevoInicio = 0, nuevoMaximo = 0;
  const String estadoSonido = q.valor("soundEnabled");
  const bool nuevoSonido = estadoSonido == "1";
  if (!parsearHorarios(q.valor("rows"), nuevosHorarios) ||
      !parsearColores(q.valor("colors"), nuevosColores) ||
      !parsearPorcentaje(q.valor("startBrightness"), nuevoInicio) ||
      !parsearPorcentaje(q.valor("maxBrightness"), nuevoMaximo) ||
      !validarBrillos(nuevoInicio, nuevoMaximo) ||
      (estadoSonido != "0" && estadoSonido != "1")) {
    r.error("Revisa los horarios, colores, brillos (inicio menor al maximo) y sonido.");
    return;
  }
  if (!guardarV6(nuevosHorarios, nuevosColores, nuevoAnticipo, nuevoBrillo,
                 nuevoInicio, nuevoMaximo, nuevoSonido)) {
    r.error("No se pudo guardar la configuracion en memoria.", 500);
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
  forzarRedibujo();
  Serial.println("[NVS] Configuracion web guardada.");
  r.ok("Horarios, colores, brillo progresivo y avisos guardados correctamente.");
}

bool confirmarCasilleroActivo() {
  // Leer nuevamente el reloj para impedir confirmar una franja ya vencida.
  struct tm h;
  if (!obtenerHora(h)) {
    Serial.println("Boton: sin reloj valido; no se confirma.");
    return false;
  }
  const int dia = (h.tm_wday + 6) % 7;
  const int fila = filaActiva(h.tm_hour * 60 + h.tm_min);
  if (fila < 0) {
    Serial.println("Boton: no hay franja activa; confirmacion ignorada.");
    return false;
  }
  const uint32_t evento = codigoEvento(h, (uint8_t)fila);
  if (evento == ultimoEventoConfirmado) {
    Serial.println("Boton: esta franja ya estaba confirmada.");
    return false;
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
  forzarRedibujo();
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

static void accionProbarLeds(const Solicitud& q, Respuesta& r) {
  if (!autorizar(q, r)) return;
  if (!q.tiene("led")) {
    r.error("Falta indicar tipo de prueba."); return;
  }
  const String opcion = q.valor("led");
  if (opcion == "0") {
    ledPrueba = 0;  // Dos colores ON/OFF x2, luego 21 LEDs por columnas.
  } else {
    r.error("Tipo de prueba inexistente."); return;
  }
  inicioPrueba = millis();
  forzarRedibujo();
  Serial.println("[TEST LEDS] Rojo ON/OFF x2, azul ON/OFF x2, luego lunes..domingo (manana/tarde/noche, 1 s por LED).");
  r.ok("Prueba de LEDs iniciada.");
}

static void accionBeep(const Solicitud& q, Respuesta& r) {
  if (!autorizar(q, r)) return;
  if (!q.tiene("count")) { r.error("Falta cantidad de pitidos."); return; }
  const String c = q.valor("count");
  if (c != "3" && c != "4" && c != "5") {
    r.error("Usa 3, 4 o 5 pitidos."); return;
  }
  iniciarBeep((uint8_t)c.toInt());
  r.ok("Prueba sonora iniciada.");
}

// ---------------------------------------------------------------------------
// Servicio Bluetooth LE para la app movil (ver BLE_PROTOCOLO.txt).
// Los comandos se copian en la tarea de Bluetooth y se ejecutan en loop(),
// igual que los de la web, para no modificar el estado desde otra tarea.
// ---------------------------------------------------------------------------
constexpr size_t BLE_COMANDO_MAX = 255;
BLECharacteristic* bleEstado = nullptr;
BLECharacteristic* bleConfig = nullptr;
BLECharacteristic* bleRespuesta = nullptr;
volatile bool bleConectado = false;
volatile bool bleReanunciar = false;
portMUX_TYPE bleMux = portMUX_INITIALIZER_UNLOCKED;
char bleComando[BLE_COMANDO_MAX + 1];
volatile bool bleComandoPendiente = false;
volatile bool bleComandoLargo = false;

class CallbacksServidorBLE : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { bleConectado = true; }
  void onDisconnect(BLEServer*) override { bleConectado = false; bleReanunciar = true; }
};
class CallbacksComandoBLE : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    const String valor = c->getValue();
    portENTER_CRITICAL(&bleMux);
    if (!bleComandoPendiente) { // Uno por vez: la app espera la respuesta.
      bleComandoLargo = valor.length() > BLE_COMANDO_MAX;
      const size_t n = bleComandoLargo ? 0 : valor.length();
      memcpy(bleComando, valor.c_str(), n);
      bleComando[n] = '\0';
      bleComandoPendiente = true;
    }
    portEXIT_CRITICAL(&bleMux);
  }
};
CallbacksServidorBLE callbacksServidorBLE;
CallbacksComandoBLE callbacksComandoBLE;

static bool leerPreferenciaBLE() {
  Preferences p;
  if (!p.begin("pl_ble", false)) return false;
  const bool activo = p.getBool("activo", false);
  p.end();
  return activo;
}
static void guardarPreferenciaBLE(bool activo) {
  Preferences p;
  if (!p.begin("pl_ble", false)) return;
  p.putBool("activo", activo);
  p.end();
}

static bool falloBLE(const char* motivo) {
  bleUltimoError = motivo;
  BLEDevice::deinit(false);
  bleEstado = bleConfig = bleRespuesta = nullptr;
  Serial.printf("[BT] Fallo: %s heap=%u\n", motivo, (unsigned)ESP.getFreeHeap());
  return false;
}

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
  bleConectado = false;
  bleComandoPendiente = false;
  BLEServer* servidor = BLEDevice::createServer();
  if (!servidor) return falloBLE("No fue posible crear el servidor BLE.");
  servidor->setCallbacks(&callbacksServidorBLE);
  BLEService* servicio = servidor->createService(BLE_UUID_SERVICIO);
  if (!servicio) return falloBLE("No fue posible crear el servicio BLE.");
  BLECharacteristic* info = servicio->createCharacteristic(
      BLE_UUID_LECTURA, BLECharacteristic::PROPERTY_READ);
  bleEstado = servicio->createCharacteristic(BLE_UUID_ESTADO, BLECharacteristic::PROPERTY_READ);
  bleConfig = servicio->createCharacteristic(BLE_UUID_CONFIG, BLECharacteristic::PROPERTY_READ);
  BLECharacteristic* comando = servicio->createCharacteristic(
      BLE_UUID_COMANDO, BLECharacteristic::PROPERTY_WRITE);
  bleRespuesta = servicio->createCharacteristic(
      BLE_UUID_RESPUESTA, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  if (!info || !bleEstado || !bleConfig || !comando || !bleRespuesta)
    return falloBLE("No fue posible crear las caracteristicas BLE.");
  info->setValue(String("Pastillero LEDS ") + FW_VERSION);
  comando->setCallbacks(&callbacksComandoBLE);
  bleEstado->setValue(jsonEstado());
  bleConfig->setValue(jsonConfiguracion());
  bleRespuesta->setValue(jsonMensaje(true, "Listo."));
  servicio->start();
  BLEAdvertising* anuncio = BLEDevice::getAdvertising();
  if (!anuncio) return falloBLE("No fue posible crear el anuncio Bluetooth LE.");
  anuncio->addServiceUUID(BLE_UUID_SERVICIO);
  anuncio->setScanResponse(true);
  BLEDevice::startAdvertising();
  delay(80);
  const size_t libreDespues = ESP.getFreeHeap();
  if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_ENABLED ||
      libreDespues < BLE_HEAP_MIN_DESPUES)
    return falloBLE("Bluetooth no confirmado o memoria demasiado baja; se apago para proteger el sistema.");
  bleActivo = true;
  Serial.printf("[BT] BLE ACTIVADO, anunciando=%s heap=%u\n", BLE_NOMBRE, (unsigned)libreDespues);
  return true;
}

static void desactivarBluetoothLE() {
  if (bleActivo) {
    BLEDevice::stopAdvertising();
    BLEDevice::deinit(false); // false: permite activarlo de nuevo sin reiniciar
  }
  bleActivo = false;
  bleConectado = false;
  bleComandoPendiente = false;
  bleEstado = bleConfig = bleRespuesta = nullptr;
  bleUltimoError = "";
  Serial.printf("[BT] BLE APAGADO, heap=%u\n", (unsigned)ESP.getFreeHeap());
}

// Pedido desde la web o el portal: aplica y recuerda la eleccion.
static bool aplicarEstadoBLE(const String& estado) {
  if (estado == "1") {
    if (!activarBluetoothLE()) return false;
  } else if (estado == "0") {
    desactivarBluetoothLE();
  } else {
    bleUltimoError = "Solicitud desconocida; usar 1 para activar o 0 para desactivar.";
    return false;
  }
  guardarPreferenciaBLE(bleActivo);
  return true;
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

// Reiniciar horarios: si el boton se apreto por error, borra la confirmacion
// guardada (ack_evt/ack_time) y la franja actual vuelve a encender su LED segun
// el horario. No toca horarios, colores ni brillo y no reinicia la placa.
static void accionReiniciarHorarios(const Solicitud& q, Respuesta& r) {
  if (!autorizar(q, r)) return;
  if (reiniciarPendiente) {
    r.error("Hay un reinicio programado.", 409);
    return;
  }
  if (!memoriaDisponible) {
    r.error("Memoria NVS no disponible.", 500);
    return;
  }
  if (ultimoEventoConfirmado == 0) {
    r.ok("No habia ninguna toma confirmada: los horarios ya estaban normales.");
    return;
  }
  preferencias.remove("ack_evt");
  preferencias.remove("ack_time");
  ultimoEventoConfirmado = 0;
  ultimoInstanteConfirmado = 0;
  buscarCasilleroActual();
  forzarRedibujo();
  Serial.println("[CFG] Horarios reiniciados: confirmacion borrada.");
  r.ok("Horarios reiniciados: la franja actual vuelve a encenderse.");
}

// Reinicio sin modificar NVS; el loop reinicia 1,8 s despues de responder.
static void accionReiniciar(const Solicitud& q, Respuesta& r) {
  if (!autorizar(q, r)) return;
  if (reiniciarPendiente) {
    r.error("Ya hay un reinicio programado.", 409);
    return;
  }
  if (!q.tiene("confirm") || q.valor("confirm") != "1") {
    r.error("Se requiere confirmacion explicita del reinicio.", 400);
    return;
  }
  reinicioManualWeb = true;
  reiniciarPendiente = true;
  reiniciarDesde = millis();
  Serial.println("[CFG] Reinicio solicitado (web o Bluetooth). NVS intacta.");
  r.ok("Reinicio solicitado sin borrar datos.");
}

// Ejecuta el comando BLE pendiente y mantiene actualizado el estado legible.
static void procesarBluetoothLE() {
  if (!bleActivo) return;
  if (bleReanunciar) {
    bleReanunciar = false;
    BLEDevice::startAdvertising(); // Volver a ser visible tras desconectarse la app.
  }
  if (bleComandoPendiente) {
    char texto[BLE_COMANDO_MAX + 1];
    portENTER_CRITICAL(&bleMux);
    memcpy(texto, bleComando, sizeof(texto));
    const bool largo = bleComandoLargo;
    bleComandoPendiente = false;
    portEXIT_CRITICAL(&bleMux);
    static const struct { const char* nombre; Accion accion; } COMANDOS[] = {
      {"save", accionGuardar}, {"rtc-sync", accionSincronizarRTC},
      {"test", accionProbarLeds}, {"beep", accionBeep}, {"restart", accionReiniciar},
      {"reset-ack", accionReiniciarHorarios}, {"set-pin", accionDefinirPin},
    };
    const SolicitudTexto q{String(texto)};
    const String cmd = q.valor("cmd");
    Respuesta r;
    r.error(largo ? "Comando demasiado largo." : "Comando desconocido.");
    if (!largo)
      for (const auto& c : COMANDOS)
        if (cmd == c.nombre) { c.accion(q, r); break; }
    Serial.printf("[BT] Comando '%s': %s\n", cmd.c_str(), r.codigo == 200 ? "OK" : "rechazado");
    bleConfig->setValue(jsonConfiguracion());
    bleEstado->setValue(jsonEstado());
    bleRespuesta->setValue(r.json);
    if (bleConectado) bleRespuesta->notify();
  }
  static uint32_t ultimoEstado = 0;
  if (bleConectado && millis() - ultimoEstado >= 1000UL) {
    ultimoEstado = millis();
    bleEstado->setValue(jsonEstado());
  }
}

void configurarWeb() {
  web.on("/", HTTP_GET, []() {
    web.sendHeader("Cache-Control", "no-store");
    web.send_P(200, PSTR("text/html; charset=utf-8"), PAGINA);
  });
  web.on("/api/config", HTTP_GET, apiConfiguracion);
  web.on("/api/state", HTTP_GET, apiEstado);
  web.on("/api/rtc-sync", HTTP_POST, []() { ejecutarWeb(accionSincronizarRTC); });
  web.on("/api/save", HTTP_POST, []() { ejecutarWeb(accionGuardar); });
  web.on("/api/test", HTTP_POST, []() { ejecutarWeb(accionProbarLeds); });
  web.on("/api/beep", HTTP_POST, []() { ejecutarWeb(accionBeep); });
  web.on("/api/ble", HTTP_POST, apiBluetoothLE);
  web.on("/api/restart", HTTP_POST, []() { ejecutarWeb(accionReiniciar); });
  web.on("/api/reset-ack", HTTP_POST, []() { ejecutarWeb(accionReiniciarHorarios); });
  web.on("/api/pin", HTTP_POST, []() { ejecutarWeb(accionDefinirPin); });
  web.onNotFound([]() { responderError("Ruta inexistente.", 404); });
  web.begin();
  Serial.printf("[WEB] Pastillero %s en puerto 8080.\n", FW_VERSION);
}

// Fila central naranja (LEDs 8..14), sin tapar el LED indicado (1..21).
static void pintarFilaNaranja(int ledExcluido) {
  const uint32_t naranja = escalarColor(COLOR_WIFI_NARANJA, INTENSIDAD_WIFI);
  for (uint8_t i = 7; i <= 13; ++i)
    if ((int)i != ledExcluido - 1) tira.setPixelColor(i, naranja);
}

void pintarLuces() {
  const uint32_t ahora = millis();
  const bool sinWifi = WiFi.status() != WL_CONNECTED;
  const bool sinHora = !relojConfiable || time(nullptr) < EPOCH_MINIMO;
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
      if (naranjaEncendido) pintarFilaNaranja(-1);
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

  // Un codigo distinto por fase: solo se redibuja cuando algo cambia.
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
    if (naranjaEncendido) pintarFilaNaranja(modoActual == 1 ? ledSeleccionado : -1);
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
  html += F("<title>Pastillero LEDS - Wi-Fi</title>");
  html += F("<style>body{font:16px Arial,sans-serif;max-width:600px;margin:25px auto;padding:0 16px;color:#1e293b}");
  html += F("h2{color:#164e63}label{display:block;margin-top:13px;font-weight:bold}");
  html += F("input,select,button{width:100%;box-sizing:border-box;padding:11px;margin-top:5px;border:1px solid #94a3b8;border-radius:7px;font-size:16px}");
  html += F("button{background:#0369a1;color:white;border:0;margin-top:20px;font-weight:bold}");
  html += F(".info{background:#f1f5f9;padding:14px;border-radius:9px}</style></head><body>");
  html += F("<h2>Pastillero LEDS - Configuración Wi-Fi</h2>");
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
  // Sin PIN, para que la primera conexion sea simple.
  html += F("<form action='/guardar' method='post'>");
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
  html += F(".</p>");
  html += F("<form action='/bluetooth' method='post'><label>PIN de administracion</label><input type='password' name='pin' inputmode='numeric' minlength='4' maxlength='8' pattern='[0-9]{4,8}' required autocomplete='off'><input type='hidden' name='enable' value='");
  html += bleActivo ? F("0") : F("1");
  html += F("'><button type='submit'>");
  html += bleActivo ? F("Desactivar Bluetooth LE") : F("Activar Bluetooth LE");
  html += F("</button></form><small>La eleccion se recuerda al reiniciar. Si afecta al Wi-Fi, desactivarlo.</small></div>");
  html += F("<p><small>Horarios y colores: puerto 8080.</small></p>");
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
    iniciarNTP();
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
  Serial.begin(115200);
  delay(900);
  Serial.printf("\n=== PASTILLERO LEDS %s | core %s | IDF %s ===\n",
                FW_VERSION, ESP_ARDUINO_VERSION_STR, esp_get_idf_version());
  Serial.println("GPIO4=21 LEDs, GPIO5=buzzer activo, GPIO3=boton 3 pines activo HIGH; RTC SDA6 SCL7.");
  pinMode(PIN_BUZZER, OUTPUT);
  detenerBeep();
  pinMode(PIN_BOTON, INPUT_PULLDOWN); // OUT=HIGH presionado; LOW liberado.
  comprobarBorradoPin();
  iniciarPinAdministracion();
  ultimaLecturaBoton = (bool)digitalRead(PIN_BOTON);
  estadoEstableBoton = ultimaLecturaBoton;
  cambioLecturaBoton = millis();
  botonHabilitado = (estadoEstableBoton == BOTON_LIBERADO);
  Serial.printf("[BOTON] GPIO3 entrada PULLDOWN, OUT inicial=%d, armado=%d, confirmar>=1800 ms.\n",
                (int)estadoEstableBoton, (int)botonHabilitado);
  cargarConfiguracion(); // Los colores guardados se respetan hasta que el usuario los cambie.
  cargarConfirmacion();
  iniciarRTC();

  tira.begin();
  tira.setBrightness(BRILLO_GLOBAL_NEOPIXEL);
  Serial.printf("[LEDS] Limite fisico global: %u/255.\n",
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
      const bool apOK = WiFi.softAP(RED_CONFIG, nullptr, 1, 0, 4) /* red abierta */;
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
  if (leerPreferenciaBLE()) {
    Serial.println("[BT] Bluetooth guardado como ACTIVADO: iniciando.");
    if (!activarBluetoothLE())
      Serial.printf("[BT] No se pudo iniciar: %s\n", bleUltimoError.c_str());
  }
}

void loop() {
  if (dnsCautivoActivo) dnsCautivo.processNextRequest();
  portalWifi.handleClient();
  web.handleClient();
  procesarBluetoothLE();
  if (reiniciarPendiente && millis() - reiniciarDesde > 1800UL) {
    Serial.println(reinicioManualWeb
      ? "[CFG] Reiniciando a pedido; datos conservados."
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
