// adaptive.h - controle adaptativo da secadora (C++ puro, sem dependencias do Arduino)
// Contem: psicrometria, modelo termico aprendido (RLS), controlador, tendencia de umidade e a maquina do ciclo.
#pragma once
#include <math.h>
#include <stdint.h>

namespace fc {

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// ---------- psicrometria (Magnus) ----------
inline float pSat(float tC) { return 6.1094f * expf(17.625f * tC / (tC + 243.04f)); }          // hPa
inline float dewPoint(float tC, float rh) {
  if (rh < 1) rh = 1;
  float g = logf(rh / 100.0f) + 17.625f * tC / (243.04f + tC);
  return 243.04f * g / (17.625f - g);
}
inline float absHum(float tC, float rh) { return 216.7f * (pSat(tC) * rh / 100.0f) / (273.15f + tC); }  // g/m3

// ---------- modelo termico aprendido ----------
// dT(passo de 15 s) = -th1*(T-Tref) + th2*u      u = potencia media do passo (0..1)
// th1 = dt/tau (perda), th2 = ganho de aquecimento por passo. Tres estimadores recursivos simples,
// cada um so aprende quando a situacao isola o parametro (muito mais robusto que um ajuste conjunto):
//  - resfriando (u=0): inclinacao da queda da th1 (constante de tempo)
//  - aquecendo forte (u>0.6): th2 (potencia do aquecedor)
//  - temperatura estavel por 10 min: potencia de equilibrio fixa a razao th1/th2 (perda no patamar)
struct ThermalModel {
  static constexpr float kDt = 15.0f;
  float th1 = 0.0165f, th2 = 0.9f;
  uint16_t nHeat = 0, nCool = 0, nSteady = 0;
  // estado interno da observacao
  bool have = false;
  float Tprev = 0;
  int wn = 0;
  float wT0 = 0, wU = 0, wTsum = 0;

  uint16_t n() const { return nHeat + nCool + 4 * nSteady; }

