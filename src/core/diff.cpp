// diff.cpp — ver diff.h (difficulty.js de la web).
#include "core/diff.h"

#include <algorithm>
#include <cmath>

namespace ps {

const char* const kDiffId[DF_COUNT] = {"normal", "hard", "nightmare"};
const char* const kDiffName[DF_COUNT] = {"Normal", "Difícil", "Pesadilla"};
const uint32_t kDiffColor[DF_COUNT] = {0x6fdc8c, 0xffb24d, 0xff5a7a};

double diff_curve(int c, double t) {
  const double (*p)[2] = kDiffCurve[c];
  const int n = kDiffCurveN[c];
  if (t <= p[0][0]) return p[0][1];
  for (int i = 1; i < n; ++i) {
    if (t <= p[i][0]) {
      const double k = (t - p[i - 1][0]) / (p[i][0] - p[i - 1][0]);
      return std::exp(std::log(p[i - 1][1]) + (std::log(p[i][1]) - std::log(p[i - 1][1])) * k);
    }
  }
  return p[n - 1][1];
}

static int md(int mode) { return mode >= 0 && mode < DF_COUNT ? mode : 0; }

// Vida y daño de cada dificultad en el port: ver diff.h. Difícil y Pesadilla son el Normal y el
// Difícil de la web (×1 y ×1,4 de vida, ×1 y ×1,25 de daño, tope del 30 % por golpe).
float g_diff_hp[DF_COUNT] = {0.75f, 1.0f, 1.4f};      // enemigos normales
float g_diff_big[DF_COUNT] = {0.6f, 1.0f, 1.4f};      // jefes, legendarios y Eternatus
float g_diff_judge[DF_COUNT] = {0.6f, 1.0f, 1.0f};    // Arceus y sus legendarios (la web no los cambia)
float g_diff_dmg[DF_COUNT] = {0.6f, 1.0f, 1.25f};     // todo lo que te pega
float g_diff_guard[DF_COUNT] = {0.2f, 0.3f, 0.3f};    // un golpe no quita más de esto de tu vida
double diff_hp_k(int mode) { return double(g_diff_hp[md(mode)]); }
double diff_big_k(int mode) { return double(g_diff_big[md(mode)]); }
double diff_judge_k(int mode) { return double(g_diff_judge[md(mode)]); }
double diff_dmg_k(int mode) { return double(g_diff_dmg[md(mode)]); }
float diff_guard(int mode) { return g_diff_guard[md(mode)]; }

double diff_spawn_k(double t) { return 1 + std::pow(std::min(1.0, t / 1080), 0.8) * 3; }
double diff_rate(double t, int players) { return diff_spawn_k(t) * diff_coop(players); }
double diff_mob_hp(int mode, double t, int players) {
  return diff_curve(DC_CROWD, t) / double(kDiffFieldK) / diff_spawn_k(t) * (std::max(1, players) / diff_coop(players)) * diff_hp_k(mode);
}
double diff_mob_dmg(int mode, double t) { return diff_curve(DC_DMG, t) * diff_dmg_k(mode); }
double diff_mob_xp(double t) { return diff_curve(DC_XP, t) / diff_spawn_k(t); }
double diff_boss_hp(int mode, int idx, double t, int players) {
  const int i = std::min(std::max(idx, 0), 4);
  return diff_curve(DC_SINGLE, t) * double(kDiffBossS[i]) * double(kDiffBossK[i]) * std::max(1, players) * diff_big_k(mode);
}
double diff_boss_dmg(int mode, double t) { return diff_curve(DC_DMG, t) * 1.6 * diff_dmg_k(mode); }
double diff_legend_hp(int mode, int idx, double t, int players, double dps, double floor_) {
  const double one = diff_curve(DC_SINGLE, t) * std::max(1, players);
  const double base = one * double(kDiffLegendS[std::min(std::max(idx, 0), 4)]);
  const double k = dps > 0 ? std::min(4.0, std::max(0.25, dps / one)) : 1;
  return std::max(base * std::pow(k, 0.585) * diff_big_k(mode), floor_ * 1.15);
}
double diff_legend_dmg(int mode, double t) { return diff_curve(DC_DMG, t) * 1.1 * diff_dmg_k(mode); }
double diff_eterna_hp(int mode, int players) { return diff_curve(DC_SINGLE, 1200) * double(kDiffEternaS) * double(kDiffEternaK) * std::max(1, players) * diff_big_k(mode); }
// (medido con el bot, tests/levels_main.cpp, el 15-11-2026: con esta curva, 80 partidas en normal y 60
// en rápido dan los mismos jefes, el mismo Eternatus y el mismo daño recibido que el ritmo de la web)
float g_bal_hp_a = 1.2f, g_bal_hp_p = 0.3f;
double port_hp_k(double t) { return 1.0 / (1.0 + double(g_bal_hp_a) * std::pow(std::min(1.0, std::max(0.0, t) / 1200.0), double(g_bal_hp_p))); }

double diff_judge_hp(int mode, int players) { return diff_curve(DC_SINGLE, 1800) * 3 * std::max(1, players) * diff_big_k(mode); }

}  // namespace ps
