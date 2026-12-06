// Filament Care C3 v1.2.0 - secadora de filamento com controle adaptativo e painel web
// Arquivos da pasta: SECADORA.ino (este), adaptive.h (controle adaptativo), ui.h (painel web)
#include <esp_system.h>
#include <stdarg.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_BME280.h>
#include "adaptive.h"
#include "ui.h"

#define FW_VERSION   "1.2.0"
#define ONE_WIRE_BUS 3
#define PIN_HEATER   2
#define PIN_FAN      7
#define PIN_LED      8          // LED azul da placa (ativo em LOW)

// OLED 0.42" 72x40
U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 6, 5);

Adafruit_BME280 bme;
WebServer server(80);
Preferences prefs;      // namespace "wifi"
Preferences pai;        // namespace "ai"

// Perfil = ate 6 etapas (temperatura, minutos, umidade opcional para encerrar a etapa antes) + minutos de resfriamento
struct EtapaP { uint8_t temp; uint16_t dur; uint8_t hum; };
struct Perfil { char nome[14]; uint16_t cool; uint8_t n; EtapaP st[6]; };

#define PERF_MAX 11          // indice 0 = "Parado" (reservado) + ate 10 perfis
Perfil perfis[PERF_MAX];
int nPerfis = 1;

void perfisPadrao() {
  static const Perfil padrao[] = {
    {"PLA",   15, 1, {{50, 240, 0}}},
    {"PETG",  20, 1, {{65, 360, 0}}},
    {"ASA",   25, 1, {{80, 360, 0}}},
    {"ABS",   25, 1, {{80, 360, 0}}},
    {"TPU",   15, 1, {{50, 240, 0}}},
    {"Nylon", 20, 1, {{70, 480, 0}}}
  };
  memset(perfis, 0, sizeof(perfis));
  strlcpy(perfis[0].nome, "Parado", sizeof(perfis[0].nome));
  nPerfis = 1;
  for (unsigned i = 0; i < sizeof(padrao) / sizeof(padrao[0]); i++) perfis[nPerfis++] = padrao[i];
}

int perfilAtual = 0;
float setpointAtual = 0.0;

float t1 = 0, t2 = 0, umid = 0, tHum = 0;
String statusWifiMsg = "Sem rede";
bool oledOk = false;
int humSrc = 0;                 // 0 = sem sensor, 1 = BME280, 2 = AHT20
bool humOk = false;
unsigned long ultimoHumOk = 0;
int dsCount = 0;
volatile int ultimoMotivo = 0;
unsigned long ultimaBuscaDs = 0;
unsigned long ultimoT1Ok = 0, ultimoT2Ok = 0;
bool falhaSensor = false;
unsigned long ultimoIpSerial = 0, ultimaTentativaWifi = 0;
const char* resetMotivo = "?";

// ---- controle adaptativo ----
fc::ThermalModel model;
fc::Controller ctl;
fc::Cycle cyc;
fc::HumTrend htr;
fc::Pid pid;
fc::AutoTune tune;
bool aiOn = true;
float uCmd = 0;                 // potencia pedida ao aquecedor (0..1)
int fanPct = 0;
bool cutAtivo = false;
uint16_t ciclosAprendidos = 0;
float ambSalvo = 25.0f;

// ---- historico do grafico (1 ponto a cada 40 s = 8 h) ----
#define HN 720
int16_t hT[HN], hS[HN], hH[HN];
int hCount = 0, hHead = 0;

// ---- eventos / notificacoes ----
struct Evento { uint32_t sec; uint8_t lvl; char msg[64]; };
Evento evs[10];
int evCount = 0, evHead = 0;

// ---- avisos no celular (CallMeBot / Telegram / ntfy) ----
char waPhone[40] = "", waKey[72] = "";
uint8_t waMode = 0;            // 0 = desligado, 1 = CallMeBot, 2 = Telegram, 3 = ntfy
char waMsg[200];
volatile bool waPending = false;


bool parseIP(const String &str, IPAddress &ipOut) {
  String s = str;
  s.trim();
  if (s.length() == 0) return false;
  return ipOut.fromString(s);
}

void reportarStatusSerial() {
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WIFI_OK_IP:" + WiFi.localIP().toString());
  } else {
    Serial.println("WIFI_DESCONECTADO");
  }
}