  void observe(float T, float Tref, float u) {      // chamar a cada kDt segundos
    if (!have) { have = true; Tprev = T; wn = 0; return; }
    float dT = T - Tprev, Tdiff = Tprev - Tref;
    Tprev = T;
    if (u > 0.6f) {
      float inst = (dT + th1 * Tdiff) / u;
      if (inst > 0.02f && inst < 4.0f) { th2 += 0.05f * (inst - th2); if (nHeat < 65000) nHeat++; }
    } else if (u < 0.02f && Tdiff > 4.0f) {
      float inst = -dT / Tdiff;
      if (inst > 0.001f && inst < 0.2f) {
        float velho = th1;
        th1 += 0.03f * (inst - th1);
        if (nSteady > 0) th2 *= th1 / velho;          // ja conhecemos o equilibrio: mantem o ganho K coerente
        if (nCool < 65000) nCool++;
      }
    }
    // janela de 10 min para o equilibrio
    if (wn == 0) { wT0 = T; wU = 0; wTsum = 0; }
    wU += u; wTsum += T; wn++;
    if (wn >= 40) {
      float Tm = wTsum / wn, um = wU / wn, d = T - wT0;
      if (fabsf(d) < 0.4f && um > 0.05f && Tm - Tref > 5.0f) {
        if (nCool >= 10) th2 += 0.3f * (th1 * (Tm - Tref) / um - th2);   // th1 ja foi medido no resfriamento: ajusta a potencia
        else th1 += 0.3f * (th2 * um / (Tm - Tref) - th1);               // senao ajusta a perda
        if (nSteady < 16000) nSteady++;
      }
      wn = 0;
    }
    th1 = clampf(th1, 0.002f, 0.12f);
    th2 = clampf(th2, 0.02f, 4.0f);
  }
  float a() const { return th1 / kDt; }              // 1/s
  float b() const { return th2 / kDt; }              // C/s a plena potencia
  float tau() const { return kDt / th1; }            // s
  float gain() const { return th2 / th1; }           // C acima do ambiente a plena potencia
  float confidence() const { return clampf(n() / 80.0f, 0.0f, 1.0f); }
  void reset() { *this = ThermalModel(); }
};

// ---------- controlador: inversao do modelo + integral ----------
struct Controller {
  float integ = 0;
  void reset() { integ = 0; }
  float step(float sp, float T, float Tref, float dt, const ThermalModel& m) {
    float a = m.a(), b = m.b();
    float tauc = clampf(m.tau() * 0.45f, 150.0f, 600.0f);
    float err = sp - T;
    float uff = (err / tauc + a * (T - Tref)) / b;     // potencia que faz o modelo seguir o alvo
    if (fabsf(err) < 4.0f && uff > 0.0f && uff < 1.0f) integ += 0.0005f * err * dt;
    if (err < -1.0f) integ *= 0.9f;
    integ = clampf(integ, -0.3f, 0.3f);
    return clampf(uff + integ, 0.0f, 1.0f);
  }
};


// ---------- PID manual (calibravel pelo painel) ----------
// u = Kp*erro + integral + Kd*derivada   (u de 0 a 1; erro em C; Ki em 1/(C*s); Kd em s/C)
struct Pid {
  float kp = 0.15f, ki = 0.0003f, kd = 0.0f;
  float integ = 0, prev = 0, dF = 0;
  float pT = 0, iT = 0, dT = 0;               // parcelas do ultimo calculo (para mostrar no painel)
  bool have = false;
  void reset() { integ = 0; dF = 0; have = false; pT = iT = dT = 0; }
  float step(float sp, float T, float dt) {
    float e = sp - T;
    if (have && dt > 0) dF += 0.3f * ((-(T - prev) / dt) - dF);   // derivada sobre a medida, filtrada
    prev = T; have = true;
    pT = kp * e; dT = kd * dF;
    float u = clampf(pT + integ + dT, 0.0f, 1.0f);
    bool satura = (u >= 1.0f && e > 0) || (u <= 0.0f && e < 0);
    if (!satura && fabsf(e) < 5.0f) integ += ki * e * dt;          // integra so perto do alvo e sem saturar
    integ = clampf(integ, -0.3f, 1.0f);
    iT = integ;
    return clampf(pT + integ + dT, 0.0f, 1.0f);
  }
};

// ---------- autoajuste por rele (Astrom-Hagglund) ----------
// Liga/desliga o aquecedor em torno do alvo, mede o periodo e a amplitude da oscilacao e calcula Kp, Ki, Kd (Tyreus-Luyben: pouco ultrapasso).
struct AutoTune {
  static const int NEED = 4;
  bool active = false, done = false, failed = false;
  float sp = 0, uHigh = 0.6f, h = 0.5f;
  bool high = true;
  float tmax = -1e9f, tmin = 1e9f, tSw = 0, el = 0;
  int cyc = 0, cnt = 0;
  float sumP = 0, sumA = 0;
  float Ku = 0, Pu = 0, kp = 0, ki = 0, kd = 0;
  void begin(float setp, float uh) { *this = AutoTune(); active = true; sp = setp; uHigh = uh; }
  void abort() { active = false; }
  void finish() {
    float P = sumP / cnt, A = sumA / cnt, d = uHigh / 2.0f;
    float a2 = A * A - h * h;
    active = false;
    if (a2 < 0.01f || P < 60.0f) { failed = true; return; }
    Ku = 4.0f * d / (3.14159265f * sqrtf(a2));
    Pu = P;
    kp = Ku / 2.2f;
    ki = kp / (2.2f * Pu);
    kd = kp * Pu / 6.3f;
    done = true;
  }
  float step(float T, float dt) {
    el += dt;
    if (el > 4 * 3600.0f) { active = false; failed = true; return 0; }
    if (T > tmax) tmax = T;
    if (T < tmin) tmin = T;
    if (high && T > sp + h) high = false;
    else if (!high && T < sp - h) {
      high = true;
      if (tSw > 0) {
        cyc++;
        if (cyc >= 2) { sumP += el - tSw; sumA += (tmax - tmin) / 2.0f; cnt++; }   // descarta o 1o ciclo (transitorio)
      }
      tSw = el; tmax = -1e9f; tmin = 1e9f;
      if (cnt >= NEED) finish();
    }
    return active ? (high ? uHigh : 0.0f) : 0.0f;
  }
};

// ---------- tendencia da umidade absoluta ----------
struct HumTrend {
  static const int N = 48;
  float v[N];
  int n = 0, head = 0;
  void clear() { n = 0; head = 0; }
  void add(float x) { v[head] = x; head = (head + 1) % N; if (n < N) n++; }     // 1 amostra por minuto
  float at(int back) const { return v[(head - 1 - back + 2 * N) % N]; }
  float avg3(int back) const { return (at(back) + at(back + 1) + at(back + 2)) / 3.0f; }
  // inclinacao em g/m3 por minuto na janela de 'min' minutos; NAN se faltam dados
  float slope(int min) const {
    if (n < min + 3) return NAN;
    return (avg3(0) - avg3(min)) / (float)min;
  }
};

// ---------- ciclo de secagem (varias etapas) ----------
enum Phase : uint8_t { PH_IDLE = 0, PH_HEAT = 1, PH_HOLD = 2, PH_COOL = 3, PH_DONE = 4 };
enum EndReason : uint8_t { END_TIME = 0, END_HUMIDITY = 1, END_STOPPED = 2 };

// Etapa: vai para 'temp' C, fica ate 'durMin' minutos (contados depois de chegar na temperatura)
// e, se humMax > 0, passa para a proxima etapa antes quando a umidade ficar <= humMax %.
struct StepCfg { float temp; int durMin; float humMax; };
struct CycleCfg { int n; StepCfg st[6]; int coolMin; };

struct Cycle {
  Phase ph = PH_IDLE;
  bool paused = false, stall = false, earlyEnd = false, extended = false, dirUp = true, lastByHum = false, autoHum = false;
  CycleCfg cfg{};
  int step = 0;
  float tRef = 25, offset = 0, spCur = 25;
  float heatSec = 0, holdSec = 0, coolSec = 0, totalSec = 0, holdExtra = 0, stableSec = 0, humLowSec = 0, tMax = 0;

