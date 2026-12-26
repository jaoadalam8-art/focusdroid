/*
  FocusDroid v16.2 Signal - ESP32 "CYD" (ESP32-2432S028R) smart study clock + Sample Routine.
  All 24 v11 apps preserved (Weather Open-Meteo/OW, low-RAM ArcGIS JPEG Map, Sample Routine, THE BAT)
  + THE BAT Evolution, QR Wi-Fi/Dashboard Connect, Live Routine Editor + 4 Themes, Ambient Clock Modes,
  Auto Routine Alarms + RGB LED Cues, and Exam Mock Timer (MCQ/CQ Mode).
  Keep DialEngine.h, DialFont.h, FaceArt.h, SolarArt.h, Dashboard.h, FocusDroid.ino, qrcode_lite.h, study_routine_data.h, CyberPetEngine.h, cyber_pet_sprites.h together.
  Libraries: LovyanGFX, ESP8266Audio (Earle Philhower), ArduinoJson. Board: ESP32 Dev Module, esp32 core 2.0.x.
  Partition: "Huge APP (3MB No OTA/1MB SPIFFS)". If sketch too big: set ENABLE_BT 0 and/or ENABLE_MUSIC 0.
*/
#define ENABLE_MUSIC 1
#define ENABLE_BT 1

#include <Arduino.h>
#include <mbedtls/base64.h>
static volatile bool transferBusy=false;
#if ENABLE_BT
  #include <BLEDevice.h>
#endif
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <SD.h>
#include <Preferences.h>
#include <SPI.h>
#include <time.h>
#include <sys/time.h>
#include <stdarg.h>
#include <math.h>
#include <complex>
#include <cmath>
#include <new>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "CyberPetEngine.h"      // THE BAT Cyber Pet animation engine
#include "study_routine_data.h"  // Sample Science + BGS study routine
#include "qrcode_lite.h"         // Zero-heap QR encoder (Versions 1-4, ECC-L)
#if ENABLE_MUSIC
  #include <SD.h>
  #include <AudioFileSourceSD.h>
  #include <AudioGeneratorMP3.h>
  #include <AudioOutputI2S.h>
  #include <driver/i2s.h>
  #include <driver/dac.h>
#endif

#define FOCUSOS_VERSION "16.2"
#include "DialEngine.h"

// ===================== USER CONFIG =====================
static const char* WIFI_SSID      = "";
static const char* WIFI_PASS      = "";
static const char* HOST_NAME      = "focusos";
static const long  GMT_OFFSET_SEC = 6L * 3600L;              // Bangladesh UTC+6
static const char* NTP_SERVER_1   = "pool.ntp.org";
static const char* NTP_SERVER_2   = "time.google.com";

static const char* SUPABASE_URL      = "";
static const char* SUPABASE_KEY      = "";
static const char* CHAT_EMAIL_DOMAIN = "users.chatnow.invalid";
static const char* CHAT_ROOT_CA      = nullptr;

#define CYD_PANEL      1   // 0 = ILI9341, 1 = ST7789
#define CYD_INVERT     0   // 0 = normal dark bg (set to 1 only if screen shows white/inverted colors)
#define CYD_BGR        0   // 0 = RGB (set to 1 only if red and blue appear swapped)
#define CYD_ROTATION   1
#define LDR_INVERT     0
#define SD_MUSIC_DIR   "/music"

static const uint8_t PIN_BUZZER = 26;
static const uint8_t PIN_LDR    = 34;
static const uint8_t PIN_LED_R = 4, PIN_LED_G = 16, PIN_LED_B = 17;
static const uint8_t PIN_SD_CS  = 5;
static const uint8_t PIN_BOOT   = 0;
static const uint8_t T_CLK = 25, T_MOSI = 32, T_MISO = 39, T_CS = 33, T_IRQ = 36;
#define BUZZER_PASSIVE 1

class LGFX : public lgfx::LGFX_Device {
#if CYD_PANEL == 1
  lgfx::Panel_ST7789 _panel;
#else
  lgfx::Panel_ILI9341 _panel;
#endif
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
public:
  LGFX() {
    { auto c = _bus.config();
      c.spi_host = SPI2_HOST; c.spi_mode = 0; c.freq_write = 40000000; c.freq_read = 16000000;
      c.spi_3wire = false; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk = 14; c.pin_mosi = 13; c.pin_miso = 12; c.pin_dc = 2;
      _bus.config(c); _panel.setBus(&_bus); }
    { auto c = _panel.config();
      c.pin_cs = 15; c.pin_rst = -1; c.pin_busy = -1;
      c.memory_width = 240; c.memory_height = 320; c.panel_width = 240; c.panel_height = 320;
      c.offset_x = 0; c.offset_y = 0; c.offset_rotation = 0;
      c.dummy_read_pixel = 8; c.dummy_read_bits = 1; c.readable = false;
      c.invert = (CYD_INVERT != 0); c.rgb_order = (CYD_BGR != 0); c.dlen_16bit = false; c.bus_shared = false;
      _panel.config(c); }
    { auto c = _light.config();
      c.pin_bl = 21; c.invert = false; c.freq = 12000; c.pwm_channel = 7;
      _light.config(c); _panel.setLight(&_light); }
    setPanel(&_panel);
  }
  void setDisplayFlags(bool inv, bool bgr) {
    auto c = _panel.config();
    c.invert = inv;
    c.rgb_order = bgr;
    _panel.config(c);
    _panel.setInvert(inv);
    setRotation(getRotation());
  }
};

#define RGB565(r,g,b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
// FOCUSDROID v15.0 — Signal and nine other palettes
// C_BG kept at 0x1082 across all themes so THE BAT Cyber Pet sprites blend seamlessly.
const uint16_t C_BG    = 0x1082; // #05051B Solar ink
uint16_t C_CARD  = 0x0844; // #080A24 obsidian cyberdeck panel
uint16_t C_LINE  = 0x1949; // #18294A sharp tech-grid hairline
uint16_t C_TXT   = 0xF7FF; // #F0FFFF razor ice white
uint16_t C_MUT   = 0x7CF3; // #7B9EB8 cool steel cyan-slate
uint16_t C_ACC   = 0x07FF; // #00FFFF electric neon cyan
uint16_t C_OK    = 0x07F3; // #00FF9C acid cyber-mint green
uint16_t C_AMBER = 0xFFE1; // #FFFC08 iconic cyberpunk yellow
uint16_t C_BAD   = 0xF950; // #FF2980 electric hot magenta
uint16_t C_BLUE  = 0x3C3F; // #3B86FF hyper electric blue
uint16_t C_PURP  = 0x99DF; // #993BFF neon ultraviolet
uint16_t C_WARN  = 0xFFE1; // cyber yellow warning
const uint16_t C_DARK  = 0x1082; // void ink on bright neon CTAs
static const char* const THEME_NAMES[10] = { "SOLAR", "NEON CYAN", "BLADE RUN", "VAPORWAVE", "NIGHT CITY", "SIGNAL", "REACTOR", "WEB", "CRIMSON", "VICTORY" };
static const char* const FACE_NAMES[15]={"Matrix","Flip","Synth","Orbit","Night Signal","Reactor","Web Strike","Crimson","Victory","Moonfall","Red Knight","Monarch","Infinity","Symbiote","Omni"};

static const uint8_t  MAX_Q      = 20;
static const uint8_t  QLEN       = 112;
static const uint8_t  QUOTE_MAX  = 110;
static const uint8_t  HIST_DAYS  = 7;
static const uint32_t PERSIST_INTERVAL_MS = 120000UL;
static const uint32_t AUTO_HOME_MS        = 60000UL;
static const uint32_t CHAT_POLL_MS        = 30000UL;
#define SET_N 25

enum Phase    : uint8_t { PH_FOCUS = 0, PH_SHORT = 1, PH_LONG = 2 };
enum RunState : uint8_t { RS_IDLE = 0, RS_RUNNING = 1, RS_PAUSED = 2 };
enum Screen   : uint8_t { SC_BOOT, SC_LOCK, SC_HOME, SC_APPS, SC_ALARMS, SC_ALARM_EDIT, SC_REMS, SC_REM_EDIT, SC_RING,
                          SC_FOCUS, SC_STATS, SC_TODO, SC_COACH, SC_QUOTES, SC_CHAT, SC_THREAD, SC_CALC, SC_SOLVE,
                          SC_SYSTEM, SC_GRAPH, SC_FORM_SUBJ, SC_FORM_TOPIC, SC_FORM_VIEW, SC_PERIODIC, SC_ELEMENT,
                          SC_MUSIC, SC_SETTINGS, SC_PREFS, SC_WIFI, SC_KEYB, SC_PINPAD, SC_CAL, SC_ABOUT, SC_TIMESET, SC_CONTROL, SC_SOLVER,
                          SC_BOOKS, SC_READER, SC_CONST, SC_SYSMON, SC_MATRIX, SC_SNAKE, SC_CYBERPET, SC_WEATHER, SC_MAP, SC_ROUTINE, SC_QR, SC_AMBIENT };

struct Settings { uint8_t focusMin, shortMin, longMin, longEvery, goal, sound, autoStart, bright,
                  weekGoal, dimSec, sleepMin, wifiOn, privacy, shield,
                  autoBright, snoozeMin, fmt24, vol, ledOn, pinOn,
                  theme, dispInvert, dispBgr, ambMode, rtAlert, rtRgb; };
struct Stats    { uint32_t dayKey; uint32_t focusSec; uint32_t breakSec; uint32_t lifeFocusSec;
                  uint32_t lifeSessions; uint16_t sessions; uint16_t bestSessions;
                  uint16_t skipped; uint16_t interrupted; };
struct DayRec   { uint32_t day; uint16_t sessions; uint16_t focusMin; };
struct TimerSnap{ uint8_t phase, cycle, state, valid; uint32_t remSec; uint32_t totalSec; };
struct SetItem  { const char* label; uint8_t* val; uint8_t lo; uint8_t hi; uint8_t kind; uint8_t step; };
struct Todo     { char text[41]; uint8_t done; };
struct Streak   { uint32_t lastGoalDay; uint32_t weekKey; uint32_t weekFocusSec;
                  uint16_t cur; uint16_t best; uint16_t weekSessions; uint16_t pad; };
struct WifiSlot { char ssid[33]; char pass[65]; };
struct Alarm    { uint8_t used, on, hour, minute, days, tone; char label[14]; };
struct Reminder { uint8_t used, done; uint32_t when; char text[42]; };
enum WifiState  : uint8_t { WS_OFF, WS_IDLE, WS_SCAN, WS_CONN, WS_UP };
enum ChatStatus : uint8_t { CHAT_OUT = 0, CHAT_LOGIN = 1, CHAT_OK = 2, CHAT_ERR = 3 };
struct ChatConv { char id[37]; char name[20]; uint8_t unread; uint8_t total; };
struct ChatMsg  { uint8_t conv; uint8_t type; uint8_t unread; uint32_t ts; char text[96]; };
struct ChatCache{ uint8_t nConv; uint8_t nMsg; uint8_t truncated; uint16_t totalUnread; uint32_t updatedAt;
                  ChatConv conv[6]; ChatMsg msg[12]; };
struct MOp { char k; uint8_t id; };
typedef void (*ObjCb)(const char* s, const char* e);

void wakeDisplay();   void goHome();   void navTo(Screen s);   void goBack();
void toast(const char* m);   void toastMs(const char* m, uint32_t ms);
void saveStreakNow(); void weekRoll(); void streakOnSession(); void applyBrightness();
void wifiForceReconnect(); void sendErr(int code, const char* msg);
void alarmsSave(); void remsSave(); void ringStart(uint8_t kind, uint8_t idx);
void applyTheme(uint8_t t); void petAwardXp(uint16_t pts); const char* petStageName(); uint32_t petXpNeeded();
void rtGetSlot(uint8_t d, uint8_t s, char* subj, size_t sn, char* det, size_t dn, uint8_t* kind);

LGFX             lcd;
CyberPetEngine   cyberPet;
WebServer        server(80);
Preferences      prefs;
bool             displayOk = true;

// Weather and map settings are configured through the FocusDroid web dashboard.
static char weatherApiKey[65] = "";
static char weatherLocation[33] = "";
static double weatherLat = 0.0, weatherLon = 0.0;
static double mapLat = 0.0, mapLon = 0.0;
static uint8_t mapZoom = 15;
static bool locationConfigured = false;
struct WeatherForecastItem { char time[12]; char description[20]; float temp; uint8_t pop; int code; };
struct WeatherSnapshot {
  bool valid; char error[64]; char description[32]; char provider[12];
  float temp, feels, wind; int humidity, pressure;
  int weatherCode; bool isDay;
  uint8_t forecastCount; WeatherForecastItem forecast[4];
  uint32_t updatedAt;
};
static WeatherSnapshot weatherData = {};
static uint32_t weatherLastFetchMs = 0; // throttle automatic weather refreshes (manual REFRESH bypasses)
static bool mapRenderFailed = false;
static char mapLastErr[40] = "";
static bool mapForceRedownload = false;

// Study Routine state (persisted in NVS Preferences)
static uint8_t  rtTab = 0;          // 0=TODAY, 1=WEEK, 2=12-WK, 3=RULES
static uint8_t  rtViewDay = 0;      // 0=SAT .. 6=FRI
static uint8_t  rtViewWeek = 0;     // 0..11
static uint8_t  rtDoneMask[7] = {}; // bitmask of completed slots per day
static uint8_t earnedToday=0;
static uint16_t earnedWeeks=0;
static uint16_t rtWeekDone = 0;     // bitmask of completed weeks (0..11)
static uint32_t rtLastDayKey = 0;   // tracks day rollover for daily slot reset
static uint32_t rtAlertedKey = 0;   // dayKey*10 + slotIdx already chimed (5-min pre-slot)

// v14.0 THE BAT Evolution state (persisted in NVS, <16 bytes static RAM)
static uint32_t petXp = 0;
static uint16_t petLevel = 1;

// v14.0 Exam Mock Timer mode inside SC_FOCUS (0=POMO, 1=MCQ25, 2=MCQ30, 3=CQ25, 4=CQ150)
static uint8_t  examMode = 0;
static uint8_t  examWarnMask = 0;   // bit0=5m amber chime, bit1=1m magenta chime
static const uint16_t EXAM_MINS[5] = { 0, 25, 30, 25, 150 };
static const char* const EXAM_LBL[5] = { "POMO", "MCQ25", "MCQ30", "CQ25", "CQ150" };
static const char* const EXAM_PACE[5] = { "", "1:00/Q  (25 MCQ)", "1:00/Q  (30 MCQ)", "25:00/CQ (1 CQ)", "25:00/CQ (6 CQ)" };

// v14.0 QR Connect screen tab (0=Dashboard URL, 1=Wi-Fi credentials)
static uint8_t  qrTab = 0;

Settings cfg;
Stats    st;
DayRec   hist[HIST_DAYS];
uint32_t hourSec[24];
char     quotes[MAX_Q][QLEN];
uint8_t  quoteCount = 0, quoteIdx = 0;

SetItem setItems[SET_N] = {
  { "Focus (min)",             &cfg.focusMin,  1, 120, 0, 1 },
  { "Short break (min)",       &cfg.shortMin,  1,  60, 0, 1 },
  { "Long break (min)",        &cfg.longMin,   1,  90, 0, 1 },
  { "Sessions before long",    &cfg.longEvery, 2,  12, 0, 1 },
  { "Daily goal (sessions)",   &cfg.goal,      1,  24, 0, 1 },
  { "Weekly goal (sessions)",  &cfg.weekGoal,  1, 150, 0, 1 },
  { "Auto-start next phase",   &cfg.autoStart, 0,   1, 1, 1 },
  { "Sound",                   &cfg.sound,     0,   1, 1, 1 },
  { "Music volume",            &cfg.vol,       0, 100, 0, 10 },
  { "Brightness",              &cfg.bright,    1,   5, 0, 1 },
  { "Auto brightness",         &cfg.autoBright,0,   1, 1, 1 },
  { "Dim after (s, 0=never)",  &cfg.dimSec,    0, 120, 2, 5 },
  { "Sleep after (min, 0=never)", &cfg.sleepMin, 0, 60, 2, 1 },
  { "Wi-Fi",                   &cfg.wifiOn,    0,   1, 1, 1 },
  { "Chat: hide message text", &cfg.privacy,   0,   1, 1, 1 },
  { "Focus shield",            &cfg.shield,    0,   1, 1, 1 },
  { "Alarm snooze (min)",      &cfg.snoozeMin, 1,  30, 0, 1 },
  { "24-hour clock",           &cfg.fmt24,     0,   1, 1, 1 },
  { "Status LED",              &cfg.ledOn,     0,   1, 1, 1 },
  { "Theme", &cfg.theme, 0,   9, 0, 1 },
  { "Invert display colors",   &cfg.dispInvert,0,   1, 1, 1 },
  { "Swap red/blue (BGR)",     &cfg.dispBgr,   0,   1, 1, 1 },
  { "Watch face",&cfg.ambMode,   0,  14, 0, 1 },
  { "Routine 5m pre-alert",    &cfg.rtAlert,   0,   1, 1, 1 },
  { "Routine RGB LED cues",    &cfg.rtRgb,     0,   1, 1, 1 }
};

Phase    phase = PH_FOCUS;
RunState rstate = RS_IDLE;
uint32_t phaseTotalSec = 1500;
uint32_t remMs = 1500000UL;
uint32_t endMs = 0;
uint32_t lastTickMs = 0;
uint8_t  cycleCount = 0;
bool     restoredFlag = false;

struct tm tmNow;
bool      timeValid = false;
uint32_t  lastClockMs = 0;

bool statsDirty = false, histDirty = false, hoursDirty = false, settingsDirty = false;
uint32_t settingsDirtyAt = 0, lastPersistMs = 0;

Todo     todos[8];   uint8_t todoCount = 0, todoSel = 0, todoTop = 0;
Streak   sg;         bool streakDirty = false;
WifiSlot wslot[3];
Alarm    alarms[6];
Reminder rems[10];
char     dashPin[5] = "0000";
uint32_t pinHash = 0, pinSalt = 0;
bool     locked = false;
bool     displayAsleep = false, dimmed = false;
uint8_t  coachIdx = 0, shieldHeld = 0;
bool     threadReveal = false;
uint8_t  ringKind = 0, ringIdx = 0;
uint32_t ringSince = 0, snoozeAt = 0;
uint8_t  snoozeKind = 0, snoozeIdx = 0;

Screen   screen = SC_BOOT, backScreen = SC_HOME;
bool     uiDirty = true;
uint32_t lastDrawMs = 0, lastInputMs = 0;
char     toastMsg[28] = "";
uint32_t toastUntil = 0;

ChatCache chatC;
SemaphoreHandle_t chatMutex = nullptr;
volatile ChatStatus chatStatus = CHAT_OUT;
char     chatErr[28] = "", chatUser[25] = "", chatNewName[20] = "";
volatile uint8_t chatNewCount = 0;
volatile bool chatLoginPending = false, chatLogoutPending = false, chatMarkPending = false, chatPollNow = false;
volatile bool chatSendPending = false;
char     chatLoginUser[25], chatLoginPass[73], chatMarkConv[37], chatSendConv[37], chatSendText[160];

bool     wifiUp = false, wifiWasUp = false, serverStarted = false;
WifiState wifiState = WS_OFF;
static char jbuf[1900];
#define QBUF_SZ 6500                  // allocated on demand per JSON response to save .dram0.bss

struct BuzzSeq { const uint16_t* p; uint8_t n; uint8_t i; uint32_t t; bool active; };
BuzzSeq bz = { nullptr, 0, 0, 0, false };

static inline unsigned long UL(uint32_t v) { return (unsigned long)v; }

void fmtDur(uint32_t sec, char* out, size_t n) {
  uint32_t h = sec / 3600UL, m = (sec % 3600UL) / 60UL;
  if (h > 0) snprintf(out, n, "%luh %02lum", UL(h), UL(m));
  else       snprintf(out, n, "%lum", UL(m));
}

uint8_t wrapText(const char* s, uint8_t cols, char lines[][22], uint8_t maxLines) {
  uint8_t nl = 0;
  size_t len = strlen(s), pos = 0;
  while (pos < len && nl < maxLines) {
    while (pos < len && s[pos] == ' ') pos++;
    if (pos >= len) break;
    size_t remain = len - pos, take;
    if (remain <= cols) take = remain;
    else {
      take = cols;
      size_t k = cols;
      while (k > 0 && s[pos + k] != ' ') k--;
      if (k > 0) take = k;
    }
    size_t adv = take;
    memcpy(lines[nl], s + pos, take);
    lines[nl][take] = 0;
    while (take > 0 && lines[nl][take - 1] == ' ') lines[nl][--take] = 0;
    nl++;
    pos += adv;
  }
  while (pos < len && s[pos] == ' ') pos++;
  if (pos < len && nl > 0) {
    size_t L = strlen(lines[nl - 1]);
    if (L > (size_t)cols - 3) L = cols - 3;
    memcpy(lines[nl - 1] + L, "...", 4);
  }
  return nl;
}

void sanitizeAscii(const char* in, char* out, size_t n) {
  size_t o = 0, i = 0;
  while (in[i] && o + 1 < n) {
    uint8_t c = (uint8_t)in[i];
    if (c == 0xE2 && (uint8_t)in[i + 1] == 0x80 && in[i + 2]) {
      uint8_t d = (uint8_t)in[i + 2];
      char r = 0;
      if (d == 0x98 || d == 0x99) r = '\'';
      else if (d == 0x9C || d == 0x9D) r = '"';
      else if (d == 0x93 || d == 0x94) r = '-';
      if (r) out[o++] = r;
      i += 3;
      continue;
    }
    if (c >= 0x80) {
      i++;
      while (((uint8_t)in[i] & 0xC0) == 0x80) i++;
      continue;
    }
    out[o++] = (c >= 32 && c < 127) ? (char)c : ' ';
    i++;
  }
  out[o] = 0;
  while (o > 0 && out[o - 1] == ' ') out[--o] = 0;
  size_t s = 0;
  while (out[s] == ' ') s++;
  if (s) memmove(out, out + s, strlen(out + s) + 1);
}

void jappend(char* b, size_t n, size_t& len, const char* fmt, ...) {
  if (len + 1 >= n) return;
  va_list ap;
  va_start(ap, fmt);
  int r = vsnprintf(b + len, n - len, fmt, ap);
  va_end(ap);
  if (r > 0) { len += (size_t)r; if (len > n - 1) len = n - 1; }
}
void jappendEsc(char* b, size_t n, size_t& len, const char* s) {
  for (; *s && len + 2 < n; s++) {
    if (*s == '"' || *s == '\\') b[len++] = '\\';
    b[len++] = *s;
  }
  b[len] = 0;
}
bool parseLong(const char* s, long& out) {
  if (!s || !*s) return false;
  char* e;
  long v = strtol(s, &e, 10);
  if (*e != 0) return false;
  out = v;
  return true;
}

void toastMs(const char* m, uint32_t ms) {
  strncpy(toastMsg, m, sizeof(toastMsg) - 1);
  toastMsg[sizeof(toastMsg) - 1] = 0;
  toastUntil = millis() + ms;
  if (toastUntil == 0) toastUntil = 1;
  uiDirty = true;
}
void toast(const char* m) { toastMs(m, 1500); }

const uint16_t PAT_TAP[]        = { 40 };
const uint16_t PAT_FOCUS_DONE[] = { 220, 110, 220, 110, 450 };
const uint16_t PAT_BREAK_DONE[] = { 140, 90, 140 };
const uint16_t PAT_GOAL[]       = { 160, 90, 160, 90, 160, 90, 600 };
const uint16_t PAT_CHAT[]       = { 70, 60, 70 };
const uint16_t PAT_RING0[]      = { 250, 200, 250, 200, 250, 900 };
const uint16_t PAT_RING1[]      = { 100, 90, 100, 700, 100, 90, 100, 700 };
const uint16_t PAT_RING2[]      = { 120, 100, 120, 100, 120, 100, 120, 800 };
#define BUZZ(p) buzzPlay(p, (uint8_t)(sizeof(p) / sizeof(p[0])))

bool musicActive = false;
static bool buzzAttached = false;
static uint16_t buzzFreq = 2700;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define BZ_ID PIN_BUZZER
#else
  #define BZ_ID 0
#endif

void buzzAttach() {
  if (buzzAttached) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, 2000, 8);
#else
  ledcSetup(0, 2000, 8);
  ledcAttachPin(PIN_BUZZER, 0);
#endif
  buzzAttached = true;
}
void buzzDetach() {
  if (!buzzAttached) return;
  ledcWriteTone(BZ_ID, 0);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcDetach(PIN_BUZZER);
#else
  ledcDetachPin(PIN_BUZZER);
#endif
  buzzAttached = false;
}
void buzzInit() { buzzAttach(); }
void buzzSet(bool on) { if (!buzzAttached) return; ledcWriteTone(BZ_ID, on ? buzzFreq : 0); }
void buzzPlay(const uint16_t* p, uint8_t n, uint16_t freq = 2700, bool force = false) {
  if ((!cfg.sound && !force) || musicActive) return;
  buzzAttach();
  buzzFreq = freq;
  bz.p = p; bz.n = n; bz.i = 0; bz.t = millis(); bz.active = true;
  buzzSet(true);
}
void buzzStop() { bz.active = false; buzzSet(false); }
void buzzTick() {
  if (!bz.active) return;
  if (millis() - bz.t >= bz.p[bz.i]) {
    bz.i++;
    bz.t = millis();
    if (bz.i >= bz.n) { bz.active = false; buzzSet(false); return; }
    buzzSet((bz.i % 2) == 0);
  }
}

uint32_t phaseDurSec(Phase p) {
  if (p == PH_FOCUS) {
    if (examMode >= 1 && examMode <= 4) return (uint32_t)EXAM_MINS[examMode] * 60UL;
    return (uint32_t)cfg.focusMin * 60UL;
  }
  if (p == PH_SHORT) return (uint32_t)cfg.shortMin * 60UL;
  return (uint32_t)cfg.longMin * 60UL;
}
uint32_t timerRemainingMs() {
  if (rstate == RS_RUNNING) {
    int32_t d = (int32_t)(endMs - millis());
    return d > 0 ? (uint32_t)d : 0;
  }
  return remMs;
}

void setDefaults() {
  cfg.focusMin = 25; cfg.shortMin = 5; cfg.longMin = 15; cfg.longEvery = 4;
  cfg.goal = 8; cfg.sound = 1; cfg.autoStart = 0; cfg.bright = 3;
  cfg.weekGoal = 40; cfg.dimSec = 30; cfg.sleepMin = 5; cfg.wifiOn = 1; cfg.privacy = 1; cfg.shield = 1;
  cfg.autoBright = 0; cfg.snoozeMin = 5; cfg.fmt24 = 0; cfg.vol = 60; cfg.ledOn = 1; cfg.pinOn = 0;
  cfg.theme = 5; cfg.dispInvert = CYD_INVERT; cfg.dispBgr = CYD_BGR; cfg.ambMode = 4; cfg.rtAlert = 1; cfg.rtRgb = 1;
}
void clampSettings() {
  for (uint8_t i = 0; i < SET_N; i++) {
    SetItem& it = setItems[i];
    if (*it.val < it.lo) *it.val = it.lo;
    if (*it.val > it.hi) *it.val = it.hi;
  }
}

const char* const DEFAULT_QUOTES[] = {
  "The secret of getting ahead is getting started.",
  "Focus on being productive instead of busy.",
  "Small steps every day add up to big results.",
  "Discipline is choosing what you want most over what you want now.",
  "You don't have to be perfect to start, but you have to start.",
  "Done is better than perfect.",
  "One focused hour beats three distracted ones.",
  "Don't watch the clock. Keep going.",
  "Future you is watching. Make them proud.",
  "Start where you are. Use what you have. Do what you can."
};
const uint8_t N_DEFAULT_QUOTES = (uint8_t)(sizeof(DEFAULT_QUOTES) / sizeof(DEFAULT_QUOTES[0]));

void saveSettingsNow() { prefs.putBytes("cfg", &cfg, sizeof(cfg)); settingsDirty = false; }
void saveStatsNow()    { prefs.putBytes("stats", &st, sizeof(st)); statsDirty = false; }
void saveHistNow()     { prefs.putBytes("hist", hist, sizeof(hist)); histDirty = false; }
void saveHoursNow()    { prefs.putBytes("hours", hourSec, sizeof(hourSec)); hoursDirty = false; }
void saveQuotesNow()   { prefs.putUChar("qn", quoteCount); prefs.putBytes("quotes", quotes, sizeof(quotes)); }

void saveSnapNow() {
  TimerSnap sn;
  sn.phase = (uint8_t)phase; sn.cycle = cycleCount; sn.state = (uint8_t)rstate; sn.valid = 1 + examMode; // V13 flag 1 = Pomodoro
  sn.totalSec = phaseTotalSec;
  sn.remSec = (timerRemainingMs() + 999UL) / 1000UL;
  prefs.putBytes("snap", &sn, sizeof(sn));
}
void persistNow() {
  saveStatsNow();
  saveSnapNow();
  if (hoursDirty) saveHoursNow();
  if (histDirty)  saveHistNow();
  if (streakDirty) saveStreakNow();
  lastPersistMs = millis();
}
void seedQuotes() {
  memset(quotes, 0, sizeof(quotes));
  quoteCount = 0;
  for (uint8_t i = 0; i < N_DEFAULT_QUOTES && i < MAX_Q; i++) { strncpy(quotes[i], DEFAULT_QUOTES[i], QLEN - 1); quoteCount++; }
  saveQuotesNow();
}

void loadAll() {
  prefs.begin("focusos", false);
  setDefaults();
  String ow = prefs.getString("owkey", "");
  String loc = prefs.getString("locname", "");
  strncpy(weatherApiKey, ow.c_str(), sizeof(weatherApiKey)-1); weatherApiKey[sizeof(weatherApiKey)-1] = 0;
  strncpy(weatherLocation, loc.c_str(), sizeof(weatherLocation)-1); weatherLocation[sizeof(weatherLocation)-1] = 0;
  weatherLat = prefs.getDouble("loclat", 0.0);
  weatherLon = prefs.getDouble("loclon", 0.0);
  if (!weatherLocation[0] || (weatherLat == 0.0 && weatherLon == 0.0)) {
    strncpy(weatherLocation, "Dhaka, BD", sizeof(weatherLocation) - 1);
    weatherLat = 23.8103;
    weatherLon = 90.4125;
  }
  mapLat = prefs.getDouble("maplat", weatherLat);
  mapLon = prefs.getDouble("maplon", weatherLon);
  if (mapLat == 0.0 && mapLon == 0.0) { mapLat = weatherLat; mapLon = weatherLon; }
  mapZoom = prefs.getUChar("mapzoom", 14);
  if (mapZoom < 3 || mapZoom > 18) mapZoom = 14;
  locationConfigured = weatherLocation[0] && weatherLat >= -90.0 && weatherLat <= 90.0 && weatherLon >= -180.0 && weatherLon <= 180.0 && !(weatherLat == 0.0 && weatherLon == 0.0);
  // Load Sample study routine checkmarks
  if (prefs.getBytesLength("rtdone") == sizeof(rtDoneMask)) prefs.getBytes("rtdone", rtDoneMask, sizeof(rtDoneMask));
  rtWeekDone = prefs.getUShort("rtwkdone", 0);
  rtLastDayKey = prefs.getULong("rtdaykey", 0);
  earnedToday=prefs.getUChar("earnedDay",0);
  earnedWeeks=prefs.getUShort("earnedWk",rtWeekDone);
  petXp = prefs.getULong("petxp", 0);
  petLevel = prefs.getUShort("petlvl", 1);
  if (petLevel < 1) petLevel = 1;
  size_t n;
  n = prefs.getBytesLength("cfg");
  if (n > 0 && n <= sizeof(cfg)) prefs.getBytes("cfg", &cfg, n);
  clampSettings();
  if(!prefs.getBool("v161home",false)){cfg.ambMode=4;saveSettingsNow();prefs.putBool("v161home",true);}
  n = prefs.getBytesLength("stats");
  if (n == sizeof(st)) prefs.getBytes("stats", &st, n);
  n = prefs.getBytesLength("hist");
  if (n == sizeof(hist)) prefs.getBytes("hist", hist, n);
  n = prefs.getBytesLength("hours");
  if (n == sizeof(hourSec)) prefs.getBytes("hours", hourSec, n);
  uint8_t qn = prefs.getUChar("qn", 255);
  n = prefs.getBytesLength("quotes");
  if (qn <= MAX_Q && n == sizeof(quotes)) {
    prefs.getBytes("quotes", quotes, n);
    quoteCount = qn;
    for (uint8_t i = 0; i < MAX_Q; i++) quotes[i][QLEN - 1] = 0;
  } else seedQuotes();

  phaseTotalSec = phaseDurSec(PH_FOCUS);
  remMs = phaseTotalSec * 1000UL;
  TimerSnap sn;
  n = prefs.getBytesLength("snap");
  if (n == sizeof(sn)) {
    prefs.getBytes("snap", &sn, n);
    if (sn.valid>=1 && sn.valid<=5 && sn.phase <= 2 && sn.state <= 2 && sn.totalSec >= 1 && sn.totalSec <= 10800UL && sn.remSec <= sn.totalSec) {
      examMode=sn.valid-1;
      phase = (Phase)sn.phase;
      cycleCount = sn.cycle;
      if (sn.state == RS_IDLE) {
        phaseTotalSec = phaseDurSec(phase);
        remMs = phaseTotalSec * 1000UL;
        rstate = RS_IDLE;
      } else {
        phaseTotalSec = sn.totalSec;
        remMs = sn.remSec * 1000UL;
        if (remMs == 0) remMs = 1000;
        rstate = RS_PAUSED;
        if (sn.state == RS_RUNNING) {
          restoredFlag = true;
          if (phase == PH_FOCUS) { st.interrupted++; statsDirty = true; }
          toastMs("Restored: paused", 4000);
        }
      }
    }
  }
  if (statsDirty) saveStatsNow();
}
void persistTick() {
  uint32_t now = millis();
  if (settingsDirty && now - settingsDirtyAt >= 2000) saveSettingsNow();
  if (rstate == RS_RUNNING && now - lastPersistMs >= PERSIST_INTERVAL_MS) persistNow();
}

uint32_t todayKey() {
  return (uint32_t)(tmNow.tm_year + 1900) * 10000UL + (uint32_t)(tmNow.tm_mon + 1) * 100UL + (uint32_t)tmNow.tm_mday;
}
void pushHist() {
  if (st.dayKey == 0) return;
  if (st.sessions == 0 && st.focusSec < 60) return;
  for (int i = HIST_DAYS - 1; i > 0; i--) hist[i] = hist[i - 1];
  uint32_t fm = st.focusSec / 60UL;
  hist[0].day = st.dayKey;
  hist[0].sessions = st.sessions;
  hist[0].focusMin = (uint16_t)(fm > 65535UL ? 65535UL : fm);
  histDirty = true;
}
void rolloverTo(uint32_t key) {
  if (st.dayKey != 0 && st.dayKey != key) { pushHist(); st.sessions = 0; st.focusSec = 0; st.breakSec = 0; }
  st.dayKey = key;
  statsDirty = true;
  persistNow();
  uiDirty = true;
}
void clockTick() {
  uint32_t now = millis();
  if (now - lastClockMs < 500) return;
  lastClockMs = now;
  time_t t = time(nullptr);
  if (t > 1700000000L) {
    localtime_r(&t, &tmNow);
    timeValid = true;
    uint32_t key = todayKey();
    if (key != st.dayKey) rolloverTo(key);
    weekRoll();
  }
}

int32_t daysFromCivil(int y, int m, int d) {
  y -= (m <= 2);
  int era = (y >= 0 ? y : y - 399) / 400;
  int yoe = y - era * 400;
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int32_t)(era * 146097 + doe - 719468);
}
int32_t todayIdx() { return daysFromCivil(tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday); }

uint32_t parseIso(const char* s) {
  if (!s || strlen(s) < 19) return 0;
  int Y, M, D, h, m, sec;
  if (sscanf(s, "%4d-%2d-%2d%*c%2d:%2d:%2d", &Y, &M, &D, &h, &m, &sec) != 6) return 0;
  if (Y < 2020 || M < 1 || M > 12 || D < 1 || D > 31) return 0;
  const char* p = s + 19;
  if (*p == '.') { p++; while (*p >= '0' && *p <= '9') p++; }
  long off = 0;
  if (*p == '+' || *p == '-') {
    int th = 0, tm = 0;
    sscanf(p + 1, "%2d:%2d", &th, &tm);
    off = (th * 3600L + tm * 60L) * (*p == '+' ? 1 : -1);
  }
  long long e = (long long)daysFromCivil(Y, M, D) * 86400LL + h * 3600LL + m * 60LL + sec - off;
  return e > 0 ? (uint32_t)e : 0;
}

void saveTodos()       { prefs.putUChar("tn", todoCount); prefs.putBytes("todo", todos, sizeof(todos)); }
void saveStreakNow()   { prefs.putBytes("streak", &sg, sizeof(sg)); streakDirty = false; }
void saveWifiSlots()   { prefs.putBytes("wifi", wslot, sizeof(wslot)); }

void wifiSeedFromSketch() {
  if (!WIFI_SSID[0] || strcmp(WIFI_SSID, "YOUR_WIFI_NAME") == 0) return;
  int idx = -1;
  for (int i = 0; i < 3; i++) if (strcmp(wslot[i].ssid, WIFI_SSID) == 0) idx = i;
  if (idx < 0) for (int i = 0; i < 3; i++) if (!wslot[i].ssid[0]) { idx = i; break; }
  if (idx < 0) idx = 0;
  if (strcmp(wslot[idx].ssid, WIFI_SSID) == 0 && strcmp(wslot[idx].pass, WIFI_PASS) == 0) return;
  strncpy(wslot[idx].ssid, WIFI_SSID, 32); wslot[idx].ssid[32] = 0;
  strncpy(wslot[idx].pass, WIFI_PASS, 64); wslot[idx].pass[64] = 0;
  saveWifiSlots();
}

void loadExtras() {
  size_t n = prefs.getBytesLength("todo");
  uint8_t tn = prefs.getUChar("tn", 0);
  if (n == sizeof(todos) && tn <= 8) {
    prefs.getBytes("todo", todos, n);
    todoCount = tn;
    for (uint8_t i = 0; i < 8; i++) todos[i].text[40] = 0;
  }
  n = prefs.getBytesLength("streak");
  if (n == sizeof(sg)) prefs.getBytes("streak", &sg, n);
  n = prefs.getBytesLength("wifi");
  if (n == sizeof(wslot)) prefs.getBytes("wifi", wslot, n);
  for (uint8_t i = 0; i < 3; i++) { wslot[i].ssid[32] = 0; wslot[i].pass[64] = 0; }
  wifiSeedFromSketch();
  n = prefs.getBytesLength("alarms");
  if (n == sizeof(alarms)) prefs.getBytes("alarms", alarms, n);
  n = prefs.getBytesLength("rems");
  if (n == sizeof(rems)) prefs.getBytes("rems", rems, n);
  for (uint8_t i = 0; i < 6; i++)  alarms[i].label[13] = 0;
  for (uint8_t i = 0; i < 10; i++) rems[i].text[41] = 0;
  pinHash = prefs.getUInt("pinh", 0);
  pinSalt = prefs.getUInt("pins", 0);
  if (!pinHash) cfg.pinOn = 0;
  char pin[8] = "";
  size_t pl = prefs.getString("pin", pin, sizeof(pin));
  bool ok = (pl == 4);
  for (uint8_t i = 0; ok && i < 4; i++) if (pin[i] < '0' || pin[i] > '9') ok = false;
  if (ok) memcpy(dashPin, pin, 5);
  else {
    snprintf(dashPin, sizeof(dashPin), "%04lu", UL(esp_random() % 10000UL));
    prefs.putString("pin", dashPin);
  }
}

static uint8_t autoLevel = 150;

int32_t weekStart(int32_t idx) { return idx - ((idx + 3) % 7); }
void weekRoll() {
  if (!timeValid) return;
  uint32_t wk = (uint32_t)weekStart(todayIdx());
  if (sg.weekKey == wk) return;
  if (sg.weekKey != 0) { sg.weekSessions = 0; sg.weekFocusSec = 0; }
  sg.weekKey = wk;
  streakDirty = true;
}
void streakOnSession() {
  if (sg.weekSessions < 65535) sg.weekSessions++;
  streakDirty = true;
  if (!timeValid) return;
  uint32_t t = (uint32_t)todayIdx();
  if (st.sessions >= cfg.goal && sg.lastGoalDay != t) {
    if (sg.lastGoalDay == t - 1) sg.cur++; else sg.cur = 1;
    sg.lastGoalDay = t;
    if (sg.cur > sg.best) sg.best = sg.cur;
  }
}
uint16_t streakNow() {
  if (sg.lastGoalDay == 0) return 0;
  if (!timeValid) return sg.cur;
  uint32_t t = (uint32_t)todayIdx();
  return (sg.lastGoalDay == t || sg.lastGoalDay == t - 1) ? sg.cur : 0;
}

void wakeDisplay() {
  lastInputMs = millis();
  if (displayAsleep) {
    displayAsleep = false;
    if (locked && screen != SC_LOCK) navTo(SC_LOCK);
  }
  dimmed = false;
  applyBrightness();
  uiDirty = true;
}
void powerTick() {
  if (musicActive || ringKind || screen == SC_MATRIX || screen == SC_AMBIENT) return;
  uint32_t idle = millis() - lastInputMs;
  if (screen == SC_READER) idle /= 4;
  if (!displayAsleep && cfg.sleepMin && idle >= (uint32_t)cfg.sleepMin * 60000UL) {
    displayAsleep = true;
    if (cfg.pinOn && pinHash) locked = true;
    applyBrightness();
    return;
  }
  if (!displayAsleep && !dimmed && cfg.dimSec && idle >= (uint32_t)cfg.dimSec * 1000UL) { dimmed = true; applyBrightness(); }
}

const char* const TIPS_SHORT[] = {
  "20-20-20: look at something 20 feet away for 20 seconds.", "Drink a glass of water.",
  "Stand up and stretch your arms overhead.", "Roll your shoulders and neck slowly.",
  "Breathe in 4, hold 4, out 6. Repeat five times.", "Look out of a window and rest your eyes.",
  "Walk around the room for a minute.", "Straighten your back and relax your jaw."
};
const char* const TIPS_LONG[] = {
  "Take a short walk and get some fresh air.", "Have a healthy snack and some water.",
  "Do 10 squats or a few stretches.", "Tidy your desk and plan the next session.",
  "Rest your eyes. Avoid scrolling your phone.", "Write down what you finished, then relax."
};
const uint8_t N_TIPS_SHORT = (uint8_t)(sizeof(TIPS_SHORT) / sizeof(TIPS_SHORT[0]));
const uint8_t N_TIPS_LONG  = (uint8_t)(sizeof(TIPS_LONG) / sizeof(TIPS_LONG[0]));
const char* coachTip() { return (phase == PH_LONG) ? TIPS_LONG[coachIdx % N_TIPS_LONG] : TIPS_SHORT[coachIdx % N_TIPS_SHORT]; }

void creditSecond() {
  if (phase == PH_FOCUS) {
    st.focusSec++; st.lifeFocusSec++; sg.weekFocusSec++;
    streakDirty = true;
    if (timeValid && tmNow.tm_hour >= 0 && tmNow.tm_hour < 24) { hourSec[tmNow.tm_hour]++; hoursDirty = true; }
  } else st.breakSec++;
  statsDirty = true;
}
void timerStart() {
  if (rstate == RS_RUNNING) return;
  if (remMs == 0) remMs = phaseTotalSec * 1000UL;
  uint32_t now = millis();
  endMs = now + remMs;
  lastTickMs = now;
  rstate = RS_RUNNING;
  restoredFlag = false;
  // BAT follows the real Pomodoro state: focused while a focus session runs.
  if (phase == PH_FOCUS) cyberPet.setContext(ANIM_READING);
  else cyberPet.clearContext();
}
void enterPhase(Phase p, bool run) {
  phase = p;
  phaseTotalSec = phaseDurSec(p);
  remMs = phaseTotalSec * 1000UL;
  rstate = RS_IDLE;
  restoredFlag = false;
  examWarnMask = 0;
  if (run) timerStart();
  else cyberPet.clearContext();
}
void timerComplete() {
  Phase next;
  if (phase == PH_FOCUS) {
    st.sessions++; st.lifeSessions++;
    if (st.sessions > st.bestSessions) st.bestSessions = st.sessions;
    streakOnSession();
    uint16_t xpGain = (examMode == 1 || examMode == 2) ? 80 : ((examMode == 3 || examMode == 4) ? 120 : 50);
    petAwardXp(xpGain);
    cycleCount++;
    if (cycleCount >= cfg.longEvery) { next = PH_LONG; cycleCount = 0; } else next = PH_SHORT;
    if (st.sessions == cfg.goal) { BUZZ(PAT_GOAL); toastMs("Goal reached! +XP", 4000); }
    else if (examMode) { BUZZ(PAT_GOAL); toastMs("Mock complete! +XP", 4000); }
    else { BUZZ(PAT_FOCUS_DONE); toastMs("Focus done! +50 XP", 4000); }
  } else {
    next = PH_FOCUS;
    BUZZ(PAT_BREAK_DONE);
    toastMs("Break over!", 4000);
  }
  statsDirty = true;
  enterPhase(next, cfg.autoStart != 0);
  cyberPet.celebrate();
  persistNow();
  wakeDisplay();
  if (next != PH_FOCUS && (screen == SC_HOME || screen == SC_FOCUS)) { coachIdx++; navTo(SC_COACH); }
  else if (next == PH_FOCUS && screen == SC_COACH) goHome();
  uiDirty = true;
}
void timerTick() {
  if (rstate != RS_RUNNING) return;
  uint32_t now = millis();
  while ((uint32_t)(now - lastTickMs) >= 1000UL) {
    lastTickMs += 1000UL;
    if ((int32_t)(lastTickMs - endMs) > 0) break;
    creditSecond();
  }
  if (phase == PH_FOCUS && examMode > 0) {
    uint32_t remS = (timerRemainingMs() + 999UL) / 1000UL;
    if (remS <= 300UL && remS > 60UL && !(examWarnMask & 1)) {
      examWarnMask |= 1; BUZZ(PAT_CHAT); toastMs("5 min left!", 2500);
    } else if (remS <= 60UL && remS > 0 && !(examWarnMask & 2)) {
      examWarnMask |= 2; BUZZ(PAT_RING0); toastMs("FINAL MINUTE!", 2500);
    }
  }
  if ((int32_t)(endMs - now) <= 0) timerComplete();
}
void actStartOrResume() {
  if (rstate == RS_RUNNING) { toast("Already running"); return; }
  bool resuming = (rstate == RS_PAUSED);
  timerStart();
  BUZZ(PAT_TAP);
  toast(resuming ? "Resumed" : "Started");
  saveSnapNow();
  uiDirty = true;
}
void actPause() {
  if (rstate != RS_RUNNING) { toast("Not running"); return; }
  remMs = timerRemainingMs();
  rstate = RS_PAUSED;
  cyberPet.clearContext();
  BUZZ(PAT_TAP);
  toast("Paused");
  persistNow();
  uiDirty = true;
}
void actReset() {
  if (phase == PH_FOCUS && rstate != RS_IDLE && !restoredFlag) { st.interrupted++; statsDirty = true; }
  enterPhase(phase, false);
  cyberPet.clearContext();
  toast("Phase reset");
  persistNow();
  uiDirty = true;
}
void actSkip() {
  Phase next;
  if (phase == PH_FOCUS) { st.skipped++; statsDirty = true; next = PH_SHORT; } else next = PH_FOCUS;
  enterPhase(next, cfg.autoStart != 0);
  toast("Phase skipped");
  persistNow();
  uiDirty = true;
}
void applyBrightness() {
  static const uint8_t lv[5] = { 25, 70, 120, 190, 255 };
  uint8_t b = cfg.bright;
  if (b < 1) b = 1;
  if (b > 5) b = 5;
  uint8_t v = dimmed ? 6 : (cfg.autoBright ? autoLevel : lv[b - 1]);
  if (displayAsleep) v = 0;
  lcd.setBrightness(v);
}
void settingsChanged() {
  if (rstate == RS_IDLE) { phaseTotalSec = phaseDurSec(phase); remMs = phaseTotalSec * 1000UL; }
  applyTheme(cfg.theme);
  lcd.setDisplayFlags(cfg.dispInvert != 0, cfg.dispBgr != 0);
  applyBrightness();
  settingsDirty = true;
  settingsDirtyAt = millis();
  uiDirty = true;
}

// ===================== CYD HARDWARE =====================
struct TouchCal { float ax0, kx, ay0, ky; uint8_t swap, valid; };
TouchCal tcal = { 0, 0, 0, 0, 0, 0 };
void musicStop();

static uint16_t tsXfer(uint8_t cmd) {
  digitalWrite(T_CS, LOW);
  for (int i = 7; i >= 0; i--) {
    digitalWrite(T_MOSI, (cmd >> i) & 1);
    digitalWrite(T_CLK, HIGH); delayMicroseconds(1);
    digitalWrite(T_CLK, LOW);  delayMicroseconds(1);
  }
  uint16_t v = 0;
  for (int i = 0; i < 16; i++) {
    digitalWrite(T_CLK, HIGH); delayMicroseconds(1);
    v = (uint16_t)((v << 1) | digitalRead(T_MISO));
    digitalWrite(T_CLK, LOW);  delayMicroseconds(1);
  }
  digitalWrite(T_CS, HIGH);
  return (v >> 3) & 0x0FFF;
}
void touchInit() {
  pinMode(T_CS, OUTPUT);   digitalWrite(T_CS, HIGH);
  pinMode(T_CLK, OUTPUT);  digitalWrite(T_CLK, LOW);
  pinMode(T_MOSI, OUTPUT); digitalWrite(T_MOSI, LOW);
  pinMode(T_MISO, INPUT);
  pinMode(T_IRQ, INPUT);
}
bool touchRaw(int& rx, int& ry) {
  int z = (int)tsXfer(0xB1) + 4095 - (int)tsXfer(0xC1);
  if (z < 450) return false;
  tsXfer(0xD1); tsXfer(0x91);
  int xs[5], ys[5];
  for (int i = 0; i < 5; i++) { xs[i] = tsXfer(0xD1); ys[i] = tsXfer(0x91); }
  for (int i = 0; i < 4; i++) for (int j = i + 1; j < 5; j++) {
    if (xs[j] < xs[i]) { int t = xs[i]; xs[i] = xs[j]; xs[j] = t; }
    if (ys[j] < ys[i]) { int t = ys[i]; ys[i] = ys[j]; ys[j] = t; }
  }
  z = (int)tsXfer(0xB1) + 4095 - (int)tsXfer(0xC1);
  if (z < 450) return false;
  rx = xs[2]; ry = ys[2];
  return true;
}
void touchMap(int rx, int ry, int& sx, int& sy) {
  float a = tcal.swap ? (float)ry : (float)rx;
  float b = tcal.swap ? (float)rx : (float)ry;
  sx = (int)(20.0f + (a - tcal.ax0) * tcal.kx);
  sy = (int)(20.0f + (b - tcal.ay0) * tcal.ky);
  if (sx < 0) sx = 0;
  if (sy < 0) sy = 0;
  if (sx > lcd.width() - 1)  sx = lcd.width() - 1;
  if (sy > lcd.height() - 1) sy = lcd.height() - 1;
}
bool touchCalibrate(const int raw[3][2]) {
  float dxr = (float)(raw[1][0] - raw[0][0]), dyr = (float)(raw[1][1] - raw[0][1]);
  tcal.swap = (fabsf(dyr) > fabsf(dxr)) ? 1 : 0;
  float ax0 = tcal.swap ? raw[0][1] : raw[0][0];
  float ax1 = tcal.swap ? raw[1][1] : raw[1][0];
  float ay0 = tcal.swap ? raw[0][0] : raw[0][1];
  float ay2 = tcal.swap ? raw[2][0] : raw[2][1];
  if (fabsf(ax1 - ax0) < 300 || fabsf(ay2 - ay0) < 300) return false;
  tcal.ax0 = ax0; tcal.kx = (float)(lcd.width() - 40) / (ax1 - ax0);
  tcal.ay0 = ay0; tcal.ky = (float)(lcd.height() - 40) / (ay2 - ay0);
  tcal.valid = 1;
  prefs.putBytes("tcal", &tcal, sizeof(tcal));
  return true;
}
void touchLoadCal() { if (prefs.getBytesLength("tcal") == sizeof(tcal)) prefs.getBytes("tcal", &tcal, sizeof(tcal)); }

static int ldrSmooth = -1;
static uint32_t lastAmbientMs = 0;
int ldrValue() { return ldrSmooth < 0 ? 0 : ldrSmooth; }
void ambientTick() {
  uint32_t now = millis();
  if (now - lastAmbientMs < 400) return;
  lastAmbientMs = now;
  int v = analogRead(PIN_LDR);
#if LDR_INVERT
  v = 4095 - v;
#endif
  ldrSmooth = (ldrSmooth < 0) ? v : (ldrSmooth * 7 + v) / 8;
  if (!cfg.autoBright) return;
  int lvl = 20 + (int)((long)ldrSmooth * 235L / 2000L);
  if (lvl > 255) lvl = 255;
  if (lvl < 20) lvl = 20;
  if (abs(lvl - (int)autoLevel) > 6) { autoLevel = (uint8_t)lvl; applyBrightness(); }
}
void ledSet(bool r, bool g, bool b) {
  digitalWrite(PIN_LED_R, r ? LOW : HIGH);
  digitalWrite(PIN_LED_G, g ? LOW : HIGH);
  digitalWrite(PIN_LED_B, b ? LOW : HIGH);
}
void ledTick() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 100) return;
  last = now;
  if (!cfg.ledOn) { ledSet(false, false, false); return; }
  if (ringKind) { ledSet((now / 250) % 2 == 0, false, false); return; }
  if (chatStatus != CHAT_OUT && chatC.totalUnread > 0) { ledSet(false, false, (now % 3000) < 150); return; }
  if (cfg.rtRgb && timeValid && !displayAsleep) {
    uint8_t dIdx = rtDayFromWday(tmNow.tm_wday);
    bool isAct = false;
    uint8_t sIdx = rtActiveSlot(tmNow, &isAct);
    if (isAct && !(rtDoneMask[dIdx] & (1U << sIdx))) {
      char s1[24], s2[36]; uint8_t kind = RTK_REST;
      rtGetSlot(dIdx, sIdx, s1, sizeof(s1), s2, sizeof(s2), &kind);
      // Soft ambient pulse (250ms on every 1.6s) so desk glow is calm & clear
      bool pulse = (now % 1600) < 280;
      if (pulse) {
        switch (kind) {
          case RTK_CORE:    ledSet(false, true, true);  return; // Cyan
          case RTK_TUITION: ledSet(true, true, false);  return; // Yellow
          case RTK_BGS:     ledSet(true, false, true);  return; // Magenta
          case RTK_LANG:    ledSet(false, false, true); return; // Blue
          case RTK_TEST:    ledSet(false, true, false); return; // Green
          default: break;
        }
      }
    }
  }
  ledSet(false, false, false);
}
void routineAlertTick() {
  if (!cfg.rtAlert || !timeValid || ringKind) return;
  static uint32_t lastCheck = 0;
  uint32_t now = millis();
  if (now - lastCheck < 5000UL) return;
  lastCheck = now;
  uint8_t dIdx = rtDayFromWday(tmNow.tm_wday);
  int curMin = tmNow.tm_hour * 60 + tmNow.tm_min;
  uint32_t dk = todayKey();
  for (uint8_t s = 0; s < RT_SLOTS; s++) {
    int diff = (int)RT_WINDOWS[s].startMin - curMin;
    if (diff == 5 || diff == 4) {
      uint32_t key = dk * 10UL + s;
      if (rtAlertedKey != key) {
        rtAlertedKey = key;
        char subj[24], det[36]; uint8_t kind = 0;
        rtGetSlot(dIdx, s, subj, sizeof(subj), det, sizeof(det), &kind);
        if (kind != RTK_REST) {
          char msg[44];
          snprintf(msg, sizeof(msg), "In 5m: %s", subj);
          toastMs(msg, 4500);
          BUZZ(PAT_CHAT);
          wakeDisplay();
        }
      }
      break;
    }
  }
}
void ringStop(bool snooze);
void musicTogglePause();
void bootButtonTick() {
  static bool prev = false;
  static uint32_t downAt = 0;
  bool dn = (digitalRead(PIN_BOOT) == LOW);
  if (dn && !prev) downAt = millis();
  if (!dn && prev && millis() - downAt > 40 && millis() - downAt < 800) {
    wakeDisplay();
    if (ringKind) ringStop(false);
    else if (musicActive) musicTogglePause();
  }
  prev = dn;
}

// ===================== ALARMS, REMINDERS, PIN, CLOCK =====================
void alarmsSave() { prefs.putBytes("alarms", alarms, sizeof(alarms)); }
void remsSave()   { prefs.putBytes("rems", rems, sizeof(rems)); }
uint32_t pinHashOf(const char* pin, uint32_t salt) {
  uint32_t h = 2166136261u ^ salt;
  for (; *pin; pin++) { h ^= (uint8_t)*pin; h *= 16777619u; }
  h ^= (salt >> 7);
  return h ? h : 1;
}
bool pinCheck(const char* pin) { return pinHash && pinHashOf(pin, pinSalt) == pinHash; }
void pinSet(const char* pin) {
  pinSalt = esp_random();
  pinHash = pinHashOf(pin, pinSalt);
  prefs.putUInt("pinh", pinHash);
  prefs.putUInt("pins", pinSalt);
  cfg.pinOn = 1;
  settingsDirty = true; settingsDirtyAt = millis();
}
void pinClear() {
  pinHash = 0;
  prefs.remove("pinh");
  cfg.pinOn = 0;
  locked = false;
  settingsDirty = true; settingsDirtyAt = millis();
}
void setClockLocal(int y, int mo, int d, int h, int mi) {
  long long e = (long long)daysFromCivil(y, mo, d) * 86400LL + h * 3600LL + mi * 60LL - GMT_OFFSET_SEC;
  struct timeval tv;
  tv.tv_sec = (time_t)e;
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
  lastClockMs = 0;
}
int8_t freeAlarmSlot() { for (uint8_t i = 0; i < 6; i++) if (!alarms[i].used) return (int8_t)i; return -1; }
int8_t freeRemSlot()   { for (uint8_t i = 0; i < 10; i++) if (!rems[i].used) return (int8_t)i; return -1; }
void alarmDaysText(uint8_t d, char* out, size_t n) {
  static const char* const nm[7] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
  if (d == 0) { snprintf(out, n, "Once"); return; }
  if (d == 0x7F) { snprintf(out, n, "Every day"); return; }
  if (d == 0x1F) { snprintf(out, n, "Weekdays"); return; }
  if (d == 0x60) { snprintf(out, n, "Weekend"); return; }
  size_t o = 0;
  out[0] = 0;
  for (uint8_t i = 0; i < 7 && o + 5 < n; i++) if (d & (1 << i)) o += snprintf(out + o, n - o, "%s%.2s", o ? "," : "", nm[i]);
}
void fmtClock(int h, int m, char* out, size_t n) {
  if (cfg.fmt24) snprintf(out, n, "%02d:%02d", h, m);
  else snprintf(out, n, "%d:%02d %s", (h % 12) == 0 ? 12 : h % 12, m, h < 12 ? "AM" : "PM");
}
void ringStart(uint8_t kind, uint8_t idx) {
  if (musicActive) musicStop();
  ringKind = kind; ringIdx = idx; ringSince = millis();
  cyberPet.startle();
  wakeDisplay();
  navTo(SC_RING);
}
void ringStop(bool snooze) {
  if (!ringKind) return;
  buzzStop();
  if (snooze && timeValid) {
    snoozeKind = ringKind; snoozeIdx = ringIdx;
    snoozeAt = (uint32_t)time(nullptr) + (uint32_t)cfg.snoozeMin * 60UL;
  }
  ringKind = 0;
  if (locked) navTo(SC_LOCK); else goHome();
}
void ringSoundTick() {
  if (!ringKind || bz.active) return;
  uint8_t tone = (ringKind == 1) ? alarms[ringIdx].tone : 2;
  if (tone == 0)      buzzPlay(PAT_RING0, sizeof(PAT_RING0) / sizeof(PAT_RING0[0]), 2700, true);
  else if (tone == 1) buzzPlay(PAT_RING1, sizeof(PAT_RING1) / sizeof(PAT_RING1[0]), 2000, true);
  else                buzzPlay(PAT_RING2, sizeof(PAT_RING2) / sizeof(PAT_RING2[0]), 3200, true);
}
void alarmTick() {
  static uint32_t lastChk = 0, lastKey = 0;
  uint32_t ms = millis();
  if (ms - lastChk < 500) return;
  lastChk = ms;
  ringSoundTick();
  if (!timeValid) return;
  uint32_t nowE = (uint32_t)time(nullptr);
  if (ringKind) { if (ms - ringSince > 180000UL) ringStop(false); return; }
  if (snoozeAt && nowE >= snoozeAt) { snoozeAt = 0; ringStart(snoozeKind, snoozeIdx); return; }
  uint32_t key = todayKey() * 1440UL + (uint32_t)(tmNow.tm_hour * 60 + tmNow.tm_min);
  if (key != lastKey) {
    lastKey = key;
    for (uint8_t i = 0; i < 6; i++) {
      Alarm& a = alarms[i];
      if (!a.used || !a.on || a.hour != tmNow.tm_hour || a.minute != tmNow.tm_min) continue;
      if (a.days && !(a.days & (1 << ((tmNow.tm_wday + 6) % 7)))) continue;
      if (a.days == 0) { a.on = 0; alarmsSave(); }
      ringStart(1, i);
      return;
    }
  }
  for (uint8_t i = 0; i < 10; i++) {
    Reminder& r = rems[i];
    if (!r.used || r.done || !r.when || nowE < r.when) continue;
    r.done = 1;
    remsSave();
    if (nowE - r.when < 3600UL) { ringStart(2, i); return; }
  }
}

// ===================== WI-FI MANAGER =====================
static uint8_t  wifiTrying = 255, wifiSkip = 0;
static uint32_t wifiStateAt = 0, wifiLastScan = 0;
bool wifiPickerOpen = false;

void onWifiUp() {
  configTime(GMT_OFFSET_SEC, 0, NTP_SERVER_1, NTP_SERVER_2);
  MDNS.end();
  if (MDNS.begin(HOST_NAME)) MDNS.addService("http", "tcp", 80);
  if (!serverStarted) { server.begin(); serverStarted = true; }
  IPAddress ip = WiFi.localIP();
  Serial.printf("Wi-Fi connected. Dashboard: http://%u.%u.%u.%u/  (or http://%s.local/)\n",
                (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3], HOST_NAME);
}
bool wifiHasSlots() { for (uint8_t i = 0; i < 3; i++) if (wslot[i].ssid[0]) return true; return false; }
void wifiStart() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOST_NAME);
  WiFi.setAutoReconnect(false);
  wifiState = WS_IDLE;
  wifiLastScan = 0;
  wifiSkip = 0;
  wifiStateAt = millis();
}
void wifiStop() {
  MDNS.end();
  if (serverStarted) { server.stop(); serverStarted = false; }
  WiFi.scanDelete();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiState = WS_OFF;
  wifiUp = false;
  wifiWasUp = false;
  uiDirty = true;
}
void wifiForceReconnect() {
  if (!cfg.wifiOn || wifiState == WS_OFF) return;
  if (wifiState == WS_SCAN) WiFi.scanDelete();
  WiFi.disconnect();
  wifiState = WS_IDLE;
  wifiLastScan = 0;
  wifiSkip = 0;
}
void wifiTick() {
  uint32_t now = millis();
  if (!cfg.wifiOn) { if (wifiState != WS_OFF) wifiStop(); return; }
  if (wifiState == WS_OFF) wifiStart();
  bool up = (WiFi.status() == WL_CONNECTED);
  if (up) {
    if (wifiState != WS_UP) { wifiState = WS_UP; wifiSkip = 0; onWifiUp(); uiDirty = true; }
    wifiUp = true;
    wifiWasUp = true;
    return;
  }
  wifiUp = false;
  if (wifiPickerOpen && wifiState != WS_UP) return;
  if (wifiState == WS_UP) { wifiState = WS_CONN; wifiStateAt = now; WiFi.reconnect(); uiDirty = true; return; }
  switch (wifiState) {
    case WS_IDLE:
      if (!wifiHasSlots()) return;
      if (wifiLastScan == 0 || now - wifiLastScan >= 8000UL) {
        wifiLastScan = now ? now : 1;
        WiFi.scanNetworks(true);
        wifiState = WS_SCAN;
        wifiStateAt = now;
      }
      break;
    case WS_SCAN: {
      int n = WiFi.scanComplete();
      if (n == WIFI_SCAN_RUNNING) { if (now - wifiStateAt > 12000UL) { WiFi.scanDelete(); wifiState = WS_IDLE; } break; }
      if (n < 0) { WiFi.scanDelete(); wifiState = WS_IDLE; break; }
      int best = -1, bestRssi = -1000;
      for (int i = 0; i < n; i++) {
        String found = WiFi.SSID(i);
        int r = WiFi.RSSI(i);
        for (uint8_t k = 0; k < 3; k++) {
          if (!wslot[k].ssid[0] || (wifiSkip & (1 << k))) continue;
          if (strcmp(found.c_str(), wslot[k].ssid) == 0 && r > bestRssi) { best = k; bestRssi = r; }
        }
      }
      WiFi.scanDelete();
      if (best < 0) { wifiSkip = 0; wifiState = WS_IDLE; break; }
      wifiTrying = (uint8_t)best;
      WiFi.begin(wslot[best].ssid, wslot[best].pass[0] ? wslot[best].pass : nullptr);
      wifiState = WS_CONN;
      wifiStateAt = now;
      uiDirty = true;
      break;
    }
    case WS_CONN:
      if (now - wifiStateAt > 15000UL) {
        if (wifiTrying < 3) wifiSkip |= (uint8_t)(1 << wifiTrying);
        WiFi.disconnect();
        wifiState = WS_IDLE;
        wifiLastScan = (now - 5000UL) ? (now - 5000UL) : 1;
      }
      break;
    default: break;
  }
}

// ===================== CHAT NOW CLIENT (own task, core 0) =====================
struct ChatGuard {
  bool ok;
  ChatGuard()  { ok = chatMutex && xSemaphoreTake(chatMutex, pdMS_TO_TICKS(40)) == pdTRUE; }
  ~ChatGuard() { if (ok) xSemaphoreGive(chatMutex); }
};
const char* jsonFindKey(const char* s, const char* end, const char* key) {
  size_t kl = strlen(key);
  for (const char* p = s; p + kl + 3 < end; p++) {
    if (*p == '"' && strncmp(p + 1, key, kl) == 0 && p[kl + 1] == '"') {
      const char* q = p + kl + 2;
      while (q < end && *q == ' ') q++;
      if (q < end && *q == ':') { q++; while (q < end && *q == ' ') q++; return q; }
    }
  }
  return nullptr;
}
bool jsonGetStr(const char* s, const char* end, const char* key, char* out, size_t n) {
  out[0] = 0;
  const char* p = jsonFindKey(s, end, key);
  if (!p || p >= end || *p != '"') return false;
  p++;
  size_t o = 0;
  while (p < end && *p != '"') {
    char c = *p++;
    if (c == '\\' && p < end) {
      char e = *p++;
      if (e == 'n' || e == 'r' || e == 't') c = ' ';
      else if (e == 'u') { if (p + 4 <= end) p += 4; c = '?'; }
      else c = e;
    }
    if ((uint8_t)c >= 0x80) continue;
    if ((uint8_t)c < 32) c = ' ';
    if (o + 1 < n) out[o++] = c;
  }
  out[o] = 0;
  return true;
}
long jsonGetNum(const char* s, const char* end, const char* key, long def) {
  const char* p = jsonFindKey(s, end, key);
  return p ? strtol(p, nullptr, 10) : def;
}
bool jsonGetBool(const char* s, const char* end, const char* key) {
  const char* p = jsonFindKey(s, end, key);
  return p && strncmp(p, "true", 4) == 0;
}
int jsonEachObject(const char* body, ObjCb cb) {
  int depth = 0, cnt = 0;
  bool inStr = false, esc = false;
  const char* start = nullptr;
  for (const char* p = body; *p; p++) {
    char c = *p;
    if (inStr) { if (esc) esc = false; else if (c == '\\') esc = true; else if (c == '"') inStr = false; continue; }
    if (c == '"') { inStr = true; continue; }
    if (c == '{') { if (depth == 0) start = p; depth++; }
    else if (c == '}' && depth > 0) { depth--; if (depth == 0 && start) { cb(start, p + 1); cnt++; start = nullptr; } }
  }
  return cnt;
}

static WiFiClientSecure chatTls;
static Preferences cprefs;
#define CHAT_BUF_SZ 5600
static char*    chatBuf = nullptr;    // heap-allocated only during active chat HTTP calls (saves 5.6 KB .dram0.bss)
static char     chatAccess[1400];
static char     chatRefresh[200];
static char     chatUid[40];
static uint32_t chatTokenExpAt = 0;
static uint32_t chatAlertTs = 0;
static uint32_t chatNowEp = 0;
volatile uint8_t chatSendResult = 0;
volatile bool chatFast = false;
static ChatCache chatTmp;
static char     memId[24][37];
static uint32_t memRead[24];
static bool     memMuted[24];
static uint8_t  memN = 0;

static bool chatBufEnsure() {
  if (!chatBuf) chatBuf = (char*)malloc(CHAT_BUF_SZ);
  return chatBuf != nullptr;
}
static void chatBufFree() {
  chatTls.stop();
  if (chatBuf) { free(chatBuf); chatBuf = nullptr; }
}
static void chatFail(int code) {
  chatStatus = CHAT_ERR;
  if (code <= 0) strcpy(chatErr, "Network error");
  else if (code == 429) strcpy(chatErr, "Too many tries, wait");
  else snprintf(chatErr, sizeof(chatErr), "Server error %d", code);
}
static void chatCacheClear() { ChatGuard g; memset(&chatC, 0, sizeof(chatC)); chatNewCount = 0; }
static void chatClearTokens() {
  cprefs.remove("rt"); cprefs.remove("uid"); cprefs.remove("user");
  chatRefresh[0] = 0; chatAccess[0] = 0; chatUid[0] = 0; chatUser[0] = 0;
}
static int chatHttp(bool post, const char* path, bool userToken, const char* payload) {
  if (!*SUPABASE_URL || !*SUPABASE_KEY || !chatBufEnsure()) return -1;
  chatBuf[0] = 0;
  char url[420];
  snprintf(url, sizeof(url), "%s%s", SUPABASE_URL, path);
  HTTPClient http;
  http.useHTTP10(true);
  http.setConnectTimeout(8000);
  http.setTimeout(10000);
  if (!http.begin(chatTls, url)) return -1;
  http.addHeader("apikey", SUPABASE_KEY);
  http.addHeader("Accept", "application/json");
  if (userToken) { String auth = "Bearer "; auth += chatAccess; http.addHeader("Authorization", auth); }
  int code;
  if (post) {
    http.addHeader("Content-Type", "application/json");
    code = http.POST((uint8_t*)const_cast<char*>(payload), strlen(payload));
  } else code = http.GET();
  if (code > 0) {
    WiFiClient* s = http.getStreamPtr();
    size_t n = 0;
    uint32_t t0 = millis();
    while (n + 1 < CHAT_BUF_SZ && millis() - t0 < 8000) {
      int a = s->available();
      if (a > 0) {
        size_t room = CHAT_BUF_SZ - 1 - n;
        size_t take = (size_t)a < room ? (size_t)a : room;
        int r = s->readBytes(chatBuf + n, take);
        if (r > 0) n += (size_t)r;
        t0 = millis();
      } else if (!http.connected()) break;
      else vTaskDelay(5 / portTICK_PERIOD_MS);
    }
    chatBuf[n] = 0;
  }
  http.end();
  return code;
}
static bool chatParseTokens() {
  if (!chatBuf) return false;
  const char* e = chatBuf + strlen(chatBuf);
  if (!jsonGetStr(chatBuf, e, "access_token", chatAccess, sizeof(chatAccess)) || !chatAccess[0]) return false;
  if (strlen(chatAccess) >= sizeof(chatAccess) - 2) { chatAccess[0] = 0; return false; }
  char rt[200];
  if (!jsonGetStr(chatBuf, e, "refresh_token", rt, sizeof(rt)) || !rt[0]) return false;
  strcpy(chatRefresh, rt);
  long exp = jsonGetNum(chatBuf, e, "expires_in", 3600);
  chatTokenExpAt = millis() + (uint32_t)(exp > 180 ? exp - 120 : 60) * 1000UL;
  const char* u = strstr(chatBuf, "\"user\":");
  if (u) jsonGetStr(u, e, "id", chatUid, sizeof(chatUid));
  return chatUid[0] != 0;
}
static void chatSaveTokens() {
  cprefs.putString("rt", chatRefresh);
  cprefs.putString("uid", chatUid);
  cprefs.putString("user", chatUser);
}
static void chatDoLogin() {
  chatStatus = CHAT_LOGIN;
  chatErr[0] = 0;
  char pb[330];
  size_t len = 0;
  pb[0] = 0;
  jappend(pb, sizeof(pb), len, "{\"email\":\"%s@%s\",\"password\":\"", chatLoginUser, CHAT_EMAIL_DOMAIN);
  jappendEsc(pb, sizeof(pb), len, chatLoginPass);
  jappend(pb, sizeof(pb), len, "\"}");
  int code = chatHttp(true, "/auth/v1/token?grant_type=password", false, pb);
  memset(pb, 0, sizeof(pb));
  memset(chatLoginPass, 0, sizeof(chatLoginPass));
  if (code == 200 && chatParseTokens()) {
    strncpy(chatUser, chatLoginUser, sizeof(chatUser) - 1);
    chatUser[sizeof(chatUser) - 1] = 0;
    chatSaveTokens();
    chatStatus = CHAT_OK;
    chatAlertTs = 0;
  } else if (code == 400 || code == 401 || code == 422) {
    chatStatus = CHAT_ERR;
    strcpy(chatErr, "Wrong username/password");
  } else chatFail(code);
}
static bool chatRefreshToken() {
  char pb[260];
  snprintf(pb, sizeof(pb), "{\"refresh_token\":\"%.190s\"}", chatRefresh);
  int code = chatHttp(true, "/auth/v1/token?grant_type=refresh_token", false, pb);
  if (code == 200 && chatParseTokens()) { chatSaveTokens(); return true; }
  if (code == 400 || code == 401) {
    chatClearTokens();
    chatCacheClear();
    chatStatus = CHAT_ERR;
    strcpy(chatErr, "Session expired");
  } else chatFail(code);
  return false;
}
static bool chatEnsureToken() {
  if (chatAccess[0] && (int32_t)(millis() - chatTokenExpAt) < 0) return true;
  return chatRefreshToken();
}
static void chatDoLogout() {
  if (chatAccess[0] && wifiUp) chatHttp(true, "/auth/v1/logout", true, "{}");
  chatClearTokens();
  chatCacheClear();
  chatStatus = CHAT_OUT;
  chatErr[0] = 0;
}
static void memCb(const char* s, const char* e) {
  if (memN >= 24) return;
  char tmp[40];
  if (!jsonGetStr(s, e, "conversation_id", memId[memN], 37)) return;
  jsonGetStr(s, e, "last_read_at", tmp, sizeof(tmp));
  memRead[memN] = parseIso(tmp);
  memMuted[memN] = jsonGetBool(s, e, "is_muted");
  memN++;
}
static void msgCb(const char* s, const char* e) {
  if (chatTmp.nMsg >= 12) return;
  char cid[37], iso[40], typ[12], who[24], ex[40];
  if (!jsonGetStr(s, e, "conversation_id", cid, sizeof(cid))) return;
  jsonGetStr(s, e, "created_at", iso, sizeof(iso));
  uint32_t ts = parseIso(iso);
  if (jsonGetStr(s, e, "expires_at", ex, sizeof(ex)) && ex[0]) {
    uint32_t xe = parseIso(ex);
    if (xe && chatNowEp && xe <= chatNowEp) return;
  }
  jsonGetStr(s, e, "message_type", typ, sizeof(typ));
  if (!jsonGetStr(s, e, "display_name", who, sizeof(who)) || !who[0]) strcpy(who, "Friend");
  int ci = -1;
  for (uint8_t i = 0; i < chatTmp.nConv; i++) if (strcmp(chatTmp.conv[i].id, cid) == 0) { ci = i; break; }
  if (ci < 0) {
    if (chatTmp.nConv >= 6) return;
    ci = chatTmp.nConv++;
    strncpy(chatTmp.conv[ci].id, cid, 36);
    strncpy(chatTmp.conv[ci].name, who, 19);
  }
  ChatMsg& m = chatTmp.msg[chatTmp.nMsg];
  m.conv = (uint8_t)ci;
  m.ts = ts;
  if (strcmp(typ, "image") == 0)      { m.type = 1; strcpy(m.text, "[photo]"); }
  else if (strcmp(typ, "voice") == 0) { m.type = 2; strcpy(m.text, "[voice note]"); }
  else {
    m.type = (strcmp(typ, "call") == 0) ? 3 : 0;
    jsonGetStr(s, e, "content", m.text, sizeof(m.text));
    if (!m.text[0]) strcpy(m.text, "[emoji / other script]");
  }
  bool unread = false;
  for (uint8_t i = 0; i < memN; i++) {
    if (strcmp(memId[i], cid) == 0) { unread = (ts > memRead[i]) && !memMuted[i]; break; }
  }
  m.unread = unread ? 1 : 0;
  chatTmp.conv[ci].total++;
  if (unread) { chatTmp.conv[ci].unread++; chatTmp.totalUnread++; }
  chatTmp.nMsg++;
}
static bool chatPoll(bool first) {
  if (!chatEnsureToken()) return false;
  char path[400];
  snprintf(path, sizeof(path),
    "/rest/v1/conversation_members?select=conversation_id,last_read_at,is_muted&user_id=eq.%s&limit=24", chatUid);
  int code = chatHttp(false, path, true, nullptr);
  if (code == 401) { chatTokenExpAt = 0; chatAccess[0] = 0; return false; }
  if (code != 200) { chatFail(code); return false; }
  memN = 0;
  jsonEachObject(chatBuf, memCb);
  snprintf(path, sizeof(path),
    "/rest/v1/messages?select=conversation_id,message_type,content,created_at,expires_at,profiles(display_name)"
    "&sender_id=neq.%s&order=created_at.desc&limit=12", chatUid);
  code = chatHttp(false, path, true, nullptr);
  if (code != 200 && code != 401) {
    snprintf(path, sizeof(path),
      "/rest/v1/messages?select=conversation_id,message_type,content,created_at,expires_at"
      "&sender_id=neq.%s&order=created_at.desc&limit=12", chatUid);
    code = chatHttp(false, path, true, nullptr);
  }
  if (code == 401) { chatTokenExpAt = 0; chatAccess[0] = 0; return false; }
  if (code != 200) { chatFail(code); return false; }
  memset(&chatTmp, 0, sizeof(chatTmp));
  chatNowEp = timeValid ? (uint32_t)time(nullptr) : 0;
  jsonEachObject(chatBuf, msgCb);
  chatTmp.truncated = (chatTmp.nMsg >= 12) ? 1 : 0;
  uint8_t newN = 0;
  char who[20] = "";
  uint32_t maxTs = chatAlertTs;
  for (uint8_t i = 0; i < chatTmp.nMsg; i++) {
    ChatMsg& m = chatTmp.msg[i];
    if (m.ts > maxTs) maxTs = m.ts;
    if (!first && m.unread && m.ts > chatAlertTs) { newN++; if (!who[0]) strncpy(who, chatTmp.conv[m.conv].name, 19); }
  }
  chatAlertTs = maxTs;
  {
    ChatGuard g;
    memcpy(&chatC, &chatTmp, sizeof(chatC));
    chatC.updatedAt = millis() ? millis() : 1;
    if (newN) {
      uint16_t t = (uint16_t)chatNewCount + newN;
      chatNewCount = (uint8_t)(t > 250 ? 250 : t);
      strncpy(chatNewName, who, 19);
      chatNewName[19] = 0;
    }
  }
  chatStatus = CHAT_OK;
  chatErr[0] = 0;
  return true;
}
static void chatDoSend() {
  chatSendResult = 0;
  for (const char* c = chatSendConv; *c; c++) {
    bool okc = (*c >= '0' && *c <= '9') || (*c >= 'a' && *c <= 'f') || *c == '-';
    if (!okc) { chatSendResult = 2; return; }
  }
  if (!chatSendConv[0] || !chatSendText[0] || !chatEnsureToken()) { chatSendResult = 2; return; }
  static char pb[420];
  size_t len = 0;
  pb[0] = 0;
  jappend(pb, sizeof(pb), len, "{\"conversation_id\":\"%s\",\"sender_id\":\"%s\",\"message_type\":\"text\",\"content\":\"", chatSendConv, chatUid);
  jappendEsc(pb, sizeof(pb), len, chatSendText);
  jappend(pb, sizeof(pb), len, "\"}");
  int code = chatHttp(true, "/rest/v1/messages", true, pb);
  if (code >= 200 && code < 300) { chatSendResult = 1; chatPollNow = true; } else chatSendResult = 2;
}
static void chatDoMarkRead() {
  for (const char* c = chatMarkConv; *c; c++) {
    bool okc = (*c >= '0' && *c <= '9') || (*c >= 'a' && *c <= 'f') || *c == '-';
    if (!okc) return;
  }
  if (!chatEnsureToken()) return;
  char pb[80];
  snprintf(pb, sizeof(pb), "{\"conv_id\":\"%s\"}", chatMarkConv);
  int code = chatHttp(true, "/rest/v1/rpc/mark_conversation_read", true, pb);
  if (code >= 200 && code < 300) chatPollNow = true;
}
void chatTask(void*) {
  cprefs.begin("chat", false);
  if (CHAT_ROOT_CA) chatTls.setCACert(CHAT_ROOT_CA); else chatTls.setInsecure();
  if (cprefs.getString("rt", chatRefresh, sizeof(chatRefresh)) > 10) {
    cprefs.getString("uid", chatUid, sizeof(chatUid));
    cprefs.getString("user", chatUser, sizeof(chatUser));
    chatStatus = CHAT_LOGIN;
  } else chatRefresh[0] = 0;
  uint32_t nextPoll = 0;
  uint8_t fails = 0;
  bool first = true;
  for (;;) {
    vTaskDelay(250 / portTICK_PERIOD_MS);
    if(transferBusy) continue;
    if (chatLogoutPending) { chatLogoutPending = false; chatDoLogout(); chatBufFree(); first = true; continue; }
    bool net = wifiUp && cfg.wifiOn && (CHAT_ROOT_CA == nullptr || timeValid);
    if (!net) { chatBufFree(); continue; }
    if (chatLoginPending) { chatLoginPending = false; chatDoLogin(); chatBufFree(); first = true; fails = 0; nextPoll = 0; continue; }
    if (!chatRefresh[0]) { chatBufFree(); continue; }
    if (chatMarkPending) { chatMarkPending = false; chatDoMarkRead(); chatBufFree(); }
    if (chatSendPending) { chatSendPending = false; chatDoSend(); chatBufFree(); }
    if (chatPollNow) { chatPollNow = false; nextPoll = 0; }
    if ((int32_t)(millis() - nextPoll) >= 0) {
      if (chatPoll(first)) { first = false; fails = 0; nextPoll = millis() + (chatFast ? 8000UL : CHAT_POLL_MS); }
      else {
        if (fails < 4) fails++;
        uint32_t d = CHAT_POLL_MS << fails;
        nextPoll = millis() + (d > 300000UL ? 300000UL : d);
        if (chatRefresh[0] == 0) first = true;
      }
      chatBufFree();
    }
  }
}
uint16_t chatUnreadForBadge() { return chatStatus == CHAT_OUT ? 0 : chatC.totalUnread; }
void chatAlertTick() {
  if (!chatNewCount) return;
  uint8_t n;
  char who[20];
  { ChatGuard g; n = chatNewCount; strncpy(who, chatNewName, 19); who[19] = 0; chatNewCount = 0; }
  bool shielded = cfg.shield && phase == PH_FOCUS && rstate == RS_RUNNING;
  if (shielded) { shieldHeld = (uint8_t)((shieldHeld + n) > 99 ? 99 : shieldHeld + n); uiDirty = true; return; }
  wakeDisplay();
  BUZZ(PAT_CHAT);
  char b[24];
  if (cfg.privacy) snprintf(b, sizeof(b), "Chat: %u new", (unsigned)n);
  else             snprintf(b, sizeof(b), "New: %.13s", who);
  toastMs(b, 3000);
}
void chatStartTask() {
  chatMutex = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(chatTask, "chat", 12288, nullptr, 1, nullptr, 0);
}

// ===================== CALCULATOR + SOLVER ENGINE =====================
enum { MT_NUM, MT_VAR, MT_FUN, MT_OP, MT_NEG, MT_FACT };
struct MTok { uint8_t t; uint8_t id; double v; };
enum { F_SIN, F_COS, F_TAN, F_ASIN, F_ACOS, F_ATAN, F_SINH, F_COSH, F_TANH, F_LN, F_LOG, F_SQRT, F_CBRT,
       F_ABS, F_EXP, F_NCR, F_NPR };
struct MWord { const char* name; uint8_t kind; uint8_t id; };
static const MWord M_WORDS[] = {
  {"asin",0,F_ASIN},{"acos",0,F_ACOS},{"atan",0,F_ATAN},{"sinh",0,F_SINH},{"cosh",0,F_COSH},{"tanh",0,F_TANH},
  {"sqrt",0,F_SQRT},{"cbrt",0,F_CBRT},{"sin",0,F_SIN},{"cos",0,F_COS},{"tan",0,F_TAN},{"exp",0,F_EXP},
  {"abs",0,F_ABS},{"log",0,F_LOG},{"ncr",0,F_NCR},{"npr",0,F_NPR},{"ln",0,F_LN},
  {"pi",1,0},{"ans",1,1},{"e",1,2},{"x",1,3}
};
static MTok mrpn[96];
static uint8_t mrpnN = 0;
static bool mDeg = true;
static double mAns = 0;
static const char* mErr = "";
static bool mHasX = false;
static inline bool mFail(const char* m) { mErr = m; return false; }
static int mPrec(char k) { return (k == '+' || k == '-') ? 1 : (k == '*' || k == '/') ? 2 : (k == 'N') ? 3 : (k == '^') ? 4 : 0; }
static bool mPushOut(uint8_t t, uint8_t id, double v) {
  if (mrpnN >= 96) return mFail("Too long");
  mrpn[mrpnN].t = t; mrpn[mrpnN].id = id; mrpn[mrpnN].v = v; mrpnN++;
  return true;
}
static bool mPopToOut(const MOp& o) {
  if (o.k == 'F') return mPushOut(MT_FUN, o.id, 0);
  if (o.k == 'N') return mPushOut(MT_NEG, 0, 0);
  return mPushOut(MT_OP, (uint8_t)o.k, 0);
}
bool mParse(const char* s) {
  MOp ops[48];
  int sp = 0;
  bool prevOperand = false;
  mrpnN = 0; mHasX = false; mErr = "";
  while (*s) {
    char c = *s;
    if (c == ' ') { s++; continue; }
    auto implicitMul = [&]() -> bool {
      while (sp > 0 && ops[sp - 1].k != '(' && ops[sp - 1].k != 'F' && mPrec(ops[sp - 1].k) >= 2)
        if (!mPopToOut(ops[--sp])) return false;
      if (sp >= 48) return mFail("Too long");
      ops[sp].k = '*'; ops[sp].id = 0; sp++;
      return true;
    };
    if ((c >= '0' && c <= '9') || c == '.') {
      if (prevOperand && !implicitMul()) return false;
      double v = 0; bool dot = false; double scale = 1; int digits = 0;
      while ((*s >= '0' && *s <= '9') || *s == '.') {
        if (*s == '.') { if (dot) return mFail("Syntax ERROR"); dot = true; }
        else { digits++; if (!dot) v = v * 10 + (*s - '0'); else { scale /= 10; v += (*s - '0') * scale; } }
        s++;
      }
      if (!digits) return mFail("Syntax ERROR");
      if (!mPushOut(MT_NUM, 0, v)) return false;
      prevOperand = true;
      continue;
    }
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
      const MWord* w = nullptr;
      size_t wl = 0;
      for (size_t i = 0; i < sizeof(M_WORDS) / sizeof(M_WORDS[0]); i++) {
        size_t l = strlen(M_WORDS[i].name);
        bool ok = true;
        for (size_t k = 0; k < l; k++) if (tolower((unsigned char)s[k]) != M_WORDS[i].name[k]) { ok = false; break; }
        if (ok) { w = &M_WORDS[i]; wl = l; break; }
      }
      if (!w) return mFail("Syntax ERROR");
      if (prevOperand && !implicitMul()) return false;
      if (w->kind == 0) {
        if (s[wl] != '(') return mFail("Syntax ERROR");
        if (sp >= 48) return mFail("Too long");
        ops[sp].k = 'F'; ops[sp].id = w->id; sp++;
        prevOperand = false;
      } else {
        if (w->id == 0)      mPushOut(MT_NUM, 0, M_PI);
        else if (w->id == 1) mPushOut(MT_NUM, 0, mAns);
        else if (w->id == 2) mPushOut(MT_NUM, 0, M_E);
        else { mPushOut(MT_VAR, 0, 0); mHasX = true; }
        prevOperand = true;
      }
      s += wl;
      continue;
    }
    if (c == '(') {
      if (prevOperand && !implicitMul()) return false;
      if (sp >= 48) return mFail("Too long");
      ops[sp].k = '('; ops[sp].id = 0; sp++;
      prevOperand = false; s++;
      continue;
    }
    if (c == ')' || c == ',') {
      if (!prevOperand) return mFail("Syntax ERROR");
      while (sp > 0 && ops[sp - 1].k != '(') if (!mPopToOut(ops[--sp])) return false;
      if (sp == 0) return mFail("Syntax ERROR");
      if (c == ')') {
        sp--;
        if (sp > 0 && ops[sp - 1].k == 'F') { if (!mPopToOut(ops[--sp])) return false; }
        prevOperand = true;
      } else prevOperand = false;
      s++;
      continue;
    }
    if (c == '!') {
      if (!prevOperand) return mFail("Syntax ERROR");
      if (!mPushOut(MT_FACT, 0, 0)) return false;
      s++;
      continue;
    }
    if (c == '+' || c == '-' || c == '*' || c == '/' || c == '^') {
      if (!prevOperand) {
        if (c == '+') { s++; continue; }
        if (c != '-') return mFail("Syntax ERROR");
        if (sp >= 48) return mFail("Too long");
        ops[sp].k = 'N'; ops[sp].id = 0; sp++;
        s++;
        continue;
      }
      int p = mPrec(c);
      while (sp > 0 && ops[sp - 1].k != '(' && ops[sp - 1].k != 'F') {
        int tp = mPrec(ops[sp - 1].k);
        if (tp > p || (tp == p && c != '^')) { if (!mPopToOut(ops[--sp])) return false; }
        else break;
      }
      if (sp >= 48) return mFail("Too long");
      ops[sp].k = c; ops[sp].id = 0; sp++;
      prevOperand = false; s++;
      continue;
    }
    return mFail("Syntax ERROR");
  }
  if (!prevOperand) return mFail("Syntax ERROR");
  while (sp > 0) {
    if (ops[sp - 1].k == '(' || ops[sp - 1].k == 'F') return mFail("Syntax ERROR");
    if (!mPopToOut(ops[--sp])) return false;
  }
  return mrpnN > 0;
}
static double sinD(double a) {
  if (!mDeg) return sin(a);
  if (fmod(a, 180.0) == 0.0) return 0.0;
  double m = fmod(a, 360.0); if (m < 0) m += 360.0;
  if (m == 90.0) return 1.0;
  if (m == 270.0) return -1.0;
  if (m == 30.0 || m == 150.0) return 0.5;
  if (m == 210.0 || m == 330.0) return -0.5;
  return sin(a * M_PI / 180.0);
}
static double cosD(double a) { return mDeg ? sinD(90.0 - a) : cos(a); }
static double angOut(double r) { return mDeg ? r * 180.0 / M_PI : r; }
static bool mFact(double n, double& r) {
  if (n < 0 || n > 170 || n != floor(n)) return mFail("Math ERROR");
  r = 1;
  for (int i = 2; i <= (int)n; i++) r *= i;
  return true;
}
static bool mFunc(uint8_t id, double a, double b, double& r) {
  switch (id) {
    case F_SIN: r = sinD(a); return true;
    case F_COS: r = cosD(a); return true;
    case F_TAN: {
      double c = cosD(a);
      if (c == 0.0 || (mDeg && fmod(a - 90.0, 180.0) == 0.0)) return mFail("Math ERROR");
      r = sinD(a) / c; return true; }
    case F_ASIN: if (a < -1 || a > 1) return mFail("Math ERROR"); r = angOut(asin(a)); return true;
    case F_ACOS: if (a < -1 || a > 1) return mFail("Math ERROR"); r = angOut(acos(a)); return true;
    case F_ATAN: r = angOut(atan(a)); return true;
    case F_SINH: r = sinh(a); return true;
    case F_COSH: r = cosh(a); return true;
    case F_TANH: r = tanh(a); return true;
    case F_LN:   if (a <= 0) return mFail("Math ERROR"); r = log(a); return true;
    case F_LOG:  if (a <= 0) return mFail("Math ERROR"); r = log10(a); return true;
    case F_SQRT: if (a < 0) return mFail("Math ERROR"); r = sqrt(a); return true;
    case F_CBRT: r = cbrt(a); return true;
    case F_ABS:  r = fabs(a); return true;
    case F_EXP:  r = exp(a); return true;
    case F_NCR: case F_NPR: {
      if (a < 0 || b < 0 || b > a || a != floor(a) || b != floor(b) || a > 170) return mFail("Math ERROR");
      double v = 1;
      int rr = (int)b, nn = (int)a;
      if (id == F_NCR && rr > nn - rr) rr = nn - rr;
      for (int i = 0; i < rr; i++) { v *= (double)(nn - i); if (id == F_NCR) v /= (double)(i + 1); }
      r = (id == F_NCR) ? floor(v + 0.5) : v;
      return true; }
  }
  return mFail("Syntax ERROR");
}
bool mEval(double x, double& out) {
  double stk[40];
  int sp = 0;
  for (uint8_t i = 0; i < mrpnN; i++) {
    const MTok& t = mrpn[i];
    switch (t.t) {
      case MT_NUM: if (sp >= 40) return mFail("Too long"); stk[sp++] = t.v; break;
      case MT_VAR: if (sp >= 40) return mFail("Too long"); stk[sp++] = x; break;
      case MT_NEG: if (sp < 1) return mFail("Syntax ERROR"); stk[sp - 1] = -stk[sp - 1]; break;
      case MT_FACT: { if (sp < 1) return mFail("Syntax ERROR"); double r; if (!mFact(stk[sp - 1], r)) return false; stk[sp - 1] = r; break; }
      case MT_OP: {
        if (sp < 2) return mFail("Syntax ERROR");
        double b = stk[--sp], a = stk[sp - 1], r = 0;
        switch ((char)t.id) {
          case '+': r = a + b; break;
          case '-': r = a - b; break;
          case '*': r = a * b; break;
          case '/': if (b == 0.0) return mFail("Divide by 0"); r = a / b; break;
          case '^':
            if (a == 0.0 && b <= 0.0) return mFail("Math ERROR");
            if (a < 0.0 && b != floor(b)) return mFail("Math ERROR");
            r = pow(a, b); break;
        }
        stk[sp - 1] = r;
        break; }
      case MT_FUN: {
        int ar = (t.id == F_NCR || t.id == F_NPR) ? 2 : 1;
        if (sp < ar) return mFail("Syntax ERROR");
        double b = stk[sp - 1], a = (ar == 2) ? stk[sp - 2] : b, r;
        if (ar == 1) b = 0;
        if (!mFunc(t.id, a, b, r)) return false;
        sp -= ar;
        stk[sp++] = r;
        break; }
    }
  }
  if (sp != 1 || !std::isfinite(stk[0])) return mFail("Math ERROR");
  out = stk[0];
  return true;
}
bool calcEval(const char* expr, double& out) { if (!mParse(expr)) return false; return mEval(0, out); }
void fmtNum(double v, char* out, size_t n) {
  if (!std::isfinite(v)) { snprintf(out, n, "Math ERROR"); return; }
  if (fabs(v) < 1e-11) { snprintf(out, n, "0"); return; }
  snprintf(out, n, "%.10g", v);
}
bool toFraction(double v, long& p, long& q) {
  if (!std::isfinite(v) || fabs(v) > 1e7 || v == floor(v)) return false;
  double x = fabs(v);
  long h0 = 0, h1 = 1, k0 = 1, k1 = 0;
  double y = x;
  for (int i = 0; i < 12; i++) {
    long a = (long)floor(y);
    long h2 = a * h1 + h0, k2 = a * k1 + k0;
    h0 = h1; h1 = h2; k0 = k1; k1 = k2;
    if (k1 > 5000) return false;
    if (fabs(x - (double)h1 / (double)k1) < 1e-10 * (x > 1 ? x : 1)) { p = v < 0 ? -h1 : h1; q = k1; return q > 1; }
    double fr = y - (double)a;
    if (fr < 1e-12) break;
    y = 1.0 / fr;
  }
  return false;
}

static char solveLines[9][44];
static uint8_t solveN = 0;
static void sAdd(const char* fmt, ...) {
  if (solveN >= 9) return;
  va_list ap; va_start(ap, fmt);
  vsnprintf(solveLines[solveN], sizeof(solveLines[0]), fmt, ap);
  va_end(ap);
  solveN++;
}
static void sNum(double v, char* b, size_t n) {
  if (fabs(v - floor(v + 0.5)) < 1e-9 && fabs(v) < 1e9) v = floor(v + 0.5);
  fmtNum(v, b, n);
}
static void sRoot(const char* name, double re, double im) {
  char a[20], b[20];
  if (fabs(im) < 1e-9 * (1 + fabs(re))) {
    sNum(re, a, sizeof(a));
    long p, q;
    if (toFraction(re, p, q)) sAdd("%s = %s  (%ld/%ld)", name, a, p, q); else sAdd("%s = %s", name, a);
  } else {
    sNum(re, a, sizeof(a)); sNum(fabs(im), b, sizeof(b));
    sAdd("%s = %s %c %si", name, a, im < 0 ? '-' : '+', b);
  }
}
static int polyFit(double c[5]) {
  double A[5][6];
  for (int i = 0; i < 5; i++) {
    double f;
    if (!mEval((double)i, f)) return -1;
    double p = 1;
    for (int j = 0; j < 5; j++) { A[i][j] = p; p *= i; }
    A[i][5] = f;
  }
  for (int col = 0; col < 5; col++) {
    int piv = col;
    for (int r = col + 1; r < 5; r++) if (fabs(A[r][col]) > fabs(A[piv][col])) piv = r;
    if (fabs(A[piv][col]) < 1e-12) return -1;
    if (piv != col) for (int k = 0; k < 6; k++) { double t = A[col][k]; A[col][k] = A[piv][k]; A[piv][k] = t; }
    for (int r = 0; r < 5; r++) if (r != col) {
      double f = A[r][col] / A[col][col];
      for (int k = col; k < 6; k++) A[r][k] -= f * A[col][k];
    }
  }
  double mx = 0;
  for (int i = 0; i < 5; i++) { c[i] = A[i][5] / A[i][i]; if (fabs(c[i]) > mx) mx = fabs(c[i]); }
  static const double tests[5] = { -37.0, 0.5, 12.0, 61.0, -7.5 };
  for (int t = 0; t < 5; t++) {
    double f, p = 0;
    if (!mEval(tests[t], f)) return -1;
    for (int j = 4; j >= 0; j--) p = p * tests[t] + c[j];
    if (fabs(f - p) > 1e-8 * (1.0 + fabs(f))) return -1;
  }
  for (int i = 0; i < 5; i++) {
    if (fabs(c[i]) < 1e-9 * (mx > 1 ? mx : 1)) c[i] = 0;
    else if (fabs(c[i] - floor(c[i] + 0.5)) < 1e-9) c[i] = floor(c[i] + 0.5);
  }
  int deg = 0;
  for (int i = 4; i >= 0; i--) if (c[i] != 0) { deg = i; break; }
  return deg;
}
static void dkRoots(const double c[], int n, double re[], double im[]) {
  typedef std::complex<double> cd;
  cd z[4], a[5];
  for (int i = 0; i <= n; i++) a[i] = c[i] / c[n];
  double rad = 1;
  for (int i = 0; i < n; i++) if (fabs(a[i].real()) + 1 > rad) rad = fabs(a[i].real()) + 1;
  cd seed(0.4, 0.9), p(1, 0);
  for (int k = 0; k < n; k++) { z[k] = p * rad * 0.5; p *= seed; }
  for (int it = 0; it < 500; it++) {
    double maxd = 0;
    for (int k = 0; k < n; k++) {
      cd v = a[n];
      for (int i = n - 1; i >= 0; i--) v = v * z[k] + a[i];
      cd d(1, 0);
      for (int j = 0; j < n; j++) if (j != k) d *= (z[k] - z[j]);
      if (std::abs(d) < 1e-300) d = cd(1e-300, 0);
      cd dz = v / d;
      z[k] -= dz;
      if (std::abs(dz) > maxd) maxd = std::abs(dz);
    }
    if (maxd < 1e-13) break;
  }
  for (int k = 0; k < n; k++) { re[k] = z[k].real(); im[k] = z[k].imag(); }
}
bool solveEquation(const char* text) {
  solveN = 0;
  char buf[96];
  strncpy(buf, text, sizeof(buf) - 1); buf[sizeof(buf) - 1] = 0;
  char* eq = strchr(buf, '=');
  char expr[200];
  if (eq) { *eq = 0; snprintf(expr, sizeof(expr), "(%s)-(%s)", buf, eq + 1); }
  else    { snprintf(expr, sizeof(expr), "%s", buf); }
  if (!mParse(expr)) { sAdd("%s", mErr); return false; }
  if (!mHasX) { sAdd("Use x in the equation"); return false; }
  double c[5];
  int deg = polyFit(c);
  if (deg == 0) { sAdd(c[0] == 0 ? "True for every x" : "No solution"); return true; }
  if (deg >= 1) {
    char b1[20], b2[20], b3[20];
    if (deg == 1) {
      sNum(c[1], b1, sizeof(b1)); sNum(c[0], b2, sizeof(b2));
      sAdd("Linear: (%s)x + (%s) = 0", b1, b2);
      sRoot("x", -c[0] / c[1], 0);
    } else if (deg == 2) {
      double a = c[2], b = c[1], cc = c[0], D = b * b - 4 * a * cc;
      sNum(a, b1, sizeof(b1)); sNum(b, b2, sizeof(b2)); sNum(cc, b3, sizeof(b3));
      sAdd("a=%s  b=%s  c=%s", b1, b2, b3);
      sNum(D, b1, sizeof(b1));
      sAdd("D = b^2-4ac = %s  (%s)", b1, D > 1e-12 ? "2 real roots" : (D < -1e-12 ? "complex roots" : "1 repeated root"));
      if (D >= -1e-12) {
        double sq = sqrt(D < 0 ? 0 : D);
        sRoot("x1", (-b + sq) / (2 * a), 0);
        sRoot("x2", (-b - sq) / (2 * a), 0);
      } else {
        double sq = sqrt(-D);
        sRoot("x1", -b / (2 * a),  sq / (2 * a));
        sRoot("x2", -b / (2 * a), -sq / (2 * a));
      }
    } else {
      double re[4], im[4];
      dkRoots(c, deg, re, im);
      sAdd("Degree %d polynomial", deg);
      char nm[4];
      for (int i = 0; i < deg; i++) { snprintf(nm, sizeof(nm), "x%d", i + 1); sRoot(nm, re[i], im[i]); }
    }
    return true;
  }
  double lo = mDeg ? -720.0 : -50.0, hi = mDeg ? 720.0 : 50.0, step = mDeg ? 0.25 : 0.01;
  double px = lo, pf;
  bool pOk = mEval(px, pf);
  int found = 0;
  double roots[8];
  for (double x = lo + step; x <= hi && found < 8; x += step) {
    double f;
    bool ok = mEval(x, f);
    if (ok && pOk && ((pf < 0 && f > 0) || (pf > 0 && f < 0) || f == 0)) {
      double a = px, b = x, fa = pf, fb = f;
      for (int i = 0; i < 70; i++) {
        double m = 0.5 * (a + b), fm;
        if (!mEval(m, fm)) break;
        if ((fa < 0) == (fm < 0)) { a = m; fa = fm; } else { b = m; fb = fm; }
      }
      double r = 0.5 * (a + b), fr;
      if (mEval(r, fr) && fabs(fr) < 1e-6 * (1 + fabs(fa) + fabs(fb)) + 1e-7) {
        if (fabs(r) < 1e-9) r = 0;
        if (found == 0 || fabs(roots[found - 1] - r) > step * 0.5) roots[found++] = r;
      }
    }
    px = x; pf = f; pOk = ok;
  }
  if (!found) { sAdd("No solution found in the range"); return true; }
  sAdd("Roots in [%g, %g]%s:", lo, hi, mDeg ? " deg" : " rad");
  char nm[6];
  int show = found > 7 ? 7 : found;
  for (int i = 0; i < show; i++) { snprintf(nm, sizeof(nm), "x%d", i + 1); sRoot(nm, roots[i], 0); }
  return true;
}
bool solveSystem(int n, double A[4][5], double xs[4]) {
  for (int col = 0; col < n; col++) {
    int piv = col;
    for (int r = col + 1; r < n; r++) if (fabs(A[r][col]) > fabs(A[piv][col])) piv = r;
    if (fabs(A[piv][col]) < 1e-12) return false;
    if (piv != col) for (int k = 0; k <= n; k++) { double t = A[col][k]; A[col][k] = A[piv][k]; A[piv][k] = t; }
    for (int r = 0; r < n; r++) if (r != col) {
      double f = A[r][col] / A[col][col];
      for (int k = col; k <= n; k++) A[r][k] -= f * A[col][k];
    }
  }
  for (int i = 0; i < n; i++) xs[i] = A[i][n] / A[i][i];
  return true;
}

// ===================== FORMULAS + PERIODIC TABLE =====================
struct FTopic { const char* name; const char* lines; };
struct FSubj  { const char* name; const FTopic* t; uint8_t n; };
static const FTopic F_MATH[] = {
  { "Algebra",
    "Quadratic: x = (-b +/- sqrt(D)) / 2a\nD = b^2 - 4ac\nSum of roots = -b/a\nProduct of roots = c/a\n(a+b)^2 = a^2 + 2ab + b^2\n(a-b)^2 = a^2 - 2ab + b^2\na^2 - b^2 = (a+b)(a-b)\na^3 + b^3 = (a+b)(a^2-ab+b^2)\nAP: an = a + (n-1)d\nAP sum: Sn = n/2 (2a + (n-1)d)\nGP: an = a r^(n-1)\nGP sum: Sn = a (r^n - 1)/(r - 1)\nGP infinite: S = a/(1 - r), |r|<1\nlog(ab) = log a + log b\nlog(a/b) = log a - log b\nlog(a^n) = n log a\nlog_b(a) = ln a / ln b\nnCr = n! / (r! (n-r)!)\nnPr = n! / (n-r)!\nBinomial: (a+b)^n = sum nCr a^(n-r) b^r" },
  { "Trigonometry",
    "sin^2 + cos^2 = 1\n1 + tan^2 = sec^2\n1 + cot^2 = cosec^2\nsin(A+B) = sinA cosB + cosA sinB\nsin(A-B) = sinA cosB - cosA sinB\ncos(A+B) = cosA cosB - sinA sinB\ncos(A-B) = cosA cosB + sinA sinB\ntan(A+B) = (tanA+tanB)/(1-tanA tanB)\nsin2A = 2 sinA cosA\ncos2A = cos^2A - sin^2A\ncos2A = 2cos^2A - 1 = 1 - 2sin^2A\ntan2A = 2tanA / (1 - tan^2A)\nsin3A = 3sinA - 4sin^3A\ncos3A = 4cos^3A - 3cosA\nsinC+sinD = 2 sin((C+D)/2) cos((C-D)/2)\nSine rule: a/sinA = b/sinB = c/sinC = 2R\nCosine rule: a^2 = b^2 + c^2 - 2bc cosA\nArea = 1/2 ab sinC\nRad = Deg x pi/180" },
  { "Geometry",
    "Circle: A = pi r^2, C = 2 pi r\nSector: A = 1/2 r^2 theta\nArc: l = r theta\nTriangle: A = 1/2 b h\nHeron: A = sqrt(s(s-a)(s-b)(s-c))\nPythagoras: a^2 + b^2 = c^2\nDistance: sqrt((x2-x1)^2+(y2-y1)^2)\nMidpoint: ((x1+x2)/2, (y1+y2)/2)\nLine: y = mx + c\nSlope m = (y2-y1)/(x2-x1)\nPoint-line dist: |ax+by+c|/sqrt(a^2+b^2)\nCircle: (x-h)^2 + (y-k)^2 = r^2\nSphere: V = 4/3 pi r^3, A = 4 pi r^2\nCylinder: V = pi r^2 h\nCone: V = 1/3 pi r^2 h\nCone curved area = pi r l" },
  { "Calculus",
    "d/dx x^n = n x^(n-1)\nd/dx sin x = cos x\nd/dx cos x = -sin x\nd/dx tan x = sec^2 x\nd/dx e^x = e^x\nd/dx ln x = 1/x\nd/dx a^x = a^x ln a\n(uv)' = u'v + uv'\n(u/v)' = (u'v - uv')/v^2\nChain: dy/dx = dy/du . du/dx\nInt x^n dx = x^(n+1)/(n+1) + C\nInt 1/x dx = ln|x| + C\nInt e^x dx = e^x + C\nInt sin x dx = -cos x + C\nInt cos x dx = sin x + C\nParts: Int u dv = uv - Int v du\nTaylor: f(a)+f'(a)(x-a)+f''(a)(x-a)^2/2!" },
  { "Statistics",
    "Mean = sum x / n\nVariance = sum (x-mean)^2 / n\nStd dev = sqrt(variance)\nP(A or B) = P(A)+P(B)-P(A and B)\nP(A|B) = P(A and B) / P(B)\nBayes: P(A|B) = P(B|A)P(A)/P(B)\nBinomial: P(r) = nCr p^r q^(n-r)\nBinomial mean = np, var = npq\nPoisson: P(r) = e^-m m^r / r!\nZ = (x - mean) / sigma" }
};
static const FTopic F_PHYS[] = {
  { "Mechanics",
    "v = u + at\ns = ut + 1/2 a t^2\nv^2 = u^2 + 2as\ns = (u+v)t / 2\nF = ma\np = mv\nImpulse = F t = change in p\nW = F s cos(theta)\nKE = 1/2 m v^2\nPE = m g h\nP = W / t = F v\nCircular: a = v^2 / r = w^2 r\nw = 2 pi f = 2 pi / T\nF (gravity) = G m1 m2 / r^2\ng = G M / r^2\nEscape speed = sqrt(2GM/R)\nTorque = r F sin(theta)\nI (ring) = m r^2, disc = 1/2 m r^2\nSHM: T = 2 pi sqrt(m/k)\nPendulum: T = 2 pi sqrt(L/g)\nFriction: f = mu N" },
  { "Waves + Optics",
    "v = f lambda\nf = 1/T\nSnell: n1 sin i = n2 sin r\nn = c / v\nCritical: sin C = n2 / n1\nMirror/lens: 1/f = 1/u + 1/v\nMagnification m = v/u (= h'/h)\nLens power P = 1/f (metre)\nLensmaker: 1/f = (n-1)(1/R1 - 1/R2)\nYoung: fringe w = lambda D / d\nGrating: d sin(theta) = n lambda\nSound v = sqrt(gamma P / rho)\nDoppler: f' = f (v +/- vo)/(v -/+ vs)\nBeats = |f1 - f2|\nI = P / (4 pi r^2)" },
  { "Electricity",
    "V = I R\nP = V I = I^2 R = V^2 / R\nSeries R = R1 + R2 + ...\nParallel 1/R = 1/R1 + 1/R2 + ...\nR = rho L / A\nCoulomb: F = k q1 q2 / r^2\nk = 9e9 N m^2/C^2\nE = F / q = k q / r^2\nV = k q / r\nC = Q / V\nCapacitor energy = 1/2 C V^2\nSeries C: 1/C = 1/C1 + 1/C2\nParallel C = C1 + C2\nF = B I L sin(theta)\nF = q v B\nEMF = -N d(phi)/dt\nTransformer: Vs/Vp = Ns/Np\nXL = w L, XC = 1/(w C)\nZ = sqrt(R^2 + (XL-XC)^2)" },
  { "Heat + Modern",
    "Q = m c dT\nQ = m L\nPV = nRT\nR = 8.314 J/mol K\nKE avg = 3/2 k T\nk = 1.38e-23 J/K\nFirst law: dU = Q - W\nEfficiency = 1 - Tc/Th\nE = h f\nh = 6.626e-34 J s\nE = m c^2, c = 3e8 m/s\nde Broglie: lambda = h / p\nPhotoelectric: KE = h f - phi\nN = N0 e^(-lambda t)\nHalf life T = 0.693 / lambda\nBohr: En = -13.6 / n^2 eV" }
};
static const FTopic F_CHEM[] = {
  { "Mole + Basics",
    "n = m / M\nn = N / NA\nNA = 6.022e23 /mol\nMolarity M = n / V(L)\nMolality m = n / kg solvent\nMole fraction x = n1 / ntotal\n% mass = m_solute / m_total x 100\nDilution: M1 V1 = M2 V2\nEmpirical: divide by smallest mole\nYield % = actual / theoretical x 100\nAtomic no. Z = protons\nMass no. A = protons + neutrons" },
  { "Gases + Thermo",
    "PV = nRT (R = 0.0821 L atm/mol K)\nBoyle: P1 V1 = P2 V2\nCharles: V1/T1 = V2/T2\nGay-Lussac: P1/T1 = P2/T2\nCombined: P1V1/T1 = P2V2/T2\nDalton: Ptotal = P1 + P2 + ...\nGraham: r1/r2 = sqrt(M2/M1)\nUrms = sqrt(3RT/M)\nvan der Waals: (P+an^2/V^2)(V-nb)=nRT\ndH = dU + P dV\ndG = dH - T dS\nHess: dH = sum products - reactants\nq = m c dT" },
  { "Equilibrium + Acids",
    "Kc = [C]^c [D]^d / [A]^a [B]^b\nKp = Kc (RT)^(dn)\nQ < K: reaction goes forward\npH = -log[H+]\npOH = -log[OH-]\npH + pOH = 14 (25 C)\nKw = [H+][OH-] = 1e-14\nKa = [H+][A-] / [HA]\nHenderson: pH = pKa + log([A-]/[HA])\nKsp = product of ion conc. at saturation\nNernst: E = E0 - (0.0592/n) log Q\ndG = -n F E\nFaraday F = 96485 C/mol" },
  { "Kinetics + Organic",
    "Rate = k [A]^m [B]^n\n1st order: ln[A] = ln[A0] - kt\n1st order: t1/2 = 0.693 / k\n0th order: [A] = [A0] - kt\n2nd order: 1/[A] = 1/[A0] + kt\nArrhenius: k = A e^(-Ea/RT)\nAlkane: CnH(2n+2)\nAlkene: CnH(2n)\nAlkyne: CnH(2n-2)\nDegree of unsaturation = (2C+2+N-H-X)/2" }
};
static const FSubj F_SUBJ[] = {
  { "Mathematics", F_MATH, (uint8_t)(sizeof(F_MATH) / sizeof(F_MATH[0])) },
  { "Physics",     F_PHYS, (uint8_t)(sizeof(F_PHYS) / sizeof(F_PHYS[0])) },
  { "Chemistry",   F_CHEM, (uint8_t)(sizeof(F_CHEM) / sizeof(F_CHEM[0])) }
};
#define N_FSUBJ 3
static uint8_t fSubj = 0, fTopic = 0, fTop = 0;
static uint16_t countLines(const char* s) { uint16_t n = 1; for (; *s; s++) if (*s == '\n') n++; return n; }
static const char* nthLine(const char* s, uint16_t k, char* out, size_t n) {
  while (k && *s) { if (*s == '\n') k--; s++; }
  size_t o = 0;
  while (*s && *s != '\n' && o + 1 < n) out[o++] = *s++;
  out[o] = 0;
  return out;
}

struct Elem { char sym[3]; const char* name; float mass; };
static const Elem ELEMS[118] = {
  {"H","Hydrogen",1.008f},{"He","Helium",4.0026f},{"Li","Lithium",6.94f},{"Be","Beryllium",9.0122f},{"B","Boron",10.81f},
  {"C","Carbon",12.011f},{"N","Nitrogen",14.007f},{"O","Oxygen",15.999f},{"F","Fluorine",18.998f},{"Ne","Neon",20.180f},
  {"Na","Sodium",22.990f},{"Mg","Magnesium",24.305f},{"Al","Aluminium",26.982f},{"Si","Silicon",28.085f},{"P","Phosphorus",30.974f},
  {"S","Sulfur",32.06f},{"Cl","Chlorine",35.45f},{"Ar","Argon",39.948f},{"K","Potassium",39.098f},{"Ca","Calcium",40.078f},
  {"Sc","Scandium",44.956f},{"Ti","Titanium",47.867f},{"V","Vanadium",50.942f},{"Cr","Chromium",51.996f},{"Mn","Manganese",54.938f},
  {"Fe","Iron",55.845f},{"Co","Cobalt",58.933f},{"Ni","Nickel",58.693f},{"Cu","Copper",63.546f},{"Zn","Zinc",65.38f},
  {"Ga","Gallium",69.723f},{"Ge","Germanium",72.630f},{"As","Arsenic",74.922f},{"Se","Selenium",78.971f},{"Br","Bromine",79.904f},
  {"Kr","Krypton",83.798f},{"Rb","Rubidium",85.468f},{"Sr","Strontium",87.62f},{"Y","Yttrium",88.906f},{"Zr","Zirconium",91.224f},
  {"Nb","Niobium",92.906f},{"Mo","Molybdenum",95.95f},{"Tc","Technetium",98.0f},{"Ru","Ruthenium",101.07f},{"Rh","Rhodium",102.91f},
  {"Pd","Palladium",106.42f},{"Ag","Silver",107.87f},{"Cd","Cadmium",112.41f},{"In","Indium",114.82f},{"Sn","Tin",118.71f},
  {"Sb","Antimony",121.76f},{"Te","Tellurium",127.60f},{"I","Iodine",126.90f},{"Xe","Xenon",131.29f},{"Cs","Caesium",132.91f},
  {"Ba","Barium",137.33f},{"La","Lanthanum",138.91f},{"Ce","Cerium",140.12f},{"Pr","Praseodymium",140.91f},{"Nd","Neodymium",144.24f},
  {"Pm","Promethium",145.0f},{"Sm","Samarium",150.36f},{"Eu","Europium",151.96f},{"Gd","Gadolinium",157.25f},{"Tb","Terbium",158.93f},
  {"Dy","Dysprosium",162.50f},{"Ho","Holmium",164.93f},{"Er","Erbium",167.26f},{"Tm","Thulium",168.93f},{"Yb","Ytterbium",173.05f},
  {"Lu","Lutetium",174.97f},{"Hf","Hafnium",178.49f},{"Ta","Tantalum",180.95f},{"W","Tungsten",183.84f},{"Re","Rhenium",186.21f},
  {"Os","Osmium",190.23f},{"Ir","Iridium",192.22f},{"Pt","Platinum",195.08f},{"Au","Gold",196.97f},{"Hg","Mercury",200.59f},
  {"Tl","Thallium",204.38f},{"Pb","Lead",207.2f},{"Bi","Bismuth",208.98f},{"Po","Polonium",209.0f},{"At","Astatine",210.0f},
  {"Rn","Radon",222.0f},{"Fr","Francium",223.0f},{"Ra","Radium",226.0f},{"Ac","Actinium",227.0f},{"Th","Thorium",232.04f},
  {"Pa","Protactinium",231.04f},{"U","Uranium",238.03f},{"Np","Neptunium",237.0f},{"Pu","Plutonium",244.0f},{"Am","Americium",243.0f},
  {"Cm","Curium",247.0f},{"Bk","Berkelium",247.0f},{"Cf","Californium",251.0f},{"Es","Einsteinium",252.0f},{"Fm","Fermium",257.0f},
  {"Md","Mendelevium",258.0f},{"No","Nobelium",259.0f},{"Lr","Lawrencium",266.0f},{"Rf","Rutherfordium",267.0f},{"Db","Dubnium",268.0f},
  {"Sg","Seaborgium",269.0f},{"Bh","Bohrium",270.0f},{"Hs","Hassium",277.0f},{"Mt","Meitnerium",278.0f},{"Ds","Darmstadtium",281.0f},
  {"Rg","Roentgenium",282.0f},{"Cn","Copernicium",285.0f},{"Nh","Nihonium",286.0f},{"Fl","Flerovium",289.0f},{"Mc","Moscovium",290.0f},
  {"Lv","Livermorium",293.0f},{"Ts","Tennessine",294.0f},{"Og","Oganesson",294.0f}
};
enum { CAT_NONMETAL, CAT_NOBLE, CAT_HALOGEN, CAT_ALKALI, CAT_ALKEARTH, CAT_METALLOID, CAT_LANTH, CAT_ACTIN, CAT_POST, CAT_TRANS };
static const char* const CAT_NAME[10] = { "Nonmetal", "Noble gas", "Halogen", "Alkali metal", "Alkaline earth", "Metalloid",
                                          "Lanthanide", "Actinide", "Post-transition", "Transition metal" };
static const uint16_t CAT_COL[10] = { RGB565(90,200,120), RGB565(170,120,230), RGB565(240,200,60), RGB565(240,110,90), RGB565(240,160,70),
                                      RGB565(70,190,190), RGB565(90,160,240), RGB565(120,130,230), RGB565(150,170,180), RGB565(200,200,120) };
static bool zIn(uint8_t z, const uint8_t* list, uint8_t n) { for (uint8_t i = 0; i < n; i++) if (list[i] == z) return true; return false; }
uint8_t elemCat(uint8_t z) {
  static const uint8_t nonm[] = { 1, 6, 7, 8, 15, 16, 34 };
  static const uint8_t noble[] = { 2, 10, 18, 36, 54, 86, 118 };
  static const uint8_t halo[] = { 9, 17, 35, 53, 85, 117 };
  static const uint8_t alk[] = { 3, 11, 19, 37, 55, 87 };
  static const uint8_t ale[] = { 4, 12, 20, 38, 56, 88 };
  static const uint8_t meta[] = { 5, 14, 32, 33, 51, 52 };
  static const uint8_t post[] = { 13, 31, 49, 50, 81, 82, 83, 84, 113, 114, 115, 116 };
  if (zIn(z, nonm, sizeof(nonm))) return CAT_NONMETAL;
  if (zIn(z, noble, sizeof(noble))) return CAT_NOBLE;
  if (zIn(z, halo, sizeof(halo))) return CAT_HALOGEN;
  if (zIn(z, alk, sizeof(alk))) return CAT_ALKALI;
  if (zIn(z, ale, sizeof(ale))) return CAT_ALKEARTH;
  if (zIn(z, meta, sizeof(meta))) return CAT_METALLOID;
  if (zIn(z, post, sizeof(post))) return CAT_POST;
  if (z >= 57 && z <= 71) return CAT_LANTH;
  if (z >= 89 && z <= 103) return CAT_ACTIN;
  return CAT_TRANS;
}
const char* elemState(uint8_t z) {
  static const uint8_t gas[] = { 1, 2, 7, 8, 9, 10, 17, 18, 36, 54, 86 };
  if (z == 35 || z == 80) return "Liquid";
  if (zIn(z, gas, sizeof(gas))) return "Gas";
  if (z >= 104) return "Unknown";
  return "Solid";
}
void elemPos(uint8_t z, uint8_t& row, uint8_t& col) {
  if (z == 1)        { row = 0; col = 0; }
  else if (z == 2)   { row = 0; col = 17; }
  else if (z <= 4)   { row = 1; col = z - 3; }
  else if (z <= 10)  { row = 1; col = z - 5 + 12 - 0; }
  else if (z <= 12)  { row = 2; col = z - 11; }
  else if (z <= 18)  { row = 2; col = z - 13 + 12; }
  else if (z <= 36)  { row = 3; col = z - 19; }
  else if (z <= 54)  { row = 4; col = z - 37; }
  else if (z <= 56)  { row = 5; col = z - 55; }
  else if (z <= 71)  { row = 7; col = z - 57 + 2; }
  else if (z <= 86)  { row = 5; col = z - 72 + 3; }
  else if (z <= 88)  { row = 6; col = z - 87; }
  else if (z <= 103) { row = 8; col = z - 89 + 2; }
  else               { row = 6; col = z - 104 + 3; }
}
void elemConfig(uint8_t z, char* out, size_t n) {
  struct Ex { uint8_t z; const char* s; };
  static const Ex ex[] = {
    {24,"[Ar] 4s1 3d5"},{29,"[Ar] 4s1 3d10"},{41,"[Kr] 5s1 4d4"},{42,"[Kr] 5s1 4d5"},{44,"[Kr] 5s1 4d7"},{45,"[Kr] 5s1 4d8"},
    {46,"[Kr] 4d10"},{47,"[Kr] 5s1 4d10"},{57,"[Xe] 6s2 5d1"},{58,"[Xe] 6s2 4f1 5d1"},{64,"[Xe] 6s2 4f7 5d1"},{78,"[Xe] 6s1 4f14 5d9"},
    {79,"[Xe] 6s1 4f14 5d10"},{89,"[Rn] 7s2 6d1"},{90,"[Rn] 7s2 6d2"},{91,"[Rn] 7s2 5f2 6d1"},{92,"[Rn] 7s2 5f3 6d1"},
    {93,"[Rn] 7s2 5f4 6d1"},{96,"[Rn] 7s2 5f7 6d1"},{103,"[Rn] 7s2 5f14 7p1"}
  };
  for (uint8_t i = 0; i < sizeof(ex) / sizeof(ex[0]); i++) if (ex[i].z == z) { snprintf(out, n, "%s", ex[i].s); return; }
  static const char* const orb[19] = { "1s","2s","2p","3s","3p","4s","3d","4p","5s","4d","5p","6s","4f","5d","6p","7s","5f","6d","7p" };
  static const uint8_t cap[19] = { 2,2,6,2,6,2,10,6,2,10,6,2,14,10,6,2,14,10,6 };
  static const uint8_t nobleZ[6] = { 2, 10, 18, 36, 54, 86 };
  static const char* const nobleN[6] = { "[He]", "[Ne]", "[Ar]", "[Kr]", "[Xe]", "[Rn]" };
  static const uint8_t nobleEnd[6] = { 0, 2, 4, 7, 10, 14 };
  int core = -1;
  for (int i = 0; i < 6; i++) if (nobleZ[i] < z) core = i;
  size_t o = 0;
  out[0] = 0;
  int left = z, start = 0;
  if (core >= 0) { o += snprintf(out, n, "%s", nobleN[core]); left = z - nobleZ[core]; start = nobleEnd[core] + 1; }
  for (int i = start; i < 19 && left > 0 && o + 8 < n; i++) {
    int k = left < cap[i] ? left : cap[i];
    o += snprintf(out + o, n - o, "%s%s%d", o ? " " : "", orb[i], k);
    left -= k;
  }
}

// ===================== BOOKS (.bkp page files made by the web page) + CONSTANTS =====================
bool     sdOk = false;
uint8_t  mTrackN = 0, mSel = 0, mTop = 0;
int8_t   mCur = -1;
bool     mPaused = false;
static char mTracks[30][36];
#define MUSIC_MAX 30
static char     bNames[20][36];
static uint8_t  bN = 0, rdIdx = 0, rdTurn = 0;
static char     rdPath[64] = "";
static uint16_t rdPages = 0, rdCur = 0;
static bool     rdPdfPack = false;       // true for browser-converted PDF packs (FDB2/FDB3)
static bool     rdPdfV3 = false;          // FDB3 uses indexed, variable-sized 4x zoom tiles
static bool     rdZoomMode = false;      // false = full PDF page, true = enlarged reading tiles
static uint8_t  rdZoomTile = 0;          // current zoom tile within the logical PDF page
static uint8_t  rdPdfTiles = 0;          // number of available tiles on the current PDF page
static uint8_t  rdPdfCols = 1, rdPdfRows = 1;
#define BK_W 320
#define BK_H 176
#define BK_ROWB (BK_W / 4)
#define BK_PS   (BK_ROWB * BK_H)
#define BK_PDF_ZOOM_TILES 4
#define BK_PDF_HEADER 12UL
#define BK_PDF_RECORD_BYTES (4UL + ((uint32_t)(1 + BK_PDF_ZOOM_TILES) * BK_PS))

#if ENABLE_MUSIC
static AudioFileSourceSD* mFile = nullptr;
static AudioGeneratorMP3* mMp3  = nullptr;
class BatDAC:public AudioOutput {
  bool up=false;
  uint32_t block[128];
  int used=0;
public:
  bool fault=false;
  uint32_t sent=0;
  BatDAC(){hertz=44100;channels=2;bps=16;}
  bool begin() override {
    i2s_config_t c={};
    c.mode=(i2s_mode_t)(I2S_MODE_MASTER|I2S_MODE_TX|I2S_MODE_DAC_BUILT_IN);
    c.sample_rate=hertz?hertz:44100;c.bits_per_sample=I2S_BITS_PER_SAMPLE_16BIT;
    c.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;c.communication_format=I2S_COMM_FORMAT_STAND_MSB;
    c.dma_buf_count=6;c.dma_buf_len=128;c.tx_desc_auto_clear=true;
    if(i2s_driver_install(I2S_NUM_0,&c,0,nullptr)!=ESP_OK)return false;
    up=true;
    return i2s_set_dac_mode(I2S_DAC_CHANNEL_LEFT_EN)==ESP_OK;
  }
  bool SetRate(int hz) override {
    if(hz<=0)return false;
    hertz=hz;
    if(up && i2s_set_sample_rates(I2S_NUM_0,hz)!=ESP_OK)fault=true;
    return !fault;
  }
  bool ConsumeSample(int16_t a[2]) override {
    if(!up||fault)return false;
    if(used==128){
      size_t bytes=0;
      if(i2s_write(I2S_NUM_0,block,sizeof(block),&bytes,0)!=ESP_OK){fault=true;return false;}
      if(!bytes)return false;
      sent+=bytes/4;used-=bytes/4;
      if(used)memmove(block,block+bytes/4,used*4);
    }
    int16_t mono=channels==1?a[0]:(int(a[0])+a[1])/2;
    uint32_t u=uint16_t(Amplify(mono)+32768);
    block[used++]=u|(u<<16);return true;
  }
  bool stop() override {
    if(up){i2s_set_dac_mode(I2S_DAC_CHANNEL_DISABLE);i2s_driver_uninstall(I2S_NUM_0);up=false;}
    return true;
  }
};
static BatDAC* mOut  = nullptr;
static SemaphoreHandle_t  mMux  = nullptr;
static volatile bool      mEnded = false;
static bool               mTaskStarted = false;
static uint32_t           mStartMs = 0;
static void musicTask(void*) {
  for (;;) {
    bool did = false;
    if (xSemaphoreTake(mMux, pdMS_TO_TICKS(20)) == pdTRUE) {
      if (mMp3 && !mPaused && mMp3->isRunning()) { if (!mMp3->loop() || mOut->fault || (!mOut->sent && millis()-mStartMs>4000)) { mMp3->stop(); mEnded = true; } did = true; }
      xSemaphoreGive(mMux);
    }
    vTaskDelay((did ? 1 : 30) / portTICK_PERIOD_MS);
  }
}
bool sdInit() {
  if (sdOk) return true;
  sdOk = SD.begin(PIN_SD_CS);
  if (sdOk && !SD.exists(SD_MUSIC_DIR)) SD.mkdir(SD_MUSIC_DIR);
  if (sdOk && !SD.exists("/books")) SD.mkdir("/books");
  return sdOk;
}
static bool isExt(const char* n, const char* e3) {
  size_t l = strlen(n);
  if (l < 5 || n[0] == '.') return false;
  const char* e = n + l - 4;
  return e[0] == '.' && tolower((unsigned char)e[1]) == e3[0] && tolower((unsigned char)e[2]) == e3[1] && tolower((unsigned char)e[3]) == e3[2];
}
void musicScan() {
  mTrackN = 0;
  if (!sdInit()) return;
  File dir = SD.open(SD_MUSIC_DIR);
  if (!dir || !dir.isDirectory()) { if (dir) dir.close(); return; }
  File f = dir.openNextFile();
  while (f && mTrackN < MUSIC_MAX) {
    if (!f.isDirectory()) {
      const char* nm = f.name();
      const char* slash = strrchr(nm, '/');
      if (slash) nm = slash + 1;
      if (isExt(nm, "mp3") && strlen(nm) < sizeof(mTracks[0])) { strcpy(mTracks[mTrackN], nm); mTrackN++; }
    }
    f.close();
    f = dir.openNextFile();
  }
  if (f) f.close();
  dir.close();
}
void bookScan() {
  bN = 0;
  if (!sdInit()) return;
  if (mMux) xSemaphoreTake(mMux, portMAX_DELAY);
  File dir = SD.open("/books");
  if (dir && dir.isDirectory()) {
    File f = dir.openNextFile();
    while (f && bN < 20) {
      if (!f.isDirectory()) {
        const char* nm = f.name();
        const char* sl = strrchr(nm, '/');
        if (sl) nm = sl + 1;
        if (isExt(nm, "bkp") && strlen(nm) < sizeof(bNames[0])) { strcpy(bNames[bN], nm); bN++; }
      }
      f.close();
      f = dir.openNextFile();
    }
    if (f) f.close();
  }
  if (dir) dir.close();
  if (mMux) xSemaphoreGive(mMux);
}
// Opens legacy FDB1 text books, fixed-layout FDB2 PDF packs, and indexed FDB3 PDF packs.
// FDB1 remains byte-for-byte compatible with existing TXT books.
// FDB2 remains readable for previously uploaded PDFs.
// FDB3 stores a full-page image plus a variable grid of high-magnification 4x reading tiles.
static bool bkHeader() {
  rdPdfPack = false;
  rdPdfV3 = false;
  rdPdfTiles = 0;
  rdPdfCols = rdPdfRows = 1;
  if (mMux) xSemaphoreTake(mMux, portMAX_DELAY);
  File f = SD.open(rdPath);
  bool ok = false;
  if (f) {
    uint8_t h[12] = {0};
    size_t got = f.read(h, 8);
    if (got == 8 && h[0] == 'F' && h[1] == 'D' && h[2] == 'B' && h[3] == '1') {
      rdPages = (uint16_t)(h[4] | (h[5] << 8));
      rdPdfPack = false;
      ok = rdPages > 0;
    } else if (got == 8 && h[0] == 'F' && h[1] == 'D' && h[2] == 'B' && h[3] == '2') {
      uint32_t recBytes = 0;
      if (f.read(h + 8, 4) == 4) {
        recBytes = (uint32_t)h[8] | ((uint32_t)h[9] << 8) | ((uint32_t)h[10] << 16) | ((uint32_t)h[11] << 24);
        rdPages = (uint16_t)(h[4] | (h[5] << 8));
        rdPdfPack = true;
        rdPdfV3 = false;
        ok = rdPages > 0 && h[6] == BK_PDF_ZOOM_TILES && h[7] == 3 && recBytes == BK_PDF_RECORD_BYTES;
        if (ok) {
          uint64_t expected = BK_PDF_HEADER + (uint64_t)rdPages * BK_PDF_RECORD_BYTES;
          ok = (uint64_t)f.size() >= expected;
        }
      }
    } else if (got == 8 && h[0] == 'F' && h[1] == 'D' && h[2] == 'B' && h[3] == '3') {
      uint32_t indexBytes = 0;
      if (f.read(h + 8, 4) == 4) {
        indexBytes = (uint32_t)h[8] | ((uint32_t)h[9] << 8) | ((uint32_t)h[10] << 16) | ((uint32_t)h[11] << 24);
        rdPages = (uint16_t)(h[4] | (h[5] << 8));
        rdPdfPack = true;
        rdPdfV3 = true;
        ok = rdPages > 0 && h[6] == 4 && h[7] == 3 && indexBytes == (uint32_t)rdPages * 4UL;
        if (ok) {
          uint64_t minData = BK_PDF_HEADER + (uint64_t)indexBytes;
          ok = (uint64_t)f.size() >= minData + 4UL + BK_PS * 2UL;
          // Validate first and final record offsets before accepting the file.
          if (ok) {
            uint8_t off[4];
            uint32_t first = 0, last = 0;
            ok = f.seek(BK_PDF_HEADER) && f.read(off, 4) == 4;
            if (ok) first = (uint32_t)off[0] | ((uint32_t)off[1] << 8) | ((uint32_t)off[2] << 16) | ((uint32_t)off[3] << 24);
            if (ok) ok = f.seek(BK_PDF_HEADER + (uint32_t)(rdPages - 1) * 4UL) && f.read(off, 4) == 4;
            if (ok) last = (uint32_t)off[0] | ((uint32_t)off[1] << 8) | ((uint32_t)off[2] << 16) | ((uint32_t)off[3] << 24);
            if (ok) ok = first >= minData && last >= first && last < f.size();
          }
        }
      }
    }
    f.close();
  }
  if (mMux) xSemaphoreGive(mMux);
  if (!ok) { rdPdfPack = false; rdPdfV3 = false; rdPdfTiles = 0; }
  return ok;
}
// Legacy FDB1 renderer. Kept byte-for-byte compatible with existing .bkp books.
static void bkBlit(int y0) {
  static uint16_t line[BK_W];
  uint16_t sh[4];
  uint16_t tc = RGB565(240,232,226), bg = RGB565(22,15,18);
  for (int k = 0; k < 4; k++) {
    int r = (((bg >> 11) & 31) * (3 - k) + ((tc >> 11) & 31) * k) / 3;
    int g = (((bg >> 5) & 63) * (3 - k) + ((tc >> 5) & 63) * k) / 3;
    int b = ((bg & 31) * (3 - k) + (tc & 31) * k) / 3;
    sh[k] = (uint16_t)((r << 11) | (g << 5) | b);
  }
  if (mMux) xSemaphoreTake(mMux, portMAX_DELAY);
  File f = SD.open(rdPath);
  if (f && f.seek(8 + (uint32_t)rdCur * BK_PS)) {
    uint8_t row[BK_ROWB];
    for (int y = 0; y < BK_H; y++) {
      if (f.read(row, BK_ROWB) != BK_ROWB) break;
      for (int i = 0; i < BK_ROWB; i++) {
        uint8_t v = row[i];
        line[i * 4]     = sh[(v >> 6) & 3];
        line[i * 4 + 1] = sh[(v >> 4) & 3];
        line[i * 4 + 2] = sh[(v >> 2) & 3];
        line[i * 4 + 3] = sh[v & 3];
      }
      lcd.pushImage(0, y0 + y, BK_W, 1, line);
    }
  }
  if (f) f.close();
  if (mMux) xSemaphoreGive(mMux);
}
// PDF renderer for FDB2 (legacy fixed records) and FDB3 (indexed variable records).
// Reads one 320x176 2-bpp image a row at a time; no large page buffer is allocated.
static void bkPdfBlit(int y0) {
  static uint16_t line[BK_W];
  uint16_t sh[4];
  const uint16_t tc = RGB565(240,232,226), bg = RGB565(22,15,18);
  for (int k = 0; k < 4; k++) {
    int r = (((bg >> 11) & 31) * (3 - k) + ((tc >> 11) & 31) * k) / 3;
    int g = (((bg >> 5) & 63) * (3 - k) + ((tc >> 5) & 63) * k) / 3;
    int b = ((bg & 31) * (3 - k) + (tc & 31) * k) / 3;
    sh[k] = (uint16_t)((r << 11) | (g << 5) | b);
  }
  if (mMux) xSemaphoreTake(mMux, portMAX_DELAY);
  File f = SD.open(rdPath);
  if (f) {
    uint32_t base = 0;
    bool baseOk = false;
    if (rdPdfV3) {
      uint8_t off[4] = {0};
      if (f.seek(BK_PDF_HEADER + (uint32_t)rdCur * 4UL) && f.read(off, 4) == 4) {
        base = (uint32_t)off[0] | ((uint32_t)off[1] << 8) | ((uint32_t)off[2] << 16) | ((uint32_t)off[3] << 24);
        baseOk = base >= BK_PDF_HEADER + (uint32_t)rdPages * 4UL && base + 4UL + BK_PS <= f.size();
      }
    } else {
      base = BK_PDF_HEADER + (uint32_t)rdCur * BK_PDF_RECORD_BYTES;
      baseOk = base + 4UL + BK_PS <= f.size();
    }

    uint8_t meta[4] = {0};
    if (baseOk && f.seek(base) && f.read(meta, 4) == 4) {
      if (rdPdfV3) {
        rdPdfCols = meta[0] < 1 ? 1 : (meta[0] > 6 ? 6 : meta[0]);
        rdPdfRows = meta[1] < 1 ? 1 : (meta[1] > 8 ? 8 : meta[1]);
        rdPdfTiles = (uint8_t)(rdPdfCols * rdPdfRows);
      } else {
        rdPdfTiles = meta[0] < 1 ? 1 : (meta[0] > BK_PDF_ZOOM_TILES ? BK_PDF_ZOOM_TILES : meta[0]);
        rdPdfCols = 1;
        rdPdfRows = rdPdfTiles;
      }
      uint8_t imageSlot = 0;
      if (rdZoomMode) {
        if (rdZoomTile >= rdPdfTiles) rdZoomTile = 0;
        imageSlot = (uint8_t)(1 + rdZoomTile);
      }
      uint32_t imageOffset = base + 4UL + (uint32_t)imageSlot * BK_PS;
      if (f.seek(imageOffset) && imageOffset + BK_PS <= f.size()) {
        uint8_t row[BK_ROWB];
        for (int y = 0; y < BK_H; y++) {
          if (f.read(row, BK_ROWB) != BK_ROWB) break;
          for (int i = 0; i < BK_ROWB; i++) {
            uint8_t v = row[i];
            line[i * 4]     = sh[(v >> 6) & 3];
            line[i * 4 + 1] = sh[(v >> 4) & 3];
            line[i * 4 + 2] = sh[(v >> 2) & 3];
            line[i * 4 + 3] = sh[v & 3];
          }
          lcd.pushImage(0, y0 + y, BK_W, 1, line);
        }
      }
    }
    f.close();
  }
  if (mMux) xSemaphoreGive(mMux);
}

void musicStop() {
  if (!mMux) return;
  xSemaphoreTake(mMux, portMAX_DELAY);
  if (mMp3) { if (mMp3->isRunning()) mMp3->stop(); delete mMp3; mMp3 = nullptr; }
  if (mFile) { delete mFile; mFile = nullptr; }
  if (mOut) { mOut->stop(); delete mOut; mOut = nullptr; }
  xSemaphoreGive(mMux);
  mEnded = false;
  if (musicActive) {
    musicActive = false;
    dac_output_disable(DAC_CHANNEL_2);
    pinMode(T_CLK, OUTPUT); digitalWrite(T_CLK, LOW);
    buzzAttach();
  }
  mPaused = false;
  mCur = -1;
  uiDirty = true;
}
static void musicApplyGain() { if (mOut) mOut->SetGain((float)cfg.vol * 0.012f); }
bool musicPlay(int8_t i) {
  if(transferBusy){toast("Upload in progress");return false;}
  if (i < 0 || i >= (int8_t)mTrackN) return false;
  if (!mMux) mMux = xSemaphoreCreateMutex();
  if (!mMux){toast("No audio memory");return false;}
  if(!mTaskStarted)mTaskStarted=xTaskCreatePinnedToCore(musicTask,"music",12288,nullptr,2,nullptr,0)==pdPASS;
  if(!mTaskStarted){toast("Audio task failed");return false;}
  musicStop();
  if (ESP.getFreeHeap() < 50000 || ESP.getMaxAllocHeap() < 14000) {
    static char lm[32];
    snprintf(lm, sizeof(lm), "Low RAM: %uK free, %uK block", (unsigned)(ESP.getFreeHeap() / 1024), (unsigned)(ESP.getMaxAllocHeap() / 1024));
    toast(lm);
    return false;
  }
  char path[64];
  snprintf(path, sizeof(path), "%s/%s", SD_MUSIC_DIR, mTracks[i]);
  buzzStop();
  buzzDetach();
  xSemaphoreTake(mMux, portMAX_DELAY);
  mFile = new AudioFileSourceSD(path);
  mOut  = new BatDAC();
  musicApplyGain();
  mMp3  = new AudioGeneratorMP3();
  bool ok = mFile->isOpen() && mMp3->begin(mFile, mOut);
  if(!ok)xSemaphoreGive(mMux);
  if (!ok) { musicActive = true; musicStop(); toast("Cannot play file"); return false; }

  pinMode(T_CLK, OUTPUT); digitalWrite(T_CLK, LOW);
  musicActive = true;
  mPaused = false;
  mEnded = false;
  mCur = i;
  mStartMs = millis();
  xSemaphoreGive(mMux);
  uiDirty = true;
  return true;
}
void musicTogglePause() { if (!musicActive) return; mPaused = !mPaused; uiDirty = true; }
void musicNext(int8_t dir) {
  if (!mTrackN) return;
  int8_t n = (int8_t)(mCur < 0 ? 0 : (mCur + dir + mTrackN) % mTrackN);
  musicPlay(n);
}
void musicTick() { if (mEnded) { mEnded = false; if(!mOut||mOut->fault||mOut->sent<8000){musicStop();toast("Playback failed - check MP3");}else musicNext(1); } }
void musicVolumeChanged() { if (mMux && mOut) { xSemaphoreTake(mMux, portMAX_DELAY); musicApplyGain(); xSemaphoreGive(mMux); } }
uint32_t musicElapsedS() { return musicActive ? (mPaused ? 0 : (millis() - mStartMs) / 1000UL) : 0; }
#define MAP_LOCK()   do { if (mMux) xSemaphoreTake(mMux, portMAX_DELAY); } while(0)
#define MAP_UNLOCK() do { if (mMux) xSemaphoreGive(mMux); } while(0)
#else
#define MAP_LOCK()   do {} while(0)
#define MAP_UNLOCK() do {} while(0)
bool sdInit() { return false; }
void musicScan() { mTrackN = 0; }
void bookScan() { bN = 0; }
static bool bkHeader() { rdPdfPack = false; rdPdfV3 = false; rdPdfTiles = 0; rdPdfCols = rdPdfRows = 1; return false; }
static void bkBlit(int) {}
static void bkPdfBlit(int) {}
void musicStop() {}
bool musicPlay(int8_t) { return false; }
void musicTogglePause() {}
void musicNext(int8_t) {}
void musicTick() {}
void musicVolumeChanged() {}
uint32_t musicElapsedS() { return 0; }
#endif

static const char* rdKey() {
  static char k[12];
  uint32_t h = 2166136261u;
  for (const char* p = bNames[rdIdx]; *p; p++) { h ^= (uint8_t)*p; h *= 16777619u; }
  snprintf(k, sizeof(k), "b%08lx", (unsigned long)h);
  return k;
}
static const char* rdViewKey() {
  static char k[12];
  const char* base = rdKey();
  snprintf(k, sizeof(k), "v%s", base + 1);
  return k;
}
void rdSaveBookmark() {
  if (!rdPath[0]) return;
  prefs.putUShort(rdKey(), rdCur);
  if (rdPdfPack) prefs.putUChar(rdViewKey(), (uint8_t)((rdZoomMode ? 0x80 : 0) | (rdZoomTile & 0x7F)));
}
void rdOpen(uint8_t i) {
  if (i >= bN) return;
  rdIdx = i;
  snprintf(rdPath, sizeof(rdPath), "/books/%s", bNames[i]);
  if (!bkHeader()) { toast("Not a valid book"); rdPath[0] = 0; return; }
  rdCur = prefs.getUShort(rdKey(), 0);
  if (rdCur >= rdPages) rdCur = 0;
  rdZoomMode = false;
  rdZoomTile = 0;
  if (rdPdfPack) {
    uint8_t view = prefs.getUChar(rdViewKey(), 0);
    rdZoomMode = (view & 0x80) != 0;
    rdZoomTile = view & 0x7F;
    if (!rdPdfV3 && rdZoomTile >= BK_PDF_ZOOM_TILES) rdZoomTile = 0;
  }
  rdPdfTiles = 0;
  rdTurn = 0;
  navTo(SC_READER);
}
static void rdTogglePdfView() {
  if (!rdPdfPack) { toast("Zoom mode is for PDF books"); return; }
  rdZoomMode = !rdZoomMode;
  rdZoomTile = 0;
  rdSaveBookmark();
  uiDirty = true;
}
void rdGo(int d) {
  if (rdPdfPack && rdZoomMode) {
    if (d > 0) {
      if (rdZoomTile + 1 < rdPdfTiles) rdZoomTile++;
      else if (rdCur + 1 < rdPages) { rdCur++; rdZoomTile = 0; rdPdfTiles = 0; }
      else { toast("End of PDF"); return; }
    } else {
      if (rdZoomTile > 0) rdZoomTile--;
      else if (rdCur > 0) { rdCur--; rdZoomTile = 0; rdPdfTiles = 0; }
      else { toast("First page"); return; }
    }
  } else {
    int n = (int)rdCur + d;
    if (n < 0) { toast("First page"); return; }
    if (n >= rdPages) { toast("The end"); return; }
    rdCur = (uint16_t)n;
    rdZoomTile = 0;
    rdPdfTiles = 0;
  }
  if (++rdTurn % 3 == 0) rdSaveBookmark();
  uiDirty = true;
}

struct KConst { const char* n; const char* v; const char* u; uint8_t cat; };
static const KConst KC[] = {
  {"Speed of light c","299792458","m/s",0},{"Gravitational G","6.67430e-11","N m^2/kg^2",0},
  {"Planck h","6.62607015e-34","J s",0},{"Reduced Planck hbar","1.054571817e-34","J s",0},
  {"Elementary charge e","1.602176634e-19","C",0},{"Boltzmann k","1.380649e-23","J/K",0},
  {"Coulomb k","8.9875517923e9","N m^2/C^2",0},{"Permittivity eps0","8.8541878128e-12","F/m",0},
  {"Permeability mu0","1.25663706212e-6","N/A^2",0},{"Stefan-Boltzmann","5.670374419e-8","W/m^2K^4",0},
  {"Wien constant b","2.897771955e-3","m K",0},{"Std gravity g","9.80665","m/s^2",0},
  {"Std atmosphere","101325","Pa",0},{"Electron mass","9.1093837015e-31","kg",0},
  {"Proton mass","1.67262192369e-27","kg",0},{"Neutron mass","1.67492749804e-27","kg",0},
  {"Fine structure alpha","7.2973525693e-3","",0},{"Rydberg R","1.0973731568e7","1/m",0},
  {"Bohr radius","5.29177210903e-11","m",0},{"Bohr magneton","9.2740100783e-24","J/T",0},
  {"Planck length","1.616255e-35","m",0},{"Electron volt","1.602176634e-19","J",0},
  {"Avogadro NA","6.02214076e23","1/mol",1},{"Gas constant R","8.314462618","J/mol K",1},
  {"Gas const (L atm)","0.082057366","L atm/mol K",1},{"Faraday F","96485.33212","C/mol",1},
  {"Atomic mass unit u","1.66053906660e-27","kg",1},{"u in energy","931.49410242","MeV",1},
  {"Molar vol (0C,1atm)","22.41396954","L/mol",1},{"Zero Celsius","273.15","K",1},
  {"Water spec. heat","4186","J/kg K",1},{"Water fusion heat","3.34e5","J/kg",1},
  {"Water vapor. heat","2.26e6","J/kg",1},{"Water density","997","kg/m^3",1},
  {"Air density (15C)","1.225","kg/m^3",1},{"Speed of sound (20C)","343","m/s",1},
  {"Earth mass","5.9722e24","kg",2},{"Earth mean radius","6.371e6","m",2},
  {"Earth equat. radius","6.378137e6","m",2},{"Earth escape speed","1.119e4","m/s",2},
  {"Earth orbital speed","2.978e4","m/s",2},{"Sidereal day","86164.1","s",2},
  {"Earth-Sun dist (AU)","1.495978707e11","m",2},{"Earth-Moon dist","3.844e8","m",2},
  {"Moon mass","7.342e22","kg",2},{"Moon radius","1.7374e6","m",2},
  {"Sun mass","1.9885e30","kg",2},{"Sun radius","6.957e8","m",2},
  {"Sun luminosity","3.828e26","W",2},{"Sun surface temp","5772","K",2},
  {"Solar constant","1361","W/m^2",2},{"Mars mass","6.4171e23","kg",2},
  {"Jupiter mass","1.8982e27","kg",2},{"Light year","9.4607304725808e15","m",2},
  {"Parsec","3.0856775814914e16","m",2},{"Age of Earth","4.54e9","years",2},
  {"Pi","3.14159265358979","",3},{"Euler e","2.71828182845905","",3},
  {"Golden ratio phi","1.61803398874989","",3},{"sqrt(2)","1.41421356237310","",3},
  {"sqrt(3)","1.73205080756888","",3},{"ln 2","0.693147180559945","",3},
  {"ln 10","2.30258509299405","",3},{"Euler-Mascheroni","0.577215664901533","",3},
  {"Catalan G","0.915965594177219","",3},{"Apery zeta(3)","1.20205690315959","",3}
};
static const uint8_t N_KC = (uint8_t)(sizeof(KC) / sizeof(KC[0]));
static const char* const KC_CAT[4] = { "PHYSICS", "CHEM", "SPACE", "MATH" };
static uint8_t constCat = 0;
static int kcNth(uint8_t cat, int n) { for (uint8_t i = 0; i < N_KC; i++) if (KC[i].cat == cat) { if (n == 0) return i; n--; } return -1; }
static int kcCount(uint8_t cat) { int n = 0; for (uint8_t i = 0; i < N_KC; i++) if (KC[i].cat == cat) n++; return n; }

// ===================== UI TOOLKIT: sharp, chamfered, geometric =====================
#define SW 320
#define SH 240
struct Btn { int16_t x, y, w, h, id; uint8_t rep; };
static Btn     btns[56];
static uint8_t nB = 0;
static uint8_t listTop = 0;
static char    kbBuf[82], kbTitle[28];
static uint8_t kbMax = 40, kbPass = 0, kbShow = 0, kbShift = 0, kbSym = 0, kbPurpose = 0;
static Screen  kbReturn = SC_HOME;
static char    padBuf[9], padFirst[9];
static uint8_t padLen = 0, padMode = 0, padFails = 0;
static uint32_t padLockUntil = 0;
static char    cExpr[64] = "", cRes[44] = "", cFrac[30] = "", sExpr[64] = "";
static bool    btOn = false;
static uint32_t ctlSaveAt = 0;
static bool    cInv = false, cErr = false;
static double  gx0 = -360, gx1 = 360;
static uint8_t chatSel = 0, elSel = 1, edSlot = 0, wfSel = 0, wfN = 0, wfScanning = 0, sysN = 3;
static Alarm   ea;
static Reminder er;
static int     dtF[5] = { 2026, 1, 1, 12, 0 };
static char    wfName[12][33];
static int8_t  wfRssi[12];
static uint8_t wfOpen[12];
static double  sysA[4][5];
static char    sysOut[64] = "";
static uint32_t lastPeriodic = 0;
enum { KB_TODO = 1, KB_CUSER, KB_CPASS, KB_WPASS, KB_REMTXT, KB_ALABEL, KB_REPLY, KB_EXPR, KB_SYSCELL, KB_SEXPR };

static void bAdd(int x, int y, int w, int h, int id, int rep) {
  if (nB < 56) { btns[nB].x = x; btns[nB].y = y; btns[nB].w = w; btns[nB].h = h; btns[nB].id = id; btns[nB].rep = rep; nB++; }
}
static void setF(int f) {
  if (f == 0) lcd.setFont(&fonts::Font0);
  else if (f == 1) lcd.setFont(&fonts::Font2);
  else if (f == 2) lcd.setFont(&fonts::Font4);
  else lcd.setFont(&fonts::Font7);
}
static void T(int x, int y, const char* s, uint16_t fg, int f, uint16_t bg) { setF(f); lcd.setTextColor(fg, bg); lcd.setCursor(x, y); lcd.print(s); }
static int TW(const char* s, int f) { setF(f); return lcd.textWidth(s); }
static void TC(int cx, int y, const char* s, uint16_t fg, int f, uint16_t bg) { T(cx - TW(s, f) / 2, y, s, fg, f, bg); }
static void TR(int rx, int y, const char* s, uint16_t fg, int f, uint16_t bg) { T(rx - TW(s, f), y, s, fg, f, bg); }
static int FH(int f) { setF(f); return lcd.fontHeight(); }
static uint16_t mix565(uint16_t a, uint16_t b, int pct) {
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31, br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return (uint16_t)((((ar * pct + br * (100 - pct)) / 100) << 11) | (((ag * pct + bg * (100 - pct)) / 100) << 5) | ((ab * pct + bb * (100 - pct)) / 100));
}
// Chamfered rectangle: top-left and bottom-right corners are cut at 45 degrees.
// Flat surfaces with opposing 45-degree corners.
static void cut(int x,int y,int w,int h,int c,uint16_t col){
  if(w<=0||h<=0)return;
  c=c>7?7:c;if(c>w/2)c=w/2;if(c>h/2)c=h/2;
  if(c<=0){lcd.fillRect(x,y,w,h,col);return;}
  if(h>2*c)lcd.fillRect(x,y+c,w,h-2*c,col);
  for(int i=0;i<c;i++){
    lcd.drawFastHLine(x+c-i,y+i,w-c+i,col);
    lcd.drawFastHLine(x,y+h-i-1,w-c+i,col);
  }
}
static void cutO(int x,int y,int w,int h,int c,uint16_t col){
  if(w<=0||h<=0)return;
  c=c>7?7:c;if(c>w/2)c=w/2;if(c>h/2)c=h/2;
  lcd.drawLine(x+c,y,x+w-1,y,col);lcd.drawLine(x+w-1,y,x+w-1,y+h-1-c,col);
  lcd.drawLine(x+w-1,y+h-1-c,x+w-1-c,y+h-1,col);
  lcd.drawLine(x+w-1-c,y+h-1,x,y+h-1,col);
  lcd.drawLine(x,y+h-1,x,y+c,col);lcd.drawLine(x,y+c,x+c,y,col);
}
static void panel(int x, int y, int w, int h, uint16_t fill, uint16_t line) {
  int radius = h<24 ? 6 : 12;
  cut(x,y,w,h,radius,fill);
  cutO(x,y,w,h,radius,line);
}

// Application accents (refreshed dynamically by applyTheme)
static uint16_t APP_COL[24];
void applyTheme(uint8_t t) {
  switch (t) {
    case 5: case 6: case 7: case 8: case 9: {
      static const uint16_t tone[5][6]={
        {0x2124,0x52ab,0xfec8,0xffb2,0xf9e6,0xd69a},
        {0x10e5,0x29eb,0xfde6,0xcfff,0xfb08,0x67ff},
        {0x10e5,0x29eb,0x56ff,0xffff,0xfa09,0xfaea},
        {0x3802,0x8005,0xfe66,0xffd4,0xfb48,0xfba7},
        {0x0923,0x1a29,0xc76e,0xfe8e,0xfac7,0xfe0a}
      };
      const uint16_t *p=tone[t-5];
      C_CARD=p[0];C_LINE=p[1];C_ACC=p[2];C_TXT=0xffff;C_MUT=0xc638;
      C_OK=p[3];C_BAD=p[4];C_BLUE=p[5];C_PURP=p[5];C_AMBER=p[3];break;
    }
    case 0:
      C_CARD=RGB565(46,31,41); C_LINE=RGB565(78,60,67);
      C_TXT=RGB565(255,250,232); C_MUT=RGB565(202,186,183);
      C_ACC=RGB565(255,219,58); C_AMBER=RGB565(255,187,42);
      C_OK=RGB565(255,229,101); C_BAD=RGB565(255,125,99);
      C_BLUE=RGB565(247,212,110); C_PURP=RGB565(255,195,78);
      break;
    case 1: // NEON CYAN
      C_CARD = RGB565(7, 15, 34);  C_LINE = RGB565(18, 52, 88);
      C_TXT  = RGB565(235, 255, 255); C_MUT = RGB565(112, 178, 198);
      C_ACC  = RGB565(0, 240, 255); C_OK  = RGB565(100, 255, 218);
      C_AMBER= RGB565(59, 180, 255); C_BAD = RGB565(255, 77, 148);
      C_BLUE = RGB565(59, 130, 246); C_PURP= RGB565(138, 118, 255);
      break;
    case 2: // BLADE RUNNER
      C_CARD = RGB565(20, 10, 26); C_LINE = RGB565(74, 42, 48);
      C_TXT  = RGB565(255, 244, 224); C_MUT = RGB565(188, 148, 128);
      C_ACC  = RGB565(255, 158, 44); C_OK  = RGB565(76, 201, 240);
      C_AMBER= RGB565(255, 209, 102); C_BAD = RGB565(255, 77, 77);
      C_BLUE = RGB565(72, 149, 239); C_PURP= RGB565(247, 37, 133);
      break;
    case 3: // VAPORWAVE
      C_CARD = RGB565(18, 10, 38); C_LINE = RGB565(72, 44, 116);
      C_TXT  = RGB565(252, 240, 255); C_MUT = RGB565(178, 146, 214);
      C_ACC  = RGB565(255, 106, 213); C_OK  = RGB565(148, 208, 255);
      C_AMBER= RGB565(199, 116, 232); C_BAD = RGB565(255, 72, 165);
      C_BLUE = RGB565(135, 149, 232); C_PURP= RGB565(199, 116, 232);
      break;
    default: // NIGHT CITY (v11 classic)
      C_CARD = 0x0844; C_LINE = 0x1949;
      C_TXT  = 0xF7FF; C_MUT  = 0x7CF3;
      C_ACC  = 0x07FF; C_OK   = 0x07F3;
      C_AMBER= 0xFFE1; C_BAD  = 0xF950;
      C_BLUE = 0x3C3F; C_PURP = 0x99DF;
      break;
  }
  C_WARN = C_AMBER;
  uint16_t cols[24] = {
    C_ACC,   C_AMBER, C_BAD,   C_OK,    C_BAD,   C_ACC,
    C_AMBER, C_OK,    C_AMBER, C_PURP,  C_BAD,   C_OK,
    C_BAD,   C_ACC,   C_BLUE,  C_BLUE,  C_AMBER, C_OK,
    C_OK,    C_OK,    C_BAD,   C_ACC,   C_BLUE,  C_AMBER
  };
  memcpy(APP_COL, cols, sizeof(APP_COL));
}
uint32_t petXpNeeded() { return 100UL + (uint32_t)(petLevel > 0 ? petLevel - 1 : 0) * 50UL; }
const char* petStageName() {
  if (petLevel >= 15) return "APEX";
  if (petLevel >= 10) return "NETRUNNER";
  if (petLevel >= 6)  return "RUNNER";
  if (petLevel >= 3)  return "ROOKIE";
  return "SPARK";
}
void petAwardXp(uint16_t pts) {
  petXp += pts;
  bool leveled = false;
  while (petXp >= petXpNeeded() && petLevel < 99) {
    petXp -= petXpNeeded();
    petLevel++;
    leveled = true;
  }
  prefs.putULong("petxp", petXp);
  prefs.putUShort("petlvl", petLevel);
  if (leveled) {
    char msg[36];
    snprintf(msg, sizeof(msg), "BAT LV.%u %s!", (unsigned)petLevel, petStageName());
    toastMs(msg, 4500);
    cyberPet.celebrate();
  }
}
void rtGetSlot(uint8_t d, uint8_t s, char* subj, size_t sn, char* det, size_t dn, uint8_t* kind) {
  if (d >= RT_DAYS) d = 0;
  if (s >= RT_SLOTS) s = 0;
  char key[8];
  snprintf(key, sizeof(key), "ro%u_%u", (unsigned)d, (unsigned)s);
  if (prefs.isKey(key)) {
    String ov = prefs.getString(key, "");
    if (ov.length() >= 3) {
      int p1 = ov.indexOf('|');
      int p2 = (p1 >= 0) ? ov.indexOf('|', p1 + 1) : -1;
      if (p1 > 0 && p2 > p1) {
        String sj = ov.substring(0, p1);
        String dt = ov.substring(p1 + 1, p2);
        int kd = ov.substring(p2 + 1).toInt();
        if (kd < 0 || kd > 5) kd = 0;
        strncpy(subj, sj.c_str(), sn - 1); subj[sn - 1] = 0;
        strncpy(det, dt.c_str(), dn - 1); det[dn - 1] = 0;
        if (kind) *kind = (uint8_t)kd;
        return;
      }
    }
  }
  strncpy(subj, RT_SCHEDULE[d][s].subject, sn - 1); subj[sn - 1] = 0;
  strncpy(det, RT_SCHEDULE[d][s].detail, dn - 1); det[dn - 1] = 0;
  if (kind) *kind = RT_SCHEDULE[d][s].kind;
}
static const char* const APP_NM[24] = {
  "ALARMS","REMIND","FOCUS","TASKS","CHAT","CALC","SOLVER","GRAPH","FORMULA","PERIODIC",
  "MUSIC","STATS","COACH","SETTINGS","CONTROL","BOOKS","CONST","SYSMON","MATRIX","SNAKE","THE BAT","WEATHER","MAP","ROUTINE"
};
static const uint8_t APP_IC[24] = { 0,1,2,3,4,5,6,7,8,9,10,11,12,13,20,21,22,23,25,26,27,28,29,30 };

#define PX(v) (ox + (v) * sz / 24)
#define PY(v) (oy + (v) * sz / 24)
#define PS(v) ((((v) * sz / 24) > 0) ? ((v) * sz / 24) : 1)
static void ln2(int ox, int oy, int sz, int a, int b, int c, int d, uint16_t col) {
  lcd.drawLine(PX(a), PY(b), PX(c), PY(d), col);
  lcd.drawLine(PX(a) + 1, PY(b), PX(c) + 1, PY(d), col);
  lcd.drawLine(PX(a), PY(b) + 1, PX(c), PY(d) + 1, col);
}
#define TRI(a,b,c,d,e,f) lcd.fillTriangle(PX(a), PY(b), PX(c), PY(d), PX(e), PY(f), c0)
#define TRB(a,b,c,d,e,f) lcd.fillTriangle(PX(a), PY(b), PX(c), PY(d), PX(e), PY(f), b)
#define LN(a,b,c,d) ln2(ox, oy, sz, a, b, c, d, c0)
#define RC(a,b,c,d) lcd.fillRect(PX(a), PY(b), PS(c), PS(d), c0)
#define RB(a,b,c,d) lcd.fillRect(PX(a), PY(b), PS(c), PS(d), b)
// Geometric icons: only straight lines, rectangles and triangles. c0 = ink, b = background behind the icon.
static void drawIcon(int id, int ox, int oy, int sz, uint16_t c0, uint16_t b) {
  switch (id) {
    case 0: // alarm: hexagon + hands + two bell wedges
      LN(12,4,20,8); LN(20,8,20,18); LN(20,18,12,22); LN(12,22,4,18); LN(4,18,4,8); LN(4,8,12,4);
      LN(12,13,12,8); LN(12,13,16,15); TRI(1,7,7,1,7,7); TRI(23,7,17,1,17,7); break;
    case 1: // bell: triangle body
      TRI(12,2,4,18,20,18); RC(2,18,20,3); TRI(9,21,15,21,12,24); break;
    case 2: // focus: nested diamonds
      LN(12,2,22,12); LN(22,12,12,22); LN(12,22,2,12); LN(2,12,12,2);
      TRI(12,7,17,12,12,17); TRI(12,7,7,12,12,17); TRB(12,10,14,12,12,14); TRB(12,10,10,12,12,14); break;
    case 3: // checklist
      for (int i = 0; i < 3; i++) { lcd.drawRect(PX(2), PY(3 + i * 7), PS(5), PS(5), c0); RC(10, 5 + i * 7, 12, 2); }
      RC(2, 3, 5, 5); break;
    case 4: // chat bubble
      RC(2,3,20,13); TRI(5,16,5,22,11,16); for (int i = 0; i < 3; i++) RB(6 + i * 5, 8, 2, 2); break;
    case 5: // calculator
      RC(3,2,18,20); RB(6,5,12,4);
      for (int i = 0; i < 3; i++) { RB(6 + i * 5, 12, 3, 3); RB(6 + i * 5, 17, 3, 3); } break;
    case 6: // x =
      LN(2,6,10,18); LN(10,6,2,18); RC(14,8,8,3); RC(14,14,8,3); break;
    case 7: // graph
      RC(3,2,2,19); RC(3,19,19,2); LN(5,17,9,10); LN(9,10,14,14); LN(14,14,21,4); break;
    case 8: // sigma
      LN(19,3,5,3); LN(5,3,13,12); LN(13,12,5,21); LN(5,21,19,21); break;
    case 9: // table
      for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) { if ((r + k) % 2) lcd.drawRect(PX(2 + k * 7), PY(2 + r * 7), PS(6), PS(6), c0); else RC(2 + k * 7, 2 + r * 7, 6, 6); } break;
    case 10: // music
      TRI(4,18,8,15,12,18); TRI(4,18,8,21,12,18); RC(11,4,2,14); TRI(13,4,21,8,13,10); break;
    case 11: // bars
      RC(3,13,5,8); RC(10,7,5,14); RC(17,3,5,18); break;
    case 12: // angular heart
      TRI(2,10,8,3,12,10); TRI(12,10,16,3,22,10); TRI(2,10,22,10,12,22); break;
    case 13: // octagon gear
      TRI(12,12,8,3,16,3); TRI(12,12,16,3,21,8); TRI(12,12,21,8,21,16); TRI(12,12,21,16,16,21);
      TRI(12,12,16,21,8,21); TRI(12,12,8,21,3,16); TRI(12,12,3,16,3,8); TRI(12,12,3,8,8,3);
      RB(9,9,6,6); break;
    case 14: // wifi chevrons
      LN(2,10,12,4); LN(12,4,22,10); LN(5,14,12,10); LN(12,10,19,14); LN(8,18,12,16); LN(12,16,16,18); RC(11,20,3,3); break;
    case 15: // bluetooth
      LN(12,2,12,22); LN(12,2,18,7); LN(18,7,6,17); LN(12,22,18,17); LN(18,17,6,7); break;
    case 16: // speaker
      RC(3,9,5,6); TRI(8,9,15,4,15,20); TRI(8,9,8,15,15,20); LN(18,9,20,12); LN(20,12,18,15); LN(21,6,23,12); LN(23,12,21,18); break;
    case 17: // sun
      TRI(12,6,18,12,12,18); TRI(12,6,6,12,12,18); LN(12,1,12,3); LN(12,21,12,23); LN(1,12,3,12); LN(21,12,23,12); break;
    case 18: // lock
      LN(8,3,16,3); LN(8,3,8,10); LN(16,3,16,10); RC(5,10,14,11); RB(11,14,2,4); break;
    case 19: // grid
      for (int r = 0; r < 2; r++) for (int k = 0; k < 2; k++) RC(3 + k * 10, 3 + r * 10, 8, 8); break;
    case 20: // sliders
      for (int r = 0; r < 3; r++) { int kx = (r == 0) ? 8 : (r == 1 ? 16 : 10); RC(2, 5 + r * 7, 20, 2); RC(kx - 2, 3 + r * 7, 5, 6); } break;
    case 21: // book
      TRI(2,4,11,6,11,20); TRI(2,4,2,18,11,20); TRI(22,4,13,6,13,20); TRI(22,4,22,18,13,20); break;
    case 22: // pi
      RC(3,5,18,3); RC(8,8,3,13); RC(15,8,3,10); RC(15,18,6,3); break;
    case 23: // chip
      RC(6,6,12,12); RB(9,9,6,6); for (int k = 0; k < 3; k++) { RC(8 + k * 4, 2, 2, 4); RC(8 + k * 4, 18, 2, 4); } break;
    case 25: // matrix rain
      for (int k = 0; k < 4; k++) { RC(3 + k * 5, 2 + (k % 2) * 4, 3, 3); RC(3 + k * 5, 7 + (k % 2) * 4, 3, 3); RC(3 + k * 5, 12 + (k % 2) * 4, 3, 3); } break;
    case 26: // snake
      RC(2,16,6,5); RC(8,16,5,5); RC(13,10,5,11); RC(13,4,9,5); TRB(19,5,21,5,20,7); break;
  }
}
// -----------------------------------------------------------------------------
#include "SolarArt.h"
// A single scanline keeps the glyph renderer off the heap.
static void solarMask(const uint8_t *mask,int x,int y,int h,uint16_t fg,uint16_t bg){
  uint16_t pal[16],row[32];
  for(int i=0;i<16;i++)pal[i]=mix565(fg,bg,(100*i+7)/15);
  const bool priorSwap=lcd.getSwapBytes(); lcd.setSwapBytes(true);
  lcd.startWrite();
  for(int v=0;v<h;v++){
    for(int u=0;u<16;u++){
      uint8_t a=pgm_read_byte(mask++);
      row[2*u]=pal[a>>4];row[2*u+1]=pal[a&15];
    }
    lcd.pushImage(x,y+v,32,1,row);
  }
  lcd.endWrite(); lcd.setSwapBytes(priorSwap);
}
static void solarTile(int id,int x,int y,bool lit){
  uint16_t bg=lit?C_ACC:C_CARD;
  cut(x,y,42,42,11,bg);
  solarMask(solarIcons[id],x+5,y+5,32,lit?C_DARK:C_ACC,bg);
}
static void solarNumber(int cx,int y,const char *s,uint16_t fg,uint16_t bg){
  int width=0;for(const char*p=s;*p;p++)width+=*p==':'?14:32;
  int x=cx-width/2;
  for(;*s;s++){
    if(*s==':'){lcd.fillCircle(x+7,y+17,4,fg);lcd.fillCircle(x+7,y+35,4,fg);x+=14;}
    else if(*s>='0'&&*s<='9'){solarMask(solarDigits[*s-'0'],x,y,48,fg,bg);x+=32;}
  }
}
#undef PX
#undef PY
#undef PS

static void button(int x, int y, int w, int h, const char* label, int id, uint16_t bg, uint16_t fg, int f) {
  int radius = h<24 ? 6 : 12;
  cut(x,y,w,h,radius,bg);
  if(bg==C_CARD) cutO(x,y,w,h,radius,C_LINE);
  while(f>0 && TW(label,f)>w-5) --f;
  TC(x + w / 2, y + (h - FH(f)) / 2, label, fg, f, bg);
  bAdd(x, y, w, h, id, 0);
}
static void buttonR(int x, int y, int w, int h, const char* label, int id, uint16_t bg, uint16_t fg, int f) {
  button(x, y, w, h, label, id, bg, fg, f);
  btns[nB - 1].rep = 1;
}
static void clearScreen() { lcd.fillScreen(C_BG); nB = 0; }
static void header(const char* title) {
  lcd.fillRect(0,0,320,28,C_BG);
  cut(5,2,34,23,10,C_ACC);
  for(int k=0;k<3;k++){
    lcd.drawLine(17+k,13,23+k,7,C_DARK);lcd.drawLine(17+k,13,23+k,19,C_DARK);
  }
  T(46,6,title,C_TXT,TW(title,1)>174?0:1,C_BG);
  bAdd(0, 0, 44, 28, 1, 0);
  char b[12] = "";
  if (timeValid) fmtClock(tmNow.tm_hour, tmNow.tm_min, b, sizeof(b));
  TR(SW - 26, 9, b, C_MUT, 0, C_BG);
  drawIcon(14, SW - 22, 5, 17, wifiUp ? C_ACC : C_MUT, C_BG);
}
static void progressBar(int x, int y, int w, int h, int pct, uint16_t col) {
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  int n=w*pct/100;
  cut(x,y,w,h,h/2,C_LINE);
  if(n>0)cut(x,y,n,h,(n<h?n:h)/2,col);
}
static void drawToast() {
  if (!toastMsg[0] || (int32_t)(toastUntil - millis()) <= 0) return;
  int w = TW(toastMsg, 1) + 28;
  if(w>310)w=310;
  cut((SW-w)/2,SH-42,w,30,14,C_ACC);
  TC(160,SH-42+(w==310?11:7),toastMsg,C_DARK,w==310?0:1,C_ACC);
}
#define LROWS 5
static void listArrows(int n) {
  button(SW - 44, 34, 40, 50, "^", 90, C_CARD, C_ACC, 2);
  button(SW - 44, 150, 40, 50, "v", 91, C_CARD, C_ACC, 2);
  char b[10];
  snprintf(b, sizeof(b), "%u/%d", (unsigned)(listTop + 1 > n ? n : listTop + 1), n);
  TC(SW - 24, 112, n ? b : "0", C_MUT, 0, C_BG);
}
static void listRow(int i, int y, const char* l1, const char* l2, uint16_t col) {
  panel(4, y, SW - 52, 36, C_CARD, C_LINE);
  lcd.fillRect(4, y + 8, 3, 20, C_ACC);
  T(14, y + 2, l1, col, 1, C_CARD);
  if (l2 && l2[0]) T(14, y + 20, l2, C_MUT, 0, C_CARD);
  bAdd(4, y, SW - 52, 36, 100 + i, 0);
}
static bool listNav(int id, int n) {
  if (id == 90) { listTop = listTop >= LROWS ? listTop - LROWS : 0; uiDirty = true; return true; }
  if (id == 91) { if (listTop + LROWS < n) listTop += LROWS; uiDirty = true; return true; }
  return false;
}

// ---- boot: logo (RLE palette image) + terminal log ----
void drawBootLogo(){
  lcd.fillScreen(0x0862);
  TC(160,90,"FocusDroid",0xffe0,2,0x0862);
  TC(160,135,"OPEN EDITION  /  16.2",0xffff,1,0x0862);
}
// ---- keyboard ----
#if ENABLE_BT
void btSet(bool on) {
  if (on == btOn) return;
  if (on) {
    if (ESP.getMaxAllocHeap() < 70000) { toast("Low memory"); return; }
    BLEDevice::init("FocusDroid");
    BLEDevice::getAdvertising()->start();
    btOn = true;
  } else {
    BLEDevice::getAdvertising()->stop();
    BLEDevice::deinit(true);
    btOn = false;
  }
}
#else
void btSet(bool on) { (void)on; toast("Bluetooth is off in this build"); }
#endif
void kbOpen(uint8_t purpose, const char* title, const char* init, uint8_t maxLen, uint8_t pass, Screen ret) {
  kbPurpose = purpose; kbMax = maxLen; kbPass = pass; kbShow = 0; kbShift = 0; kbSym = 0; kbReturn = ret;
  snprintf(kbTitle, sizeof(kbTitle), "%s", title);
  snprintf(kbBuf, sizeof(kbBuf), "%.*s", (int)maxLen, init ? init : "");
  navTo(SC_KEYB);
}
static void drawKeyboard() {
  static const char* const pg[2][4] = {
    { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm,._" },
    { "!@#$%^&*()", "-_=+[]{};:", "'\"\\|/?<>~`", ".,:;!?=^x@" } };
  clearScreen();
  lcd.fillRect(0, 0, SW, 40, C_CARD);
  lcd.fillRect(0, 40, SW, 2, C_ACC);
  T(6, 2, kbTitle, C_MUT, 0, C_CARD);
  char shown[84];
  size_t n = strlen(kbBuf);
  if (kbPass && !kbShow) { memset(shown, '*', n); shown[n] = 0; } else strcpy(shown, kbBuf);
  const char* tail = shown;
  while (TW(tail, 1) > SW - 50 && *tail) tail++;
  T(6, 16, tail, C_TXT, 1, C_CARD);
  if (kbPass) bAdd(0, 0, SW - 40, 40, 995, 0);
  button(SW - 38, 4, 34, 32, "X", 994, C_BAD, C_DARK, 1);
  for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
    char ch = pg[kbSym][r][c];
    if (!kbSym && kbShift && ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
    char l[2] = { ch, 0 };
    button(c * 32 + 1, 46 + r * 37, 30, 35, l, 1000 + (uint8_t)ch, C_CARD, C_TXT, 1);
  }
  button(0, 198, 50, 40, kbShift ? "SHIFT" : "Shift", 990, kbShift ? C_ACC : C_CARD, kbShift ? C_DARK : C_TXT, 1);
  button(52, 198, 50, 40, kbSym ? "abc" : "123", 991, C_CARD, C_TXT, 1);
  button(104, 198, 110, 40, "space", 1032, C_CARD, C_TXT, 1);
  button(216, 198, 50, 40, "<-", 992, C_CARD, C_TXT, 1);
  button(268, 198, 52, 40, "OK", 993, C_ACC, C_DARK, 1);
}
static void onKbDone();
static void keyboardBtn(int id) {
  if (id >= 1000 || id == 1032) {
    char ch = (char)(id >= 1000 ? id - 1000 : 32);
    size_t n = strlen(kbBuf);
    if (n < kbMax && n + 1 < sizeof(kbBuf)) { kbBuf[n] = ch; kbBuf[n + 1] = 0; }
    if (kbShift) kbShift = 0;
  } else if (id == 990) kbShift = !kbShift;
  else if (id == 991) kbSym = !kbSym;
  else if (id == 992) { size_t n = strlen(kbBuf); if (n) kbBuf[n - 1] = 0; }
  else if (id == 995) kbShow = !kbShow;
  else if (id == 994) { navTo(kbReturn); return; }
  else if (id == 993) { onKbDone(); return; }
  uiDirty = true;
}
static void padStart(uint8_t mode) { padMode = mode; padLen = 0; padBuf[0] = 0; padFirst[0] = 0; navTo(mode == 0 ? SC_LOCK : SC_PINPAD); }
static void drawPad() {
  clearScreen();
  static const char* const ttl[5]={"Unlock","New PIN","Repeat PIN","Current PIN","Current PIN"};
  solarTile(25,24,17,true);
  TC(45,72,ttl[padMode],C_TXT,0,C_BG);
  TC(45,87,"4-8 digits",C_MUT,0,C_BG);
  for(int i=0;i<8;i++)lcd.fillCircle(18+(i%4)*18,112+(i/4)*17,5,i<padLen?C_ACC:C_LINE);
  if(padLockUntil && (int32_t)(padLockUntil-millis())>0)TC(45,154,"Please wait",C_BAD,0,C_BG);
  if(padMode!=0)button(8,190,73,40,"Cancel",214,C_CARD,C_TXT,1);
  for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) {
    int x = 90 + c * 76, y = 4 + r * 58;
    char l[3] = { 0, 0, 0 };
    int id;
    if (r < 3) { l[0] = (char)('1' + r * 3 + c); id = 200 + (r * 3 + c + 1); }
    else if (c == 0) { strcpy(l, "C"); id = 210; }
    else if (c == 1) { l[0] = '0'; id = 200; }
    else { strcpy(l, "OK"); id = 211; }
    button(x, y, 72, 54, l, id, id == 211 ? C_ACC : C_CARD, id == 211 ? C_DARK : C_TXT, 2);
  }
}
static void padDone() {
  if (padLockUntil && (int32_t)(padLockUntil - millis()) > 0) { toast("Wait a moment"); return; }
  if (padLen < 4) { toast("Min 4 digits"); return; }
  if (padMode == 0 || padMode == 3 || padMode == 4) {
    if (pinCheck(padBuf)) {
      padFails = 0;
      if (padMode == 0) { locked = false; goHome(); }
      else if (padMode == 3) padStart(1);
      else { pinClear(); cfg.pinOn = 0; settingsChanged(); toast("PIN removed"); navTo(SC_SETTINGS); }
    } else {
      padLen = 0; padBuf[0] = 0;
      if (++padFails >= 5) { padFails = 0; padLockUntil = millis() + 30000UL; }
      toast("Wrong PIN"); BUZZ(PAT_TAP);
    }
  } else if (padMode == 1) { strcpy(padFirst, padBuf); padMode = 2; padLen = 0; padBuf[0] = 0; }
  else {
    if (strcmp(padFirst, padBuf) == 0) { pinSet(padBuf); cfg.pinOn = 1; settingsChanged(); toast("PIN saved"); navTo(SC_SETTINGS); }
    else { toast("PINs differ"); padMode = 1; padLen = 0; padBuf[0] = 0; }
  }
  uiDirty = true;
}
static void padBtn(int id) {
  if (id == 214) { navTo(SC_SETTINGS); return; }
  if (id == 210) { padLen = 0; padBuf[0] = 0; }
  else if (id == 211) { padDone(); return; }
  else if (id >= 200 && id <= 209 && padLen < 8) { padBuf[padLen++] = (char)('0' + id - 200); padBuf[padLen] = 0; }
  uiDirty = true;
}

// ===================== SCREENS =====================
static const char* const DOWN[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static const char* const MONN[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static ChatCache cs;

static bool nextAlarmText(char* out, size_t n) {
  if (!timeValid) return false;
  int nowM = tmNow.tm_hour * 60 + tmNow.tm_min, best = 1 << 30, bi = -1;
  for (int i = 0; i < 6; i++) {
    const Alarm& a = alarms[i];
    if (!a.used || !a.on) continue;
    for (int dd = 0; dd < 8; dd++) {
      bool ok = a.days ? (a.days & (1 << ((tmNow.tm_wday + 6 + dd) % 7))) != 0 : dd <= 1;
      int m = dd * 1440 + a.hour * 60 + a.minute - nowM;
      if (ok && m > 0) { if (m < best) { best = m; bi = i; } break; }
    }
  }
  if (bi < 0) return false;
  char t[12];
  fmtClock(alarms[bi].hour, alarms[bi].minute, t, sizeof(t));
  snprintf(out, n, "NEXT ALARM %s  (in %dh %02dm)", t, best / 60, best % 60);
  return true;
}
static void statusBar(bool reg){
  lcd.fillRect(0,0,112,26,C_BG); lcd.fillRect(206,0,114,26,C_BG);
  drawIcon(14,8,3,18,wifiUp?C_ACC:C_MUT,C_BG);
  drawIcon(15,36,3,18,btOn?C_ACC:C_MUT,C_BG);
  drawIcon(16,60,3,18,cfg.sound?C_ACC:C_MUT,C_BG);
  if(!cfg.sound)lcd.drawLine(62,20,76,5,C_BAD);
  char b[30]; unsigned n=chatUnreadForBadge();
  if(n)snprintf(b,sizeof(b),"%u NEW",n);
  else if(shieldHeld)snprintf(b,sizeof(b),"%u HELD",unsigned(shieldHeld));
  else if(weatherData.valid)snprintf(b,sizeof(b),"%.0fC  LV%u",weatherData.temp,unsigned(petLevel));
  else snprintf(b,sizeof(b),"BAT  LV%u",unsigned(petLevel));
  TR(310,8,b,C_ACC,0,C_BG);
  if(reg){ bAdd(0,0,32,26,19,0); bAdd(32,0,80,26,14,0); bAdd(206,0,114,26,14,0); }
}
static uint16_t rtKindColor(uint8_t kind) {
  switch (kind) {
    case RTK_CORE:    return C_ACC;
    case RTK_TUITION: return C_AMBER;
    case RTK_BGS:     return C_BAD;
    case RTK_LANG:    return C_BLUE;
    case RTK_TEST:    return C_OK;
    default:          return C_MUT;
  }
}
static uint8_t shelf = 0;
static void drawHome(bool full){
  char b[52]; bool live=rstate==RS_RUNNING;
  if(full){
    clearScreen();
    cut(7,27,181,78,15,C_CARD);
    cut(194,27,119,78,15,C_ACC);
    cut(7,111,306,54,14,C_CARD);
    bAdd(7,27,181,78,16,0); bAdd(194,27,119,78,17,0);
    bAdd(7,111,306,54,15,0);
    static const int icons[]={24,2,20,4,14};
    static const int ids[]={10,11,18,13,14};
    static const char*const names[]={"Apps","Focus","BAT","Chat","Control"};
    for(int i=0;i<5;i++){
      int x=34+63*i;
      solarTile(icons[i],x-21,174,i%2==0);TC(x,222,names[i],C_TXT,0,C_BG);
      bAdd(x-29,169,58,69,ids[i],0);
    }
  }
  statusBar(full);
  static int shown=-2;
  int minute=timeValid?tmNow.tm_hour*60+tmNow.tm_min:-1;
  if(full||shown!=minute){
    shown=minute;
    lcd.fillRect(18,32,158,67,C_CARD);
    lcd.fillRect(16,117,286,41,C_CARD);
    if(timeValid){
      int h=tmNow.tm_hour;
      snprintf(b,sizeof(b),"%02d:%02d",cfg.fmt24?h:(h+11)%12+1,tmNow.tm_min);
      solarNumber(97,31,b,C_TXT,C_CARD);
      snprintf(b,sizeof(b),"%s  %d %s %s",DOWN[tmNow.tm_wday],tmNow.tm_mday,MONN[tmNow.tm_mon],cfg.fmt24?"":(h<12?"AM":"PM"));
      TC(97,86,b,C_ACC,0,C_CARD);
      bool active=false;uint8_t slot=rtActiveSlot(tmNow,&active),kind=0;
      uint8_t d=rtDayFromWday(tmNow.tm_wday);
      char subject[24],detail[36];
      rtGetSlot(d,slot,subject,sizeof(subject),detail,sizeof(detail),&kind);
      snprintf(b,sizeof(b),"%s   %s",active?"NOW":"NEXT",RT_WINDOWS[slot].label);
      T(18,119,b,C_ACC,0,C_CARD);
      int days=rtDaysUntilExam(tmNow);
      if(days>=0){snprintf(b,sizeof(b),"SSC D-%d",days);TR(300,119,b,C_MUT,0,C_CARD);}
      T(18,135,subject,C_TXT,1,C_CARD);
      if(rtDoneMask[d]&(1U<<slot))TR(300,139,"DONE",C_ACC,0,C_CARD);
      else {int room=(275-TW(subject,1))/6;if(room>4){if(room<35)detail[room]=0;TR(300,139,detail,C_MUT,0,C_CARD);}}
    }else{
      TC(97,42,"Set time",C_TXT,2,C_CARD);TC(97,82,"Tap for settings",C_ACC,0,C_CARD);
      T(20,121,"STUDY PLAN",C_ACC,0,C_CARD);T(20,135,"Open weekly routine",C_TXT,1,C_CARD);
    }
  }
  lcd.fillRect(204,33,99,65,C_ACC);
  snprintf(b,sizeof(b),"TODAY  %u/%u",unsigned(st.sessions),unsigned(cfg.goal));
  TC(253,39,b,C_DARK,0,C_ACC);
  snprintf(b,sizeof(b),"%lum",UL(st.focusSec/60));TC(253,54,b,C_DARK,2,C_ACC);
  cut(207,87,92,6,3,mix565(C_DARK,C_ACC,20));
  int n=cfg.goal?92*st.sessions/cfg.goal:0;
  if(n>0)cut(207,87,n>92?92:n,6,3,C_DARK);
  if(full)bAdd(113,0,92,25,12,0);
  uint32_t left=(timerRemainingMs()+999UL)/1000UL;
  snprintf(b,sizeof(b),"%02lu:%02lu",UL(left/60),UL(left%60));
  cut(114,1,91,23,11,live?C_ACC:C_CARD);
  uint16_t fg=live?C_DARK:C_ACC;
  if(live){lcd.fillRect(127,8,3,10,fg);lcd.fillRect(133,8,3,10,fg);}
  else lcd.fillTriangle(127,7,127,17,135,12,fg);
  TC(166,5,b,fg,1,live?C_ACC:C_CARD);
}
static void drawApps(){
  clearScreen();header("Apps");
  static const uint8_t order[24]={2,23,3,11,5,6,7,8,9,16,15,12,0,1,4,10,20,19,21,22,18,17,14,13};
  static const char*const name[24]={"Alarms","Remind","Focus","Tasks","Chat","Calc","Solver","Graph","Formulas","Elements","Music","Stats","Coach","Settings","Control","Books","Constants","System","Matrix","Snake","BAT","Weather","Maps","Routine"};
  for(int j=0;j<12;j++){
    int i=order[shelf*12+j],x=40+80*(j%4),y=30+58*(j/4);
    solarTile(i,x-21,y,((j+j/4+shelf)&1)==0);
    TC(x,y+45,name[i],C_TXT,0,C_BG);
    bAdd(x-37,y,74,56,20+i,0);
  }
  button(7,205,150,31,"Study",80,shelf?C_CARD:C_ACC,shelf?C_MUT:C_DARK,1);
  button(163,205,150,31,"Life & tools",81,shelf?C_ACC:C_CARD,shelf?C_DARK:C_MUT,1);
}
static void drawFocus(bool full){
  if(full){
    clearScreen();header(examMode?"Mock exam":"Focus");
    for(int i=0;i<5;i++)button(6+i*62,31,59,26,EXAM_LBL[i],44+i,examMode==i?C_ACC:C_CARD,examMode==i?C_DARK:C_TXT,0);
    button(7,169,141,37,rstate==RS_RUNNING?"Pause":rstate==RS_PAUSED?"Resume":"Start",40,C_ACC,C_DARK,2);
    button(154,169,76,37,"Reset",41,C_CARD,C_TXT,1);
    button(236,169,77,37,"Skip",42,C_CARD,C_TXT,1);
    button(7,211,150,25,"Quotes",43,C_CARD,C_ACC,0);
    button(163,211,150,25,"Desk clock",49,C_CARD,C_ACC,0);
  }
  uint32_t rem=(timerRemainingMs()+999UL)/1000UL;
  bool mock=phase==PH_FOCUS&&examMode;
  bool alert=mock&&rstate==RS_RUNNING&&rem<=300;
  uint16_t ink=alert?(rem<=60?C_BAD:C_AMBER):C_ACC;
  char b[60];
  lcd.fillRect(8,60,304,14,C_BG);
  snprintf(b,sizeof(b),"%s  /  %s",phase==PH_SHORT?"SHORT BREAK":phase==PH_LONG?"LONG BREAK":mock?EXAM_LBL[examMode]:"FOCUS",rstate==RS_RUNNING?"RUNNING":rstate==RS_PAUSED?"PAUSED":"READY");
  TC(160,64,b,ink,0,C_BG);
  if(rem>=3600)snprintf(b,sizeof(b),"%lu:%02lu:%02lu",UL(rem/3600),UL(rem%3600/60),UL(rem%60));
  else snprintf(b,sizeof(b),"%02lu:%02lu",UL(rem/60),UL(rem%60));
  lcd.fillRect(38,75,244,48,C_BG);solarNumber(160,75,b,alert?ink:C_TXT,C_BG);
  progressBar(26,131,268,7,phaseTotalSec?100-int(100ULL*rem/phaseTotalSec):0,ink);
  lcd.fillRect(6,143,308,18,C_BG);
  if(mock)TC(160,149,alert?(rem<=60?"FINAL MINUTE  /  Check your answers":"5 MIN LEFT  /  Review answers"):EXAM_PACE[examMode],ink,0,C_BG);
  else{snprintf(b,sizeof(b),"Cycle %u/%u     Today %u/%u",unsigned(cycleCount+1),unsigned(cfg.longEvery),unsigned(st.sessions),unsigned(cfg.goal));TC(160,149,b,C_MUT,0,C_BG);}
}
static void drawStats(){
  clearScreen();header("Insights");
  char b[60],d[18];fmtDur(st.focusSec,d,sizeof(d));
  cut(7,32,150,59,13,C_ACC);cut(163,32,150,59,13,C_CARD);
  snprintf(b,sizeof(b),"TODAY   %u/%u",unsigned(st.sessions),unsigned(cfg.goal));
  TC(82,42,b,C_DARK,0,C_ACC);TC(82,56,d,C_DARK,2,C_ACC);
  snprintf(b,sizeof(b),"STREAK   BEST %u",unsigned(sg.best));TC(238,42,b,C_MUT,0,C_CARD);
  snprintf(b,sizeof(b),"%u days",unsigned(streakNow()));TC(238,56,b,C_TXT,2,C_CARD);
  fmtDur(sg.weekFocusSec,d,sizeof(d));snprintf(b,sizeof(b),"Week   %u/%u sessions   %s",unsigned(sg.weekSessions),unsigned(cfg.weekGoal),d);T(12,101,b,C_TXT,0,C_BG);
  fmtDur(st.lifeFocusSec,d,sizeof(d));snprintf(b,sizeof(b),"Total  %lu sessions   %s",UL(st.lifeSessions),d);T(12,115,b,C_TXT,0,C_BG);
  snprintf(b,sizeof(b),"Skipped %u   Interrupted %u",unsigned(st.skipped),unsigned(st.interrupted));T(12,129,b,C_MUT,0,C_BG);
  uint16_t mx=1;
  for(int i=0;i<HIST_DAYS;i++)if(hist[i].sessions>mx)mx=hist[i].sessions;
  for(int i=0;i<HIST_DAYS;i++){
    int v=hist[HIST_DAYS-1-i].sessions,h=v*54/mx,x=15+i*42;
    cut(x,160,36,55,6,C_CARD);
    if(h)cut(x,215-h,36,h,h<12?h/2:6,C_ACC);
    snprintf(b,sizeof(b),"%d",v);TC(x+18,147,b,C_TXT,0,C_BG);
  }
  TC(160,225,"7 DAYS   /   SESSIONS   /   OLDEST FIRST",C_MUT,0,C_BG);
}
static void drawTodo() {
  clearScreen();
  header("Tasks");
  char b[48];
  for (int i = 0; i < LROWS && listTop + i < todoCount; i++) {
    int k = listTop + i;
    snprintf(b, sizeof(b), "%s %s", todos[k].done ? "[x]" : "[ ]", todos[k].text);
    listRow(i, 34 + i * 40, b, "tap = done, hold = delete", todos[k].done ? C_MUT : C_TXT);
  }
  if (!todoCount) TC(SW / 2 - 20, 100, "No tasks yet", C_MUT, 1, C_BG);
  listArrows(todoCount);
  button(SW - 44, 206, 40, 30, "+", 92, C_ACC, C_DARK, 2);
}
static void drawWrapped(const char* s, int y0, int f, uint16_t col) {
  char lines[8][22];
  uint8_t n = wrapText(s, 21, lines, 8);
  for (uint8_t i = 0; i < n; i++) T(10, y0 + i * (FH(f) + 2), lines[i], col, f, C_BG);
}
static void drawCoach() {
  clearScreen();
  header(phase == PH_LONG ? "Long break" : "Break coach");
  drawWrapped(coachTip(), 40, 2, C_TXT);
  button(8, 196, 96, 40, "Next tip", 30, C_CARD, C_TXT, 1);
  button(112, 196, 200, 40, phase == PH_FOCUS ? "Start focus" : "Start break", 31, C_ACC, C_DARK, 2);
}
static void drawQuotes() {
  clearScreen();
  header("Motivation");
  if (quoteCount) drawWrapped(quotes[quoteIdx % quoteCount], 40, 2, C_TXT);
  button(8, 196, 96, 40, "Prev", 32, C_CARD, C_TXT, 1);
  button(216, 196, 96, 40, "Next", 33, C_CARD, C_TXT, 1);
}
static void drawAlarms() {
  clearScreen();
  header("Alarms");
  uint8_t idx[6], n = 0;
  for (uint8_t i = 0; i < 6; i++) if (alarms[i].used) idx[n++] = i;
  char t[12], d[24], b[40];
  for (int i = 0; i < LROWS && listTop + i < n; i++) {
    const Alarm& a = alarms[idx[listTop + i]];
    fmtClock(a.hour, a.minute, t, sizeof(t));
    alarmDaysText(a.days, d, sizeof(d));
    snprintf(b, sizeof(b), "%s  %s", t, a.on ? "ON" : "off");
    int y = 34 + i * 40;
    listRow(i, y, b, d, a.on ? C_ACC : C_MUT);
    T(150, y + 2, a.label, C_MUT, 1, C_CARD);
    button(SW - 108, y + 4, 52, 28, a.on ? "ON" : "off", 120 + i, a.on ? C_ACC : C_LINE, a.on ? C_DARK : C_TXT, 1);
  }
  if (!n) TC(SW / 2 - 20, 100, "No alarms", C_MUT, 1, C_BG);
  listArrows(n);
  button(SW - 44, 206, 40, 30, "+", 92, C_ACC, C_DARK, 2);
}
static void drawAlarmEdit() {
  clearScreen();
  header("Edit alarm");
  char b[16];
  snprintf(b, sizeof(b), "%02d", ea.hour); TC(80, 66, b, C_TXT, 2, C_BG);
  snprintf(b, sizeof(b), "%02d", ea.minute); TC(160, 66, b, C_TXT, 2, C_BG);
  TC(120, 64, ":", C_TXT, 2, C_BG);
  buttonR(56, 34, 48, 26, "+", 300, C_CARD, C_ACC, 1); buttonR(56, 98, 48, 26, "-", 301, C_CARD, C_ACC, 1);
  buttonR(136, 34, 48, 26, "+", 302, C_CARD, C_ACC, 1); buttonR(136, 98, 48, 26, "-", 303, C_CARD, C_ACC, 1);
  button(210, 40, 100, 34, ea.on ? "ON" : "OFF", 304, ea.on ? C_ACC : C_LINE, ea.on ? C_DARK : C_TXT, 1);
  static const char* const tn[3] = { "Tone: Classic", "Tone: Fast", "Tone: High" };
  button(210, 84, 100, 34, tn[ea.tone % 3] + 6, 305, C_CARD, C_TXT, 1);
  for (int i = 0; i < 7; i++) {
    static const char* const dn[7] = { "M", "T", "W", "T", "F", "S", "S" };
    bool on = ea.days & (1 << i);
    button(8 + i * 44, 134, 40, 30, dn[i], 310 + i, on ? C_ACC : C_CARD, on ? C_DARK : C_TXT, 1);
  }
  alarmDaysText(ea.days, b, sizeof(b));
  T(8, 170, b, C_MUT, 1, C_BG);
  button(110, 168, 200, 26, ea.label[0] ? ea.label : "(tap to add label)", 306, C_CARD, C_TXT, 1);
  button(8, 202, 96, 34, "Save", 307, C_ACC, C_DARK, 1);
  button(112, 202, 96, 34, "Delete", 308, C_BAD, C_DARK, 1);
  button(216, 202, 96, 34, "Cancel", 309, C_CARD, C_TXT, 1);
}
static void dtDraw(int y0) {
  static const char* const nm[5] = { "Year", "Mon", "Day", "Hour", "Min" };
  static const int xs[5] = { 8, 72, 128, 184, 244 };
  static const int ws[5] = { 56, 48, 48, 52, 52 };
  for (int i = 0; i < 5; i++) {
    char b[8];
    snprintf(b, sizeof(b), i == 0 ? "%d" : "%02d", dtF[i]);
    T(xs[i] + 2, y0 - 12, nm[i], C_MUT, 0, C_BG);
    buttonR(xs[i], y0, ws[i], 26, "+", 400 + i * 2, C_CARD, C_ACC, 1);
    TC(xs[i] + ws[i] / 2, y0 + 34, b, C_TXT, 2, C_BG);
    buttonR(xs[i], y0 + 66, ws[i], 26, "-", 401 + i * 2, C_CARD, C_ACC, 1);
  }
}
static void dtAdjust(int id) {
  int f = (id - 400) / 2, dir = ((id - 400) % 2) ? -1 : 1;
  static const int lo[5] = { 2024, 1, 1, 0, 0 }, hi[5] = { 2099, 12, 31, 23, 59 };
  dtF[f] += dir;
  if (dtF[f] > hi[f]) dtF[f] = lo[f];
  if (dtF[f] < lo[f]) dtF[f] = hi[f];
  uiDirty = true;
}
static uint32_t dtEpoch() {
  long long e = (long long)daysFromCivil(dtF[0], dtF[1], dtF[2]) * 86400LL + dtF[3] * 3600LL + dtF[4] * 60LL - GMT_OFFSET_SEC;
  return e > 0 ? (uint32_t)e : 0;
}
static void dtFromNow() {
  if (timeValid) { dtF[0] = tmNow.tm_year + 1900; dtF[1] = tmNow.tm_mon + 1; dtF[2] = tmNow.tm_mday; dtF[3] = tmNow.tm_hour; dtF[4] = tmNow.tm_min; }
  else { dtF[0] = 2026; dtF[1] = 1; dtF[2] = 1; dtF[3] = 12; dtF[4] = 0; }
}
static void drawRems() {
  clearScreen();
  header("Reminders");
  uint8_t idx[10], n = 0;
  for (uint8_t i = 0; i < 10; i++) if (rems[i].used) idx[n++] = i;
  char b[44];
  for (int i = 0; i < LROWS && listTop + i < n; i++) {
    const Reminder& r = rems[idx[listTop + i]];
    struct tm lt;
    time_t tl = (time_t)r.when + GMT_OFFSET_SEC;
    gmtime_r(&tl, &lt);
    snprintf(b, sizeof(b), "%d %s %02d:%02d %s", lt.tm_mday, MONN[lt.tm_mon % 12], lt.tm_hour, lt.tm_min, r.done ? "(done)" : "");
    listRow(i, 34 + i * 40, r.text, b, r.done ? C_MUT : C_TXT);
  }
  if (!n) TC(SW / 2 - 20, 100, "No reminders", C_MUT, 1, C_BG);
  listArrows(n);
  button(SW - 44, 206, 40, 30, "+", 92, C_ACC, C_DARK, 2);
}
static void drawRemEdit() {
  clearScreen();
  header("Edit reminder");
  dtDraw(52);
  button(8, 158, 304, 30, er.text[0] ? er.text : "(tap to type the reminder)", 320, C_CARD, C_TXT, 1);
  button(8, 202, 96, 34, "Save", 321, C_ACC, C_DARK, 1);
  button(112, 202, 96, 34, "Delete", 322, C_BAD, C_DARK, 1);
  button(216, 202, 96, 34, "Cancel", 323, C_CARD, C_TXT, 1);
}
static void drawRing(bool full) {
  static bool flip = false;
  flip = !flip;
  uint16_t bg = flip ? C_ACC : C_BG, fg = flip ? C_DARK : C_ACC;
  (void)full;
  nB = 0;
  lcd.fillScreen(bg);
  char b[48];
  if (ringKind == 1) {
    fmtClock(alarms[ringIdx].hour, alarms[ringIdx].minute, b, sizeof(b));
    TC(SW / 2, 30, "ALARM", fg, 2, bg);
    TC(SW / 2, 70, b, fg, 2, bg);
    TC(SW / 2, 110, alarms[ringIdx].label, fg, 1, bg);
  } else {
    TC(SW / 2, 30, "REMINDER", fg, 2, bg);
    TC(SW / 2, 80, rems[ringIdx].text, fg, 1, bg);
  }
  button(20, 160, 130, 60, "Snooze", 50, C_CARD, C_TXT, 2);
  button(170, 160, 130, 60, "Stop", 51, C_BAD, C_DARK, 2);
}
static void drawChat() {
  clearScreen();
  header("Chat Now");
  if (chatStatus == CHAT_OUT) {
    TC(SW / 2, 60, "Not logged in", C_TXT, 2, C_BG);
    TC(SW / 2, 96, cfg.wifiOn ? (wifiUp ? "Log in with your Chat Now account" : "Waiting for Wi-Fi...") : "Turn Wi-Fi on in Settings", C_MUT, 1, C_BG);
    if (chatErr[0]) TC(SW / 2, 120, chatErr, C_BAD, 1, C_BG);
    button(80, 150, 160, 44, "Log in", 60, C_ACC, C_DARK, 2);
    return;
  }
  { ChatGuard g; if (g.ok) memcpy(&cs, &chatC, sizeof(cs)); }
  char b[44];
  snprintf(b, sizeof(b), "@%s %s", chatUser, chatStatus == CHAT_LOGIN ? "(connecting)" : (chatStatus == CHAT_ERR ? chatErr : ""));
  T(8, 32, b, chatStatus == CHAT_ERR ? C_BAD : C_MUT, 0, C_BG);
  for (int i = 0; i < LROWS && listTop + i < cs.nConv; i++) {
    const ChatConv& c = cs.conv[listTop + i];
    snprintf(b, sizeof(b), "%s%s", c.name, c.unread ? "  *" : "");
    char s2[40];
    if (cfg.privacy) snprintf(s2, sizeof(s2), "%u new", (unsigned)c.unread);
    else { s2[0] = 0; for (int k = 0; k < cs.nMsg; k++) if (cs.msg[k].conv == listTop + i) { snprintf(s2, sizeof(s2), "%.36s", cs.msg[k].text); break; } }
    listRow(i, 44 + i * 36, b, s2, c.unread ? C_ACC : C_TXT);
  }
  if (!cs.nConv) TC(SW / 2 - 20, 110, chatStatus == CHAT_OK ? "No new messages" : "Loading...", C_MUT, 1, C_BG);
  listArrows(cs.nConv);
  button(SW - 44, 206, 40, 30, "R", 61, C_CARD, C_ACC, 1);
  button(8, 214, 70, 24, "Log out", 62, C_CARD, C_BAD, 0);
}
static void drawThread() {
  clearScreen();
  { ChatGuard g; if (g.ok) memcpy(&cs, &chatC, sizeof(cs)); }
  header(chatSel < cs.nConv ? cs.conv[chatSel].name : "Chat");
  int y = 34, shown = 0;
  char lines[3][22];
  for (int k = 0; k < cs.nMsg && shown < 4; k++) {
    if (cs.msg[k].conv != chatSel) continue;
    bool hide = cfg.privacy && !threadReveal;
    uint8_t nl = wrapText(hide ? "[hidden - tap Reveal]" : cs.msg[k].text, 21, lines, 2);
    for (uint8_t l = 0; l < nl; l++) T(10, y + l * 18, lines[l], cs.msg[k].unread ? C_ACC : C_TXT, 1, C_BG);
    y += nl * 18 + 8;
    shown++;
  }
  if (!shown) TC(SW / 2, 90, "No recent messages", C_MUT, 1, C_BG);
  button(8, 202, 96, 34, "Reply", 70, C_ACC, C_DARK, 1);
  button(112, 202, 96, 34, threadReveal ? "Hide" : "Reveal", 71, C_CARD, C_TXT, 1);
  button(216, 202, 96, 34, "Mark read", 72, C_CARD, C_TXT, 1);
}
static const char* const CK[5][8] = {
  { "7", "8", "9", "/", "(", ")", "DEL", "AC" },
  { "4", "5", "6", "*", "^", "sqrt(", "!", "ans" },
  { "1", "2", "3", "-", "sin(", "cos(", "tan(", "pi" },
  { "0", ".", "e", "+", "ln(", "log(", "exp(", "abs(" },
  { "DEG", "INV", ",", "cbrt(", "nCr(", "^2", "^(-1)", "=" }
};
static const char* const SK[4][8] = {
  { "7", "8", "9", "x", "(", ")", "DEL", "AC" },
  { "4", "5", "6", "^", "=", "+", "-", "*" },
  { "1", "2", "3", "/", "sqrt(", "sin(", "cos(", "tan(" },
  { "0", ".", "pi", "ln(", "log(", "abs(", "exp(", "DEG" }
};
static void drawKeys(int which, int y0, int rh) {
  int rows = which ? 4 : 5;
  for (int r = 0; r < rows; r++) for (int c = 0; c < 8; c++) {
    const char* k = which ? SK[r][c] : CK[r][c];
    char l[8], ins[10];
    snprintf(ins, sizeof(ins), "%s", k);
    if (!which && cInv && r == 2 && c >= 4 && c <= 6) snprintf(ins, sizeof(ins), "a%s", k);
    if (!strcmp(k, "DEG")) snprintf(l, sizeof(l), "%s", mDeg ? "DEG" : "RAD");
    else if (!strcmp(k, "^2")) strcpy(l, "x2");
    else if (!strcmp(k, "^(-1)")) strcpy(l, "x-1");
    else snprintf(l, sizeof(l), "%s", ins);
    size_t ln = strlen(l);
    if (ln > 1 && l[ln - 1] == '(') l[ln - 1] = 0;
    uint16_t bg = C_CARD, fg = C_TXT;
    if (!strcmp(k, "=")) { bg = C_ACC; fg = C_DARK; }
    else if (!strcmp(k, "DEL") || !strcmp(k, "AC")) { bg = mix565(C_BAD, C_CARD, 30); fg = C_BAD; }
    else if (!strcmp(k, "x")) { bg = mix565(C_ACC, C_CARD, 35); fg = C_ACC; }
    else if (strlen(k) == 1 && strchr("+-*/^", k[0])) { bg = mix565(C_ACC, C_CARD, 25); fg = C_ACC; }
    else if (!strcmp(k, "DEG") || !strcmp(k, "INV")) { bg = mix565(C_WARN, C_CARD, 30); fg = C_WARN; }
    else if (strlen(k) > 1 && !(k[0] >= '0' && k[0] <= '9')) { bg = mix565(C_TXT, C_CARD, 14); fg = C_TXT; }
    button(c * 40 + 1, y0 + r * rh, 38, rh - 2, l, (which ? 650 : 600) + r * 8 + c, bg, fg, 1);
  }
}
static void drawCalc() {
  clearScreen();
  lcd.fillRect(0, 0, SW, 86, C_CARD);
  lcd.fillRect(0, 86, SW, 2, C_ACC);
  bAdd(0, 0, SW, 40, 130, 0);
  const char* e = cExpr;
  while (TW(e, 2) > SW - 12 && *e) e++;
  T(6, 6, cExpr[0] ? e : "tap here to type", cExpr[0] ? C_TXT : C_MUT, 2, C_CARD);
  TR(SW - 6, 44, cRes, cErr ? C_BAD : C_ACC, 2, C_CARD);
  T(6, 70, cFrac, C_MUT, 0, C_CARD);
  lcd.fillTriangle(SW - 28, 70, SW - 20, 63, SW - 20, 77, C_ACC);
  bAdd(SW - 40, 58, 40, 26, 131, 0);
  drawKeys(0, 90, 30);
}
static void drawSolver() {
  clearScreen();
  header("Equation solver");
  panel(4, 32, SW - 8, 38, C_CARD, C_ACC);
  const char* e = sExpr;
  while (TW(e, 2) > SW - 24 && *e) e++;
  T(12, 40, sExpr[0] ? e : "tap to type, e.g. 2x^2-3x-2=0", sExpr[0] ? C_TXT : C_MUT, sExpr[0] ? 2 : 1, C_CARD);
  bAdd(4, 32, SW - 8, 38, 140, 0);
  drawKeys(1, 74, 28);
  button(6, 192, 128, 44, "SOLVE", 141, C_ACC, C_DARK, 2);
  button(140, 192, 84, 44, "Graph", 142, C_CARD, C_ACC, 1);
  button(230, 192, 84, 44, "System", 143, C_CARD, C_ACC, 1);
}
static void drawSliders() {
  lcd.fillRect(0, 100, SW, 92, C_BG);
  for (int s = 0; s < 2; s++) {
    int y = 106 + s * 46, pct = s == 0 ? (cfg.bright - 1) * 25 : cfg.vol;
    drawIcon(s == 0 ? 17 : 16, 8, y, 24, C_ACC, C_BG);
    cut(44,y+8,252,8,4,C_LINE);
    lcd.fillRect(44, y + 8, 14 + (238 * pct) / 100, 8, C_ACC);
    int kx = 44 + 7 + (238 * pct) / 100;
    lcd.fillCircle(kx,y+12,10,C_TXT);lcd.fillCircle(kx,y+12,5,C_ACC);
    char b[8];
    snprintf(b, sizeof(b), "%d%%", pct);
    TR(SW - 4, y + 28, b, C_MUT, 0, C_BG);
  }
}
static void drawControl() {
  clearScreen();
  header("Control center");
  static const uint8_t ti[4] = { 14, 15, 16, 17 };
  static const char* const tn[4] = { "Wi-Fi", "Bluetooth", "Sound", "Auto light" };
  bool on[4] = { cfg.wifiOn != 0, btOn, cfg.sound != 0, cfg.autoBright != 0 };
  char sub[4][14];
  snprintf(sub[0], sizeof(sub[0]), "%s", wifiUp ? "Connected" : (cfg.wifiOn ? "Searching" : "Off"));
  snprintf(sub[1], sizeof(sub[1]), "%s", ENABLE_BT ? (btOn ? "Visible" : "Off") : "N/A");
  snprintf(sub[2], sizeof(sub[2]), "%s", cfg.sound ? "On" : "Muted");
  snprintf(sub[3], sizeof(sub[3]), "%s", cfg.autoBright ? "Auto" : "Manual");
  for (int i = 0; i < 4; i++) {
    int x = 6 + i * 80;
    uint16_t bg = on[i] ? C_ACC : C_CARD, fg = on[i] ? C_DARK : C_MUT;
    cut(x,34,74,60,13,bg);
    if (!on[i]) cutO(x,34,74,60,13,C_LINE);
    drawIcon(ti[i], x + 25, 39, 24, fg, bg);
    TC(x + 37, 68, tn[i], on[i] ? C_DARK : C_TXT, 0, bg);
    TC(x + 37, 80, sub[i], fg, 0, bg);
    bAdd(x, 34, 74, 60, 1110 + i, 0);
  }
  drawSliders();
  bAdd(36, 100, 268, 40, 1100, 1);
  bAdd(36, 146, 268, 40, 1101, 1);
  static const char* const bn[4] = { "LOCK", "QR LINK", "AMBIENT", "SETTINGS" };
  const uint16_t bc[4] = { C_BAD, C_OK, C_AMBER, C_ACC };
  for (int i = 0; i < 4; i++) {
    int x = 6 + i * 78;
    cut(x,196,74,38,12,C_CARD);
    TC(x + 37, 208, bn[i], bc[i], 0, C_CARD);
    bAdd(x, 196, 74, 38, 1120 + i, 0);
  }
}
static void drawSolve() {
  clearScreen();
  header("Solver");
  T(8, 34, sExpr, C_MUT, 1, C_BG);
  for (int i = 0; i < solveN; i++) T(8, 58 + i * 18, solveLines[i], i == 0 && solveN > 1 ? C_MUT : C_ACC, 1, C_BG);
}
static void drawSystem() {
  clearScreen();
  header("Linear system");
  for (int r = 0; r < sysN; r++) for (int c = 0; c <= sysN; c++) {
    char b[12];
    fmtNum(sysA[r][c], b, sizeof(b));
    button(6 + c * 62, 34 + r * 32, 58, 28, b, 700 + r * 5 + c, c == sysN ? C_LINE : C_CARD, C_TXT, 0);
  }
  T(6, 34 + sysN * 32 + 2, "x1 x2 .. = coefficients, last column = constant", C_MUT, 0, C_BG);
  button(6, 190, 90, 26, "Size", 711, C_CARD, C_TXT, 1);
  button(102, 190, 90, 26, "Solve", 710, C_ACC, C_DARK, 1);
  button(198, 190, 90, 26, "Clear", 712, C_CARD, C_TXT, 1);
  T(6, 222, sysOut, C_ACC, 1, C_BG);
}
static void drawGraph() {
  clearScreen();
  lcd.drawRect(8, 30, 304, 180, C_LINE);
  bool ok = mParse(sExpr);
  double ymin = 1e300, ymax = -1e300, ys[300];
  bool has[300];
  if (ok) for (int i = 0; i < 300; i++) {
    double x = gx0 + (gx1 - gx0) * i / 299.0, y;
    has[i] = mEval(x, y) && fabs(y) < 1e9;
    ys[i] = y;
    if (has[i]) { if (y < ymin) ymin = y; if (y > ymax) ymax = y; }
  }
  if (!ok || ymin > ymax) TC(SW / 2, 110, "Cannot plot", C_BAD, 1, C_BG);
  else {
    if (ymax - ymin < 1e-9) { ymin -= 1; ymax += 1; }
    double pad = (ymax - ymin) * 0.08; ymin -= pad; ymax += pad;
    if (gx0 < 0 && gx1 > 0) { int ax = 8 + (int)((0 - gx0) / (gx1 - gx0) * 303); lcd.drawFastVLine(ax, 31, 178, C_LINE); }
    if (ymin < 0 && ymax > 0) { int ay = 31 + (int)((ymax - 0) / (ymax - ymin) * 178); lcd.drawFastHLine(9, ay, 302, C_LINE); }
    int px = -1, py = 0;
    for (int i = 0; i < 300; i++) {
      if (!has[i]) { px = -1; continue; }
      int x = 9 + i, y = 31 + (int)((ymax - ys[i]) / (ymax - ymin) * 178);
      if (px >= 0 && abs(y - py) < 150) lcd.drawLine(px, py, x, y, C_ACC); else lcd.drawPixel(x, y, C_ACC);
      px = x; py = y;
    }
    char b[28];
    snprintf(b, sizeof(b), "x:%g..%g", gx0, gx1); T(12, 33, b, C_MUT, 0, C_BG);
    snprintf(b, sizeof(b), "y:%.3g..%.3g", ymin, ymax); T(12, 43, b, C_MUT, 0, C_BG);
  }
  button(4, 213, 52, 26, "Back", 1, C_CARD, C_TXT, 1);
  button(60, 213, 60, 26, "In", 500, C_CARD, C_TXT, 1);
  button(124, 213, 60, 26, "Out", 501, C_CARD, C_TXT, 1);
  button(188, 213, 60, 26, "<", 502, C_CARD, C_TXT, 1);
  button(252, 213, 60, 26, ">", 503, C_CARD, C_TXT, 1);
}
static void drawFormSubj() {
  clearScreen();
  header("Formulas");
  for (int i = 0; i < N_FSUBJ; i++) button(20, 40 + i * 62, 280, 54, F_SUBJ[i].name, 800 + i, C_CARD, C_TXT, 2);
}
static void drawFormTopic() {
  clearScreen();
  header(F_SUBJ[fSubj].name);
  for (int i = 0; i < F_SUBJ[fSubj].n && i < 5; i++) button(20, 36 + i * 40, 280, 36, F_SUBJ[fSubj].t[i].name, 810 + i, C_CARD, C_TXT, 1);
}
static void drawFormView() {
  clearScreen();
  const FTopic& t = F_SUBJ[fSubj].t[fTopic];
  header(t.name);
  uint16_t n = countLines(t.lines);
  char b[44];
  for (int i = 0; i < 9 && fTop + i < n; i++) { nthLine(t.lines, fTop + i, b, sizeof(b)); T(8, 34 + i * 20, b, C_TXT, 1, C_BG); }
  button(SW - 44, 34, 40, 60, "^", 90, C_CARD, C_ACC, 2);
  button(SW - 44, 150, 40, 60, "v", 91, C_CARD, C_ACC, 2);
}
static void elemCell(uint8_t z, int& x, int& y) {
  uint8_t r, c;
  elemPos(z, r, c);
  x = 7 + c * 17;
  y = (r < 7) ? 30 + r * 20 : 30 + 7 * 20 + 8 + (r - 7) * 20;
}
static void drawPeriodic() {
  clearScreen();
  header("Periodic table");
  for (uint8_t z = 1; z <= 118; z++) {
    int x, y;
    elemCell(z, x, y);
    uint16_t col = CAT_COL[elemCat(z)];
    lcd.fillRect(x, y, 16, 19, mix565(col, C_BG, 28));
    lcd.fillRect(x, y, 16, 2, col);
    T(x + 1, y + 6, ELEMS[z - 1].sym, C_TXT, 0, mix565(col, C_BG, 28));
  }
  TC(SW / 2, 226, "Tap an element", C_MUT, 0, C_BG);
}
static void drawElement() {
  clearScreen();
  header("Element");
  const Elem& e = ELEMS[elSel - 1];
  uint16_t col = CAT_COL[elemCat(elSel)];
  cut(8, 36, 96, 96, 10, col);
  char b[48];
  snprintf(b, sizeof(b), "%u", (unsigned)elSel); T(16, 42, b, C_DARK, 1, col);
  TC(56, 68, e.sym, C_DARK, 2, col);
  snprintf(b, sizeof(b), "%.4g", (double)e.mass); TC(56, 108, b, C_DARK, 1, col);
  T(114, 38, e.name, C_TXT, 2, C_BG);
  T(114, 70, CAT_NAME[elemCat(elSel)], col, 1, C_BG);
  snprintf(b, sizeof(b), "State: %s", elemState(elSel)); T(114, 90, b, C_MUT, 1, C_BG);
  uint8_t r, c; elemPos(elSel, r, c);
  if (r < 7) snprintf(b, sizeof(b), "Period %u, group %u", (unsigned)(r + 1), (unsigned)(c + 1)); else snprintf(b, sizeof(b), "f-block (%s)", r == 7 ? "lanthanide" : "actinide");
  T(114, 110, b, C_MUT, 1, C_BG);
  elemConfig(elSel, b, sizeof(b));
  T(8, 144, "Electron configuration:", C_MUT, 0, C_BG);
  T(8, 158, b, C_TXT, 1, C_BG);
  T(8, 184, "Mass = standard atomic weight (u)", C_MUT, 0, C_BG);
  button(8, 202, 96, 34, "Prev", 75, C_CARD, C_TXT, 1);
  button(216, 202, 96, 34, "Next", 76, C_CARD, C_TXT, 1);
}
static void drawMusic(bool full) {
  if (full) {
    clearScreen();
    header("Music");
    if(!musicActive)button(206,155,65,30,"Test",87,C_CARD,C_ACC,1);
    if (!ENABLE_MUSIC) { TC(SW / 2, 100, "Music is switched off in this build", C_MUT, 1, C_BG); return; }
    if (!sdOk) {
      TC(SW / 2, 70, "No microSD card found", C_TXT, 2, C_BG);
      TC(SW / 2, 106, "Insert a FAT32 card, then tap Retry", C_MUT, 1, C_BG);
      button(66, 140, 120, 40, "Retry", 83, C_ACC, C_DARK, 2);
      return;
    }
    char b[40];
    for (int i = 0; i < 4 && listTop + i < mTrackN; i++) {
      int k = listTop + i;
      snprintf(b, sizeof(b), "%s%.34s", k == mCur ? "> " : "", mTracks[k]);
      panel(4, 32 + i * 30, SW - 52, 28, C_CARD, C_LINE);
      T(12, 38 + i * 30, b, k == mCur ? C_ACC : C_TXT, 1, C_CARD);
      bAdd(4, 32 + i * 30, SW - 52, 28, 100 + i, 0);
    }
    if (!mTrackN) TC(SW / 2, 80, "No MP3 files. Upload from the web page.", C_MUT, 1, C_BG);
    listArrows(mTrackN);
    button(4, 198, 52, 38, "|<", 80, C_CARD, C_TXT, 1);
    button(60, 198, 60, 38, !musicActive || mPaused ? "Play" : "Pause", 81, C_ACC, C_DARK, 1);
    button(124, 198, 52, 38, ">|", 82, C_CARD, C_TXT, 1);
    button(180, 198, 52, 38, "Stop", 84, C_CARD, C_BAD, 1);
    buttonR(236, 198, 40, 38, "-", 85, C_CARD, C_TXT, 2);
    buttonR(280, 198, 40, 38, "+", 86, C_CARD, C_TXT, 2);
  }
  if (ENABLE_MUSIC && sdOk) {
    char b[48];
    uint32_t s = musicElapsedS();
    snprintf(b, sizeof(b), "%s  %02lu:%02lu   vol %u%%     ", musicActive ? (mPaused ? "Paused" : "Playing") : "Stopped", UL(s / 60), UL(s % 60), (unsigned)cfg.vol);
    T(8, 168, b, C_MUT, 0, C_BG);
  }
}
static void drawSettings(){
  clearScreen();header("Settings");
  const char* const titles[]={"Preferences","Wi-Fi","PIN lock","Date & time","Calibrate","Desk clock","QR link","About","Remove PIN"};
  const int actions[]={900,901,902,904,905,908,907,906,903};
  for(int i=0;i<9;i++){
    int x=6+(i%3)*104,y=32+(i/3)*68;
    cut(x,y,100,63,13,C_CARD);
    uint16_t ink=i==8?C_BAD:C_ACC;
    int cx=x+50;
    if(i==0||i==5||i==1)drawIcon(i==0?20:i==5?0:14,cx-12,y+7,24,ink,C_CARD);
    else if(i==2||i==8){
      lcd.drawCircle(cx,y+16,7,ink);cut(cx-10,y+15,21,15,3,ink);
      if(i==2)lcd.fillCircle(cx,y+22,2,C_DARK);
      else lcd.fillRect(cx-5,y+21,11,3,C_DARK);
    }else if(i==3||i==4)solarMask(solarIcons[i==3?23:2],cx-16,y+4,32,ink,C_CARD);
    else if(i==6){
      for(int k=0;k<4;k++){int ax=cx-12+(k%2)*14,ay=y+7+(k/2)*14;
        lcd.drawRect(ax,ay,10,10,ink);lcd.fillRect(ax+3,ay+3,4,4,ink);}
    }else{lcd.drawCircle(cx,y+19,12,ink);lcd.fillCircle(cx,y+13,2,ink);lcd.fillRect(cx-1,y+18,3,9,ink);}
    TC(cx,y+39,titles[i],C_TXT,1,C_CARD);bAdd(x,y,100,63,actions[i],0);
  }
}
static void drawPrefs() {
  clearScreen();
  header("Preferences");
  char b[24];
  for (int i = 0; i < LROWS && listTop + i < SET_N; i++) {
    const SetItem& s = setItems[listTop + i];
    if(s.val==&cfg.theme)snprintf(b,sizeof(b),"%s",THEME_NAMES[cfg.theme<10?cfg.theme:0]);
    else if(s.val==&cfg.ambMode)snprintf(b,sizeof(b),"%s",FACE_NAMES[cfg.ambMode%15]);
    else if (s.kind == 1) strcpy(b, *s.val ? "ON" : "off");
    else if (s.kind == 2 && *s.val == 0) strcpy(b, "Off");
    else snprintf(b, sizeof(b), "%u", (unsigned)*s.val);
    int y = 34 + i * 40;
    panel(4, y, SW - 52, 36, C_CARD, C_LINE);
    T(12, y + 9, s.label, C_TXT, 1, C_CARD);
    TR(SW - 62, y + 9, b, C_ACC, 1, C_CARD);
    bAdd(4, y, SW - 52, 36, 100 + i, 0);
  }
  listArrows(SET_N);
  T(8, 232, "tap = change, hold = step back", C_MUT, 0, C_BG);
}
static void drawWifi() {
  clearScreen();
  header("Wi-Fi networks");
  char b[44];
  for (int i = 0; i < LROWS && listTop + i < wfN; i++) {
    int k = listTop + i;
    bool saved = false;
    for (int s = 0; s < 3; s++) if (strcmp(wslot[s].ssid, wfName[k]) == 0) saved = true;
    snprintf(b, sizeof(b), "%s%s", wfOpen[k] ? "" : "* ", wfName[k]);
    char s2[28];
    snprintf(s2, sizeof(s2), "%d dBm%s", (int)wfRssi[k], saved ? "  - saved (hold = forget)" : "");
    listRow(i, 34 + i * 38, b, s2, saved ? C_ACC : C_TXT);
  }
  if (!wfN) TC(SW / 2 - 20, 100, wfScanning ? "Scanning..." : (cfg.wifiOn ? "No networks found" : "Turn Wi-Fi on first"), C_MUT, 1, C_BG);
  listArrows(wfN);
  button(SW - 44, 206, 40, 30, "Scan", 60, C_CARD, C_ACC, 0);
  snprintf(b, sizeof(b), wifiUp ? "Connected: %.24s" : "Not connected", WiFi.SSID().c_str());
  T(8, 226, b, wifiUp ? C_ACC : C_MUT, 0, C_BG);
}
static void drawTimeSet() {
  clearScreen();
  header("Set date and time");
  dtDraw(52);
  button(8, 170, 150, 40, "Apply", 330, C_ACC, C_DARK, 2);
  TC(SW / 2, 222, "Wi-Fi time (NTP) overrides this when online", C_MUT, 0, C_BG);
}
static void drawAbout() {
  clearScreen();
  header("About");
  char b[64];
  snprintf(b, sizeof(b), "FocusDroid v%s  Open Edition", FOCUSOS_VERSION); T(8, 34, b, C_TXT, 1, C_BG);
  T(8, 58, "Dashboard PIN:", C_MUT, 1, C_BG);
  T(130, 54, dashPin, C_ACC, 2, C_BG);
  IPAddress ip = WiFi.localIP();
  snprintf(b, sizeof(b), wifiUp ? "http://%u.%u.%u.%u  or  http://%s.local" : "Dashboard: connect to Wi-Fi first", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3], HOST_NAME);
  T(8, 88, b, C_TXT, 0, C_BG);
  snprintf(b, sizeof(b), "Free heap %lu KB   Light sensor %d", UL(ESP.getFreeHeap() / 1024), ldrValue()); T(8, 104, b, C_MUT, 0, C_BG);
  snprintf(b, sizeof(b), "microSD: %s   Chat: %s", sdOk ? "ready" : "none", chatStatus == CHAT_OK ? "online" : (chatStatus == CHAT_OUT ? "logged out" : "...")); T(8, 118, b, C_MUT, 0, C_BG);
  T(8, 140, "Chat connection is encrypted but the server", C_WARN, 0, C_BG);
  T(8, 152, "certificate is not verified (see CHAT_ROOT_CA).", C_WARN, 0, C_BG);
  T(8, 172, "Dashboard is for your home network only.", C_MUT, 0, C_BG);
  T(8, 184, "Do not expose it to the internet.", C_MUT, 0, C_BG);
}
static uint8_t calStep = 0, calWaitUp = 0;
static int calRaw[3][2];
static void calDraw() {
  lcd.fillScreen(C_BG);
  static const int px[3] = { 20, SW - 20, 20 }, py[3] = { 20, 20, SH - 20 };
  lcd.drawFastHLine(px[calStep] - 10, py[calStep], 21, C_ACC);
  lcd.drawFastVLine(px[calStep], py[calStep] - 10, 21, C_ACC);
  lcd.fillRect(px[calStep] - 3, py[calStep] - 3, 7, 7, C_BAD);
  TC(SW / 2, 100, "Touch calibration", C_TXT, 2, C_BG);
  char b[24];
  snprintf(b, sizeof(b), "Tap the red square (%u/3)", (unsigned)(calStep + 1));
  TC(SW / 2, 134, b, C_MUT, 1, C_BG);
}
static void calStart() { calStep = 0; calWaitUp = 1; navTo(SC_CAL); }
static void calTick() {
  int rx, ry;
  bool dn = touchRaw(rx, ry);
  if (calWaitUp) { if (!dn) calWaitUp = 0; return; }
  if (!dn) return;
  delay(40);
  if (!touchRaw(rx, ry)) return;
  calRaw[calStep][0] = rx; calRaw[calStep][1] = ry;
  BUZZ(PAT_TAP);
  calStep++;
  calWaitUp = 1;
  if (calStep >= 3) {
    if (touchCalibrate(calRaw)) { toast("Calibrated"); goHome(); return; }
    toast("Bad taps, retry");
    calStep = 0;
  }
  uiDirty = true;
}

// ---- new apps: books, constants, sysmon, matrix, snake ----
static void constToCalc(const char* v) {
  char t[52] = "(";
  size_t o = 1;
  for (const char* p = v; *p && o < 40; p++) {
    if (*p == 'e' || *p == 'E') { memcpy(t + o, "*10^", 4); o += 4; } else t[o++] = *p;
  }
  t[o++] = ')'; t[o] = 0;
  if (strlen(cExpr) + strlen(t) < sizeof(cExpr) - 1) strcat(cExpr, t);
}
static void drawConst() {
  clearScreen();
  header("Constants");
  for (int i = 0; i < 4; i++) button(4 + i * 60, 32, 56, 22, KC_CAT[i], 1200 + i, constCat == i ? C_ACC : C_CARD, constCat == i ? C_DARK : C_TXT, 0);
  int n = kcCount(constCat);
  for (int i = 0; i < LROWS && listTop + i < n; i++) {
    const KConst& k = KC[kcNth(constCat, listTop + i)];
    int y = 56 + i * 36;
    panel(4, y, SW - 52, 34, C_CARD, C_LINE);
    T(12, y + 1, k.n, C_TXT, 1, C_CARD);
    char b[48];
    snprintf(b, sizeof(b), "%s %s", k.v, k.u);
    T(12, y + 17, b, C_ACC, 1, C_CARD);
    bAdd(4, y, SW - 52, 34, 100 + i, 0);
  }
  listArrows(n);
  T(SW - 44, 206, "tap=", C_MUT, 0, C_BG);
  T(SW - 44, 216, "to calc", C_MUT, 0, C_BG);
}
static void drawBooks() {
  clearScreen();
  header("Books");
  if (!ENABLE_MUSIC) { TC(SW / 2, 100, "Disabled in this build", C_MUT, 1, C_BG); return; }
  if (!sdOk) {
    TC(SW / 2, 70, "No microSD card found", C_TXT, 2, C_BG);
    button(100, 130, 120, 40, "Retry", 1210, C_ACC, C_DARK, 2);
    return;
  }
  for (int i = 0; i < LROWS && listTop + i < bN; i++) {
    char t[36];
    snprintf(t, sizeof(t), "%s", bNames[listTop + i]);
    size_t l = strlen(t);
    if (l > 4) t[l - 4] = 0;
    for (char* p = t; *p; p++) if (*p == '_') *p = ' ';
    listRow(i, 34 + i * 40, t, "tap to read", C_TXT);
  }
  if (!bN) { TC(SW / 2, 84, "No books yet", C_MUT, 2, C_BG); TC(SW / 2, 118, "Open the web page > Books > Upload", C_MUT, 1, C_BG); }
  listArrows(bN);
}
static void drawReader() {
  clearScreen();
  char tb[24];
  snprintf(tb, sizeof(tb), "%.18s", bNames[rdIdx]);
  header(tb);
  bAdd(0, 30, 110, 176, 1300, 0);
  bAdd(110, 30, 210, 176, 1301, 0);
  if (rdPdfPack) bkPdfBlit(31); else bkBlit(31);
  int pct = rdPages > 1 ? (int)((uint32_t)rdCur * 100 / (rdPages - 1)) : 100;
  button(4, 208, 90, 30, "< Prev", 1300, C_CARD, C_ACC, 1);
  if (rdPdfPack) button(104, 208, 112, 30, rdZoomMode ? "FULL PAGE" : (rdPdfV3 ? "ZOOM 4X" : "OLD ZOOM"), 1302, C_CARD, C_BAD, 1);
  else TC(SW / 2, 215, "BKP", C_MUT, 0, C_BG);
  button(226, 208, 90, 30, "Next >", 1301, C_CARD, C_ACC, 1);
  char b[28];
  if (rdPdfPack && rdZoomMode) {
    if (rdPdfV3) snprintf(b, sizeof(b), "P%u/%u  4X %u/%u %ux%u", (unsigned)(rdCur + 1), (unsigned)rdPages, (unsigned)(rdZoomTile + 1), (unsigned)(rdPdfTiles ? rdPdfTiles : 1), (unsigned)rdPdfCols, (unsigned)rdPdfRows);
    else snprintf(b, sizeof(b), "P%u/%u  OLD ZOOM %u/%u", (unsigned)(rdCur + 1), (unsigned)rdPages, (unsigned)(rdZoomTile + 1), (unsigned)(rdPdfTiles ? rdPdfTiles : 1));
  }
  else if (rdPdfPack) snprintf(b, sizeof(b), rdPdfV3 ? "PDF %u/%u  4X READY" : "PDF %u/%u  FULL", (unsigned)(rdCur + 1), (unsigned)rdPages);
  else snprintf(b, sizeof(b), "%u / %u", (unsigned)(rdCur + 1), (unsigned)rdPages);
  TR(310, 6, b, C_ACC, 0, C_CARD);
  progressBar(104, 230, 112, 4, pct, C_ACC);
}
static void drawSysmon(bool full) {
  if (full) { clearScreen(); header("sysmon"); }
  auto row = [&](int i, const char* t, uint16_t c) { lcd.fillRect(0, 34 + i * 21, SW, 19, C_BG); T(8, 34 + i * 21, t, c, 1, C_BG); };
  char b[64];
  uint32_t s = millis() / 1000UL;
  snprintf(b, sizeof(b), "$ uptime  %02lu:%02lu:%02lu", UL(s / 3600), UL((s / 60) % 60), UL(s % 60)); row(0, b, C_ACC);
  snprintf(b, sizeof(b), "heap %lu KB free (min %lu KB)", UL(ESP.getFreeHeap() / 1024), UL(ESP.getMinFreeHeap() / 1024)); row(1, b, C_TXT);
  snprintf(b, sizeof(b), "largest free block %lu KB", UL(ESP.getMaxAllocHeap() / 1024)); row(2, b, C_TXT);
  snprintf(b, sizeof(b), "cpu %lu MHz   core temp ~%.0f C", UL(ESP.getCpuFreqMHz()), (double)temperatureRead()); row(3, b, C_TXT);
  if (wifiUp) snprintf(b, sizeof(b), "wifi %.20s  %d dBm", WiFi.SSID().c_str(), (int)WiFi.RSSI()); else snprintf(b, sizeof(b), "wifi offline");
  row(4, b, wifiUp ? C_ACC : C_WARN);
  IPAddress ip = WiFi.localIP();
  snprintf(b, sizeof(b), "ip %u.%u.%u.%u   %s.local", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3], HOST_NAME); row(5, b, C_TXT);
  snprintf(b, sizeof(b), "light sensor %d   backlight %u", ldrValue(), (unsigned)autoLevel); row(6, b, C_TXT);
  snprintf(b, sizeof(b), "sd %s   chat %s   bt %s", sdOk ? "ok" : "none", chatStatus == CHAT_OK ? "online" : "off", btOn ? "on" : "off"); row(7, b, C_TXT);
  uint32_t rem = (timerRemainingMs() + 999UL) / 1000UL;
  snprintf(b, sizeof(b), "timer %s %02lu:%02lu  sessions %u/%u", rstate == RS_RUNNING ? "run" : (rstate == RS_PAUSED ? "pause" : "idle"), UL(rem / 60), UL(rem % 60), (unsigned)st.sessions, (unsigned)cfg.goal);
  row(8, b, C_MUT);
}
static int16_t mxY[40];
static uint8_t mxL[40];
static void drawMatrix(bool full) {
  static const char gl[] = "01ABCDEF$#<>/{}=+*;:";
  if (full) {
    lcd.fillScreen(C_BG);
    nB = 0;
    bAdd(0, 0, SW, SH, 1, 0);
    for (int c = 0; c < 40; c++) { mxY[c] = (int16_t)(-(int)random(0, 240)); mxL[c] = (uint8_t)(6 + random(0, 12)); }
  }
  lcd.setFont(&fonts::Font0);
  for (int c = 0; c < 40; c++) {
    if (random(3) == 0) continue;
    int x = c * 8, y = mxY[c];
    char g[2] = { 0, 0 };
    if (y >= 10 && y - 10 < SH) { g[0] = gl[random(sizeof(gl) - 1)]; lcd.setTextColor(RGB565(150,105,0), C_BG); lcd.setCursor(x, y - 10); lcd.print(g); }
    if (y >= 0 && y < SH) { g[0] = gl[random(sizeof(gl) - 1)]; lcd.setTextColor(RGB565(255,240,200), C_BG); lcd.setCursor(x, y); lcd.print(g); }
    int ty = y - mxL[c] * 10;
    if (ty >= 0 && ty < SH) lcd.fillRect(x, ty, 8, 10, C_BG);
    mxY[c] = (int16_t)(y + 10);
    if (ty > SH) { mxY[c] = (int16_t)(-(int)random(0, 120)); mxL[c] = (uint8_t)(6 + random(0, 14)); }
  }
}

// ---- Snake: tap the left half to turn left, the right half to turn right ----
#define SN_C 16
#define SN_W 20
#define SN_H 13
static uint8_t snX[SN_W * SN_H], snY[SN_W * SN_H], snLen, snDir, snFx, snFy;
static uint16_t snScore = 0, snBest = 0;
static bool snOver = false;
static uint32_t snLast = 0;
static void snCell(int cx, int cy, uint16_t col) { lcd.fillRect(cx * SN_C + 1, 28 + cy * SN_C + 1, SN_C - 2, SN_C - 2, col); }
static void snFood() {
  for (int tries = 0; tries < 200; tries++) {
    snFx = (uint8_t)random(SN_W); snFy = (uint8_t)random(SN_H);
    bool hit = false;
    for (int i = 0; i < snLen; i++) if (snX[i] == snFx && snY[i] == snFy) hit = true;
    if (!hit) break;
  }
}
static void snReset() {
  snLen = 3; snDir = 1; snScore = 0; snOver = false;
  for (int i = 0; i < 3; i++) { snX[i] = (uint8_t)(8 - i); snY[i] = 6; }
  snFood();
  snLast = millis();
  snBest = prefs.getUShort("snk", 0);
}
static void drawSnake(bool full) {
  if (full) {
    lcd.fillScreen(C_BG);
    nB = 0;
    lcd.fillRect(0, 0, SW, 26, C_CARD);
    lcd.fillRect(0, 26, SW, 2, C_ACC);
    lcd.fillTriangle(10, 13, 20, 5, 20, 21, C_ACC);
    bAdd(0, 0, 44, 26, 1, 0);
    T(32, 5, "// SNAKE", C_TXT, 1, C_CARD);
    bAdd(0, 28, SW / 2, SH - 28, 1500, 0);
    bAdd(SW / 2, 28, SW / 2, SH - 28, 1501, 0);
    for (int i = 0; i < snLen; i++) snCell(snX[i], snY[i], i == 0 ? C_TXT : C_ACC);
  }
  lcd.fillRect(0, 28 + SN_H * SN_C, SW, SH, C_BG);
  char b[32];
  snprintf(b, sizeof(b), "SCORE %u  BEST %u", (unsigned)snScore, (unsigned)snBest);
  TR(SW - 8, 5, b, C_ACC, 1, C_CARD);
  int fx = snFx * SN_C + SN_C / 2, fy = 28 + snFy * SN_C + SN_C / 2;
  lcd.fillTriangle(fx, fy - 6, fx + 6, fy, fx, fy + 6, C_TXT);
  lcd.fillTriangle(fx, fy - 6, fx - 6, fy, fx, fy + 6, C_TXT);
  if (snOver) { TC(SW / 2, 100, "GAME OVER", C_BAD, 2, C_BG); TC(SW / 2, 130, "tap to play again", C_MUT, 1, C_BG); }
}
static void snakeTick() {
  if (snOver || millis() - snLast < 140) return;
  snLast = millis();
  int nx = snX[0], ny = snY[0];
  if (snDir == 0) ny--; else if (snDir == 1) nx++; else if (snDir == 2) ny++; else nx--;
  bool dead = nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H;
  for (int i = 0; !dead && i < snLen - 1; i++) if (snX[i] == nx && snY[i] == ny) dead = true;
  if (dead) {
    snOver = true;
    if (snScore > snBest) { snBest = snScore; prefs.putUShort("snk", snBest); }
    BUZZ(PAT_BREAK_DONE);
    drawSnake(false);
    return;
  }
  bool eat = (nx == snFx && ny == snFy);
  if (!eat) snCell(snX[snLen - 1], snY[snLen - 1], C_BG);
  else if (snLen < SN_W * SN_H - 1) snLen++;
  for (int i = snLen - 1; i > 0; i--) { snX[i] = snX[i - 1]; snY[i] = snY[i - 1]; }
  snX[0] = (uint8_t)nx; snY[0] = (uint8_t)ny;
  snCell(snX[1], snY[1], C_ACC);
  snCell(nx, ny, C_TXT);
  if (eat) { snScore++; BUZZ(PAT_TAP); lcd.fillRect(snFx * SN_C, 28 + snFy * SN_C, SN_C, SN_C, C_BG); snFood(); drawSnake(false); }
}

static void drawCyberPet(bool full) {
  if (full) {
    clearScreen();
    lcd.fillScreen(C_BG);
    header("LIVING COMPANION // THE BAT");
    // Open arena. The top strip is reserved for BAT's live mood/status.
    lcd.drawFastHLine(8, 56, 304, 0x1087);
    lcd.drawFastHLine(8, 222, 304, 0x1087);
    lcd.drawFastVLine(8, 56, 166, 0x1087);
    lcd.drawFastVLine(311, 56, 166, 0x1087);
    lcd.fillRect(8, 56, 8, 2, C_ACC); lcd.fillRect(8, 56, 2, 8, C_ACC);
    lcd.fillRect(304, 56, 8, 2, C_BAD); lcd.fillRect(310, 56, 2, 8, C_BAD);
    lcd.fillRect(8, 220, 8, 2, C_BAD); lcd.fillRect(8, 214, 2, 8, C_BAD);
    lcd.fillRect(304, 220, 8, 2, C_ACC); lcd.fillRect(310, 214, 2, 8, C_ACC);
    TC(SW / 2, 226, "TAP BAT: PLAY   TAP FLOOR: FOLLOW   HOLD: SLEEP", C_MUT, 0, C_BG);
    cyberPet.invalidate();
  }

  // Refresh only this compact HUD strip during idle animation; never repaint the arena.
  lcd.fillRect(10, 32, 300, 21, C_CARD);
  lcd.drawFastHLine(10, 32, 300, C_LINE);
  uint16_t stgCol = (petLevel >= 15) ? C_BAD : (petLevel >= 10) ? C_BLUE : (petLevel >= 6) ? C_AMBER : (petLevel >= 3) ? C_OK : C_ACC;
  char lb[32];
  snprintf(lb, sizeof(lb), "LV.%u %s", (unsigned)petLevel, petStageName());
  T(15, 35, lb, stgCol, 0, C_CARD);
  TR(304, 35, cyberPet.getStatusText(), C_TXT, 0, C_CARD);
  uint32_t need = petXpNeeded();
  int xpPct = (int)(need ? (petXp * 100UL / need) : 0);
  if (xpPct > 100) xpPct = 100;
  lcd.fillRect(15, 46, 178, 4, C_LINE);
  lcd.fillRect(15, 46, xpPct * 178 / 100, 4, stgCol);
  snprintf(lb, sizeof(lb), "%lu/%lu XP", UL(petXp), UL(need));
  TR(304, 44, lb, C_MUT, 0, C_CARD);
}


// ===================== WEATHER (OPEN-METEO ZERO-KEY + OPENWEATHER) =====================
static const char* wmoText(int code) {
  if (code == 0) return "Clear sky";
  if (code == 1 || code == 2) return "Partly cloudy";
  if (code == 3) return "Overcast";
  if (code == 45 || code == 48) return "Foggy";
  if (code >= 51 && code <= 57) return "Drizzle";
  if (code >= 61 && code <= 65) return "Rain";
  if (code == 66 || code == 67) return "Freezing rain";
  if (code >= 71 && code <= 77) return "Snow";
  if (code >= 80 && code <= 82) return "Rain showers";
  if (code >= 95) return "Thunderstorm";
  return "Variable";
}

static void drawWeatherIcon(int x, int y, int code, bool isDay) {
  if (code == 0) {
    if (isDay) {
      lcd.fillCircle(x + 16, y + 16, 7, C_AMBER);
      for (int i = 0; i < 8; i++) {
        float a = i * 3.14159f / 4.0f;
        lcd.drawLine(x + 16 + (int)(cosf(a) * 10), y + 16 + (int)(sinf(a) * 10),
                     x + 16 + (int)(cosf(a) * 14), y + 16 + (int)(sinf(a) * 14), C_AMBER);
      }
    } else {
      lcd.fillCircle(x + 16, y + 16, 9, C_ACC);
      lcd.fillCircle(x + 20, y + 13, 8, C_CARD);
    }
    return;
  }
  if (code == 1 || code == 2) {
    lcd.fillCircle(x + 21, y + 10, 5, isDay ? C_AMBER : C_ACC);
  }
  uint16_t cc = (code >= 61 || code >= 95) ? C_MUT : C_TXT;
  lcd.fillCircle(x + 10, y + 18, 6, cc);
  lcd.fillCircle(x + 17, y + 14, 7, cc);
  lcd.fillCircle(x + 23, y + 19, 5, cc);
  lcd.fillRect(x + 10, y + 18, 14, 6, cc);
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    lcd.drawLine(x + 10, y + 26, x + 8, y + 30, C_BLUE);
    lcd.drawLine(x + 16, y + 26, x + 14, y + 30, C_ACC);
    lcd.drawLine(x + 22, y + 26, x + 20, y + 30, C_BLUE);
  } else if (code >= 95) {
    lcd.fillTriangle(x + 17, y + 22, x + 12, y + 28, x + 18, y + 28, C_AMBER);
    lcd.fillTriangle(x + 16, y + 26, x + 21, y + 26, x + 14, y + 32, C_AMBER);
  } else if (code == 45 || code == 48) {
    lcd.fillRect(x + 6, y + 25, 20, 2, C_MUT);
    lcd.fillRect(x + 9, y + 29, 16, 2, C_LINE);
  }
}

static bool weatherFetchOpenMeteo() {
  WiFiClientSecure tls;
  tls.setInsecure();
  tls.setTimeout(12);
  HTTPClient http;
  http.useHTTP10(true);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(12000);
  http.setUserAgent("FocusDroid/16.1 ESP32-CYD");

  char url[340];
  snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,surface_pressure,wind_speed_10m,weather_code"
    "&hourly=temperature_2m,precipitation_probability,weather_code"
    "&forecast_hours=12&timezone=auto&wind_speed_unit=ms",
    weatherLat, weatherLon);

  if (!http.begin(tls, url)) {
    snprintf(weatherData.error, sizeof(weatherData.error), "Open-Meteo connect error");
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    snprintf(weatherData.error, sizeof(weatherData.error), "Open-Meteo HTTP %d", code);
    http.end();
    tls.stop();
    return false;
  }

  DynamicJsonDocument doc(4096);
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  tls.stop();
  if (err) {
    snprintf(weatherData.error, sizeof(weatherData.error), "JSON err: %.24s", err.c_str());
    return false;
  }

  JsonObject cur = doc["current"];
  if(cur["temperature_2m"].isNull() || cur["weather_code"].isNull()){
    snprintf(weatherData.error,sizeof(weatherData.error),"Incomplete weather response");
    return false;
  }
  weatherData.temp        = cur["temperature_2m"] | 0.0f;
  weatherData.feels       = cur["apparent_temperature"] | weatherData.temp;
  weatherData.humidity    = cur["relative_humidity_2m"] | 0;
  weatherData.pressure    = (int)roundf(cur["surface_pressure"] | 0.0f);
  weatherData.wind        = cur["wind_speed_10m"] | 0.0f;
  weatherData.weatherCode = cur["weather_code"] | 0;
  weatherData.isDay       = (cur["is_day"] | 1) != 0;
  strncpy(weatherData.description, wmoText(weatherData.weatherCode), sizeof(weatherData.description) - 1);
  weatherData.description[sizeof(weatherData.description) - 1] = 0;
  strcpy(weatherData.provider, "OPEN-METEO");

  weatherData.forecastCount = 0;
  JsonArray times = doc["hourly"]["time"].as<JsonArray>();
  JsonArray temps = doc["hourly"]["temperature_2m"].as<JsonArray>();
  JsonArray pops  = doc["hourly"]["precipitation_probability"].as<JsonArray>();
  JsonArray codes = doc["hourly"]["weather_code"].as<JsonArray>();
  static const int pick[4] = { 2, 5, 8, 11 };
  for (int i = 0; i < 4; i++) {
    int idx = pick[i];
    if (idx >= (int)times.size() || temps[idx].isNull() || pops[idx].isNull() || codes[idx].isNull()) continue;
    WeatherForecastItem& f = weatherData.forecast[weatherData.forecastCount++];
    const char* dt = times[idx] | "--:--";
    const char* t = (strlen(dt) >= 16) ? dt + 11 : dt;
    snprintf(f.time, sizeof(f.time), "%.5s", t);
    f.temp = temps[idx] | 0.0f;
    f.pop  = (uint8_t)(pops[idx] | 0);
    f.code = codes[idx] | 0;
    strncpy(f.description, wmoText(f.code), sizeof(f.description) - 1);
    f.description[sizeof(f.description) - 1] = 0;
  }

  weatherData.valid = true;
  weatherData.error[0] = 0;
  weatherData.updatedAt = millis();
  weatherLastFetchMs = millis();
  return true;
}

static bool weatherFetchOpenWeather() {
  WiFiClientSecure tls;
  tls.setInsecure();
  tls.setTimeout(12);
  HTTPClient http;
  http.useHTTP10(true);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(12000);
  http.setUserAgent("FocusDroid/16.1 ESP32-CYD");

  char url[340];
  snprintf(url, sizeof(url),
    "https://api.openweathermap.org/data/2.5/weather?lat=%.4f&lon=%.4f&appid=%s&units=metric&lang=en",
    weatherLat, weatherLon, weatherApiKey);
  if (!http.begin(tls, url)) {
    snprintf(weatherData.error, sizeof(weatherData.error), "OpenWeather connect error");
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    if (code == 401) snprintf(weatherData.error, sizeof(weatherData.error), "OWM 401: Invalid API key");
    else if (code == 429) snprintf(weatherData.error, sizeof(weatherData.error), "OWM 429: Rate limit");
    else snprintf(weatherData.error, sizeof(weatherData.error), "OpenWeather HTTP %d", code);
    http.end();
    tls.stop();
    return false;
  }
  StaticJsonDocument<256> curFilter;
  curFilter["main"]["temp"] = true;
  curFilter["main"]["feels_like"] = true;
  curFilter["main"]["humidity"] = true;
  curFilter["main"]["pressure"] = true;
  curFilter["wind"]["speed"] = true;
  curFilter["weather"][0]["id"] = true;
  curFilter["weather"][0]["description"] = true;
  DynamicJsonDocument doc(2048);
  DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(curFilter));
  http.end();
  tls.stop();
  if (err) {
    snprintf(weatherData.error, sizeof(weatherData.error), "Weather JSON error");
    return false;
  }
  weatherData.temp     = doc["main"]["temp"] | 0.0f;
  weatherData.feels    = doc["main"]["feels_like"] | weatherData.temp;
  weatherData.humidity = doc["main"]["humidity"] | 0;
  weatherData.pressure = doc["main"]["pressure"] | 0;
  weatherData.wind     = doc["wind"]["speed"] | 0.0f;
  int owId = doc["weather"][0]["id"] | 800;
  if (owId >= 200 && owId < 300) weatherData.weatherCode = 95;
  else if (owId >= 300 && owId < 400) weatherData.weatherCode = 53;
  else if (owId >= 500 && owId < 600) weatherData.weatherCode = 63;
  else if (owId >= 600 && owId < 700) weatherData.weatherCode = 73;
  else if (owId >= 700 && owId < 800) weatherData.weatherCode = 45;
  else if (owId == 800) weatherData.weatherCode = 0;
  else if (owId == 801 || owId == 802) weatherData.weatherCode = 2;
  else weatherData.weatherCode = 3;
  weatherData.isDay = !timeValid || (tmNow.tm_hour >= 6 && tmNow.tm_hour < 18);
  const char* desc = doc["weather"][0]["description"] | "Unknown";
  strncpy(weatherData.description, desc, sizeof(weatherData.description) - 1);
  weatherData.description[sizeof(weatherData.description) - 1] = 0;
  strcpy(weatherData.provider, "OPENWEATHER");

  weatherData.forecastCount = 0;
  snprintf(url, sizeof(url),
    "https://api.openweathermap.org/data/2.5/forecast?lat=%.4f&lon=%.4f&appid=%s&units=metric&cnt=4&lang=en",
    weatherLat, weatherLon, weatherApiKey);
  if (http.begin(tls, url)) {
    if (http.GET() == HTTP_CODE_OK) {
      StaticJsonDocument<256> fFilter;
      fFilter["list"][0]["dt_txt"] = true;
      fFilter["list"][0]["main"]["temp"] = true;
      fFilter["list"][0]["pop"] = true;
      fFilter["list"][0]["weather"][0]["description"] = true;
      DynamicJsonDocument fDoc(3072);
      if (!deserializeJson(fDoc, http.getStream(), DeserializationOption::Filter(fFilter))) {
        for (JsonObject item : fDoc["list"].as<JsonArray>()) {
          if (weatherData.forecastCount >= 4) break;
          WeatherForecastItem& f = weatherData.forecast[weatherData.forecastCount++];
          const char* dt = item["dt_txt"] | "--:--";
          const char* t = (strlen(dt) >= 16) ? dt + 11 : dt;
          snprintf(f.time, sizeof(f.time), "%.5s", t);
          f.temp = item["main"]["temp"] | 0.0f;
          float popF = item["pop"] | 0.0f;
          f.pop = (uint8_t)roundf(popF * 100.0f);
          const char* d = item["weather"][0]["description"] | "--";
          strncpy(f.description, d, sizeof(f.description) - 1);
          f.description[sizeof(f.description) - 1] = 0;
        }
      }
    }
    http.end();
    tls.stop();
  }
  weatherData.valid = true;
  weatherData.error[0] = 0;
  weatherData.updatedAt = millis();
  weatherLastFetchMs = millis();
  return true;
}

static bool weatherFetch(bool force = false) {
  if (!force && weatherData.valid && weatherLastFetchMs && (uint32_t)(millis() - weatherLastFetchMs) < 10UL * 60UL * 1000UL) {
    weatherData.error[0] = 0;
    return true;
  }
  if (!locationConfigured) {
    snprintf(weatherData.error, sizeof(weatherData.error), "Set location in web dashboard");
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    snprintf(weatherData.error, sizeof(weatherData.error), "Wi-Fi is offline");
    return false;
  }
  if (weatherApiKey[0]) {
    if (weatherFetchOpenWeather()) return true;
    char owErr[64]; strncpy(owErr, weatherData.error, sizeof(owErr) - 1); owErr[sizeof(owErr) - 1] = 0;
    if (weatherFetchOpenMeteo()) return true;
    snprintf(weatherData.error,sizeof(weatherData.error),"%s",owErr);
    return false;
  }
  return weatherFetchOpenMeteo();
}

static void drawWeather(bool full) {
  if (full) { clearScreen(); header("Weather"); }
  if (!locationConfigured) {
    TC(SW / 2, 72, "LOCATION NOT SET", C_WARN, 1, C_BG);
    TC(SW / 2, 98, "Configure lat/lon in Web Dashboard", C_TXT, 0, C_BG);
  } else if (!weatherData.valid) {
    TC(SW / 2, 76, weatherData.error[0] ? weatherData.error : "Loading weather...", C_WARN, 1, C_BG);
    TC(SW / 2, 102, "Tap REFRESH to fetch live data", C_MUT, 0, C_BG);
    TC(SW / 2, 120, "Open-Meteo works without any API key", C_ACC, 0, C_BG);
  } else {
    char b[52];
    uint32_t age = weatherData.updatedAt ? ((millis() - weatherData.updatedAt) / 60000UL) : 0;
    snprintf(b, sizeof(b), "%s  (%s)", weatherLocation, weatherData.provider[0] ? weatherData.provider : "LIVE");
    T(10, 34, b, C_ACC, 0, C_BG);
    snprintf(b, sizeof(b), "%lum ago", (unsigned long)age);
    TR(310, 34, b, C_MUT, 0, C_BG);

    panel(8, 48, 304, 62, C_CARD, C_LINE);
    drawWeatherIcon(18, 62, weatherData.weatherCode, weatherData.isDay);
    snprintf(b, sizeof(b), "%.1fC", weatherData.temp);
    T(62, 56, b, C_TXT, 3, C_CARD);
    snprintf(b, sizeof(b), "%.22s", weatherData.description);
    T(62, 90, b, C_AMBER, 0, C_CARD);
    snprintf(b, sizeof(b), "FEELS %.0fC", weatherData.feels);
    TR(302, 58, b, C_MUT, 0, C_CARD);
    snprintf(b, sizeof(b), "HUM %d%%", weatherData.humidity);
    TR(302, 72, b, C_ACC, 0, C_CARD);
    snprintf(b, sizeof(b), "%.1f m/s", weatherData.wind);
    TR(302, 86, b, C_TXT, 0, C_CARD);
    snprintf(b, sizeof(b), "%d hPa", weatherData.pressure);
    TR(302, 98, b, C_MUT, 0, C_CARD);

    if(!weatherData.error[0]) T(10, 118, "OUTLOOK / 3H INTERVALS", C_MUT, 0, C_BG);
    if (weatherData.error[0]) TR(310, 118, weatherData.error, C_WARN, 0, C_BG);
    for (uint8_t i = 0; i < weatherData.forecastCount && i < 4; i++) {
      int x = 8 + i * 77;
      const WeatherForecastItem& fi = weatherData.forecast[i];
      panel(x, 132, 73, 62, C_CARD, C_LINE);
      TC(x + 36, 138, fi.time, C_MUT, 0, C_CARD);
      snprintf(b, sizeof(b), "%.1fC", fi.temp);
      TC(x + 36, 152, b, C_TXT, 1, C_CARD);
      snprintf(b, sizeof(b), "Rain %u%%", (unsigned)fi.pop);
      TC(x + 36, 174, b, fi.pop >= 40 ? C_BLUE : C_MUT, 0, C_CARD);
    }
  }
  button(8, 204, 146, 28, "REFRESH", 1700, C_ACC, C_DARK, 1);
  button(166, 204, 146, 28, "OPEN MAP", 1701, C_CARD, C_BLUE, 1);
}

// ===================== OPENSTREETMAP RASTER MAP (FIXED) =====================
static void mapPixelFromLatLon(double lat, double lon, int z, double& px, double& py) {
  const double n = 256.0 * (double)(1UL << z);
  if (lat > 85.05112878) lat = 85.05112878;
  if (lat < -85.05112878) lat = -85.05112878;
  px = (lon + 180.0) / 360.0 * n;
  double r = lat * PI / 180.0;
  py = (1.0 - log(tan(r) + 1.0 / cos(r)) / PI) * 0.5 * n;
}
static void mapLatLonFromPixel(double px, double py, int z, double& lat, double& lon) {
  const double n = 256.0 * (double)(1UL << z);
  lon = px / n * 360.0 - 180.0;
  double a = PI * (1.0 - 2.0 * py / n);
  lat = atan(sinh(a)) * 180.0 / PI;
}
// Streaming JPEG tile renderer via LovyanGFX TJpgDec (~4 KB RAM instead of PNGdec's ~48 KB).
static bool mapDownloadTileFromUrl(const char* url, const char* path, const char* stampPath) {
  WiFiClientSecure tls;
  tls.setInsecure();
  tls.setTimeout(10);
  HTTPClient http;
  http.useHTTP10(true);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);
  http.setUserAgent("FocusDroid/16.1 (ESP32-CYD study-clock)");

  if (!http.begin(tls, url)) {
    snprintf(mapLastErr, sizeof(mapLastErr), "TLS init fail (%uK)", (unsigned)(ESP.getMaxAllocHeap() / 1024));
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    if (code < 0) snprintf(mapLastErr, sizeof(mapLastErr), "TLS err %d (%uK)", code, (unsigned)(ESP.getMaxAllocHeap() / 1024));
    else snprintf(mapLastErr, sizeof(mapLastErr), "Tile HTTP %d", code);
    http.end();
    tls.stop();
    return false;
  }
  int expected = http.getSize();
  if (expected > 120000 || (expected >= 0 && expected < 64)) {
    snprintf(mapLastErr, sizeof(mapLastErr), "Bad tile size %d", expected);
    http.end();
    tls.stop();
    return false;
  }

  char tmpPath[56];
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
  MAP_LOCK();
  if (!SD.exists("/maps")) SD.mkdir("/maps");
  SD.remove(tmpPath);
  File out = SD.open(tmpPath, FILE_WRITE);
  MAP_UNLOCK();
  if (!out) {
    snprintf(mapLastErr, sizeof(mapLastErr), "SD write error");
    http.end();
    tls.stop();
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  uint8_t chunk[512];
  uint8_t magic[3] = { 0, 0, 0 };
  int magicN = 0;
  int totalRead = 0;
  bool writeOK = true;
  bool badMagic = false;
  uint32_t idleStart = millis();
  while (totalRead < 120000) {
    int avail = stream->available();
    if (avail > 0) {
      size_t want = (size_t)(avail > (int)sizeof(chunk) ? sizeof(chunk) : avail);
      if (expected > 0 && totalRead + (int)want > expected) want = (size_t)(expected - totalRead);
      size_t got = stream->readBytes(chunk, want);
      if (got == 0) continue;
      for (size_t i = 0; i < got && magicN < 3; i++) magic[magicN++] = chunk[i];
      if (magicN == 3 && (magic[0] != 0xFF || magic[1] != 0xD8 || magic[2] != 0xFF)) {
        badMagic = true; writeOK = false; break;
      }
      MAP_LOCK();
      size_t written = out.write(chunk, got);
      MAP_UNLOCK();
      if (written != got) { writeOK = false; break; }
      totalRead += (int)got;
      idleStart = millis();
      if (expected > 0 && totalRead >= expected) break;
    } else {
      if (!http.connected()) break;
      if (millis() - idleStart > 6000UL) { writeOK = false; break; }
      delay(5);
    }
  }
  bool sizeOk = (totalRead >= 64) && (expected <= 0 || totalRead == expected);

  MAP_LOCK();
  out.close();
  bool committed = false;
  if (writeOK && sizeOk && magicN == 3) {
    SD.remove(path);
    committed = SD.rename(tmpPath, path);
    if (committed) {
      SD.remove(stampPath);
      File sf = SD.open(stampPath, FILE_WRITE);
      if (sf) { uint32_t t = (uint32_t)time(nullptr); sf.write((uint8_t*)&t, sizeof(t)); sf.close(); }
    }
  }
  if (!committed) SD.remove(tmpPath);
  MAP_UNLOCK();
  http.end();
  tls.stop();
  if (!committed) {
    if (badMagic) snprintf(mapLastErr, sizeof(mapLastErr), "Not a JPG tile");
    else snprintf(mapLastErr, sizeof(mapLastErr), "Incomplete tile (%dB)", totalRead);
  }
  return committed;
}

static bool mapDownloadTileToSD(int z, int x, int y, const char* path, const char* stampPath) {
  if (WiFi.status() != WL_CONNECTED) { snprintf(mapLastErr, sizeof(mapLastErr), "Wi-Fi offline"); return false; }
  if (!sdInit()) { snprintf(mapLastErr, sizeof(mapLastErr), "Insert microSD card"); return false; }
  char url[180];
  // Esri ArcGIS tile coordinate order is /{z}/{y}/{x} (256x256 baseline JPEG, no API key required).
  snprintf(url, sizeof(url), "https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/%d/%d/%d", z, y, x);
  if (mapDownloadTileFromUrl(url, path, stampPath)) return true;
  snprintf(url, sizeof(url), "https://server.arcgisonline.com/ArcGIS/rest/services/World_Topo_Map/MapServer/tile/%d/%d/%d", z, y, x);
  return mapDownloadTileFromUrl(url, path, stampPath);
}

static bool mapLoadTile(int z, int x, int y, int dx, int dy) {
  const int worldTiles = 1 << z;
  x = (x % worldTiles + worldTiles) % worldTiles;
  if (y < 0 || y >= worldTiles) return false;
  if (!sdInit()) { snprintf(mapLastErr, sizeof(mapLastErr), "Insert microSD card"); return false; }

  char path[48], stampPath[52];
  snprintf(path, sizeof(path), "/maps/%d_%d_%d.jpg", z, x, y);
  snprintf(stampPath, sizeof(stampPath), "/maps/%d_%d_%d.ts", z, x, y);


  MAP_LOCK();
  bool cached=SD.exists(path);
  MAP_UNLOCK();
  if(mapForceRedownload && !mapRenderFailed && WiFi.status()==WL_CONNECTED){
    if(ESP.getFreeHeap()<65000 || ESP.getMaxAllocHeap()<24000) {
      strcpy(mapLastErr,"Low RAM"); mapRenderFailed=true;
    } else if(mapDownloadTileToSD(z,x,y,path,stampPath)) cached=true;
    else mapRenderFailed=true;
  }
  if(!cached){if(!mapLastErr[0]) strcpy(mapLastErr,"Tap SYNC for tiles");return false;}
  // LovyanGFX built-in TJpgDec streams directly from SD using ~4 KB RAM (no PNGdec needed).
  MAP_LOCK();
  bool ok = lcd.drawJpgFile(SD, path, dx, dy);
  MAP_UNLOCK();
  if (!ok) {
    snprintf(mapLastErr, sizeof(mapLastErr), "JPG decode err");
    MAP_LOCK(); SD.remove(path); MAP_UNLOCK();
  }
  return ok;
}

static void mapDrawTiles() {
  mapRenderFailed = false;
  mapLastErr[0] = 0;
  if (!locationConfigured) { TC(SW / 2, 96, "SET LOCATION IN WEB DASHBOARD", C_WARN, 0, C_BG); return; }
  if (!sdInit()) {
    TC(SW / 2, 92, "INSERT MICROSD CARD FOR MAPS", C_WARN, 1, C_BG);
    TC(SW / 2, 114, "Tiles cache inside /maps on SD", C_MUT, 0, C_BG);
    mapRenderFailed = true;
    return;
  }
  double cx, cy; mapPixelFromLatLon(mapLat, mapLon, mapZoom, cx, cy);
  const int viewY = 30, viewH = 170;
  double left = cx - 160.0, top = cy - viewH / 2.0;
  int tx0 = (int)floor(left / 256.0), ty0 = (int)floor(top / 256.0);
  int dx0 = (int)floor(tx0 * 256.0 - left), dy0 = viewY + (int)floor(ty0 * 256.0 - top);
  lcd.setClipRect(0, viewY, 320, viewH);
  int okCount = 0;
  for (int row = 0; row < 2; row++) for (int col = 0; col < 3; col++) {
    int dx = dx0 + col * 256, dy = dy0 + row * 256;
    if (dx >= 320 || dy >= viewY + viewH || dx + 256 <= 0 || dy + 256 <= viewY) continue;
    if (mapLoadTile(mapZoom, tx0 + col, ty0 + row, dx, dy)) okCount++;
    else mapRenderFailed = true;
  }
  double hx, hy; mapPixelFromLatLon(weatherLat, weatherLon, mapZoom, hx, hy);
  int px = (int)round(hx - left);
  int py = viewY + (int)round(hy - top);
  if (px >= -8 && px <= 328 && py >= viewY - 8 && py <= viewY + viewH + 8) {
    lcd.fillCircle(px, py - 5, 5, C_BAD);
    lcd.fillTriangle(px - 4, py - 3, px + 4, py - 3, px, py + 4, C_BAD);
    lcd.fillCircle(px, py - 5, 2, C_TXT);
  }
  lcd.drawFastHLine(155, viewY + viewH / 2, 11, C_DARK);
  lcd.drawFastVLine(160, viewY + viewH / 2 - 5, 11, C_DARK);
  lcd.drawPixel(160, viewY + viewH / 2, C_ACC);
  lcd.clearClipRect();
  if (okCount == 0 && mapRenderFailed) {
    TC(SW / 2, 102, mapLastErr[0] ? mapLastErr : "NO MAP TILES AVAILABLE", C_WARN, 1, C_BG);
    if (WiFi.status() != WL_CONNECTED) TC(SW / 2, 124, "Connect Wi-Fi to download tiles", C_MUT, 0, C_BG);
  }
  mapForceRedownload = false;
}
static void mapMove(int dxPixels, int dyPixels) {
  double x, y; mapPixelFromLatLon(mapLat, mapLon, mapZoom, x, y);
  x += dxPixels; y += dyPixels; mapLatLonFromPixel(x, y, mapZoom, mapLat, mapLon);
  prefs.putDouble("maplat", mapLat); prefs.putDouble("maplon", mapLon);
}
static void drawMap(bool full) {
  if (full) {
    clearScreen();
    header("MAP  (ARCGIS + CACHE)");
    lcd.fillRect(0, 30, 320, 170, C_BG);
    if(musicActive){mapForceRedownload=false;TC(160,95,"Stop music before Maps",C_WARN,1,C_BG);return;}
    mapDrawTiles(); mapForceRedownload=false;
  }
  char b[42]; snprintf(b, sizeof(b), "Z%d  %.3f, %.3f", (int)mapZoom, mapLat, mapLon);
  lcd.fillRect(4, 32, 168, 14, C_CARD);
  lcd.drawRect(4, 32, 168, 14, C_LINE);
  T(9, 35, b, C_TXT, 0, C_CARD);
  if (mapLastErr[0]) {
    lcd.fillRect(178, 32, 138, 14, C_CARD);
    TR(312, 35, mapLastErr, C_WARN, 0, C_CARD);
  }
  button(4,   204, 34, 24, "<",    1800, C_CARD, C_ACC, 1);
  button(41,  204, 34, 24, ">",    1801, C_CARD, C_ACC, 1);
  button(78,  204, 34, 24, "^",    1802, C_CARD, C_ACC, 1);
  button(115, 204, 34, 24, "v",    1803, C_CARD, C_ACC, 1);
  button(152, 204, 34, 24, "-",    1804, C_CARD, C_BAD, 1);
  button(189, 204, 34, 24, "+",    1805, C_CARD, C_ACC, 1);
  button(226, 204, 44, 24, "HOME", 1807, C_CARD, C_OK, 0);
  button(273, 204, 43, 24, "SYNC", 1806, C_CARD, C_BLUE, 0);
  TC(SW / 2, 231, "ArcGIS JPEG cached on SD", C_MUT, 0, C_BG);
}

// ===================== Sample STUDY ROUTINE APP (NEW v11.0) =====================
static void rtSaveProgress() {
  prefs.putBytes("rtdone", rtDoneMask, sizeof(rtDoneMask));
  prefs.putUShort("rtwkdone", rtWeekDone);
  prefs.putULong("rtdaykey", rtLastDayKey);
  prefs.putUChar("earnedDay",earnedToday);
  prefs.putUShort("earnedWk",earnedWeeks);
}
static void rtCheckDayRoll() {
  if (!timeValid) return;
  uint32_t tk = todayKey();
  if (tk && rtLastDayKey && tk != rtLastDayKey) {
    uint8_t dIdx = rtDayFromWday(tmNow.tm_wday);
    rtDoneMask[dIdx] = 0; earnedToday=0;
    rtLastDayKey = tk;
    rtSaveProgress();
  } else if (tk && !rtLastDayKey) {
    rtLastDayKey = tk; rtSaveProgress();
  }
}
static void drawRoutine(bool full) {
  rtCheckDayRoll();
  if (full) {
    clearScreen();
    header("Study routine");
    static const char* const tn[4] = { "TODAY", "WEEK", "12-WK", "RULES" };
    for (int i = 0; i < 4; i++) {
      bool act = (rtTab == i);
      button(6 + i * 78, 33, 74, 22, tn[i], 1900 + i, act ? C_ACC : C_CARD, act ? C_DARK : C_MUT, 0);
    }
  }
  lcd.fillRect(0, 58, SW, 182, C_BG);
  char b[64];

  if (rtTab == 0) {
    uint8_t dIdx = timeValid ? rtDayFromWday(tmNow.tm_wday) : rtViewDay;
    bool isAct = false;
    uint8_t actSlot = timeValid ? rtActiveSlot(tmNow, &isAct) : 0;
    uint8_t doneCnt = 0;
    for (uint8_t s = 0; s < RT_SLOTS; s++) if (rtDoneMask[dIdx] & (1 << s)) doneCnt++;
    int dLeft = timeValid ? rtDaysUntilExam(tmNow) : -1;
    if (dLeft >= 0) snprintf(b, sizeof(b), "%s  (%u/%u done)  D-%d", RT_DAY_FULL[dIdx], (unsigned)doneCnt, (unsigned)RT_SLOTS, dLeft);
    else snprintf(b, sizeof(b), "%s  (%u/%u done)", RT_DAY_FULL[dIdx], (unsigned)doneCnt, (unsigned)RT_SLOTS);
    T(8, 60, b, C_TXT, 0, C_BG);
    if (listTop > 4) listTop = 4;
    for (int i = 0; i < 4; i++) {
      uint8_t sIdx = (uint8_t)(listTop + i);
      if (sIdx >= RT_SLOTS) break;
      char rSubj[24], rDet[36]; uint8_t rKind = 0;
      rtGetSlot(dIdx, sIdx, rSubj, sizeof(rSubj), rDet, sizeof(rDet), &rKind);
      bool done = (rtDoneMask[dIdx] & (1 << sIdx)) != 0;
      bool cur = (timeValid && sIdx == actSlot);
      int y = 74 + i * 33;
      uint16_t kc = done ? C_OK : rtKindColor(rKind);
      panel(8, y, 260, 29, C_CARD, cur ? C_ACC : C_LINE);
      lcd.fillRect(8, y + 3, 3, 23, kc);
      T(16, y + 4, rSubj, done ? C_OK : C_TXT, 0, C_CARD);
      snprintf(b, sizeof(b), "%s | %s", RT_WINDOWS[sIdx].label, rDet);
      if (strlen(b) > 36) b[36] = 0;
      T(16, y + 16, b, C_MUT, 0, C_CARD);
      if (done) TR(262, y + 9, "DONE", C_OK, 0, C_CARD);
      else if (cur) TR(262, y + 9, isAct ? "NOW" : "NEXT", C_ACC, 0, C_CARD);
      bAdd(8, y, 260, 29, 1920 + sIdx, 0);
    }
    button(274, 74, 38, 62, "^", 90, C_CARD, C_ACC, 1);
    button(274, 140, 38, 62, "v", 91, C_CARD, C_ACC, 1);
    button(8, 208, 210, 26, "START FOCUS TIMER", 1910, C_OK, C_DARK, 0);
    button(224, 208, 88, 26, "RESET DAY", 1911, C_CARD, C_MUT, 0);
  } else if (rtTab == 1) {
    button(8, 60, 40, 22, "<", 1904, C_CARD, C_ACC, 1);
    TC(SW / 2, 66, RT_DAY_FULL[rtViewDay], C_TXT, 0, C_BG);
    button(272, 60, 40, 22, ">", 1905, C_CARD, C_ACC, 1);
    for (int s = 0; s < RT_SLOTS; s++) {
      char rSubj[24], rDet[36]; uint8_t rKind = 0;
      rtGetSlot(rtViewDay, (uint8_t)s, rSubj, sizeof(rSubj), rDet, sizeof(rDet), &rKind);
      int y = 86 + s * 19;
      uint16_t kc = rtKindColor(rKind);
      lcd.fillRect(8, y + 2, 3, 13, kc);
      T(15, y + 4, RT_WINDOWS[s].label, C_MUT, 0, C_BG);
      snprintf(b, sizeof(b), "%s", rSubj);
      T(92, y + 4, b, kc, 0, C_BG);
      TR(312, y + 4, rDet, C_MUT, 0, C_BG);
    }
  } else if (rtTab == 2) {
    const RtWeekPlan& wp = RT_WEEKS_DATA[rtViewWeek];
    bool wDone = (rtWeekDone & (1U << rtViewWeek)) != 0;
    button(8, 60, 36, 22, "<", 1906, C_CARD, C_ACC, 1);
    snprintf(b, sizeof(b), "%s  (%s)", wp.weekLabel, wp.dates);
    TC(SW / 2, 66, b, wDone ? C_OK : C_TXT, 0, C_BG);
    button(276, 60, 36, 22, ">", 1907, C_CARD, C_ACC, 1);

    static const char* const sn[5] = { "PHY", "CHEM", "G.MTH", "H.MTH", "BIO" };
    const char* vals[5] = { wp.phy, wp.chem, wp.gmath, wp.hmath, wp.bio };
    const uint16_t sc[5] = { C_ACC, C_AMBER, C_BLUE, C_BAD, C_OK };
    for (int i = 0; i < 5; i++) {
      int y = 88 + i * 23;
      panel(8, y, 304, 20, C_CARD, C_LINE);
      T(14, y + 6, sn[i], sc[i], 0, C_CARD);
      T(60, y + 6, vals[i], C_TXT, 0, C_CARD);
    }
    button(8, 206, 214, 26, wDone ? "WEEK COMPLETE (TAP UNDO)" : "MARK WEEK COMPLETE", 1908, wDone ? C_OK : C_CARD, wDone ? C_DARK : C_OK, 0);
    button(228, 206, 84, 26, "NOW WK", 1909, C_CARD, C_ACC, 0);
  } else {
    T(10, 62, "TIME ALLOCATION (CORE + BGS)", C_ACC, 0, C_BG);
    for (int i = 0; i < RT_ALLOC_N; i++) {
      int y = 76 + i * 14;
      T(10, y, RT_ALLOC_DATA[i].group, rtKindColor(RT_ALLOC_DATA[i].kind), 0, C_BG);
      TR(310, y, RT_ALLOC_DATA[i].share, C_TXT, 0, C_BG);
    }
    lcd.drawFastHLine(8, 162, 304, C_LINE);
    T(10, 168, "BGS A+ & GOLDEN RULES", C_AMBER, 0, C_BG);
    for (int i = 0; i < RT_RULES_N; i++) {
      T(10, 181 + i * 11, RT_RULES_DATA[i], C_MUT, 0, C_BG);
    }
  }
}

// ===================== QR WI-FI / DASHBOARD CONNECT (v14.0) =====================
static void drawQrConnect() {
  clearScreen();
  header("QR CONNECT");
  button(8, 32, 148, 22, "DASHBOARD", 2000, qrTab == 0 ? C_ACC : C_CARD, qrTab == 0 ? C_DARK : C_MUT, 0);
  button(164, 32, 148, 22, "WI-FI JOIN", 2001, qrTab == 1 ? C_OK : C_CARD, qrTab == 1 ? C_DARK : C_MUT, 0);

  char payload[96] = "";
  char line1[32] = "";
  char line2[32] = "";
  if (qrTab == 0) {
    if (wifiUp) {
      IPAddress ip = WiFi.localIP();
      snprintf(payload, sizeof(payload), "http://%u.%u.%u.%u/", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
    } else {
      snprintf(payload, sizeof(payload), "http://%s.local/", HOST_NAME);
    }
    strncpy(line1, "Scan to open Web", sizeof(line1) - 1);
    strncpy(line2, "Live Routine + Themes", sizeof(line2) - 1);
  } else {
    const char* s = wslot[0].ssid[0] ? wslot[0].ssid : WIFI_SSID;
    const char* p = wslot[0].ssid[0] ? wslot[0].pass : WIFI_PASS;
    if (p && p[0]) snprintf(payload, sizeof(payload), "WIFI:T:WPA;S:%.28s;P:%.32s;;", s, p);
    else snprintf(payload, sizeof(payload), "WIFI:T:nopass;S:%.28s;;", s);
    snprintf(line1, sizeof(line1), "SSID: %.18s", s);
    strncpy(line2, "Point phone camera", sizeof(line2) - 1);
  }

  QrLite::QrMatrix qr; // ~166 bytes on stack — zero heap, zero .dram0.bss!
  if (QrLite::encode(payload, qr)) {
    int box = 156;
    int qz = 3;
    int total = qr.size + qz * 2;
    int cell = box / total;
    if (cell < 3) cell = 3;
    int side = total * cell;
    int ox = 10 + (box - side) / 2;
    int oy = 62 + (box - side) / 2;
    lcd.fillRect(ox, oy, side, side, 0xFFFF); // pure white quiet zone
    for (int y = 0; y < qr.size; y++) {
      for (int x = 0; x < qr.size; x++) {
        if (qr.get(x, y)) lcd.fillRect(ox + (x + qz) * cell, oy + (y + qz) * cell, cell, cell, 0x0000);
      }
    }
  } else {
    panel(12, 68, 150, 140, C_CARD, C_BAD);
    TC(87, 130, "TEXT TOO LONG", C_BAD, 0, C_CARD);
  }

  panel(176, 62, 136, 166, C_CARD, qrTab == 0 ? C_ACC : C_OK);
  T(184, 70, qrTab == 0 ? "DASHBOARD URL" : "WI-FI AUTO-JOIN", qrTab == 0 ? C_ACC : C_OK, 0, C_CARD);
  T(184, 88, line1, C_TXT, 0, C_CARD);
  T(184, 102, line2, C_MUT, 0, C_CARD);
  lcd.drawFastHLine(184, 120, 120, C_LINE);
  T(184, 128, "DEVICE PIN", C_AMBER, 0, C_CARD);
  T(184, 142, dashPin, C_TXT, 2, C_CARD);
  char pb[28];
  if (qrTab == 0) {
    if (wifiUp) {
      IPAddress ip = WiFi.localIP();
      snprintf(pb, sizeof(pb), "%u.%u.%u.%u", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
    } else snprintf(pb, sizeof(pb), "%s.local", HOST_NAME);
  } else snprintf(pb, sizeof(pb), "%s", wifiUp ? "CONNECTED" : "OFFLINE");
  T(184, 180, pb, wifiUp ? C_OK : C_MUT, 0, C_CARD);
  T(184, 198, "QR Connect", C_MUT, 0, C_CARD);
  T(184, 212, "Back = Home/Ctrl", C_MUT, 0, C_CARD);
}

// ===================== DESK AMBIENT MODES (v14.0) =====================

static int game16=0,qa,qb,correct,streak=0;
static uint32_t due16,go16,best16=0;
static char result16[40]="Tap to begin";
static void ask16(){qa=random(3,20);qb=random(3,13);correct=random(3);}
static void hero16(int i,bool full){
  const uint16_t inks[]={0xFFDA,0xFA49,0x77D4,0xB51F,0x4FDF,0xAFF0};
  uint16_t ink=inks[i];char b[48];
  if(full){
    nB=0;lcd.fillScreen(0);for(int y=0;y<208;y++)for(int x=0;x<120;x++)lcd.drawPixel(x,y,ridgePixel(i,x+12,y));lcd.fillRect(120,0,2,240,ink);
    if(game16){
      button(5,208,110,30,game16==1?"Reflex":"Math",game16==1?2021:2020,C_CARD,ink,1);
      button(130,197,182,34,"RETURN",2029,C_CARD,ink,1);
      if(game16==1){
        TC(220,20,"MENTAL MATH",ink,1,0);
        snprintf(b,sizeof b,"%d x %d",qa,qb);TC(220,55,b,0xffff,2,0);
        for(int j=0;j<3;j++){snprintf(b,sizeof b,"%d",qa*qb+(j-correct)*3);button(127+j*64,100,59,44,b,2022+j,C_CARD,ink,1);}
        TC(220,160,result16,ink,0,0);
      }else{
        TC(220,20,"REFLEX",ink,1,0);
        TC(220,51,result16,0xffff,0,0);
        button(130,78,182,70,game16==3?"WAIT":"START",2025,C_CARD,ink,1);
        snprintf(b,sizeof b,"BEST  %lu ms",(unsigned long)best16);TC(220,162,b,ink,0,0);
      }
    }
  }
  if(game16==3 && int32_t(millis()-due16)>=0){
    lcd.fillRect(130,78,182,70,0x07e0);TC(221,101,"TAP",0,2,0x07e0);go16=millis();game16=4;
  }
}
static int16_t ambDrop[16];
static void selectFace15(int step){
  game16=0;cfg.ambMode=(cfg.ambMode+15+step)%15;
  settingsDirty=true;settingsDirtyAt=millis();uiDirty=true;
}
static void drawAmbient(bool full) {
  const uint8_t face=cfg.ambMode%15;
  if(game16){hero16(face>=9?face-9:0,full);return;}
  if(face>=4){
    if(full){
      nB=0;
      bAdd(0,208,72,32,2011,0);
      bAdd(0,0,320,208,2027,0);
      bAdd(248,208,72,32,2010,0);
      bAdd(72,208,176,32,2012,0);
    }
    static dial15::Renderer renderer;
    dial15::State now={timeValid,cfg.fmt24!=0,tmNow.tm_hour,tmNow.tm_min,tmNow.tm_sec,
      tmNow.tm_mday,tmNow.tm_mon,tmNow.tm_wday,unsigned(st.focusSec/60),unsigned(st.sessions),unsigned(cfg.goal)};
    const bool priorSwap=lcd.getSwapBytes(); lcd.setSwapBytes(true);
  lcd.startWrite();
    renderer.draw(face-4,now,full,[](int y,uint16_t* row){lcd.pushImage(0,y,320,1,row);});
    lcd.endWrite(); lcd.setSwapBytes(priorSwap);
    return;
  }
  if (full) {
    lcd.fillScreen(C_BG);
    nB = 0;
    for (int i = 0; i < 16; i++) ambDrop[i] = (int16_t)(esp_random() % 240);
    // Discrete tap zones: bottom-left cycles mode, anywhere else wakes to Home
    bAdd(0, 206, 120, 34, 2010, 0);
  }
  uint8_t mode = face;
  char hh[4] = "--", mm[4] = "--", ss[4] = "--", tb[16] = "--:--";
  if (timeValid) {
    int h = cfg.fmt24 ? tmNow.tm_hour : ((tmNow.tm_hour % 12) == 0 ? 12 : tmNow.tm_hour % 12);
    snprintf(hh, sizeof(hh), "%02d", h);
    snprintf(mm, sizeof(mm), "%02d", tmNow.tm_min);
    snprintf(ss, sizeof(ss), "%02d", tmNow.tm_sec);
    snprintf(tb, sizeof(tb), "%s:%s", hh, mm);
  }

  if (mode == 0) {
    // MODE 0: MATRIX RAIN CLOCK
    for (int c = 0; c < 16; c++) {
      int x = c * 20 + 6;
      if (x > 52 && x < 268 && ambDrop[c] > 60 && ambDrop[c] < 165) { ambDrop[c] += 10; continue; }
      int y = ambDrop[c];
      lcd.fillRect(x, (y - 24 + 240) % 240, 6, 10, C_BG);
      lcd.fillRect(x, y, 6, 8, mix565(C_OK, C_BG, 55));
      lcd.fillRect(x, (y + 8) % 240, 6, 6, C_OK);
      ambDrop[c] = (int16_t)((y + 10 + (c & 3)) % 240);
    }
    lcd.fillRect(58, 66, 204, 88, C_BG);
    TC(SW / 2 + 2, 76, tb, mix565(C_OK, C_BG, 30), 3, C_BG);
    TC(SW / 2, 74, tb, C_TXT, 3, C_BG);
    char sb[24];
    snprintf(sb, sizeof(sb), "%s  :%s", timeValid ? DOWN[tmNow.tm_wday % 7] : "---", ss);
    TC(SW / 2, 132, sb, C_OK, 1, C_BG);
  } else if (mode == 1) {
    // MODE 1: FLIP DECK
    if (full) {
      panel(24, 46, 128, 126, C_CARD, C_LINE);
      panel(168, 46, 128, 126, C_CARD, C_LINE);
    }
    lcd.fillRect(30, 52, 116, 114, C_CARD);
    lcd.fillRect(174, 52, 116, 114, C_CARD);
    TC(88, 80, hh, C_TXT, 3, C_CARD);
    TC(232, 80, mm, C_ACC, 3, C_CARD);
    lcd.drawFastHLine(24, 109, 128, C_BG); lcd.drawFastHLine(24, 110, 128, C_LINE);
    lcd.drawFastHLine(168, 109, 128, C_BG); lcd.drawFastHLine(168, 110, 128, C_LINE);
    if (!cfg.fmt24 && timeValid) T(34, 152, tmNow.tm_hour < 12 ? "AM" : "PM", C_AMBER, 0, C_CARD);
    int sp = timeValid ? (tmNow.tm_sec * 272 / 59) : 0;
    lcd.fillRect(24, 182, 272, 4, C_LINE);
    lcd.fillRect(24, 182, sp, 4, C_ACC);
  } else if(mode==3){
    // Orbit shows remaining session time, or the wall clock when idle.
    const bool timer=rstate!=RS_IDLE;
    uint32_t left=(timerRemainingMs()+999UL)/1000UL;
    int steps=timer && phaseTotalSec?60-int(60ULL*left/phaseTotalSec):(timeValid?tmNow.tm_sec:0);
    uint16_t ink=rstate==RS_PAUSED?C_AMBER:(timer && phase!=PH_FOCUS?C_OK:C_ACC);
    for(int i=0;i<60;i++){
      float a=i*0.104719755f;
      int x=160+int(100*sinf(a)),y=104-int(99*cosf(a));
      lcd.fillCircle(x,y,i%5?2:4,i<steps?ink:C_LINE);
    }
    lcd.fillRect(80,52,160,106,C_BG);
    TC(160,58,timer?(rstate==RS_PAUSED?"PAUSED":phase==PH_FOCUS?EXAM_LBL[examMode]:"BREAK"):"ORBIT",ink,0,C_BG);
    if(timer)snprintf(tb,sizeof(tb),"%02lu:%02lu",UL(left/60),UL(left%60));
    TC(160,80,tb,C_TXT,TW(tb,3)>158?2:3,C_BG);
    char goal[32];snprintf(goal,sizeof(goal),"%u / %u SESSIONS",unsigned(st.sessions),unsigned(cfg.goal));
    TC(160,140,goal,C_MUT,0,C_BG);
  } else {
    // MODE 2: SYNTHWAVE HORIZON
    if (full) {
      // Retro sun + horizon stripes
      lcd.fillCircle(SW / 2, 134, 52, C_AMBER);
      for (int sy = 114; sy < 178; sy += 8) lcd.fillRect(96, sy, 128, 3, C_BG);
      lcd.fillRect(0, 146, SW, 94, C_BG);
      lcd.drawFastHLine(0, 146, SW, C_BAD);
      for (int r = 1; r <= 5; r++) {
        int gy = 146 + r * r * 3 + r * 4;
        if (gy < 240) lcd.drawFastHLine(0, gy, SW, mix565(C_ACC, C_BG, 45));
      }
      for (int k = -5; k <= 5; k++) lcd.drawLine(SW / 2 + k * 14, 146, SW / 2 + k * 54, 240, mix565(C_BAD, C_BG, 45));
    }
    lcd.fillRect(46, 54, 228, 56, C_BG);
    TC(SW / 2 + 2, 60, tb, mix565(C_BAD, C_BG, 35), 3, C_BG);
    TC(SW / 2, 58, tb, C_TXT, 3, C_BG);
    char db[28];
    if (timeValid) snprintf(db, sizeof(db), "%s %d %s  •  :%s", DOWN[tmNow.tm_wday % 7], tmNow.tm_mday, MONN[tmNow.tm_mon % 12], ss);
    else strcpy(db, "SYNTHWAVE CLOCK");
    TC(SW / 2, 118, db, C_ACC, 0, C_BG);
  }

  // Active routine slot footer strip + mode switch button
  static const char* const mnm[4] = { "MODE: MATRIX", "MODE: FLIP", "MODE: SYNTH", "MODE: ORBIT" };
  lcd.fillRect(0, 210, SW, 30, C_BG);
  cut(6,210,108,24,8,C_CARD); TC(60,218,mnm[mode],C_ACC,0,C_CARD);
  if (timeValid) {
    uint8_t dIdx = rtDayFromWday(tmNow.tm_wday); bool isAct = false; uint8_t sIdx = rtActiveSlot(tmNow, &isAct);
    char sj[24], dt[36]; uint8_t kd = 0;
    rtGetSlot(dIdx, sIdx, sj, sizeof(sj), dt, sizeof(dt), &kd);
    char fb[36];
    snprintf(fb, sizeof(fb), "%s: %s", isAct ? "NOW" : "NEXT", sj);
    TR(312, 218, fb, rtKindColor(kd), 0, C_BG);
  } else TR(312, 218, "TAP SCREEN: HOME", C_MUT, 0, C_BG);
}

static void drawScreen(bool full) {
  switch (screen) {
    case SC_LOCK: case SC_PINPAD: if (full) drawPad(); break;
    case SC_KEYB:    if (full) drawKeyboard(); break;
    case SC_HOME:    drawHome(full); break;
    case SC_APPS:    if (full) drawApps(); break;
    case SC_FOCUS:   drawFocus(full); break;
    case SC_STATS:   if (full) drawStats(); break;
    case SC_TODO:    if (full) drawTodo(); break;
    case SC_COACH:   if (full) drawCoach(); break;
    case SC_QUOTES:  if (full) drawQuotes(); break;
    case SC_ALARMS:  if (full) drawAlarms(); break;
    case SC_ALARM_EDIT: if (full) drawAlarmEdit(); break;
    case SC_REMS:    if (full) drawRems(); break;
    case SC_REM_EDIT: if (full) drawRemEdit(); break;
    case SC_RING:    drawRing(full); break;
    case SC_CHAT:    if (full) drawChat(); break;
    case SC_THREAD:  if (full) drawThread(); break;
    case SC_CALC:    if (full) drawCalc(); break;
    case SC_SOLVER:  if (full) drawSolver(); break;
    case SC_CONTROL: if (full) drawControl(); break;
    case SC_SOLVE:   if (full) drawSolve(); break;
    case SC_SYSTEM:  if (full) drawSystem(); break;
    case SC_GRAPH:   if (full) drawGraph(); break;
    case SC_FORM_SUBJ: if (full) drawFormSubj(); break;
    case SC_FORM_TOPIC: if (full) drawFormTopic(); break;
    case SC_FORM_VIEW: if (full) drawFormView(); break;
    case SC_PERIODIC: if (full) drawPeriodic(); break;
    case SC_ELEMENT: if (full) drawElement(); break;
    case SC_MUSIC:   drawMusic(full); break;
    case SC_SETTINGS: if (full) drawSettings(); break;
    case SC_PREFS:   if (full) drawPrefs(); break;
    case SC_WIFI:    if (full) drawWifi(); break;
    case SC_TIMESET: if (full) drawTimeSet(); break;
    case SC_ABOUT:   if (full) drawAbout(); break;
    case SC_BOOKS:   if (full) drawBooks(); break;
    case SC_READER:  if (full) drawReader(); break;
    case SC_CONST:   if (full) drawConst(); break;
    case SC_SYSMON:  drawSysmon(full); break;
    case SC_MATRIX:  drawMatrix(full); break;
    case SC_SNAKE:   drawSnake(full); break;
    case SC_CYBERPET: drawCyberPet(full); break;
    case SC_WEATHER: drawWeather(full); break;
    case SC_MAP: drawMap(full); break;
    case SC_ROUTINE: drawRoutine(full); break;
    case SC_QR:      if (full) drawQrConnect(); break;
    case SC_AMBIENT: drawAmbient(full); break;
    case SC_CAL:     if (full) calDraw(); break;
    default: break;
  }
}

// ===================== NAVIGATION, BUTTONS, TOUCH =====================
static uint8_t sysCell = 0;
static int  tBtn = -1, tx0 = 0, ty0 = 0, tx1 = 0, ty1 = 0, upCnt = 0;
static bool tDown = false, tMoved = false, tDone = false;
static uint32_t tAt = 0, tRep = 0, tPoll = 0;

static Screen parentOf(Screen s) {
  switch (s) {
    case SC_APPS: case SC_RING: case SC_LOCK: case SC_HOME: case SC_BOOT: return SC_HOME;
    case SC_ALARM_EDIT: return SC_ALARMS;
    case SC_REM_EDIT:   return SC_REMS;
    case SC_THREAD:     return SC_CHAT;
    case SC_SOLVE: case SC_GRAPH: case SC_SYSTEM: return SC_SOLVER;
    case SC_CONTROL: case SC_QR: case SC_AMBIENT: return SC_HOME;
    case SC_READER: return SC_BOOKS;
    case SC_CYBERPET: case SC_WEATHER: case SC_MAP: case SC_ROUTINE: return SC_APPS;
    case SC_FORM_TOPIC: return SC_FORM_SUBJ;
    case SC_FORM_VIEW:  return SC_FORM_TOPIC;
    case SC_ELEMENT:    return SC_PERIODIC;
    case SC_PREFS: case SC_WIFI: case SC_ABOUT: case SC_TIMESET: case SC_CAL: case SC_PINPAD: return SC_SETTINGS;
    case SC_KEYB: return kbReturn;
    case SC_COACH: case SC_QUOTES: return SC_FOCUS;
    default: return SC_APPS;
  }
}
static void wifiScanStart() {
  wfN = 0;
  if (!cfg.wifiOn) { wfScanning = 0; return; }
  WiFi.scanNetworks(true);
  wfScanning = 1;
}
void navTo(Screen s) {
  if (s == screen) { uiDirty = true; return; }
  if (screen == SC_READER && s != SC_READER) rdSaveBookmark();
  if (screen == SC_WIFI) { wifiPickerOpen = false; WiFi.scanDelete(); }
  screen = s;
  listTop = 0;
  uiDirty = true;
  chatFast = (s == SC_CHAT || s == SC_THREAD);
  if (s == SC_WIFI) { wifiPickerOpen = true; wifiScanStart(); }
  else if (s == SC_MUSIC) { if (btOn) btSet(false); if (!sdOk) sdInit(); if (sdOk) musicScan(); }
  else if (s == SC_CHAT) chatPollNow = true;
  else if (s == SC_GRAPH) { gx0 = mDeg ? -360 : -10; gx1 = mDeg ? 360 : 10; }
  else if (s == SC_FORM_VIEW) fTop = 0;
  else if (s == SC_BOOKS) { if (!sdOk) sdInit(); if (sdOk) bookScan(); }
  else if (s == SC_SNAKE) snReset();
  else if (s == SC_WEATHER) { if (!weatherData.valid || millis() - weatherData.updatedAt > 15UL*60UL*1000UL) weatherFetch(false); }
  else if (s == SC_MAP) { if (!locationConfigured) toast("Set map location in web dashboard"); }
  else if (s == SC_ROUTINE) {
    if (timeValid) { rtViewDay = rtDayFromWday(tmNow.tm_wday); rtViewWeek = (uint8_t)rtCurrentWeekIndex(tmNow); }
    listTop = (timeValid && rtTab==0 && rtActiveSlot(tmNow,nullptr)>=4)?4:0;
  }

  // Companion context: BAT reacts to the user's actual FocusDroid activity.
  // Opening Cyber Pet does not reset its mood; it resumes the current context.
  if (s == SC_READER) cyberPet.setContext(ANIM_READING);
  else if (s == SC_CALC || s == SC_SOLVER || s == SC_SOLVE || s == SC_GRAPH ||
           s == SC_SYSTEM || s == SC_FORM_VIEW || s == SC_CHAT || s == SC_THREAD)
    cyberPet.setContext(ANIM_THINKING);
  else if (s == SC_FOCUS && phase == PH_FOCUS && rstate == RS_RUNNING)
    cyberPet.setContext(ANIM_READING);
  else if (s == SC_HOME || s == SC_APPS || s == SC_SETTINGS || s == SC_BOOKS || s == SC_COACH || s == SC_QUOTES) {
    if (!(phase == PH_FOCUS && rstate == RS_RUNNING)) cyberPet.clearContext();
  }
}
void goHome() { navTo(SC_AMBIENT); }
void goBack() { Screen dest=parentOf(screen); if(dest==SC_HOME) goHome(); else navTo(dest); }

void wifiAddNetwork(const char* ssid, const char* pass) {
  int idx = -1;
  for (int i = 0; i < 3; i++) if (strcmp(wslot[i].ssid, ssid) == 0) idx = i;
  if (idx < 0) for (int i = 0; i < 3; i++) if (!wslot[i].ssid[0]) { idx = i; break; }
  if (idx < 0) idx = 2;
  strncpy(wslot[idx].ssid, ssid, 32); wslot[idx].ssid[32] = 0;
  strncpy(wslot[idx].pass, pass, 64); wslot[idx].pass[64] = 0;
  saveWifiSlots();
  wifiForceReconnect();
}
static int usedIdx(const uint8_t* used, int total, int vis) {
  int k = 0;
  for (int i = 0; i < total; i++) if (used[i]) { if (k == vis) return i; k++; }
  return -1;
}
static int alarmSlot(int vis) { uint8_t u[6]; for (int i = 0; i < 6; i++) u[i] = alarms[i].used; return usedIdx(u, 6, listTop + vis); }
static int remSlot(int vis)   { uint8_t u[10]; for (int i = 0; i < 10; i++) u[i] = rems[i].used; return usedIdx(u, 10, listTop + vis); }
static int listCount() {
  int n = 0;
  switch (screen) {
    case SC_ALARMS: for (int i = 0; i < 6; i++) n += alarms[i].used; return n;
    case SC_REMS:   for (int i = 0; i < 10; i++) n += rems[i].used; return n;
    case SC_TODO:   return todoCount;
    case SC_CHAT:   return cs.nConv;
    case SC_PREFS:  return SET_N;
    case SC_WIFI:   return wfN;
    case SC_MUSIC:  return mTrackN;
    case SC_BOOKS:  return bN;
    case SC_CONST:  return kcCount(constCat);
    default: return 0;
  }
}
static void calcEquals() {
  cErr = false; cFrac[0] = 0;
  if (!cExpr[0]) return;
  if (strchr(cExpr, '=')) { cErr = true; snprintf(cRes, sizeof(cRes), "Use the Solver app"); return; }
  double v;
  if (!mParse(cExpr)) { cErr = true; snprintf(cRes, sizeof(cRes), "%s", mErr); return; }
  if (mHasX) { cErr = true; snprintf(cRes, sizeof(cRes), "Use the Solver app"); return; }
  if (!mEval(0, v)) { cErr = true; snprintf(cRes, sizeof(cRes), "%s", mErr); return; }
  fmtNum(v, cRes, sizeof(cRes));
  mAns = v;
  long p, q;
  if (toFraction(v, p, q)) snprintf(cFrac, sizeof(cFrac), "= %ld/%ld", p, q);
}
static void calcKey(int r, int c) {
  const char* k = CK[r][c];
  if (!strcmp(k, "DEL")) { size_t n = strlen(cExpr); if (n) cExpr[n - 1] = 0; }
  else if (!strcmp(k, "AC")) { cExpr[0] = 0; cRes[0] = 0; cFrac[0] = 0; cErr = false; }
  else if (!strcmp(k, "DEG")) mDeg = !mDeg;
  else if (!strcmp(k, "INV")) cInv = !cInv;
  else if (!strcmp(k, "=")) calcEquals();
  else {
    char ins[10];
    if (cInv && r == 2 && c >= 4 && c <= 6) snprintf(ins, sizeof(ins), "a%s", k); else snprintf(ins, sizeof(ins), "%s", k);
    if (strlen(cExpr) + strlen(ins) < sizeof(cExpr) - 1) strcat(cExpr, ins);
  }
  uiDirty = true;
}
static void solverKey(int r, int c) {
  const char* k = SK[r][c];
  if (!strcmp(k, "DEL")) { size_t n = strlen(sExpr); if (n) sExpr[n - 1] = 0; }
  else if (!strcmp(k, "AC")) sExpr[0] = 0;
  else if (!strcmp(k, "DEG")) mDeg = !mDeg;
  else if (strlen(sExpr) + strlen(k) < sizeof(sExpr) - 1) strcat(sExpr, k);
  uiDirty = true;
}
static void onKbDone() {
  Screen ret = kbReturn;
  switch (kbPurpose) {
    case KB_TODO:
      if (kbBuf[0] && todoCount < 8) { strncpy(todos[todoCount].text, kbBuf, 40); todos[todoCount].text[40] = 0; todos[todoCount].done = 0; todoCount++; saveTodos(); }
      break;
    case KB_CUSER: {
      size_t n = strlen(kbBuf);
      bool ok = n >= 3 && n <= 24;
      for (size_t i = 0; i < n; i++) { kbBuf[i] = (char)tolower((unsigned char)kbBuf[i]); if (!((kbBuf[i] >= 'a' && kbBuf[i] <= 'z') || (kbBuf[i] >= '0' && kbBuf[i] <= '9') || kbBuf[i] == '_')) ok = false; }
      if (!ok) { toast("a-z 0-9 _ (3-24)"); uiDirty = true; return; }
      strncpy(chatLoginUser, kbBuf, 24); chatLoginUser[24] = 0;
      kbOpen(KB_CPASS, "Chat Now password (not stored)", "", 72, 1, SC_CHAT);
      return; }
    case KB_CPASS:
      if (!kbBuf[0]) break;
      strncpy(chatLoginPass, kbBuf, 72); chatLoginPass[72] = 0;
      chatLoginPending = true;
      toast("Logging in...");
      break;
    case KB_WPASS: if (wfSel < wfN) { wifiAddNetwork(wfName[wfSel], kbBuf); toast("Saved, connecting"); } break;
    case KB_REMTXT: strncpy(er.text, kbBuf, 41); er.text[41] = 0; break;
    case KB_ALABEL: strncpy(ea.label, kbBuf, 13); ea.label[13] = 0; break;
    case KB_REPLY:
      if (kbBuf[0] && chatSel < cs.nConv) {
        strncpy(chatSendConv, cs.conv[chatSel].id, 36); chatSendConv[36] = 0;
        strncpy(chatSendText, kbBuf, 159); chatSendText[159] = 0;
        chatSendPending = true;
        toast("Sending...");
      }
      break;
    case KB_EXPR: strncpy(cExpr, kbBuf, sizeof(cExpr) - 1); cExpr[sizeof(cExpr) - 1] = 0; break;
    case KB_SEXPR: strncpy(sExpr, kbBuf, sizeof(sExpr) - 1); sExpr[sizeof(sExpr) - 1] = 0; break;
    case KB_SYSCELL: { double v; if (calcEval(kbBuf, v)) sysA[sysCell / 5][sysCell % 5] = v; else toast("Bad number"); break; }
  }
  memset(kbBuf, 0, sizeof(kbBuf));
  navTo(ret);
}

static void onBtn(int id, bool lng) {
  if (id == 1) { goBack(); return; }
  if (screen == SC_LOCK || screen == SC_PINPAD) { padBtn(id); return; }
  if (screen == SC_KEYB) { keyboardBtn(id); return; }
  if (screen == SC_FORM_VIEW && (id == 90 || id == 91)) {
    uint16_t n = countLines(F_SUBJ[fSubj].t[fTopic].lines);
    if (id == 91 && fTop + 9 < n) fTop += 9; else if (id == 90) fTop = fTop >= 9 ? fTop - 9 : 0;
    uiDirty = true; return;
  }
  if (screen == SC_ROUTINE && rtTab == 0 && (id == 90 || id == 91)) {
    if (id == 90) listTop = (listTop >= 4) ? listTop - 4 : 0;
    else if (listTop + 4 < RT_SLOTS) listTop += 4;
    uiDirty = true; return;
  }
  if ((id == 90 || id == 91) && listNav(id, listCount())) return;
  int v = id - 100;
  switch (screen) {
    case SC_HOME:
      if (id == 10) navTo(SC_APPS);
      else if (id == 11) navTo(SC_FOCUS);
      else if (id == 12) { if (rstate == RS_RUNNING) actPause(); else actStartOrResume(); uiDirty = true; }
      else if (id == 13) navTo(SC_CHAT);
      else if (id == 14) navTo(SC_CONTROL);
      else if (id == 15) { rtTab=0; navTo(SC_ROUTINE); }
      else if (id == 16) goHome();
      else if (id == 17) navTo(SC_STATS);
      else if (id == 18) navTo(SC_CYBERPET);
      else if (id == 19) {if(!cfg.wifiOn){cfg.wifiOn=1;settingsChanged();wifiStart();} navTo(SC_WIFI);}
      break;
    case SC_APPS: {
      if(id==80 || id==81){shelf=id-80;uiDirty=true;break;}
      static const Screen tgt[24] = { SC_ALARMS, SC_REMS, SC_FOCUS, SC_TODO, SC_CHAT, SC_CALC, SC_SOLVER, SC_GRAPH, SC_FORM_SUBJ, SC_PERIODIC, SC_MUSIC, SC_STATS, SC_COACH, SC_SETTINGS, SC_CONTROL, SC_BOOKS, SC_CONST, SC_SYSMON, SC_MATRIX, SC_SNAKE, SC_CYBERPET, SC_WEATHER, SC_MAP, SC_ROUTINE };
      if (id >= 20 && id <= 43) {
        if (id == 27 && !sExpr[0]) strcpy(sExpr, "sin(x)");
        navTo(tgt[id - 20]);
      }
      break; }
    case SC_FOCUS:
      if (id == 40) { if (rstate == RS_RUNNING) actPause(); else actStartOrResume(); }
      else if (id == 41) actReset();
      else if (id == 42) actSkip();
      else if (id == 43) navTo(SC_QUOTES);
      else if (id == 49) navTo(SC_AMBIENT);
      else if (id >= 44 && id <= 48) {
        if (rstate!=RS_IDLE) {toast("Reset timer to switch modes");uiDirty=true;break;}
        examMode = (uint8_t)(id - 44);
        enterPhase(PH_FOCUS, false);
        saveSnapNow();
        toast(examMode ? EXAM_PACE[examMode] : "Pomodoro mode");
      }
      uiDirty = true;
      break;
    case SC_COACH:
      if (id == 30) { coachIdx++; uiDirty = true; }
      else if (id == 31) { if (rstate != RS_RUNNING) actStartOrResume(); goHome(); }
      break;
    case SC_QUOTES:
      if (quoteCount) { if (id == 32) quoteIdx = (uint8_t)((quoteIdx + quoteCount - 1) % quoteCount); else if (id == 33) quoteIdx = (uint8_t)((quoteIdx + 1) % quoteCount); }
      uiDirty = true;
      break;
    case SC_TODO:
      if (id == 92) { if (todoCount >= 8) toast("List full (8)"); else kbOpen(KB_TODO, "New task", "", 40, 0, SC_TODO); }
      else if (v >= 0 && v < LROWS && listTop + v < todoCount) {
        int k = listTop + v;
        if (lng) { for (int i = k; i < todoCount - 1; i++) todos[i] = todos[i + 1]; todoCount--; saveTodos(); toast("Deleted"); }
        else { todos[k].done = !todos[k].done; saveTodos(); }
        uiDirty = true;
      }
      break;
    case SC_ALARMS:
      if (id == 92) {
        int8_t f = freeAlarmSlot();
        if (f < 0) { toast("Max 6 alarms"); break; }
        edSlot = (uint8_t)f; memset(&ea, 0, sizeof(ea)); ea.used = 1; ea.on = 1; ea.hour = 7; ea.minute = 0; ea.days = 0x1F;
        navTo(SC_ALARM_EDIT);
      } else if (id >= 120 && id <= 124) { int s = alarmSlot(id - 120); if (s >= 0) { alarms[s].on = !alarms[s].on; alarmsSave(); uiDirty = true; } }
      else if (v >= 0 && v < LROWS) { int s = alarmSlot(v); if (s >= 0) { edSlot = (uint8_t)s; ea = alarms[s]; navTo(SC_ALARM_EDIT); } }
      break;
    case SC_ALARM_EDIT:
      if (id == 300) ea.hour = (ea.hour + 1) % 24; else if (id == 301) ea.hour = (ea.hour + 23) % 24;
      else if (id == 302) ea.minute = (ea.minute + 1) % 60; else if (id == 303) ea.minute = (ea.minute + 59) % 60;
      else if (id == 304) ea.on = !ea.on;
      else if (id == 305) ea.tone = (ea.tone + 1) % 3;
      else if (id == 306) { kbOpen(KB_ALABEL, "Alarm label", ea.label, 13, 0, SC_ALARM_EDIT); return; }
      else if (id == 307) { ea.used = 1; alarms[edSlot] = ea; alarmsSave(); toast("Alarm saved"); navTo(SC_ALARMS); return; }
      else if (id == 308) { alarms[edSlot].used = 0; alarmsSave(); toast("Deleted"); navTo(SC_ALARMS); return; }
      else if (id == 309) { navTo(SC_ALARMS); return; }
      else if (id >= 310 && id <= 316) ea.days ^= (uint8_t)(1 << (id - 310));
      uiDirty = true;
      break;
    case SC_REMS:
      if (id == 92) {
        int8_t f = freeRemSlot();
        if (f < 0) { toast("Max 10 reminders"); break; }
        edSlot = (uint8_t)f; memset(&er, 0, sizeof(er)); dtFromNow(); dtF[3] = (dtF[3] + 1) % 24;
        navTo(SC_REM_EDIT);
      } else if (v >= 0 && v < LROWS) {
        int s = remSlot(v);
        if (s >= 0) {
          edSlot = (uint8_t)s; er = rems[s];
          time_t tl = (time_t)er.when + GMT_OFFSET_SEC; struct tm lt; gmtime_r(&tl, &lt);
          dtF[0] = lt.tm_year + 1900; dtF[1] = lt.tm_mon + 1; dtF[2] = lt.tm_mday; dtF[3] = lt.tm_hour; dtF[4] = lt.tm_min;
          navTo(SC_REM_EDIT);
        }
      }
      break;
    case SC_REM_EDIT:
      if (id >= 400 && id <= 409) dtAdjust(id);
      else if (id == 320) kbOpen(KB_REMTXT, "Reminder text", er.text, 41, 0, SC_REM_EDIT);
      else if (id == 321) {
        uint32_t w = dtEpoch();
        if (timeValid && w <= (uint32_t)time(nullptr)) { toast("Pick a future time"); break; }
        if (!er.text[0]) strcpy(er.text, "Reminder");
        er.when = w; er.used = 1; er.done = 0; rems[edSlot] = er; remsSave(); toast("Reminder saved"); navTo(SC_REMS);
      } else if (id == 322) { rems[edSlot].used = 0; remsSave(); toast("Deleted"); navTo(SC_REMS); }
      else if (id == 323) navTo(SC_REMS);
      break;
    case SC_RING: if (id == 50) ringStop(true); else if (id == 51) ringStop(false); break;
    case SC_CHAT:
      if (id == 60) kbOpen(KB_CUSER, "Chat Now username", chatLoginUser, 24, 0, SC_CHAT);
      else if (id == 61) { chatPollNow = true; toast("Refreshing"); }
      else if (id == 62) { chatLogoutPending = true; toast("Logged out"); }
      else if (v >= 0 && v < LROWS && listTop + v < cs.nConv) {
        chatSel = (uint8_t)(listTop + v); threadReveal = false;
        strncpy(chatMarkConv, cs.conv[chatSel].id, 36); chatMarkConv[36] = 0; chatMarkPending = true;
        navTo(SC_THREAD);
      }
      break;
    case SC_THREAD:
      if (id == 70) kbOpen(KB_REPLY, "Reply (text only)", "", 150, 0, SC_THREAD);
      else if (id == 71) { threadReveal = !threadReveal; uiDirty = true; }
      else if (id == 72) { strncpy(chatMarkConv, cs.conv[chatSel].id, 36); chatMarkPending = true; toast("Marked read"); }
      break;
    case SC_CALC:
      if (id == 130) kbOpen(KB_EXPR, "Expression or equation (use x)", cExpr, 60, 0, SC_CALC);
      else if (id == 131) goBack();
      else if (id >= 600 && id < 640) calcKey((id - 600) / 8, (id - 600) % 8);
      break;
    case SC_SOLVER:
      if (id == 140) kbOpen(KB_SEXPR, "Equation or f(x) (use x)", sExpr, 60, 0, SC_SOLVER);
      else if (id == 141) { if (!sExpr[0]) toast("Type an equation"); else { solveEquation(sExpr); navTo(SC_SOLVE); } }
      else if (id == 142) { if (!sExpr[0]) toast("Type f(x) first"); else navTo(SC_GRAPH); }
      else if (id == 143) navTo(SC_SYSTEM);
      else if (id >= 650 && id < 682) solverKey((id - 650) / 8, (id - 650) % 8);
      break;
    case SC_CONTROL:
      if (id == 1100 || id == 1101) {
        int pct = (tx1 - 51) * 100 / 238;
        pct = pct < 0 ? 0 : (pct > 100 ? 100 : pct);
        if (id == 1100) { int lv = 1 + (pct + 12) / 25; cfg.bright = (uint8_t)(lv > 5 ? 5 : lv); applyBrightness(); }
        else { cfg.vol = (uint8_t)pct; musicVolumeChanged(); }
        ctlSaveAt = millis() + 900;
        drawSliders();
      }
      else if (id == 1110) { cfg.wifiOn = !cfg.wifiOn; settingsChanged(); if (lng) navTo(SC_WIFI); uiDirty = true; }
      else if (id == 1111) { btSet(!btOn); uiDirty = true; }
      else if (id == 1112) { cfg.sound = !cfg.sound; settingsChanged(); uiDirty = true; }
      else if (id == 1113) { cfg.autoBright = !cfg.autoBright; settingsChanged(); applyBrightness(); uiDirty = true; }
      else if (id == 1120) { if (pinHash) { locked = true; padStart(0); } else toast("Set a PIN in Settings"); }
      else if (id == 1121) navTo(SC_QR);
      else if (id == 1122) navTo(SC_AMBIENT);
      else if (id == 1123) navTo(SC_SETTINGS);
      break;
    case SC_SYSTEM:
      if (id >= 700 && id < 720 && id != 710 && id != 711 && id != 712) {
        sysCell = (uint8_t)(id - 700); char b[14]; fmtNum(sysA[sysCell / 5][sysCell % 5], b, sizeof(b));
        kbOpen(KB_SYSCELL, "Value (numbers or 1/2)", b, 12, 0, SC_SYSTEM);
      } else if (id == 711) { sysN = (uint8_t)(sysN >= 4 ? 2 : sysN + 1); sysOut[0] = 0; uiDirty = true; }
      else if (id == 712) { memset(sysA, 0, sizeof(sysA)); sysOut[0] = 0; uiDirty = true; }
      else if (id == 710) {
        double A[4][5], xs[4];
        for (int r = 0; r < sysN; r++) for (int c = 0; c <= sysN; c++) A[r][c] = sysA[r][c];
        if (!solveSystem(sysN, A, xs)) snprintf(sysOut, sizeof(sysOut), "No unique solution");
        else {
          sysOut[0] = 0;
          for (int i = 0; i < sysN; i++) { char b[16]; fmtNum(xs[i], b, sizeof(b)); size_t l = strlen(sysOut); snprintf(sysOut + l, sizeof(sysOut) - l, "x%d=%s  ", i + 1, b); }
        }
        uiDirty = true;
      }
      break;
    case SC_GRAPH: {
      double mid = (gx0 + gx1) / 2, half = (gx1 - gx0) / 2;
      if (id == 500) half /= 1.6; else if (id == 501) half *= 1.6;
      else if (id == 502) mid -= half / 2; else if (id == 503) mid += half / 2;
      gx0 = mid - half; gx1 = mid + half;
      uiDirty = true;
      break; }
    case SC_FORM_SUBJ: if (id >= 800 && id < 803) { fSubj = (uint8_t)(id - 800); navTo(SC_FORM_TOPIC); } break;
    case SC_FORM_TOPIC: if (id >= 810 && id < 815 && id - 810 < F_SUBJ[fSubj].n) { fTopic = (uint8_t)(id - 810); navTo(SC_FORM_VIEW); } break;
    case SC_BOOKS:
      if (id == 1210) { sdOk = false; if (sdInit()) bookScan(); uiDirty = true; }
      else if (v >= 0 && v < LROWS && listTop + v < bN) rdOpen((uint8_t)(listTop + v));
      break;
    case SC_READER:
      if (id == 1300) rdGo(-1);
      else if (id == 1301) rdGo(1);
      else if (id == 1302) rdTogglePdfView();
      break;
    case SC_CONST:
      if (id >= 1200 && id <= 1203) { constCat = (uint8_t)(id - 1200); listTop = 0; uiDirty = true; }
      else if (v >= 0 && v < LROWS) { int k = kcNth(constCat, listTop + v); if (k >= 0) { constToCalc(KC[k].v); toast("Added to calculator"); } }
      break;
    case SC_WEATHER:
      if (id == 1700) { toast("Fetching weather..."); weatherFetch(true); uiDirty = true; }
      else if (id == 1701) navTo(SC_MAP);
      break;
    case SC_MAP:
      if (id == 1800) mapMove(-100, 0);
      else if (id == 1801) mapMove(100, 0);
      else if (id == 1802) mapMove(0, -80);
      else if (id == 1803) mapMove(0, 80);
      else if (id == 1804 && mapZoom > 3) { mapZoom--; prefs.putUChar("mapzoom", mapZoom); }
      else if (id == 1805 && mapZoom < 18) { mapZoom++; prefs.putUChar("mapzoom", mapZoom); }
      else if (id == 1806) { mapForceRedownload = true; toast("Refreshing tiles..."); }
      else if (id == 1807 && locationConfigured) { mapLat = weatherLat; mapLon = weatherLon; mapZoom = 14; prefs.putDouble("maplat", mapLat); prefs.putDouble("maplon", mapLon); prefs.putUChar("mapzoom", mapZoom); }
      uiDirty = true;
      break;
    case SC_ROUTINE:
      if (id >= 1900 && id <= 1903) { rtTab = (uint8_t)(id - 1900); listTop = 0; uiDirty = true; }
      else if (id == 1904) { rtViewDay = (uint8_t)((rtViewDay + 6) % 7); uiDirty = true; }
      else if (id == 1905) { rtViewDay = (uint8_t)((rtViewDay + 1) % 7); uiDirty = true; }
      else if (id == 1906) { rtViewWeek = (uint8_t)((rtViewWeek + RT_WEEKS - 1) % RT_WEEKS); uiDirty = true; }
      else if (id == 1907) { rtViewWeek = (uint8_t)((rtViewWeek + 1) % RT_WEEKS); uiDirty = true; }
      else if (id == 1908) {
        uint16_t m = (uint16_t)(1U << rtViewWeek);
        bool adding = !(rtWeekDone & m);
        adding=adding && !(earnedWeeks&m); earnedWeeks|=m; rtWeekDone ^= m; rtSaveProgress();
        if (adding) { petAwardXp(100); toastMs("Week done! +100 XP", 3000); }
        uiDirty = true;
      }
      else if (id == 1909 && timeValid) { rtViewWeek = (uint8_t)rtCurrentWeekIndex(tmNow); uiDirty = true; }
      else if (id == 1910) { if (rstate != RS_RUNNING) actStartOrResume(); navTo(SC_FOCUS); }
      else if (id == 1911) { uint8_t d = timeValid ? rtDayFromWday(tmNow.tm_wday) : rtViewDay; rtDoneMask[d] = 0; rtSaveProgress(); uiDirty = true; toast("Day reset"); }
      else if (id >= 1920 && id < 1920 + RT_SLOTS) {
        uint8_t d = timeValid ? rtDayFromWday(tmNow.tm_wday) : rtViewDay;
        uint8_t bit = (uint8_t)(1U << (id - 1920));
        bool adding = !(rtDoneMask[d] & bit);
        adding=adding && timeValid && !(earnedToday&bit);
        if(timeValid) earnedToday|=bit;
        rtDoneMask[d] ^= bit;
        rtSaveProgress();
        if (adding) { petAwardXp(20); toast("Slot done! +20 XP"); }
        uiDirty = true;
      }
      break;
    case SC_CYBERPET:
      if (id == 1600) { cyberPet.sleep(); }
      else if (id == 1601) { cyberPet.wake(); }
      else if (id == 1602) { cyberPet.think(); }
      break;
    case SC_SNAKE:
      if (snOver) { snReset(); uiDirty = true; }
      else if (id == 1500) snDir = (uint8_t)((snDir + 3) % 4);
      else if (id == 1501) snDir = (uint8_t)((snDir + 1) % 4);
      break;
    case SC_ELEMENT:
      if (id == 75) elSel = (uint8_t)(elSel <= 1 ? 118 : elSel - 1);
      else if (id == 76) elSel = (uint8_t)(elSel >= 118 ? 1 : elSel + 1);
      uiDirty = true;
      break;
    case SC_MUSIC:
      if(id==87){static const uint16_t chirp[]={180,90,180};buzzPlay(chirp,3,880,true);}
      else if (id == 83) { sdOk = false; if (sdInit()) musicScan(); uiDirty = true; }
      else if (id == 80) musicNext(-1);
      else if (id == 82) musicNext(1);
      else if (id == 84) musicStop();
      else if (id == 81) { if (musicActive) musicTogglePause(); else musicPlay((int8_t)(mCur >= 0 ? mCur : 0)); }
      else if (id == 85 || id == 86) {
        int nv = (int)cfg.vol + (id == 86 ? 10 : -10);
        cfg.vol = (uint8_t)(nv < 0 ? 0 : (nv > 100 ? 100 : nv));
        musicVolumeChanged(); settingsChanged();
      } else if (v >= 0 && v < 4 && listTop + v < mTrackN) musicPlay((int8_t)(listTop + v));
      uiDirty = true;
      break;
    case SC_SETTINGS:
      if (id == 900) navTo(SC_PREFS);
      else if (id == 901) navTo(SC_WIFI);
      else if (id == 902) padStart(pinHash ? 3 : 1);
      else if (id == 903) { if (pinHash) padStart(4); else toast("No PIN set"); }
      else if (id == 904) { dtFromNow(); navTo(SC_TIMESET); }
      else if (id == 905) calStart();
      else if (id == 906) navTo(SC_ABOUT);
      else if (id == 907) navTo(SC_QR);
      else if (id == 908) navTo(SC_AMBIENT);
      break;
    case SC_QR:
      if (id == 2000) { qrTab = 0; uiDirty = true; }
      else if (id == 2001) { qrTab = 1; uiDirty = true; }
      break;
    case SC_AMBIENT:
      if(id>=2020 && id<=2029){
        if(id==2027){if(!lng){navTo(SC_HOME);return;}game16=1;streak=0;ask16();strcpy(result16,"Choose the product");}
        if(id==2028){navTo(SC_APPS);return;}
        if(id==2029)game16=0;
        if(id==2020){game16=1;streak=0;ask16();strcpy(result16,"Choose the product");}
        if(id==2021){game16=2;strcpy(result16,"Tap only on green");}
        if(id>=2022&&id<=2024){
          if(id-2022==correct)snprintf(result16,sizeof result16,"Correct!  Streak %d",++streak);
          else{streak=0;snprintf(result16,sizeof result16,"%d x %d = %d",qa,qb,qa*qb);}
          ask16();
        }
        if(id==2025){
          if(game16==2){game16=3;due16=millis()+random(1300,4100);strcpy(result16,"Wait for green");}
          else if(game16==3){game16=2;strcpy(result16,"Too soon!");}
          else{uint32_t t=millis()-go16;if(!best16||t<best16)best16=t;snprintf(result16,sizeof result16,"%lu ms",(unsigned long)t);game16=2;}
        }
        uiDirty=true;return;
      }
      if(id==2010 || id==2011)selectFace15(id==2010?1:-1);
      else if(id==2012 && cfg.ambMode>=4){
        static const uint8_t pair16[]={5,8,9,3,7,9};cfg.theme=cfg.ambMode<9?cfg.ambMode+1:pair16[cfg.ambMode-9];settingsChanged();toast("Matching theme applied");
      }
      break;
    case SC_PREFS:
      if (v >= 0 && v < LROWS && listTop + v < SET_N) {
        const SetItem& s = setItems[listTop + v];
        int nv = *s.val;
        if (s.kind == 1) nv = !nv;
        else if (lng) { nv -= s.step; if (nv < s.lo) nv = s.hi; }
        else { nv += s.step; if (nv > s.hi) nv = s.lo; }
        *s.val = (uint8_t)nv;
        if (s.val == &cfg.vol) musicVolumeChanged();
        settingsChanged();
      }
      break;
    case SC_WIFI:
      if (id == 60) { wifiScanStart(); uiDirty = true; }
      else if (v >= 0 && v < LROWS && listTop + v < wfN) {
        wfSel = (uint8_t)(listTop + v);
        if (lng) {
          for (int s = 0; s < 3; s++) if (strcmp(wslot[s].ssid, wfName[wfSel]) == 0) { wslot[s].ssid[0] = 0; wslot[s].pass[0] = 0; saveWifiSlots(); toast("Forgotten"); }
          uiDirty = true;
        } else if (wfOpen[wfSel]) { wifiAddNetwork(wfName[wfSel], ""); toast("Connecting"); }
        else kbOpen(KB_WPASS, wfName[wfSel], "", 63, 1, SC_WIFI);
      }
      break;
    case SC_TIMESET:
      if (id >= 400 && id <= 409) dtAdjust(id);
      else if (id == 330) { setClockLocal(dtF[0], dtF[1], dtF[2], dtF[3], dtF[4]); toast("Time set"); navTo(SC_SETTINGS); }
      break;
    default: break;
  }
}
static void onTapXY(int x, int y) {
  if (screen == SC_AMBIENT) { navTo(SC_HOME); return; }
  if (screen == SC_MAP && y >= 31 && y < 200 && locationConfigured) {
    double cx, cy; mapPixelFromLatLon(mapLat, mapLon, mapZoom, cx, cy);
    double left = cx - 160.0, top = cy - 169.0/2.0;
    mapLatLonFromPixel(left + x, top + (y - 31), mapZoom, mapLat, mapLon);
    prefs.putDouble("maplat", mapLat); prefs.putDouble("maplon", mapLon);
    uiDirty = true; return;
  }
  if (screen == SC_CYBERPET) {
    cyberPet.onTouchTap((int16_t)x, (int16_t)y);
    if (cfg.sound && !musicActive && !ringKind) BUZZ(PAT_TAP);
    return;
  }
  if (screen != SC_PERIODIC) return;
  for (uint8_t z = 1; z <= 118; z++) {
    int cx, cy;
    elemCell(z, cx, cy);
    if (x >= cx && x < cx + 17 && y >= cy && y < cy + 20) { elSel = z; navTo(SC_ELEMENT); return; }
  }
}
static int hitBtn(int x, int y) {
  for (int i = (int)nB - 1; i >= 0; i--) {
    const Btn& b = btns[i];
    if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i;
  }
  return -1;
}
static void fire(int id, bool lng) { if (cfg.sound && !ringKind && id != 1100 && id != 1101) BUZZ(PAT_TAP); onBtn(id, lng); }

void uiTouchTick() {
  if (millis() - tPoll < 15) return;
  tPoll = millis();
  int rx, ry;
  if (screen == SC_CAL) { if (displayAsleep || dimmed) wakeDisplay(); calTick(); return; }
  bool p = touchRaw(rx, ry);
  if (p) {
    upCnt = 0;
    int sx, sy;
    touchMap(rx, ry, sx, sy);
    if (!tDown) {
      tDown = true; tAt = millis(); tx0 = tx1 = sx; ty0 = ty1 = sy; tMoved = false; tDone = false; tRep = 0;
      bool swallow = displayAsleep || dimmed;
      wakeDisplay();
      if (swallow) { tDone = true; tBtn = -1; return; }
      tBtn = hitBtn(sx, sy);
      if (tBtn >= 0 && btns[tBtn].rep) { fire(btns[tBtn].id, false); tRep = millis() + 400; tDone = true; }
    } else {
      tx1 = sx; ty1 = sy;
      lastInputMs = millis();
      if (abs(tx1 - tx0) > 14 || abs(ty1 - ty0) > 14) tMoved = true;
      if (tBtn >= 0 && tBtn < (int)nB) {
        if (!tDone && !tMoved && millis() - tAt > 700) { fire(btns[tBtn].id, true); tDone = true; }
        if (btns[tBtn].rep && tRep && millis() >= tRep) { fire(btns[tBtn].id, false); tRep = millis() + 120; }
      } else if (screen == SC_CYBERPET && !tDone && !tMoved && millis() - tAt > 700) {
        cyberPet.onLongPress((int16_t)tx0, (int16_t)ty0);
        tDone = true;
      }
    }
  } else if (tDown) {
    if (++upCnt < 3) return;
    upCnt = 0; tDown = false;
    if (tDone) return;
    int dy = ty0 - ty1;
    if(screen==SC_AMBIENT && tMoved && abs(tx1-tx0)>42 && abs(tx1-tx0)>abs(dy)){
      selectFace15(tx1<tx0?1:-1);return;
    }
    if(screen==SC_APPS && tMoved && abs(tx1-tx0)>42 && abs(tx1-tx0)>abs(dy)){
      shelf=tx1<tx0?1:0;uiDirty=true;return;
    }
    if (tMoved && abs(dy) > 35 && abs(dy) > abs(tx1 - tx0)) onBtn(dy > 0 ? 91 : 90, false);
    else if (!tMoved) {
      if (tBtn >= 0 && tBtn < (int)nB) fire(btns[tBtn].id, false);
      else onTapXY(tx0, ty0);
    }
  }
}
void uiTick() {
  uint32_t now = millis();
  if (chatSendResult) {
    if (chatSendResult == 1) cyberPet.celebrate(); else cyberPet.startle();
    toast(chatSendResult == 1 ? "Sent" : "Send failed"); chatSendResult = 0;
  }
  static uint32_t lastChatUpd = 0;
  if ((screen == SC_CHAT || screen == SC_THREAD) && chatC.updatedAt != lastChatUpd) { lastChatUpd = chatC.updatedAt; uiDirty = true; }
  if (screen == SC_WIFI && wfScanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      wfN = 0;
      for (int i = 0; i < n && wfN < 12; i++) {
        String s = WiFi.SSID(i);
        if (!s.length() || s.length() > 32) continue;
        bool dup = false;
        for (int k = 0; k < wfN; k++) if (s == wfName[k]) dup = true;
        if (dup) continue;
        strcpy(wfName[wfN], s.c_str());
        wfRssi[wfN] = (int8_t)WiFi.RSSI(i);
        wfOpen[wfN] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
        wfN++;
      }
      WiFi.scanDelete();
      wfScanning = 0;
      uiDirty = true;
    } else if (n == WIFI_SCAN_FAILED) { wfScanning = 0; uiDirty = true; }
  }
  if (toastMsg[0] && (int32_t)(toastUntil - now) <= 0) { toastMsg[0] = 0; uiDirty = true; }
  if (ctlSaveAt && (int32_t)(now - ctlSaveAt) >= 0) { ctlSaveAt = 0; settingsChanged(); }
  if (screen == SC_SNAKE) snakeTick();
  if (displayAsleep) return;
  static uint32_t lastPetHudMs = 0;
  if (screen == SC_CYBERPET && (uint32_t)(now - lastPetHudMs) >= 350UL) {
    lastPetHudMs = now;
    drawCyberPet(false);
  }
  if(screen!=SC_AMBIENT)game16=0;else if(game16==3 && int32_t(now-due16)>=0)lastDrawMs=now-1100;
  bool full = uiDirty;
  if (uiDirty) { uiDirty = false; drawScreen(true); lastDrawMs = now; }
  else {
    uint32_t iv = (screen == SC_RING) ? 500 : (screen == SC_MATRIX ? 70 : (screen == SC_AMBIENT && cfg.ambMode == 0 ? 120 : 1000));
    if (now - lastDrawMs >= iv && (screen == SC_HOME || screen == SC_FOCUS || screen == SC_MUSIC || screen == SC_RING || screen == SC_SYSMON || screen == SC_MATRIX || screen == SC_AMBIENT)) { lastDrawMs = now; drawScreen(false); full = true; }
  }
  if (full && toastMsg[0]) drawToast();
}
void autoHomeTick() {
  if (screen == SC_LOCK || screen == SC_RING || screen == SC_CAL || screen == SC_KEYB || screen == SC_PINPAD || screen == SC_BOOT ||
      screen == SC_READER || screen == SC_MATRIX || screen == SC_SNAKE || screen == SC_CYBERPET || screen == SC_MAP || screen == SC_WEATHER || screen == SC_ROUTINE || screen == SC_AMBIENT || screen == SC_QR) return;
  if (screen == SC_MUSIC && musicActive) return;
  if (millis() - lastInputMs > AUTO_HOME_MS) goHome();
}

// ===================== WEB DASHBOARD =====================
#include "Dashboard.h"


void todoClearDone() {
  uint8_t w = 0;
  for (uint8_t i = 0; i < todoCount; i++) if (!todos[i].done) todos[w++] = todos[i];
  for (uint8_t i = w; i < 8; i++) memset(&todos[i], 0, sizeof(Todo));
  todoCount = w;
  if (todoSel > todoCount) todoSel = todoCount;
  if (todoTop > todoSel) todoTop = todoSel;
  saveTodos();
}
void sendErr(int code, const char* msg) {
  char b[96];
  snprintf(b, sizeof(b), "{\"error\":\"%s\"}", msg);
  server.send(code, "application/json", b);
}
bool postOk() {
  if (!server.hasHeader("X-FocusOS")) { sendErr(403, "Forbidden"); return false; }
  return true;
}
void sendState() {
  char ts[12];
  if (timeValid) snprintf(ts, sizeof(ts), "%02d:%02d:%02d", tmNow.tm_hour, tmNow.tm_min, tmNow.tm_sec);
  else           strcpy(ts, "--:--:--");
  IPAddress ip = WiFi.localIP();
  uint32_t rem = (timerRemainingMs() + 999UL) / 1000UL;
  uint8_t open = 0;
  for (uint8_t i = 0; i < todoCount; i++) if (!todos[i].done) open++;
  size_t len = 0;
  jbuf[0] = 0;
  jappend(jbuf, sizeof(jbuf), len,
    "{\"t\":\"%s\",\"timeOk\":%d,\"phase\":%u,\"state\":%u,\"rem\":%lu,\"total\":%lu,\"cycle\":%u,\"every\":%u,",
    ts, timeValid ? 1 : 0, (unsigned)phase, (unsigned)rstate, UL(rem), UL(phaseTotalSec), (unsigned)cycleCount, (unsigned)cfg.longEvery);
  jappend(jbuf, sizeof(jbuf), len,
    "\"sessions\":%u,\"goal\":%u,\"focusSec\":%lu,\"breakSec\":%lu,\"life\":%lu,\"lifeSessions\":%lu,\"best\":%u,"
    "\"skipped\":%u,\"interrupted\":%u,\"restored\":%d,",
    (unsigned)st.sessions, (unsigned)cfg.goal, UL(st.focusSec), UL(st.breakSec), UL(st.lifeFocusSec),
    UL(st.lifeSessions), (unsigned)st.bestSessions, (unsigned)st.skipped, (unsigned)st.interrupted, restoredFlag ? 1 : 0);
  jappend(jbuf, sizeof(jbuf), len,
    "\"streak\":%u,\"bestStreak\":%u,\"weekSessions\":%u,\"weekGoal\":%u,\"weekFocus\":%lu,\"todoOpen\":%u,"
    "\"wifi\":%d,\"rssi\":%d,\"ip\":\"%u.%u.%u.%u\",",
    (unsigned)streakNow(), (unsigned)sg.best, (unsigned)sg.weekSessions, (unsigned)cfg.weekGoal, UL(sg.weekFocusSec),
    (unsigned)open, wifiUp ? 1 : 0, wifiUp ? (int)WiFi.RSSI() : 0, (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
  jappend(jbuf, sizeof(jbuf), len,
    "\"plv\":%u,\"pxp\":%lu,\"pnx\":%lu,\"pstg\":\"%s\","
    "\"cfg\":{\"fm\":%u,\"sb\":%u,\"lb\":%u,\"sl\":%u,\"goal\":%u,\"snd\":%u,\"auto\":%u,\"bri\":%u,"
    "\"wg\":%u,\"dim\":%u,\"slp\":%u,\"prv\":%u,\"shd\":%u,\"thm\":%u,\"inv\":%u,\"bgr\":%u,\"amb\":%u,\"rta\":%u,\"rtr\":%u}}",
    (unsigned)petLevel, UL(petXp), UL(petXpNeeded()), petStageName(),
    (unsigned)cfg.focusMin, (unsigned)cfg.shortMin, (unsigned)cfg.longMin, (unsigned)cfg.longEvery,
    (unsigned)cfg.goal, (unsigned)cfg.sound, (unsigned)cfg.autoStart, (unsigned)cfg.bright,
    (unsigned)cfg.weekGoal, (unsigned)cfg.dimSec, (unsigned)cfg.sleepMin, (unsigned)cfg.privacy, (unsigned)cfg.shield,
    (unsigned)cfg.theme, (unsigned)cfg.dispInvert, (unsigned)cfg.dispBgr, (unsigned)cfg.ambMode, (unsigned)cfg.rtAlert, (unsigned)cfg.rtRgb);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", jbuf);
}
static uint8_t  pinFails = 0;
static uint32_t pinLockUntil = 0;
void sendStats() {
  size_t len = 0;
  jbuf[0] = 0;
  jappend(jbuf, sizeof(jbuf), len, "{\"today\":{\"d\":%lu,\"s\":%u,\"m\":%lu},\"hist\":[", UL(st.dayKey), (unsigned)st.sessions, UL(st.focusSec / 60UL));
  bool first = true;
  for (uint8_t i = 0; i < HIST_DAYS; i++) {
    if (!hist[i].day) continue;
    jappend(jbuf, sizeof(jbuf), len, "%s{\"d\":%lu,\"s\":%u,\"m\":%u}", first ? "" : ",", UL(hist[i].day), (unsigned)hist[i].sessions, (unsigned)hist[i].focusMin);
    first = false;
  }
  jappend(jbuf, sizeof(jbuf), len, "],\"hours\":[");
  for (uint8_t h = 0; h < 24; h++) jappend(jbuf, sizeof(jbuf), len, "%s%lu", h ? "," : "", UL(hourSec[h] / 60UL));
  jappend(jbuf, sizeof(jbuf), len, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", jbuf);
}
void sendQuotes() {
  char* qbuf = (char*)malloc(QBUF_SZ);
  if (!qbuf) { sendErr(503, "Low memory"); return; }
  size_t len = 0;
  qbuf[0] = 0;
  jappend(qbuf, QBUF_SZ, len, "{\"max\":%u,\"q\":[", (unsigned)MAX_Q);
  for (uint8_t i = 0; i < quoteCount; i++) {
    if (i) jappend(qbuf, QBUF_SZ, len, ",");
    jappend(qbuf, QBUF_SZ, len, "\"");
    jappendEsc(qbuf, QBUF_SZ, len, quotes[i]);
    jappend(qbuf, QBUF_SZ, len, "\"");
  }
  jappend(qbuf, QBUF_SZ, len, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", qbuf);
  free(qbuf);
}
void handleRoot() { server.sendHeader("Cache-Control", "no-cache"); server.send_P(200, "text/html", PAGE_HTML); }
void handleTimer() {
  if (!postOk()) return;
  wakeDisplay();
  String a = server.arg("action");
  if (a == "toggle") { if (rstate == RS_RUNNING) actPause(); else actStartOrResume(); }
  else if (a == "start" || a == "resume") actStartOrResume();
  else if (a == "pause") actPause();
  else if (a == "reset") actReset();
  else if (a == "skip")  actSkip();
  else { sendErr(400, "Unknown action"); return; }
  sendState();
}
bool pinOk() {
  if (pinLockUntil && (int32_t)(millis() - pinLockUntil) < 0) { sendErr(429, "Too many attempts, wait 1 minute"); return false; }
  if (!server.hasHeader("X-FocusOS-Pin") || strcmp(server.header("X-FocusOS-Pin").c_str(), dashPin) != 0) {
    if (++pinFails >= 5) { pinFails = 0; pinLockUntil = millis() + 60000UL; if (!pinLockUntil) pinLockUntil = 1; }
    sendErr(401, "Wrong PIN");
    return false;
  }
  pinFails = 0;
  return true;
}
void sendTodos() {
  char* qbuf = (char*)malloc(QBUF_SZ);
  if (!qbuf) { sendErr(503, "Low memory"); return; }
  size_t len = 0;
  qbuf[0] = 0;
  jappend(qbuf, QBUF_SZ, len, "{\"t\":[");
  for (uint8_t i = 0; i < todoCount; i++) {
    jappend(qbuf, QBUF_SZ, len, "%s{\"d\":%u,\"x\":\"", i ? "," : "", (unsigned)(todos[i].done ? 1 : 0));
    jappendEsc(qbuf, QBUF_SZ, len, todos[i].text);
    jappend(qbuf, QBUF_SZ, len, "\"}");
  }
  jappend(qbuf, QBUF_SZ, len, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", qbuf);
  free(qbuf);
}
void handleTodos() {
  if (!postOk()) return;
  String op = server.arg("op");
  long i = -1;
  if (op == "add") {
    String raw = server.arg("text");
    char tmp[64];
    if (raw.length() == 0 || raw.length() > 200) { sendErr(400, "Task must be 1 to 40 characters"); return; }
    sanitizeAscii(raw.c_str(), tmp, sizeof(tmp));
    size_t L = strlen(tmp);
    if (L == 0 || L > 40) { sendErr(400, "Task must be 1 to 40 characters (plain text)"); return; }
    if (todoCount >= 8) { sendErr(400, "Task list is full (8)"); return; }
    strcpy(todos[todoCount].text, tmp);
    todos[todoCount].done = 0;
    todoCount++;
  } else if (op == "toggle" || op == "delete") {
    if (!parseLong(server.arg("i").c_str(), i) || i < 0 || i >= (long)todoCount) { sendErr(400, "Bad index"); return; }
    if (op == "toggle") todos[i].done = todos[i].done ? 0 : 1;
    else {
      for (uint8_t k = (uint8_t)i; k + 1 < todoCount; k++) todos[k] = todos[k + 1];
      memset(&todos[todoCount - 1], 0, sizeof(Todo));
      todoCount--;
    }
  } else if (op == "clear") todoClearDone();
  else { sendErr(400, "Unknown operation"); return; }
  if (todoSel > todoCount) todoSel = todoCount;
  if (todoTop > todoSel) todoTop = todoSel;
  saveTodos();
  uiDirty = true;
  sendTodos();
}
void sendWifiInfo() {
  char* qbuf = (char*)malloc(QBUF_SZ);
  if (!qbuf) { sendErr(503, "Low memory"); return; }
  size_t len = 0;
  qbuf[0] = 0;
  String cur = wifiUp ? WiFi.SSID() : String("");
  jappend(qbuf, QBUF_SZ, len, "{\"on\":%u,\"cur\":\"", (unsigned)cfg.wifiOn);
  jappendEsc(qbuf, QBUF_SZ, len, cur.c_str());
  jappend(qbuf, QBUF_SZ, len, "\",\"slots\":[");
  for (uint8_t i = 0; i < 3; i++) {
    jappend(qbuf, QBUF_SZ, len, "%s\"", i ? "," : "");
    jappendEsc(qbuf, QBUF_SZ, len, wslot[i].ssid);
    jappend(qbuf, QBUF_SZ, len, "\"");
  }
  jappend(qbuf, QBUF_SZ, len, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", qbuf);
  free(qbuf);
}
void handleWifiGet() { if (pinOk()) sendWifiInfo(); }
void handleWifiPost() {
  if (!postOk() || !pinOk()) return;
  String op = server.arg("op");
  long slot;
  if (!parseLong(server.arg("slot").c_str(), slot) || slot < 0 || slot > 2) { sendErr(400, "Bad slot"); return; }
  if (op == "set") {
    String ssid = server.arg("ssid"), pass = server.arg("pass");
    if (ssid.length() < 1 || ssid.length() > 32) { sendErr(400, "Network name must be 1 to 32 characters"); return; }
    if (pass.length() != 0 && (pass.length() < 8 || pass.length() > 64)) { sendErr(400, "Password must be 8 to 64 characters (or empty for an open network)"); return; }
    for (size_t k = 0; k < ssid.length(); k++) if ((uint8_t)ssid[k] < 32) { sendErr(400, "Bad characters in name"); return; }
    strncpy(wslot[slot].ssid, ssid.c_str(), 32); wslot[slot].ssid[32] = 0;
    strncpy(wslot[slot].pass, pass.c_str(), 64); wslot[slot].pass[64] = 0;
  } else if (op == "delete") memset(&wslot[slot], 0, sizeof(WifiSlot));
  else { sendErr(400, "Unknown operation"); return; }
  saveWifiSlots();
  if (!wifiUp) wifiForceReconnect();
  sendWifiInfo();
}
void sendChatInfo() {
  size_t len = 0;
  jbuf[0] = 0;
  uint32_t age = chatC.updatedAt ? (millis() - chatC.updatedAt) / 1000UL : 0;
  jappend(jbuf, sizeof(jbuf), len, "{\"status\":%u,\"unread\":%u,\"age\":%lu,\"held\":%u,\"user\":\"", (unsigned)chatStatus, (unsigned)chatC.totalUnread, UL(age), (unsigned)shieldHeld);
  jappendEsc(jbuf, sizeof(jbuf), len, chatUser);
  jappend(jbuf, sizeof(jbuf), len, "\",\"err\":\"");
  jappendEsc(jbuf, sizeof(jbuf), len, chatErr);
  jappend(jbuf, sizeof(jbuf), len, "\"}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", jbuf);
}
void handleChatLogin() {
  if (!postOk() || !pinOk()) return;
  if (chatLoginPending || chatStatus == CHAT_LOGIN) { sendErr(409, "Login already in progress"); return; }
  if (!wifiUp) { sendErr(400, "Wi-Fi is not connected"); return; }
  String u = server.arg("user"), p = server.arg("pass");
  u.trim(); u.toLowerCase();
  bool okName = (u.length() >= 3 && u.length() <= 24);
  for (size_t k = 0; okName && k < u.length(); k++) {
    char c = u[k];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) okName = false;
  }
  if (!okName) { sendErr(400, "Username: 3-24 letters, numbers or _"); return; }
  if (p.length() < 1 || p.length() > 72) { sendErr(400, "Password must be 1 to 72 characters"); return; }
  strcpy(chatLoginUser, u.c_str());
  strcpy(chatLoginPass, p.c_str());
  chatStatus = CHAT_LOGIN;
  chatErr[0] = 0;
  chatLoginPending = true;
  sendChatInfo();
}
void handleChatLogout() {
  if (!postOk() || !pinOk()) return;
  chatLogoutPending = true;
  chatStatus = CHAT_OUT;
  chatUser[0] = 0;
  uiDirty = true;
  sendChatInfo();
}
void handleSettings() {
  if (!postOk()) return;
  static const char* const names[24] = { "fm", "sb", "lb", "sl", "goal", "snd", "auto", "bri", "wg", "dim", "slp", "prv", "shd", "snz", "f24", "vol", "led", "ab", "thm", "inv", "bgr", "amb", "rta", "rtr" };
  static const uint8_t lo[24] = { 1, 1, 1, 2, 1, 0, 0, 1,   1,   0,  0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
  static const uint8_t hi[24] = { 120, 60, 90, 12, 24, 1, 1, 5, 150, 120, 60, 1, 1, 30, 1, 100, 1, 1, 9, 1, 1, 14, 1, 1 };
  Settings n = cfg;
  uint8_t* f[24] = { &n.focusMin, &n.shortMin, &n.longMin, &n.longEvery, &n.goal, &n.sound, &n.autoStart, &n.bright,
                     &n.weekGoal, &n.dimSec, &n.sleepMin, &n.privacy, &n.shield, &n.snoozeMin, &n.fmt24, &n.vol, &n.ledOn, &n.autoBright,
                     &n.theme, &n.dispInvert, &n.dispBgr, &n.ambMode, &n.rtAlert, &n.rtRgb };
  for (uint8_t i = 0; i < 24; i++) {
    if (!server.hasArg(names[i])) continue;
    long v;
    if (!parseLong(server.arg(names[i]).c_str(), v) || v < lo[i] || v > hi[i]) { sendErr(400, "Value out of range"); return; }
    *f[i] = (uint8_t)v;
  }
  cfg = n;
  wakeDisplay();
  settingsChanged();
  musicVolumeChanged();
  sendState();
}
void handleQuotes() {
  if (!postOk()) return;
  String op = server.arg("op");
  if (op == "add" || op == "edit") {
    String raw = server.arg("text");
    if (raw.length() == 0 || raw.length() > 400) { sendErr(400, "Text must be 1 to 110 characters"); return; }
    char tmp[128];
    sanitizeAscii(raw.c_str(), tmp, sizeof(tmp));
    size_t L = strlen(tmp);
    if (L == 0 || L > QUOTE_MAX) { sendErr(400, "Text must be 1 to 110 characters"); return; }
    if (op == "add") {
      if (quoteCount >= MAX_Q) { sendErr(400, "Quote limit reached"); return; }
      strcpy(quotes[quoteCount], tmp);
      quoteCount++;
    } else {
      long i;
      if (!parseLong(server.arg("i").c_str(), i) || i < 0 || i >= (long)quoteCount) { sendErr(400, "Bad index"); return; }
      strcpy(quotes[i], tmp);
    }
  } else if (op == "delete") {
    long i;
    if (!parseLong(server.arg("i").c_str(), i) || i < 0 || i >= (long)quoteCount) { sendErr(400, "Bad index"); return; }
    for (uint8_t k = (uint8_t)i; k + 1 < quoteCount; k++) memcpy(quotes[k], quotes[k + 1], QLEN);
    memset(quotes[quoteCount - 1], 0, QLEN);
    quoteCount--;
  } else { sendErr(400, "Unknown operation"); return; }
  if (quoteIdx >= quoteCount) quoteIdx = 0;
  saveQuotesNow();
  uiDirty = true;
  sendQuotes();
}
static bool pinHdrOk() {
  if (pinLockUntil && (int32_t)(millis() - pinLockUntil) < 0) return false;
  if (server.hasHeader("X-FocusOS") && server.hasHeader("X-FocusOS-Pin") && strcmp(server.header("X-FocusOS-Pin").c_str(), dashPin) == 0) { pinFails = 0; return true; }
  if (++pinFails >= 5) { pinFails = 0; pinLockUntil = millis() + 60000UL; if (!pinLockUntil) pinLockUntil = 1; }
  return false;
}
void sendDev() {
  static uint32_t lastBk = 0;
  if (!transferBusy && sdOk && millis() - lastBk > 15000UL) { lastBk = millis(); bookScan(); }
  char* qbuf = (char*)malloc(QBUF_SZ);
  if (!qbuf) { sendErr(503, "Low memory"); return; }
  size_t len = 0;
  qbuf[0] = 0;
  jappend(qbuf, QBUF_SZ, len, "{\"alarms\":[");
  bool f = true;
  for (uint8_t i = 0; i < 6; i++) {
    const Alarm& a = alarms[i];
    if (!a.used) continue;
    jappend(qbuf, QBUF_SZ, len, "%s{\"i\":%u,\"h\":%u,\"m\":%u,\"d\":%u,\"on\":%u,\"tone\":%u,\"l\":\"", f ? "" : ",", i, a.hour, a.minute, a.days, a.on, a.tone);
    jappendEsc(qbuf, QBUF_SZ, len, a.label);
    jappend(qbuf, QBUF_SZ, len, "\"}");
    f = false;
  }
  jappend(qbuf, QBUF_SZ, len, "],\"rems\":[");
  f = true;
  for (uint8_t i = 0; i < 10; i++) {
    const Reminder& r = rems[i];
    if (!r.used) continue;
    jappend(qbuf, QBUF_SZ, len, "%s{\"i\":%u,\"w\":%lu,\"done\":%u,\"t\":\"", f ? "" : ",", i, UL(r.when), r.done);
    jappendEsc(qbuf, QBUF_SZ, len, r.text);
    jappend(qbuf, QBUF_SZ, len, "\"}");
    f = false;
  }
  jappend(qbuf, QBUF_SZ, len, "],\"music\":[");
  for (uint8_t i = 0; i < mTrackN; i++) {
    jappend(qbuf, QBUF_SZ, len, "%s\"", i ? "," : "");
    jappendEsc(qbuf, QBUF_SZ, len, mTracks[i]);
    jappend(qbuf, QBUF_SZ, len, "\"");
  }
  jappend(qbuf, QBUF_SZ, len, "],\"books\":[");
  for (uint8_t i = 0; i < bN; i++) {
    jappend(qbuf, QBUF_SZ, len, "%s\"", i ? "," : "");
    jappendEsc(qbuf, QBUF_SZ, len, bNames[i]);
    jappend(qbuf, QBUF_SZ, len, "\"");
  }
  jappend(qbuf, QBUF_SZ, len, "],\"sd\":%d,\"musicOn\":%d}", sdOk ? 1 : 0, ENABLE_MUSIC);
  server.send(200, "application/json", qbuf);
  free(qbuf);
}
void handleAlarmPost() {
  if (!postOk()) return;
  long i = -1;
  parseLong(server.arg("i").c_str(), i);
  if (server.hasArg("del")) { if (i >= 0 && i < 6) { alarms[i].used = 0; alarmsSave(); } sendDev(); return; }
  long h, m, d, on, tone;
  if (!parseLong(server.arg("h").c_str(), h) || !parseLong(server.arg("m").c_str(), m) || !parseLong(server.arg("d").c_str(), d) ||
      !parseLong(server.arg("on").c_str(), on) || !parseLong(server.arg("tone").c_str(), tone) ||
      h < 0 || h > 23 || m < 0 || m > 59 || d < 0 || d > 127 || on < 0 || on > 1 || tone < 0 || tone > 2 || i >= 6) { sendErr(400, "Bad alarm values"); return; }
  if (i < 0) { i = freeAlarmSlot(); if (i < 0) { sendErr(409, "No free alarm slot"); return; } }
  Alarm a;
  memset(&a, 0, sizeof(a));
  a.used = 1; a.on = (uint8_t)on; a.hour = (uint8_t)h; a.minute = (uint8_t)m; a.days = (uint8_t)d; a.tone = (uint8_t)tone;
  sanitizeAscii(server.arg("l").c_str(), a.label, sizeof(a.label));
  alarms[i] = a;
  alarmsSave();
  uiDirty = true;
  sendDev();
}
void handleRemPost() {
  if (!postOk()) return;
  long i = -1;
  parseLong(server.arg("i").c_str(), i);
  if (server.hasArg("del")) { if (i >= 0 && i < 10) { rems[i].used = 0; remsSave(); } sendDev(); return; }
  long w;
  if (!parseLong(server.arg("w").c_str(), w) || w < 1700000000L || i >= 10) { sendErr(400, "Bad reminder time"); return; }
  if (i < 0) { i = freeRemSlot(); if (i < 0) { sendErr(409, "No free reminder slot"); return; } }
  Reminder r;
  memset(&r, 0, sizeof(r));
  r.used = 1; r.when = (uint32_t)w;
  sanitizeAscii(server.arg("t").c_str(), r.text, sizeof(r.text));
  if (!r.text[0]) strcpy(r.text, "Reminder");
  rems[i] = r;
  remsSave();
  uiDirty = true;
  sendDev();
}
#if ENABLE_MUSIC
static bool upName(const char* fn, const char* ext, char* nm) {
  const char* base = fn;
  for (const char* p = fn; *p; p++) if (*p == '/' || *p == '\\') base = p + 1;
  size_t bl = strlen(base), el = strlen(ext);
  if (bl <= el || strcasecmp(base + bl - el, ext) != 0) return false;
  size_t stem = bl - el, o = 0;
  if (stem > 28) stem = 28;
  for (size_t i = 0; i < stem; i++) {
    char c = base[i];
    bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
    nm[o++] = ok ? c : '_';
  }
  if (nm[0] == '.') nm[0] = '_';
  memcpy(nm + o, ext, el);
  nm[o + el] = 0;
  return true;
}

// A single staged transfer. No multipart callbacks or file-size-dependent RAM.
static File stagedFile;
static char stagedPath[76],finalPath[72],backupPath[76];
static uint32_t transferId,transferSize,received,lastPacket;
static bool isBookTransfer;
static uint8_t packet16[3072];
static void cancelTransfer(){
  if(stagedFile)stagedFile.close();
  if(transferBusy)SD.remove(stagedPath);
  transferBusy=false;
}
static void transferReply(){
  char response[96];
  snprintf(response,sizeof response,"{\"id\":%lu,\"offset\":%lu}",(unsigned long)transferId,(unsigned long)received);
  server.send(200,"application/json",response);
}
static void transferStart(){
  if(!postOk()||!pinOk())return;
  if(transferBusy){sendErr(409,"Upload busy. Retry in 30 seconds");return;}
  if(screen==SC_READER||screen==SC_MAP){sendErr(409,"Close Books reader and Maps first");return;}
  bool book=server.arg("kind")=="book";
  char name[40];
  long size=0;
  if(!parseLong(server.arg("size").c_str(),size)||size<=0||size>268435456||
    !upName(server.arg("name").c_str(),book?".bkp":".mp3",name)){sendErr(400,"Check file type and size (max 256 MiB)");return;}
  musicStop();
  if(!sdInit()){sendErr(503,"Check FAT32 microSD");return;}
  if(ESP.getFreeHeap()<30000||ESP.getMaxAllocHeap()<10000){sendErr(503,"Low RAM. Turn off Bluetooth");return;}
  snprintf(finalPath,sizeof finalPath,"%s/%s",book?"/books":SD_MUSIC_DIR,name);
  snprintf(stagedPath,sizeof stagedPath,"%s.tmp",finalPath);
  snprintf(backupPath,sizeof backupPath,"%s.bak",finalPath);
  if(SD.exists(backupPath)&&!SD.exists(finalPath)&&!SD.rename(backupPath,finalPath)){sendErr(500,"Restore .bak on SD");return;}
  stagedFile=SD.open(stagedPath,FILE_WRITE);
  if(!stagedFile){sendErr(500,"Cannot create SD file");return;}
  isBookTransfer=book; received=0;transferSize=size;transferId=esp_random()&0x7fffffff;
  lastPacket=millis();transferBusy=true;
  Serial.printf("Upload start %u bytes, heap %u\n",transferSize,ESP.getFreeHeap());
  transferReply();
}
static void transferWrite(){
  if(!postOk()||!pinOk())return;
  if(!transferBusy||server.arg("id")!=String(transferId)||server.arg("at")!=String(received)){
    sendErr(409,"Transfer expired or out of order");return;
  }
  String block=server.arg("plain");
  size_t n=0;
  if(!block.length()||block.length()>4096||
    mbedtls_base64_decode(packet16,sizeof packet16,&n,(const unsigned char*)block.c_str(),block.length())||
    !n||n!=min((uint32_t)sizeof packet16,transferSize-received)){
    cancelTransfer();sendErr(400,"Incomplete block");return;
  }
  if(stagedFile.write(packet16,n)!=n){cancelTransfer();sendErr(507,"SD write failed. Check free space");return;}
  received+=n;lastPacket=millis();
  if(received<transferSize){transferReply();return;}
  stagedFile.flush();stagedFile.close();
  File check=SD.open(stagedPath,FILE_READ);
  bool good=check&&check.size()==transferSize;
  if(check)check.close();
  if(!good){cancelTransfer();sendErr(507,"SD size mismatch");return;}
  bool old=SD.exists(finalPath);
  if(old&&((SD.exists(backupPath)&&!SD.remove(backupPath))||!SD.rename(finalPath,backupPath))){
    cancelTransfer();sendErr(500,"Cannot back up original");return;
  }
  if(!SD.rename(stagedPath,finalPath)){
    if(old)SD.rename(backupPath,finalPath);
    cancelTransfer();sendErr(500,"SD rename failed. Check .bak");return;
  }
  if(old)SD.remove(backupPath);
  transferBusy=false;
  if(isBookTransfer)bookScan();else musicScan();
  uiDirty=true;
  Serial.printf("Upload complete %u bytes\n",received);
  transferReply();
}
static void delFile(const char* dir, const char* ext, bool books) {
  if (!postOk() || !pinOk()) return;
  if(transferBusy){sendErr(409,"Upload busy");return;}
  String f = server.arg("f");
  if (f.indexOf('/') >= 0 || f.indexOf('\\') >= 0 || f.indexOf("..") >= 0 || f.length() < 5 || f.length() > 36 || !f.endsWith(ext)) { sendErr(400, "Bad name"); return; }
  if (!sdOk) { sendErr(409, "No SD card"); return; }
  musicStop();
  char path[72];
  snprintf(path, sizeof(path), "%s/%s", dir, f.c_str());
  SD.remove(path);
  if (books) bookScan(); else musicScan();
  sendDev();
}
void handleMusicDel() { delFile(SD_MUSIC_DIR, ".mp3", false); }
void handleBookDel()  { delFile("/books", ".bkp", true); }
#else
void musicUploadChunk() {}
void bookUploadChunk() {}
void uploadDone() { sendErr(400, "Disabled in this build"); }
void handleMusicDel() { sendErr(400, "Disabled in this build"); }
void handleBookDel() { sendErr(400, "Disabled in this build"); }
#endif


static void handleAppLocationGet() {
  if (!pinOk()) return;
  char out[220];
  snprintf(out, sizeof(out), "{\"name\":\"%.32s\",\"lat\":%.6f,\"lon\":%.6f,\"keySet\":%s,\"provider\":\"%s\"}",
           weatherLocation, weatherLat, weatherLon, weatherApiKey[0] ? "true" : "false",
           weatherApiKey[0] ? "openweather" : "open-meteo");
  server.send(200, "application/json", out);
}
static void handleRoutineGet() {
  if (server.hasArg("full")) {
    char* qbuf = (char*)malloc(QBUF_SZ);
    if (!qbuf) { sendErr(503, "Low memory"); return; }
    size_t len = 0; qbuf[0] = 0;
    jappend(qbuf, QBUF_SZ, len, "{\"days\":[");
    for (uint8_t d = 0; d < RT_DAYS; d++) {
      jappend(qbuf, QBUF_SZ, len, "%s[", d ? "," : "");
      for (uint8_t s = 0; s < RT_SLOTS; s++) {
        char sj[28], dt[40]; uint8_t kd = 0;
        rtGetSlot(d, s, sj, sizeof(sj), dt, sizeof(dt), &kd);
        jappend(qbuf, QBUF_SZ, len, "%s{\"s\":\"", s ? "," : "");
        jappendEsc(qbuf, QBUF_SZ, len, sj);
        jappend(qbuf, QBUF_SZ, len, "\",\"d\":\"");
        jappendEsc(qbuf, QBUF_SZ, len, dt);
        jappend(qbuf, QBUF_SZ, len, "\",\"k\":%u}", (unsigned)kd);
      }
      jappend(qbuf, QBUF_SZ, len, "]");
    }
    jappend(qbuf, QBUF_SZ, len, "]}");
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", qbuf);
    free(qbuf);
    return;
  }
  uint8_t dIdx = timeValid ? rtDayFromWday(tmNow.tm_wday) : 0;
  bool isAct = false;
  uint8_t sIdx = timeValid ? rtActiveSlot(tmNow, &isAct) : 0;
  int dLeft = timeValid ? rtDaysUntilExam(tmNow) : -1;
  int wk = timeValid ? rtCurrentWeekIndex(tmNow) : 0;
  char rSubj[28], rDet[40]; uint8_t rKind = 0;
  rtGetSlot(dIdx, sIdx, rSubj, sizeof(rSubj), rDet, sizeof(rDet), &rKind);
  char out[260];
  snprintf(out, sizeof(out),
    "{\"day\":\"%s\",\"week\":%d,\"daysLeft\":%d,\"active\":%s,\"slot\":\"%s\",\"subject\":\"%s\",\"detail\":\"%s\",\"kind\":%u,\"doneMask\":%u}",
    RT_DAY_FULL[dIdx], wk + 1, dLeft, isAct ? "true" : "false",
    RT_WINDOWS[sIdx].label, rSubj, rDet, (unsigned)rKind, (unsigned)rtDoneMask[dIdx]);
  server.send(200, "application/json", out);
}
static void handleRoutinePost() {
  if (!postOk() || !pinOk()) return;
  String op = server.arg("op");
  if (op == "resetall") {
    for (uint8_t d = 0; d < RT_DAYS; d++) {
      for (uint8_t s = 0; s < RT_SLOTS; s++) {
        char key[8]; snprintf(key, sizeof(key), "ro%u_%u", (unsigned)d, (unsigned)s);
        prefs.remove(key);
      }
    }
    uiDirty = true;
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }
  long d = -1, s = -1, k = 0;
  if (!parseLong(server.arg("d").c_str(), d) || !parseLong(server.arg("s").c_str(), s) || d < 0 || d >= RT_DAYS || s < 0 || s >= RT_SLOTS) {
    sendErr(400, "Bad day/slot index"); return;
  }
  char key[8]; snprintf(key, sizeof(key), "ro%ld_%ld", d, s);
  if (op == "reset") {
    prefs.remove(key);
    uiDirty = true;
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }
  if (!parseLong(server.arg("k").c_str(), k) || k < 0 || k > 5) k = 0;
  char sj[24], dt[36];
  sanitizeAscii(server.arg("subj").c_str(), sj, sizeof(sj));
  sanitizeAscii(server.arg("det").c_str(), dt, sizeof(dt));
  for (char* p = sj; *p; p++) if (*p == '|') *p = '/';
  for (char* p = dt; *p; p++) if (*p == '|') *p = '/';
  if (!sj[0]) { sendErr(400, "Subject required"); return; }
  char val[68];
  snprintf(val, sizeof(val), "%s|%s|%ld", sj, dt, k);
  prefs.putString(key, val);
  uiDirty = true;
  server.send(200, "application/json", "{\"ok\":true}");
}
static void handleAppLocationPost() {
  if (!postOk() || !pinOk()) return;
  String name = server.arg("name"), key = server.arg("key");
  double lat = server.arg("lat").toDouble(), lon = server.arg("lon").toDouble();
  if (name.length() < 1 || name.length() > 32 || lat < -90.0 || lat > 90.0 || lon < -180.0 || lon > 180.0 || (lat == 0.0 && lon == 0.0)) {
    sendErr(400, "Enter a location name and valid non-zero latitude/longitude"); return;
  }
  if (key.length() > 64 || (key.length() > 0 && key.length() < 16)) { sendErr(400, "OpenWeather API key must be 16-64 characters"); return; }
  strncpy(weatherLocation, name.c_str(), sizeof(weatherLocation)-1); weatherLocation[sizeof(weatherLocation)-1] = 0;
  if (key.length()) { strncpy(weatherApiKey, key.c_str(), sizeof(weatherApiKey)-1); weatherApiKey[sizeof(weatherApiKey)-1] = 0; prefs.putString("owkey", weatherApiKey); }
  weatherLat = lat; weatherLon = lon; locationConfigured = true;
  mapLat = lat; mapLon = lon; mapZoom = 15;
  prefs.putString("locname", weatherLocation); prefs.putDouble("loclat", lat); prefs.putDouble("loclon", lon);
  prefs.putDouble("maplat", mapLat); prefs.putDouble("maplon", mapLon); prefs.putUChar("mapzoom", mapZoom);
  weatherData.valid = false; weatherLastFetchMs = 0;
  server.send(200, "application/json", "{\"ok\":true}");
}

void setupWeb() {
  static const char* hdrs[] = { "X-FocusOS", "X-FocusOS-Pin" };
  server.collectHeaders(hdrs, 2);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/stats", HTTP_GET, sendStats);
  server.on("/api/quotes", HTTP_GET, sendQuotes);
  server.on("/api/todos", HTTP_GET, sendTodos);
  server.on("/api/chat", HTTP_GET, sendChatInfo);
  server.on("/api/wifi", HTTP_GET, handleWifiGet);
  server.on("/api/location", HTTP_GET, handleAppLocationGet);
  server.on("/api/routine", HTTP_GET, handleRoutineGet);
  server.on("/api/routine", HTTP_POST, handleRoutinePost);
  server.on("/api/timer", HTTP_POST, handleTimer);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/quotes", HTTP_POST, handleQuotes);
  server.on("/api/todos", HTTP_POST, handleTodos);
  server.on("/api/wifi", HTTP_POST, handleWifiPost);
  server.on("/api/location", HTTP_POST, handleAppLocationPost);
  server.on("/api/chat/login", HTTP_POST, handleChatLogin);
  server.on("/api/chat/logout", HTTP_POST, handleChatLogout);
  server.on("/api/dev", HTTP_GET, sendDev);
  server.on("/api/alarm", HTTP_POST, handleAlarmPost);
  server.on("/api/rem", HTTP_POST, handleRemPost);
  server.on("/api/music/del", HTTP_POST, handleMusicDel);
#if ENABLE_MUSIC
  server.on("/api/transfer/start", HTTP_POST, transferStart);
  server.on("/api/transfer/write", HTTP_POST, transferWrite);
#endif
  server.on("/api/book/del", HTTP_POST, handleBookDel);

  server.onNotFound([]() { sendErr(404, "Not found"); });
}

void serialTick() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == 'f') {
      if (rstate == RS_RUNNING) { endMs = millis() + 5000UL; lastTickMs = millis(); } else remMs = 5000UL;
      Serial.println("Fast-forward: 5 s left");
    } else if (c == 'd') {
      if (timeValid) { st.dayKey = todayKey() - 1; Serial.println("Simulated midnight"); } else Serial.println("Time not synced yet");
    } else if (c == 'i') {
      Serial.printf("phase=%u state=%u rem=%lus sessions=%u focus=%lus life=%lus\n",
        (unsigned)phase, (unsigned)rstate, UL((timerRemainingMs() + 999UL) / 1000UL), (unsigned)st.sessions, UL(st.focusSec), UL(st.lifeFocusSec));
    }
  }
}

void setup() {
  Serial.begin(115200); Serial.printf("FocusDroid reset reason %d\n",int(esp_reset_reason()));
  delay(100);
  Serial.println("\nFocusDroid " FOCUSOS_VERSION " booting");
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_LED_R, OUTPUT); pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_B, OUTPUT);
  ledSet(false, false, false);
  analogReadResolution(12);
  pinMode(PIN_LDR, INPUT);
  lcd.init();
  for (int r = 0; r < 4; r++) { lcd.setRotation((CYD_ROTATION + r) & 3); if (lcd.width() == 320) break; }
  lcd.setBrightness(200);
  lcd.fillScreen(C_BG);
  if (!cyberPet.begin(&lcd, 160, 111, 2)) Serial.println("Cyber Pet disabled: sprite canvas allocation failed");  // one 48x48 RGB565 canvas (~4.6 KB SRAM)
  touchInit();
  buzzInit();
  loadAll();
  applyTheme(cfg.theme);
  lcd.setDisplayFlags(cfg.dispInvert != 0, cfg.dispBgr != 0);
  drawBootLogo();
  const uint32_t splashStart=millis();
  if(sdInit()){musicScan();bookScan();}
  loadExtras();
  touchLoadCal();
  configTime(GMT_OFFSET_SEC, 0, NTP_SERVER_1, NTP_SERVER_2);
  applyBrightness();
  setupWeb();
  chatStartTask();
  while(millis()-splashStart<2100UL)delay(10);
  if (cfg.pinOn && pinHash) locked = true;
  lastInputMs = millis();
  lastPersistMs = millis();
  BUZZ(PAT_TAP);
  if (!tcal.valid) calStart();
  else if (locked) padStart(0);
  else goHome();
}

void loop() {
  uiTouchTick();
  timerTick();
  clockTick();
  rtCheckDayRoll();
  wifiTick();
#if ENABLE_MUSIC
  if(transferBusy && millis()-lastPacket>30000UL)cancelTransfer();
#endif
  if (serverStarted) server.handleClient();
  buzzTick();
  chatAlertTick();
  alarmTick();
  powerTick();
  persistTick();
  autoHomeTick();
  ambientTick();
  routineAlertTick();
  ledTick();
  bootButtonTick();
  musicTick();
  serialTick();
  uiTick();
  if (screen == SC_CYBERPET && !displayAsleep) cyberPet.update();
  delay(1);
}
SET_LOOP_TASK_STACK_SIZE(20480);