void conectarWifiSalvo() {
  prefs.begin("wifi", true);
  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");
  String ipStr = prefs.getString("ip", "");
  String gwStr = prefs.getString("gw", "");
  String snStr = prefs.getString("sn", "255.255.255.0");
  String dnsStr = prefs.getString("dns", "8.8.8.8");
  prefs.end();
  digitalWrite(PIN_HEATER, LOW);   // enquanto conecta (pode demorar) o aquecedor fica desligado
  uCmd = 0;

  if (ssid.length() == 0) {
    statusWifiMsg = "Sem SSID";
    Serial.println("WIFI_SEM_CONFIG");
    WiFi.mode(WIFI_STA);   // liga a pilha de rede; sem isso server.begin() derruba a placa (PANIC)
    return;
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  IPAddress localIP, gateway, subnet, dns;
  if (parseIP(ipStr, localIP)) {
    if (!parseIP(gwStr, gateway)) gateway = IPAddress(localIP[0], localIP[1], localIP[2], 1);
    if (!parseIP(snStr, subnet))  subnet  = IPAddress(255, 255, 255, 0);
    if (!parseIP(dnsStr, dns))    dns     = IPAddress(8, 8, 8, 8);
    WiFi.config(localIP, gateway, subnet, dns);
  } else {
    WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
  }

  WiFi.setTxPower(WIFI_POWER_8_5dBm);   // placas ESP32-C3 mini costumam falhar em potência máxima
  ultimoMotivo = 0;
  Serial.printf("Conectando em '%s' (%d caracteres de senha, IP %s)\n", ssid.c_str(), (int)pass.length(), ipStr.length() ? ipStr.c_str() : "automatico");
  WiFi.begin(ssid.c_str(), pass.c_str());
  statusWifiMsg = "Conectando...";
  Serial.println("Tentando conectar WiFi...");

  int tentativas = 0;
  while (WiFi.status() != WL_CONNECTED && tentativas < 30) {
    // Pisca o LED enquanto procura Wi-Fi
    digitalWrite(PIN_LED, LOW);    // acende
    delay(200);
    digitalWrite(PIN_LED, HIGH);   // apaga
    delay(300);
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    statusWifiMsg = WiFi.localIP().toString();
    Serial.println("WIFI_OK_IP:" + statusWifiMsg);
  } else {
    statusWifiMsg = "Falha Wi-Fi";
    Serial.println("WIFI_MOTIVO:" + String(ultimoMotivo) + " status:" + String((int)WiFi.status()));
    Serial.println("WIFI_FALHA");
  }
}

// ===== 1-Wire próprio (sem OneWire/DallasTemperature) =====
int owPin = ONE_WIRE_BUS;
uint8_t owRom[2][8];
uint8_t owSearchRom[8];
uint8_t owLastDiscrepancy = 0;
bool owLastDevice = false;
bool owConvStarted = false;
unsigned long owConvStart = 0;
portMUX_TYPE owMux = portMUX_INITIALIZER_UNLOCKED;

void owInitPin() {
  pinMode(owPin, OUTPUT_OPEN_DRAIN | PULLUP);   // dreno aberto + pull-up interno de reforço
  digitalWrite(owPin, HIGH);
}

bool owReset() {
  digitalWrite(owPin, HIGH);
  uint32_t t0 = micros();
  while (digitalRead(owPin) == LOW) {
    if (micros() - t0 > 300) return false;       // linha presa em baixo (curto)
  }
  digitalWrite(owPin, LOW);
  delayMicroseconds(480);
  digitalWrite(owPin, HIGH);
  delayMicroseconds(70);
  bool presente = (digitalRead(owPin) == LOW);   // o sensor puxa a linha para baixo
  delayMicroseconds(410);
  return presente;
}

void owWriteBit(uint8_t b) {
  portENTER_CRITICAL(&owMux);
  digitalWrite(owPin, LOW);
  if (b) { delayMicroseconds(6);  digitalWrite(owPin, HIGH); delayMicroseconds(64); }
  else   { delayMicroseconds(60); digitalWrite(owPin, HIGH); delayMicroseconds(10); }
  portEXIT_CRITICAL(&owMux);
}

uint8_t owReadBit() {
  portENTER_CRITICAL(&owMux);
  digitalWrite(owPin, LOW);
  delayMicroseconds(2);
  digitalWrite(owPin, HIGH);
  delayMicroseconds(8);
  uint8_t r = digitalRead(owPin) ? 1 : 0;
  delayMicroseconds(55);
  portEXIT_CRITICAL(&owMux);
  return r;
}

void owWriteByte(uint8_t v) { for (uint8_t i = 0; i < 8; i++) { owWriteBit(v & 1); v >>= 1; } }
uint8_t owReadByte() { uint8_t v = 0; for (uint8_t i = 0; i < 8; i++) v |= (owReadBit() << i); return v; }

uint8_t owCrc8(const uint8_t* d, uint8_t len) {
  uint8_t crc = 0;
  while (len--) {
    uint8_t in = *d++;
    for (uint8_t i = 8; i; i--) {
      uint8_t mix = (crc ^ in) & 1;
      crc >>= 1;
      if (mix) crc ^= 0x8C;
      in >>= 1;
    }
  }
  return crc;
}

// Busca de ROM padrão (Maxim AN187)
bool owSearchNext(uint8_t* out) {
  int idBitNumber = 1, lastZero = 0, romByteNumber = 0;
  uint8_t romByteMask = 1, idBit, cmpIdBit, dir;
  bool found = false;
  if (!owLastDevice) {
    if (!owReset()) { owLastDiscrepancy = 0; owLastDevice = false; return false; }
    owWriteByte(0xF0);
    do {
      idBit = owReadBit();
      cmpIdBit = owReadBit();
      if (idBit && cmpIdBit) break;               // nenhum dispositivo respondeu
      if (idBit != cmpIdBit) {
        dir = idBit;
      } else {
        if (idBitNumber < owLastDiscrepancy) dir = ((owSearchRom[romByteNumber] & romByteMask) > 0);
        else dir = (idBitNumber == owLastDiscrepancy);
        if (!dir) lastZero = idBitNumber;
      }
      if (dir) owSearchRom[romByteNumber] |= romByteMask;
      else owSearchRom[romByteNumber] &= ~romByteMask;
      owWriteBit(dir);
      idBitNumber++;
      romByteMask <<= 1;
      if (romByteMask == 0) { romByteNumber++; romByteMask = 1; }
    } while (romByteNumber < 8);
    if (!(idBitNumber < 65)) {
      owLastDiscrepancy = lastZero;
      if (owLastDiscrepancy == 0) owLastDevice = true;
      found = true;
    }
  }
  if (!found || !owSearchRom[0]) {
    owLastDiscrepancy = 0; owLastDevice = false; found = false;
  } else {
    memcpy(out, owSearchRom, 8);
  }
  return found;
}

int owScan() {
  int n = 0;
  owLastDiscrepancy = 0; owLastDevice = false;
  memset(owSearchRom, 0, 8);
  uint8_t rom[8];
  while (n < 2 && owSearchNext(rom)) {
    if (owCrc8(rom, 7) == rom[7] && rom[0] == 0x28) memcpy(owRom[n++], rom, 8);   // 0x28 = DS18B20
  }
  return n;
}

void owStartConversion() {
  if (!owReset()) return;
  owWriteByte(0xCC);   // SKIP ROM
  owWriteByte(0x44);   // CONVERT T
}

bool owReadTemp(const uint8_t* rom, float& t) {
  if (!owReset()) return false;
  owWriteByte(0x55);   // MATCH ROM
  for (int i = 0; i < 8; i++) owWriteByte(rom[i]);
  owWriteByte(0xBE);   // READ SCRATCHPAD
  uint8_t sp[9];
  for (int i = 0; i < 9; i++) sp[i] = owReadByte();
  if (owCrc8(sp, 8) != sp[8]) return false;
  int16_t raw = (int16_t)((sp[1] << 8) | sp[0]);
  t = raw / 16.0f;
  return true;
}


// ===== eventos, WhatsApp, persistencia =====
String urlEnc(const char* s) {
  String o; char b[4];
  for (; *s; s++) {
    uint8_t c = (uint8_t)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
    else { snprintf(b, sizeof(b), "%%%02X", c); o += b; }
  }
  return o;
}

bool waConfigurado() {
  if (waMode == 3) return waPhone[0] != 0;
  return (waMode == 1 || waMode == 2) && waPhone[0] && waKey[0];
}

void waEnviar(const char* msg) {
  if (!waConfigurado() || waPending) return;
  snprintf(waMsg, sizeof(waMsg), "Filament Care: %s", msg);
  waPending = true;
}

void waTask(void*) {
  for (;;) {
    if (waPending) {
      if (WiFi.status() == WL_CONNECTED) {
        WiFiClientSecure cli;
        cli.setInsecure();
        HTTPClient http;
        String url; bool post = false;
        if (waMode == 1) url = "https://api.callmebot.com/whatsapp.php?phone=" + urlEnc(waPhone) + "&text=" + urlEnc(waMsg) + "&apikey=" + urlEnc(waKey);
        else if (waMode == 2) url = String("https://api.telegram.org/bot") + waKey + "/sendMessage?chat_id=" + urlEnc(waPhone) + "&text=" + urlEnc(waMsg);
        else if (waMode == 3) { url = String("https://ntfy.sh/") + waPhone; post = true; }
        http.setTimeout(8000);
        if (url.length() && http.begin(cli, url)) {
          int c;
          if (post) { http.addHeader("Content-Type", "text/plain; charset=utf-8"); c = http.POST(String(waMsg)); }
          else c = http.GET();
          Serial.printf("AVISO http %d\n", c);
          http.end();
        }
      }
      waPending = false;
    }
    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}

void addEv(int lvl, bool wa, const char* fmt, ...) {
  Evento& e = evs[evHead];
  va_list ap; va_start(ap, fmt);
  vsnprintf(e.msg, sizeof(e.msg), fmt, ap);
  va_end(ap);
  for (char* p = e.msg; *p; p++) if (*p == '"' || *p == '\\') *p = '\'';
  e.sec = millis() / 1000UL; e.lvl = lvl;
  evHead = (evHead + 1) % 10;
  if (evCount < 10) evCount++;
  Serial.printf("EV%d: %s\n", lvl, e.msg);
  if (wa) waEnviar(e.msg);
}

void salvarPerfis() {
  pai.begin("prof", false);
  pai.putUChar("n", nPerfis);
  pai.putBytes("tab", &perfis[1], (nPerfis - 1) * sizeof(Perfil));
  pai.end();
}

void carregarPerfis() {
  perfisPadrao();
  pai.begin("prof", true);
  int n = pai.getUChar("n", 0);
  if (n >= 2 && n <= PERF_MAX) {
    Perfil tmp[PERF_MAX];
    size_t lido = pai.getBytes("tab", tmp, (n - 1) * sizeof(Perfil));
    if (lido == (size_t)(n - 1) * sizeof(Perfil)) {
      bool ok = true;
      for (int i = 0; i < n - 1; i++) {
        tmp[i].nome[sizeof(tmp[i].nome) - 1] = 0;
        if (tmp[i].n < 1 || tmp[i].n > 6) ok = false;
      }
      if (ok) { for (int i = 0; i < n - 1; i++) perfis[1 + i] = tmp[i]; nPerfis = n; }
    }
  }
  pai.end();
}

struct LogE { uint8_t perfil, motivo; uint16_t min; int16_t tmax10; };

void salvarModelo() {
  pai.begin("ai", false);
  pai.putFloat("th1", model.th1); pai.putFloat("th2", model.th2);
  pai.putUShort("nH", model.nHeat); pai.putUShort("nC", model.nCool); pai.putUShort("nS", model.nSteady);
  pai.putFloat("kp", pid.kp); pai.putFloat("ki", pid.ki); pai.putFloat("kd", pid.kd);
  pai.putUShort("cyc", ciclosAprendidos); pai.putFloat("amb", ambSalvo); pai.putBool("on", aiOn);
  pai.end();
}

void carregarPrefs() {
  pai.begin("ai", true);
  float a = pai.getFloat("th1", 0), b = pai.getFloat("th2", 0);
  if (a > 0.001f && a < 0.2f && b > 0.01f && b < 5.0f) {
    model.th1 = a; model.th2 = b;
    model.nHeat = pai.getUShort("nH", 0); model.nCool = pai.getUShort("nC", 0); model.nSteady = pai.getUShort("nS", 0);
  }
  pid.kp = pai.getFloat("kp", pid.kp); pid.ki = pai.getFloat("ki", pid.ki); pid.kd = pai.getFloat("kd", pid.kd);
  ciclosAprendidos = pai.getUShort("cyc", 0);
  ambSalvo = pai.getFloat("amb", 25.0f);
  aiOn = pai.getBool("on", true);
  pai.end();
  pai.begin("wa", true);
  String p = pai.getString("phone", ""), k = pai.getString("key", "");
  uint8_t md = pai.getUChar("mode", p.length() ? 1 : 0);
  pai.end();
  waMode = md;
  strlcpy(waPhone, p.c_str(), sizeof(waPhone));
  strlcpy(waKey, k.c_str(), sizeof(waKey));
}

void registrarCiclo(uint8_t motivo) {
  LogE l[8];
  pai.begin("hist", false);
  size_t n = pai.getBytes("log", l, sizeof(l));
  int cnt = n / sizeof(LogE);
  for (int i = (cnt < 8 ? cnt : 7); i > 0; i--) l[i] = l[i - 1];
  l[0].perfil = perfilAtual; l[0].motivo = motivo; l[0].min = (uint16_t)(cyc.totalSec / 60.0f); l[0].tmax10 = (int16_t)(cyc.tMax * 10);
  if (cnt < 8) cnt++;
  pai.putBytes("log", l, cnt * sizeof(LogE));
  pai.end();
}

// ===== sensores de umidade: BME280 (Adafruit) ou AHT20 (driver proprio) =====
unsigned long ahtTrig = 0; bool ahtPend = false;

bool ahtInit() {
  delay(40);
  Wire.beginTransmission(0x38); Wire.write(0xBE); Wire.write(0x08); Wire.write(0x00);
  bool ok = (Wire.endTransmission() == 0);
  delay(20);
  return ok;
}

void detectarUmidade() {
  if (bme.begin(0x76) || bme.begin(0x77)) { humSrc = 1; ultimoHumOk = millis(); addEv(1, false, "Sensor de umidade BME280 detectado"); return; }
  Wire.beginTransmission(0x38);
  if (Wire.endTransmission() == 0 && ahtInit()) { humSrc = 2; ahtPend = false; ultimoHumOk = millis(); addEv(1, false, "Sensor de umidade AHT20 detectado"); }
}

void lerUmidade() {
  unsigned long ag = millis();
  if (humSrc == 1) {
    float h = bme.readHumidity(), t = bme.readTemperature();
    if (!isnan(h) && !isnan(t) && h >= 0 && h <= 100) { umid = h; tHum = t; ultimoHumOk = ag; }
  } else if (humSrc == 2) {
    if (!ahtPend) {
      Wire.beginTransmission(0x38); Wire.write(0xAC); Wire.write(0x33); Wire.write(0x00);
      if (Wire.endTransmission() == 0) { ahtPend = true; ahtTrig = ag; }
    } else if (ag - ahtTrig >= 90) {
      ahtPend = false;
      if (Wire.requestFrom(0x38, 7) == 7) {
        uint8_t d[7];
        for (int i = 0; i < 7; i++) d[i] = Wire.read();
        if (!(d[0] & 0x80)) {
          uint32_t rh = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
          uint32_t rt = ((uint32_t)(d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];
          float h = rh * 100.0f / 1048576.0f, t = rt * 200.0f / 1048576.0f - 50.0f;
          if (h >= 0 && h <= 100 && t > -40 && t < 120) { umid = h; tHum = t; ultimoHumOk = ag; }
        }
      }
    }
  }
  humOk = (humSrc != 0) && (ag - ultimoHumOk < 15000UL);
  if (humSrc != 0 && ag - ultimoHumOk > 60000UL) { humSrc = 0; humOk = false; addEv(2, false, "Sensor de umidade parou de responder"); }
}

void lerSensores() {
  unsigned long agora = millis();
  static unsigned long ultimaBuscaUmid = 0;
  if (humSrc == 0) {
    if (agora - ultimaBuscaUmid > 10000UL) { ultimaBuscaUmid = agora; detectarUmidade(); }
  } else lerUmidade();
  if (dsCount == 0) {
    // sem sensor: tenta achar de novo a cada 5 s
    if (agora - ultimaBuscaDs > 5000UL) { ultimaBuscaDs = agora; owInitPin(); dsCount = owScan(); }
    falhaSensor = true;
    return;
  }
  if (!owConvStarted) { owStartConversion(); owConvStarted = true; owConvStart = agora; return; }
  if (agora - owConvStart < 800UL) return;       // 12 bits = ~750 ms de conversão
  owConvStarted = false;
  float v;
  if (owReadTemp(owRom[0], v) && v > -50 && v < 125 && v != 85.0f) { t1 = v; ultimoT1Ok = agora; }
  if (dsCount > 1 && owReadTemp(owRom[1], v) && v > -50 && v < 125 && v != 85.0f) { t2 = v; ultimoT2Ok = agora; }
  // sem leitura válida dos dois por 10 s = falha (o aquecedor é cortado)
  falhaSensor = (agora - ultimoT1Ok > 10000UL) || (agora - ultimoT2Ok > 10000UL);
  if (agora - ultimoT1Ok > 15000UL) dsCount = 0;   // perdeu os sensores: volta a procurar
}

// ===== ciclo e controle =====
float tRefAmbiente() { return cyc.ph != fc::PH_IDLE ? cyc.tRef : ambSalvo; }

bool iniciarCiclo(int id, const char** erro) {
  if (id < 1 || id >= nPerfis) { *erro = "Perfil inválido"; return false; }
  if (falhaSensor || dsCount < 2) { *erro = "Sensores com falha: não é seguro aquecer"; return false; }
  Perfil& p = perfis[id];
  perfilAtual = id;
  float ref = t1;
  if (t1 > 35.0f) ref = ambSalvo;            // camara ainda quente: usa o ambiente guardado
  else if (fabsf(ref - ambSalvo) > 1.0f) { ambSalvo = ref; salvarModelo(); }
  fc::CycleCfg cfg{};
  cfg.n = p.n; cfg.coolMin = p.cool;
  for (int i = 0; i < p.n; i++) cfg.st[i] = {(float)p.st[i].temp, (int)p.st[i].dur, (float)p.st[i].hum};
  cyc.start(cfg, ref);
  cyc.autoHum = aiOn;                 // decisao automatica por umidade so com a IA ligada
  cyc.tMax = t1;
  model.have = false; ctl.reset(); pid.reset(); tune.abort(); htr.clear();
  hCount = 0; hHead = 0;
  addEv(1, false, "Ciclo iniciado: %s (%d etapa%s)", p.nome, p.n, p.n > 1 ? "s" : "");
  return true;
}

void pararCiclo() {
  if (cyc.running()) {
    if (cyc.totalSec > 300) registrarCiclo(fc::END_STOPPED);
    addEv(0, false, "Secagem parada manualmente");
  }
  cyc.stop();
  perfilAtual = 0;
  uCmd = 0; ctl.reset(); pid.reset(); tune.abort();
  salvarModelo();
}

void aplicarAquecedor() {   // proporcional ao tempo (janela de 2 s): serve para SSR DC e AC
  static unsigned long w = 0;
  unsigned long m = millis();
  if (m - w >= 2000UL) w = m;
  bool on = !cutAtivo && !falhaSensor && uCmd >= 0.03f && (m - w) < (unsigned long)(uCmd * 2000.0f);
  digitalWrite(PIN_HEATER, on ? HIGH : LOW);
}

bool tuneFalhou = false;
float calRef = 25;
float rhHist[11]; int rhN = 0;
float tTrend = 0;

void controleTick() {
  using namespace fc;
  unsigned long m = millis();
  static unsigned long ult = 0;
  float dt = ult ? (m - ult) / 1000.0f : 1.5f;
  ult = m;
  if (dt > 10) dt = 10;

  // --- segurança (sempre) ---
  bool corte = (t1 > 92.0f || t2 > 105.0f);
  if (corte && !cutAtivo) addEv(3, true, "Corte de segurança: temperatura alta (%.0f/%.0f°C)", t1, t2);
  cutAtivo = corte;
  static bool falhaAnt = false;
  if (falhaSensor && !falhaAnt) addEv(3, cyc.running(), "Falha em sensor de temperatura: aquecedor desligado");
  if (!falhaSensor && falhaAnt) addEv(1, false, "Sensores de temperatura normalizados");
  falhaAnt = falhaSensor;

  // --- relógio do ciclo ---
  float slope = htr.slope(30);
  if (cyc.running() && !falhaSensor) {
    Phase antes = cyc.ph; float extraAntes = cyc.holdExtra; bool stallAntes = cyc.stall; int etapaAntes = cyc.step;
    cyc.tick(dt, t1, humOk, umid, slope);
    if (cyc.step != etapaAntes) addEv(0, false, "Etapa %d concluída (%s). Etapa %d/%d: alvo %.0f°C", etapaAntes + 1, cyc.lastByHum ? "umidade atingida" : "tempo", cyc.step + 1, cyc.cfg.n, cyc.target());
    if (antes == PH_HEAT && cyc.ph == PH_HOLD) addEv(0, false, "Atingiu %.0f°C: etapa %d/%d em andamento", cyc.target(), cyc.step + 1, cyc.cfg.n);
    if (cyc.holdExtra > extraAntes) addEv(2, false, "Umidade ainda alta: patamar estendido +10 min");
    if (cyc.stall && !stallAntes) addEv(2, true, "Não atinge a temperatura em 2h30: verifique aquecedor");
    if (antes == PH_HOLD && cyc.ph == PH_COOL) addEv(0, false, cyc.earlyEnd ? "Umidade atingida: secagem concluída antes do tempo" : "Etapas concluídas: resfriando");
    if (cyc.ph == PH_DONE) {
      addEv(1, true, "Secagem concluída! %s em %d h %02d min", perfis[perfilAtual].nome, (int)(cyc.totalSec / 3600), ((int)(cyc.totalSec / 60)) % 60);
      registrarCiclo(cyc.earlyEnd ? END_HUMIDITY : END_TIME);
      if (ciclosAprendidos < 60000) ciclosAprendidos++;
      salvarModelo();
    }
    static int quartoAnt = 0;
    float tot = cyc.totalSec + cyc.etaSec(t1, model);
    int quarto = (int)(4.0f * cyc.totalSec / (tot > 1 ? tot : 1));
    if (cyc.totalSec < 120) quartoAnt = 0;
    if (quarto > quartoAnt && quarto < 4 && quarto > 0) { addEv(0, false, "Progresso: %d%%", quarto * 25); quartoAnt = quarto; }
  }

  // --- calibração do PID (independente de perfil) ---
  if (tune.active && cyc.running()) tune.abort();
  if (tune.active && (falhaSensor || cutAtivo)) { tune.abort(); addEv(2, false, "Calibração do PID cancelada (falha de segurança)"); }
  bool cal = tune.active;

  // --- potência do aquecedor ---
  bool ativo = (cyc.running() && !cyc.paused && cyc.ph != PH_COOL && !falhaSensor && !cutAtivo) || cal;
  if (ativo) {
    setpointAtual = cal ? tune.sp : cyc.setpoint();
    float u;
    if (cal) {
      u = tune.step(t1, dt);
      if (tune.done) {
        pid.kp = tune.kp; pid.ki = tune.ki; pid.kd = tune.kd; pid.reset(); aiOn = false; salvarModelo();
        tune.done = false;
        addEv(1, true, "Calibração concluída: Kp %.3f Ki %.5f Kd %.1f (modo PID ligado)", pid.kp, pid.ki, pid.kd);
      } else if (tune.failed) { tune.failed = false; tuneFalhou = true; addEv(3, true, "Calibração falhou: oscilação não detectada"); }
    }
    else if (aiOn) u = ctl.step(setpointAtual, t1, cyc.tRef, dt, model);
    else u = pid.step(setpointAtual, t1, dt);
    if (t2 > 95.0f) u = 0;                       // limite suave do elemento antes do corte duro
    uCmd = u;
  } else {
    uCmd = 0; setpointAtual = 0;
    ctl.reset(); pid.reset();
  }

  // --- ventoinha ---
  int fan;
  if (falhaSensor || cutAtivo) fan = 255;
  else if (tune.active) fan = 255;
  else if (!cyc.running()) fan = (t1 > 38.0f) ? 160 : 0;
  else if (cyc.paused) fan = 200;
  else if (cyc.ph == PH_HEAT) fan = 200;
  else fan = 255;
  fanPct = (int)(fan / 2.55f + 0.5f);
  analogWrite(PIN_FAN, fan);

  // --- aprendizado do modelo (a cada 15 s) ---
  static float uAcc = 0, tAcc = 0;
  if ((cyc.running() && !cyc.paused && !falhaSensor) || (tune.active && !falhaSensor)) {
    uAcc += uCmd * dt; tAcc += dt;
    if (tAcc >= ThermalModel::kDt) { model.observe(t1, cyc.running() ? cyc.tRef : calRef, uAcc / tAcc); uAcc = 0; tAcc = 0; }
  } else { uAcc = 0; tAcc = 0; model.have = false; }

  // --- histórico do gráfico (30 s) e tendências (60 s) ---
  static unsigned long uh = 0, um = 0, ud = 0, uSalva = 0;
  if ((cyc.running() || tune.active) && m - uh >= 40000UL) {
    uh = m;
    hT[hHead] = (int16_t)(t1 * 10); hS[hHead] = (int16_t)(setpointAtual * 10); hH[hHead] = humOk ? (int16_t)(umid * 10) : -1;
    hHead = (hHead + 1) % HN; if (hCount < HN) hCount++;
  }
  if (m - ud >= 30000UL) { ud = m; static float tOld = 0; tTrend = tTrend * 0.5f + ((t1 - tOld) * 2.0f) * 0.5f; tOld = t1; }
  if (m - um >= 60000UL) {
    um = m;
    if (humOk) {
      if (cyc.running()) htr.add(absHum(tHum, umid));
      for (int i = 10; i > 0; i--) rhHist[i] = rhHist[i - 1];
      rhHist[0] = umid; if (rhN < 11) rhN++;
    } else { rhN = 0; htr.clear(); }
    // aquecedor sem efeito / tampa aberta
    static float refT = 0, tMin = 0; static float noHeat = 0; static bool noHeatEv = false, tampaEv = false;
    if (cyc.running() && !cyc.paused && uCmd > 0.8f) {
      if (noHeat == 0) refT = t1;
      noHeat += 60;
      if (noHeat >= 600) {
        if (t1 - refT < 0.5f && !noHeatEv) { noHeatEv = true; addEv(3, true, "Aquecedor sem efeito: verifique rele, resistencia e ligacao"); }
        noHeat = 0;
      }
    } else noHeat = 0;
    if (!cyc.running()) { noHeatEv = false; tampaEv = false; }
    if (cyc.ph == PH_HOLD && !cyc.paused) {
      if (tMin - t1 > 5.0f && !tampaEv) { tampaEv = true; addEv(2, false, "Queda brusca de temperatura: tampa aberta?"); }
      if (t1 > cyc.target() - 2) tampaEv = false;
    }
    tMin = t1;
  }
  if (cyc.running() && m - uSalva >= 600000UL) { uSalva = m; salvarModelo(); }
}

void verificarComandosSerial() {
  static String buf;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n') { if (c != '\r' && buf.length() < 250) buf += c; continue; }
    String cmd = buf; buf = "";
    cmd.trim();

    if (cmd == "GET_IP") { reportarStatusSerial(); continue; }
    if (cmd == "SCAN") {
      int n = WiFi.scanNetworks();
      for (int i = 0; i < n; i++) {
        String nome = WiFi.SSID(i);
        if (nome.length() == 0 || nome.indexOf('|') >= 0) continue;
        Serial.println("NET:" + nome + "|" + String(WiFi.RSSI(i)));
      }
      WiFi.scanDelete();
      Serial.println("SCAN_END");
      continue;
    }
    if (!cmd.startsWith("WIFI:")) continue;

    String dados = cmd.substring(5);
    String partes[6];
    int idx = 0, start = 0;
    while (idx < 6) {
      int pos = dados.indexOf('|', start);
      if (pos == -1) { partes[idx++] = dados.substring(start); break; }
      partes[idx++] = dados.substring(start, pos);
      start = pos + 1;
    }
    if (partes[0].length() == 0) { Serial.println("WIFI_FALHA"); continue; }

    prefs.begin("wifi", false);
    prefs.putString("ssid", partes[0]);
    prefs.putString("pass", partes[1]);
    prefs.putString("ip",   partes[2]);
    prefs.putString("gw",   partes[3]);
    prefs.putString("sn",   partes[4].length() ? partes[4] : "255.255.255.0");
    prefs.putString("dns",  partes[5].length() ? partes[5] : "8.8.8.8");
    prefs.end();

    conectarWifiSalvo();
  }
}

// LED sem travar o programa: pisca rápido = conectando, lento = sem Wi-Fi/sem rede, aceso = conectado
void atualizarLed() {
  unsigned long m = millis();
  bool aceso;
  if (WiFi.status() == WL_CONNECTED) aceso = true;
  else if (statusWifiMsg == "Sem SSID" || statusWifiMsg == "Sem rede") aceso = (m % 2000) < 1000;
  else aceso = (m % 500) < 250;
  digitalWrite(PIN_LED, aceso ? LOW : HIGH);   // ativo em LOW
}

// Reconecta sozinho se a rede cair e repete o IP pela USB (o navegador pode abrir a porta depois do boot)
void manutencaoWifi() {
  unsigned long m = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (m - ultimoIpSerial > 2000) {
      ultimoIpSerial = m;
      Serial.println("WIFI_OK_IP:" + WiFi.localIP().toString());
    }
  } else if (statusWifiMsg != "Sem SSID" && m - ultimaTentativaWifi > 30000UL) {
    ultimaTentativaWifi = m;
    WiFi.reconnect();
  }
}


// ===== OLED =====
void atualizarOLED() {
  if (!oledOk) return;
  static const char* fn[] = {"Parado", "Aquec", "Patamar", "Resfr", "Pronto"};
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_5x8_tr);
  if (WiFi.status() == WL_CONNECTED) u8g2.drawStr(0, 8, WiFi.localIP().toString().c_str());
  else u8g2.drawStr(0, 8, statusWifiMsg.c_str());
  char buf[32];
  snprintf(buf, sizeof(buf), "C:%.1f A:%.0f", t1, setpointAtual);
  u8g2.drawStr(0, 18, buf);
  if (humOk) snprintf(buf, sizeof(buf), "P:%.0f U:%.0f%% %d%%", t2, umid, (int)(uCmd * 100));
  else snprintf(buf, sizeof(buf), "P:%.0f Pot:%d%%", t2, (int)(uCmd * 100));
  u8g2.drawStr(0, 28, buf);
  if (falhaSensor) snprintf(buf, sizeof(buf), "FALHA SENSOR");
  else snprintf(buf, sizeof(buf), "%s %s", perfis[perfilAtual].nome, cyc.paused ? "Pausa" : fn[cyc.ph]);
  u8g2.drawStr(0, 38, buf);
  u8g2.sendBuffer();
}