  void start(const CycleCfg& c, float T) {
    *this = Cycle();
    cfg = c; tRef = T; spCur = T; ph = PH_HEAT; tMax = T;
    dirUp = cfg.st[0].temp > T;
  }
  void stop() { ph = PH_IDLE; paused = false; }
  bool running() const { return ph == PH_HEAT || ph == PH_HOLD || ph == PH_COOL; }
  bool lastStep() const { return step >= cfg.n - 1; }
  float target() const { return cfg.st[step].temp + offset; }
  float setpoint() const { return (ph == PH_HEAT || ph == PH_HOLD) ? spCur : 0; }

  void endStep(bool byHum) {
    lastByHum = byHum;
    if (lastStep()) { if (byHum) earlyEnd = true; ph = PH_COOL; return; }
    step++; ph = PH_HEAT;
    heatSec = 0; holdSec = 0; stableSec = 0; humLowSec = 0; holdExtra = 0; stall = false;
    dirUp = target() > spCur;
  }

  // avanca o relogio. O tempo de cada etapa so conta depois que a camara chegou na temperatura dela.
  void tick(float dt, float T, bool humOk, float rh, float ahSlope) {
    if (!running() || paused) return;
    totalSec += dt;
    if (T > tMax) tMax = T;
    if (ph == PH_HEAT || ph == PH_HOLD) {            // o alvo "desliza" a 3 C/min ate o valor da etapa
      float tg = target(), r = 3.0f / 60.0f * dt;
      if (spCur < tg) spCur = fminf(tg, spCur + r); else spCur = fmaxf(tg, spCur - r);
    }
    if (ph == PH_HEAT) {
      heatSec += dt;
      bool reached = dirUp ? (T >= target() - 1.5f) : (T <= target() + 1.5f);
      if (reached || (!dirUp && heatSec > 2700.0f)) { ph = PH_HOLD; holdSec = 0; stableSec = 0; humLowSec = 0; }
      else if (dirUp && heatSec > 9000.0f) stall = true;       // 2h30 sem chegar: algo errado
    } else if (ph == PH_HOLD) {
      holdSec += dt;
      const StepCfg& s = cfg.st[step];
      bool last = lastStep();
      if (s.humMax > 0) {
        if (humOk && rh <= s.humMax) humLowSec += dt; else humLowSec = 0;
        if (humLowSec >= 120.0f && holdSec >= 300.0f) { endStep(true); return; }
      } else if (last && autoHum) {                              // ultima etapa sem regra: a IA decide pela tendencia da umidade (so com a IA ligada)
        bool stable = humOk && !isnan(ahSlope) && fabsf(ahSlope) < 0.01f && rh < 30.0f;
        stableSec = stable ? stableSec + dt : 0;
        if (humOk && stableSec >= 900.0f && holdSec >= 0.5f * s.durMin * 60.0f) { earlyEnd = true; lastByHum = true; ph = PH_COOL; return; }
      }
      float planned = s.durMin * 60.0f + (last ? holdExtra : 0);
      if (holdSec >= planned) {
        bool aindaSeca = humOk && !isnan(ahSlope) && ahSlope < -0.01f && rh > 30.0f;
        if (last && autoHum && s.humMax <= 0 && aindaSeca && holdExtra < 3600.0f) { holdExtra += 600.0f; extended = true; }
        else endStep(false);
      }
    } else if (ph == PH_COOL) {
      coolSec += dt;
      if (coolSec >= cfg.coolMin * 60.0f || (coolSec > 120.0f && T <= tRef + 3.0f)) ph = PH_DONE;
    }
  }

  float plannedTotalSec() const {
    float t = cfg.coolMin * 60.0f;
    for (int k = 0; k < cfg.n; k++) t += 900.0f + cfg.st[k].durMin * 60.0f;
    return t;
  }

  // tempo restante estimado (s)
  float etaSec(float T, const ThermalModel& m) const {
    float cool = cfg.coolMin * 60.0f;
    if (ph == PH_COOL) return fmaxf(0, cool - coolSec);
    if (ph != PH_HEAT && ph != PH_HOLD) return 0;
    float rest = 0;
    for (int k = step + 1; k < cfg.n; k++) rest += 900.0f + cfg.st[k].durMin * 60.0f;
    const StepCfg& s = cfg.st[step];
    if (ph == PH_HOLD) return fmaxf(0, s.durMin * 60.0f + (lastStep() ? holdExtra : 0) - holdSec) + rest + cool;
    float tg = target(), heat;
    float tss = tRef + m.gain();
    if (dirUp && tss > tg + 2.0f && T < tg - 1.5f) heat = logf((tss - T) / (tss - tg + 1.5f)) / m.a() * 1.15f;
    else heat = dirUp ? 7200.0f : 900.0f;
    return clampf(heat, 0, 14400.0f) + s.durMin * 60.0f + rest + cool;
  }
};

}  // namespace fc