// ===== servidor web =====
struct JB {
  char* b; size_t n; size_t len;
  JB(char* buf, size_t sz) : b(buf), n(sz), len(0) { b[0] = 0; }
  void p(const char* f, ...) {
    va_list a; va_start(a, f);
    int r = vsnprintf(b + len, n - len, f, a);
    va_end(a);
    if (r > 0) { len += r; if (len > n - 1) len = n - 1; }
  }
  void num(const char* k, float v, int d) { if (!isnan(v) && !isinf(v)) p("\"%s\":%.*f,", k, d, v); else p("\"%s\":null,", k); }
};

void enviarStatus() {
  using namespace fc;
  static char buf[2100];
  JB j(buf, sizeof(buf));
  bool run = cyc.running();
  float eta = run ? cyc.etaSec(t1, model) : -1;
  float tot = run ? cyc.totalSec + eta : (cyc.ph == PH_DONE ? cyc.totalSec : 0);
  float prog = (cyc.ph == PH_DONE) ? 100 : (run && tot > 1 ? 100.0f * cyc.totalSec / tot : 0);
  j.p("{");
  j.p("\"up\":%lu,", millis() / 1000UL);
  j.num("t1", t1, 1); j.num("t2", t2, 1);
  if (humOk) { j.num("hum", umid, 1); j.num("dew", dewPoint(tHum, umid), 1); j.num("ah", absHum(tHum, umid), 1); }
  else j.p("\"hum\":null,\"dew\":null,\"ah\":null,");
  j.p("\"hsrc\":%d,", humSrc);
  j.num("amb", tRefAmbiente(), 1);
  j.p("\"ph\":%d,\"pz\":%s,\"pid\":%d,\"nome\":\"%s\",", (int)cyc.ph, cyc.paused ? "true" : "false", perfilAtual, perfis[perfilAtual].nome);
  j.num("tgt", perfilAtual ? cyc.target() : 0, 1); j.num("sp", setpointAtual, 1);
  j.p("\"off\":%d,\"st\":%d,\"sn\":%d,\"hl\":%d,", (int)cyc.offset, perfilAtual ? cyc.step + 1 : 0, perfilAtual ? cyc.cfg.n : 0, perfilAtual ? (int)cyc.cfg.st[cyc.step].humMax : 0);
  j.p("\"u\":%d,\"fan\":%d,", (int)(uCmd * 100 + 0.5f), fanPct);
  j.p("\"el\":%d,\"eta\":%d,\"tot\":%d,", (int)cyc.totalSec, (int)eta, (int)tot);
  j.num("prog", prog, 0); j.num("dt", tTrend, 2);
  if (rhN >= 11) j.num("dh", rhHist[0] - rhHist[10], 0); else j.p("\"dh\":null,");
  j.p("\"fl\":%s,\"s1\":%s,\"s2\":%s,\"cut\":%s,\"stall\":%s,\"early\":%s,\"ext\":%s,",
      falhaSensor ? "true" : "false", (millis() - ultimoT1Ok < 10000UL && dsCount > 0) ? "true" : "false",
      (millis() - ultimoT2Ok < 10000UL && dsCount > 1) ? "true" : "false", cutAtivo ? "true" : "false",
      cyc.stall ? "true" : "false", cyc.earlyEnd ? "true" : "false", cyc.extended ? "true" : "false");
  j.p("\"ai\":{\"on\":%s,\"conf\":%d,\"tau\":%d,\"k\":%.1f,\"cyc\":%d,\"ref\":%.1f,\"state\":%d},",
      aiOn ? "true" : "false", (int)(model.confidence() * 100), (int)model.tau(), model.gain(), ciclosAprendidos, tRefAmbiente(), model.confidence() >= 0.6f ? 1 : 0);
  j.p("\"pid\":{\"kp\":%.4f,\"ki\":%.6f,\"kd\":%.2f,\"p\":%d,\"i\":%d,\"d\":%d,\"at\":%d,\"atc\":%d,\"atn\":%d,\"atf\":%s,\"att\":%d,\"atp\":%d},",
      pid.kp, pid.ki, pid.kd, (int)(pid.pT * 100), (int)(pid.iT * 100), (int)(pid.dT * 100), tune.active ? 1 : 0, tune.cnt, fc::AutoTune::NEED, tuneFalhou ? "true" : "false", (int)(tune.sp + 0.5f), tune.tSw > 0 ? 1 : 0);
  j.p("\"ip\":\"%s\",\"rssi\":%d,\"heap\":%u,\"rst\":\"%s\",", WiFi.localIP().toString().c_str(), WiFi.RSSI(), (unsigned)ESP.getFreeHeap(), resetMotivo);
  size_t pl = strlen(waPhone);
  j.p("\"wa\":%s,\"wm\":%d,\"wat\":\"%s\",", waConfigurado() ? "true" : "false", (int)waMode, pl >= 4 ? waPhone + pl - 4 : "");
  j.p("\"ev\":[");
  uint32_t now = millis() / 1000UL;
  for (int i = 0; i < evCount; i++) {
    Evento& e = evs[(evHead - 1 - i + 20) % 10];
    j.p("%s[%lu,%d,\"%s\"]", i ? "," : "", (unsigned long)(now - e.sec), e.lvl, e.msg);
  }
  j.p("]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

void enviarHistorico() {
  bool temH = false;
  for (int i = 0; i < hCount; i++) if (hH[(hHead - hCount + i + HN) % HN] >= 0) { temH = true; break; }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  char head[80];
  snprintf(head, sizeof(head), "{\"step\":40,\"n\":%d,\"hasH\":%s,", hCount, temH ? "true" : "false");
  server.sendContent(head);
  const int16_t* arr[3] = {hT, hS, hH};
  const char* nm[3] = {"t", "s", "h"};
  String ch;
  for (int a = 0; a < 3; a++) {
    ch = String("\"") + nm[a] + "\":[";
    for (int i = 0; i < hCount; i++) {
      ch += arr[a][(hHead - hCount + i + HN) % HN];
      if (i < hCount - 1) ch += ',';
      if (ch.length() > 900) { server.sendContent(ch); ch = ""; }
    }
    ch += a < 2 ? "]," : "]}";
    server.sendContent(ch);
  }
  server.sendContent("");
}

void enviarPerfis() {
  String s = "[";
  for (int i = 1; i < nPerfis; i++) {
    Perfil& p = perfis[i];
    if (i > 1) s += ",";
    s += "{\"id\":" + String(i) + ",\"n\":\"" + p.nome + "\",\"c\":" + String(p.cool) + ",\"s\":[";
    for (int k = 0; k < p.n; k++) {
      if (k) s += ",";
      s += "[" + String(p.st[k].temp) + "," + String(p.st[k].dur) + "," + String(p.st[k].hum) + "]";
    }
    s += "]}";
  }
  s += "]";
  server.send(200, "application/json", s);
}

void enviarLog() {
  LogE l[8];
  pai.begin("hist", true);
  size_t n = pai.getBytes("log", l, sizeof(l));
  pai.end();
  int cnt = n / sizeof(LogE);
  String s = "[";
  for (int i = 0; i < cnt; i++) {
    if (i) s += ",";
    s += "[" + String(l[i].perfil) + "," + String(l[i].motivo) + "," + String(l[i].min) + "," + String(l[i].tmax10) + "]";
  }
  s += "]";
  server.send(200, "application/json", s);
}

void respErro(int code, const char* msg) {
  String s = String("{\"err\":\"") + msg + "\"}";
  server.send(code, "application/json", s);
}

void tratarComando() {
  // cabecalho customizado: um site de terceiros nao consegue envia-lo (o navegador bloqueia), protege contra comandos "de fora"
  if (!server.hasHeader("X-FC")) { respErro(403, "Requisição não autorizada"); return; }
  String a = server.arg("a");
  const char* erro = "";
  if (a == "start") {
    if (!iniciarCiclo(server.arg("p").toInt(), &erro)) { respErro(409, erro); return; }
  } else if (a == "pause") {
    if (!cyc.running()) { respErro(409, "Nenhuma secagem em andamento"); return; }
    cyc.paused = true; addEv(0, false, "Secagem pausada");
  } else if (a == "resume") {
    cyc.paused = false; addEv(0, false, "Secagem retomada");
  } else if (a == "stop") {
    pararCiclo();
  } else if (a == "adj") {
    if (!cyc.running()) { respErro(409, "Nenhuma secagem em andamento"); return; }
    int v = constrain(server.arg("v").toInt(), -10, 10);
    int maxT = 0, minT = 255;
    for (int k = 0; k < perfis[perfilAtual].n; k++) { int tv = perfis[perfilAtual].st[k].temp; if (tv > maxT) maxT = tv; if (tv < minT) minT = tv; }
    if (maxT + v > 85) v = 85 - maxT;
    if (minT + v < 20) v = 20 - minT;
    cyc.offset = v;
    addEv(0, false, "Alvo ajustado para %.0f°C", cyc.target());
  } else if (a == "ai") {
    aiOn = server.arg("v").toInt() != 0;
    salvarModelo();
    tune.abort();
    pid.reset();
    addEv(0, false, aiOn ? "Inteligência adaptativa ligada" : "Modo PID manual ligado");
  } else if (a == "pid") {
    float kp = server.arg("kp").toFloat(), ki = server.arg("ki").toFloat(), kd = server.arg("kd").toFloat();
    if (!(kp >= 0 && kp <= 5) || !(ki >= 0 && ki <= 0.05f) || !(kd >= 0 && kd <= 2000)) { respErro(400, "Valores fora da faixa (Kp 0-5, Ki 0-0,05, Kd 0-2000)"); return; }
    pid.kp = kp; pid.ki = ki; pid.kd = kd; pid.reset(); salvarModelo();
    addEv(0, false, "PID ajustado: Kp %.3f Ki %.5f Kd %.1f", kp, ki, kd);
  } else if (a == "pidreset") {
    pid.kp = 0.15f; pid.ki = 0.0003f; pid.kd = 0.0f; pid.reset(); salvarModelo();
    addEv(0, false, "PID voltou aos valores padrao");
  } else if (a == "tune") {
    int alvo = server.arg("t").toInt();
    if (alvo < 30 || alvo > 80) { respErro(400, "Temperatura de calibração: 30 a 80 °C"); return; }
    if (cyc.running()) { respErro(409, "Pare a secagem antes de calibrar"); return; }
    if (falhaSensor || dsCount < 2) { respErro(409, "Sensores com falha: não é seguro aquecer"); return; }
    if (alvo < t1 - 2) { respErro(409, "A câmara está mais quente que o alvo: espere esfriar"); return; }
    calRef = (t1 > 35.0f) ? ambSalvo : t1;
    float uss = (alvo - calRef) / model.gain();
    tuneFalhou = false;
    perfilAtual = 0;
    model.have = false; pid.reset(); ctl.reset(); hCount = 0; hHead = 0;
    tune.begin((float)alvo, fc::clampf(2.0f * uss, 0.3f, 1.0f));
    addEv(0, false, "Calibração do PID iniciada em %d°C (20 min a 3 h)", alvo);
  } else if (a == "prof") {
    int id = server.arg("id").toInt();
    String nome = server.arg("name"), lista = server.arg("s");
    int cool = server.arg("cool").toInt();
    nome.trim();
    if (id < 0 || id >= nPerfis || (id == 0 && nPerfis >= PERF_MAX)) { respErro(400, id == 0 ? "Limite de 10 perfis" : "Perfil inválido"); return; }
    if (cyc.running() && id == perfilAtual) { respErro(409, "Pare a secagem para editar este perfil"); return; }
    if (nome.length() < 1 || nome.length() > 13) { respErro(400, "Nome de 1 a 13 caracteres"); return; }
    for (unsigned i = 0; i < nome.length(); i++) { char c = nome[i]; if (!(isalnum((unsigned char)c) || c == ' ' || c == '+' || c == '-' || c == '_')) { respErro(400, "Nome: use letras sem acento, números, espaço + - _"); return; } }
    if (cool < 0 || cool > 120) { respErro(400, "Resfriamento: 0 a 120 min"); return; }
    Perfil np; memset(&np, 0, sizeof(np));
    strlcpy(np.nome, nome.c_str(), sizeof(np.nome));
    np.cool = cool;
    int pos = 0;
    while (pos < (int)lista.length() && np.n < 6) {
      int fim = lista.indexOf(';', pos); if (fim < 0) fim = lista.length();
      String it = lista.substring(pos, fim);
      int c1 = it.indexOf(','), c2 = it.indexOf(',', c1 + 1);
      if (c1 < 0 || c2 < 0) { respErro(400, "Etapa inválida"); return; }
      int t = it.substring(0, c1).toInt(), d = it.substring(c1 + 1, c2).toInt(), h = it.substring(c2 + 1).toInt();
      if (t < 20 || t > 85) { respErro(400, "Temperatura da etapa: 20 a 85 °C"); return; }
      if (d < 1 || d > 1440) { respErro(400, "Tempo da etapa: 1 a 1440 min"); return; }
      if (h < 0 || h > 95) { respErro(400, "Umidade da etapa: 0 (sem regra) a 95 %"); return; }
      np.st[np.n].temp = t; np.st[np.n].dur = d; np.st[np.n].hum = h; np.n++;
      pos = fim + 1;
    }
    if (np.n < 1) { respErro(400, "Inclua ao menos uma etapa"); return; }
    if (id == 0) id = nPerfis++;
    perfis[id] = np;
    salvarPerfis();
    addEv(1, false, "Perfil %s salvo (%d etapa%s)", np.nome, np.n, np.n > 1 ? "s" : "");
  } else if (a == "profdel") {
    int id = server.arg("id").toInt();
    if (id < 1 || id >= nPerfis) { respErro(400, "Perfil inválido"); return; }
    if (cyc.running()) { respErro(409, "Pare a secagem antes de apagar perfis"); return; }
    if (nPerfis <= 2) { respErro(409, "Mantenha ao menos um perfil"); return; }
    for (int i = id; i < nPerfis - 1; i++) perfis[i] = perfis[i + 1];
    nPerfis--; memset(&perfis[nPerfis], 0, sizeof(Perfil));
    perfilAtual = 0;
    salvarPerfis();
    addEv(0, false, "Perfil apagado");
  } else if (a == "profreset") {
    if (cyc.running()) { respErro(409, "Pare a secagem antes"); return; }
    perfisPadrao(); perfilAtual = 0; salvarPerfis();
    addEv(0, false, "Perfis padrão restaurados");
  } else if (a == "tuneoff") {
    tune.abort(); addEv(0, false, "Calibração do PID cancelada");
  } else if (a == "resetai") {
    model.reset(); ciclosAprendidos = 0; ctl.reset(); salvarModelo();
    addEv(0, false, "Aprendizado apagado");
  } else if (a == "reboot") {
    server.send(200, "application/json", "{\"ok\":1}");
    delay(300);
    ESP.restart();
    return;
  } else if (a == "wa") {
    int md = server.arg("mode").toInt();
    String p = server.arg("phone"), k = server.arg("key");
    p.trim(); k.trim();
    if (md < 1 || md > 3) { respErro(400, "Serviço inválido"); return; }
    if (p.length() < 3 || p.length() >= sizeof(waPhone) || k.length() >= sizeof(waKey) || (md != 3 && k.length() < 3)) { respErro(400, "Dados inválidos"); return; }
    for (unsigned i = 0; i < p.length(); i++) { char c = p[i]; if (!(isalnum((unsigned char)c) || c == '+' || c == '-' || c == '_')) { respErro(400, "Use só letras, números, + - _"); return; } }
    for (unsigned i = 0; i < k.length(); i++) { char c = k[i]; if (!(isalnum((unsigned char)c) || c == ':' || c == '-' || c == '_')) { respErro(400, "Chave com caractere inválido"); return; } }
    waMode = md;
    strlcpy(waPhone, p.c_str(), sizeof(waPhone)); strlcpy(waKey, k.c_str(), sizeof(waKey));
    pai.begin("wa", false); pai.putString("phone", p); pai.putString("key", k); pai.putUChar("mode", waMode); pai.end();
    addEv(1, false, "Avisos no celular configurados");
  } else if (a == "watest") {
    if (!waConfigurado()) { respErro(409, "Configure os avisos primeiro"); return; }
    waEnviar("teste de alerta. Tudo certo!");
  } else if (a == "wadel") {
    waPhone[0] = 0; waKey[0] = 0; waMode = 0;
    pai.begin("wa", false); pai.clear(); pai.end();
    addEv(0, false, "Avisos no celular removidos");
  } else { respErro(400, "Comando desconhecido"); return; }
  server.send(200, "application/json", "{\"ok\":1}");
}

void setup() {
  // Saídas seguras primeiro
  pinMode(PIN_HEATER, OUTPUT);
  pinMode(PIN_FAN, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_HEATER, LOW);
  digitalWrite(PIN_FAN, LOW);
  digitalWrite(PIN_LED, LOW);    // LED aceso no boot: prova que o firmware está rodando

  Serial.begin(115200);
  Serial.println();
  Serial.println("=== Filament Care C3 v" FW_VERSION " ===");

  Wire.begin(5, 6);
  u8g2.begin();
  u8g2.setContrast(255);
  u8g2.setBusClock(400000);
  oledOk = true;

  esp_reset_reason_t rr = esp_reset_reason();
  const char* rn = "OUTRO";
  switch (rr) {
    case ESP_RST_POWERON:  rn = "POWERON"; break;
    case ESP_RST_SW:       rn = "SOFTWARE"; break;
    case ESP_RST_PANIC:    rn = "PANIC/CRASH"; break;
    case ESP_RST_INT_WDT:  rn = "INT_WDT"; break;
    case ESP_RST_TASK_WDT: rn = "TASK_WDT"; break;
    case ESP_RST_WDT:      rn = "WDT"; break;
    case ESP_RST_BROWNOUT: rn = "BROWNOUT"; break;
    case ESP_RST_USB:      rn = "USB"; break;
    default: break;
  }
  resetMotivo = rn;
  Serial.printf("RESET: %s (%d)\n", rn, (int)rr);
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_5x8_tr);
  u8g2.drawStr(2, 10, "Filament Care");
  u8g2.drawStr(2, 21, "C3 v" FW_VERSION);
  u8g2.drawStr(2, 34, rn);
  u8g2.sendBuffer();
  delay(2000);

  carregarPerfis();
  carregarPrefs();

  Serial.print("I2C encontrados:");
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) Serial.printf(" 0x%02X", a);
  }
  Serial.println("  (OLED=0x3C, BME280=0x76/0x77, AHT20=0x38)");
  for (int a = 0x76; a <= 0x77; a++) {
    Wire.beginTransmission(a);
    Wire.write(0xD0);
    if (Wire.endTransmission() == 0 && Wire.requestFrom(a, 1) == 1) {
      int id = Wire.read();
      Serial.printf("Chip em 0x%02X: ID 0x%02X -> %s\n", a, id,
                    id == 0x60 ? "BME280 (mede umidade)" :
                    (id >= 0x56 && id <= 0x58) ? "BMP280 (NAO mede umidade)" : "desconhecido");
    }
  }
  detectarUmidade();
  Serial.printf("Sensor de umidade: %s\n", humSrc == 1 ? "BME280" : (humSrc == 2 ? "AHT20" : "nenhum (a IA usa so a temperatura)"));

  pinMode(ONE_WIRE_BUS, INPUT);
  delay(20);
  Serial.printf("Linha de dado (GPIO %d) em repouso: %s\n", ONE_WIRE_BUS,
                digitalRead(ONE_WIRE_BUS) ? "ALTA (pull-up ok)" : "BAIXA (curto, sem pull-up ou sem alimentacao)");
  owPin = ONE_WIRE_BUS; owInitPin();
  dsCount = owScan();
  Serial.printf("DS18B20 encontrados: %d\n", dsCount);
  for (int i = 0; i < dsCount; i++) {
    Serial.printf("  #%d ROM:", i + 1);
    for (int k = 0; k < 8; k++) Serial.printf(" %02X", owRom[i][k]);
    Serial.println();
  }
  ultimoT1Ok = ultimoT2Ok = millis();

  WiFi.onEvent([](WiFiEvent_t ev, WiFiEventInfo_t info) {
    if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) ultimoMotivo = info.wifi_sta_disconnected.reason;
  });
  conectarWifiSalvo();
  Serial.println("STEP 1: wifi ok");
  atualizarOLED();
  Serial.println("STEP 2: oled ok");

  server.on("/", []() { server.sendHeader("Cache-Control", "no-cache"); server.send_P(200, "text/html", UI_HTML); });
  server.on("/status", enviarStatus);
  server.on("/history", enviarHistorico);
  server.on("/profiles", enviarPerfis);
  server.on("/log", enviarLog);
  server.on("/cmd", tratarComando);
  static const char* hk[] = {"X-FC"};
  server.collectHeaders(hk, 1);
  Serial.println("STEP 3: rotas ok");
  server.begin();
  Serial.println("STEP 4: servidor ok");
  xTaskCreate(waTask, "wa", 12288, NULL, 1, NULL);
  addEv(0, false, "Sistema iniciado (v" FW_VERSION ")");
}

unsigned long ultimoCiclo = 0;
void loop() {
  server.handleClient();
  verificarComandosSerial();
  atualizarLed();
  manutencaoWifi();
  aplicarAquecedor();

  if (millis() - ultimoCiclo >= 1500) {
    ultimoCiclo = millis();
    static unsigned long ultimoDiag = 0;
    if (millis() - ultimoDiag > 5000UL) {
      ultimoDiag = millis();
      Serial.printf("DIAG ds=%d hum=%d t1=%.1f t2=%.1f u=%.0f%% umid=%.0f ph=%d\n", dsCount, humSrc, t1, t2, uCmd * 100, umid, (int)cyc.ph);
      if (dsCount == 0) {
        owPin = ONE_WIRE_BUS;
        pinMode(owPin, INPUT);
        delay(2);
        int nivel = digitalRead(owPin);
        owInitPin();
        bool pres = owReset();
        Serial.printf("DIAG-1W GPIO%d linha=%s presenca=%d\n", owPin, nivel ? "ALTA" : "BAIXA", (int)pres);
      }
    }
    lerSensores();
    controleTick();
    atualizarOLED();
  }
}
