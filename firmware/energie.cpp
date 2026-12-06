#include <WiFi.h>
#include "esp_sleep.h"
#include "config.h"
#include "energie.h"

// Pour une démo rapide en simulation, on peut définir SLEEP_DEMO_SECONDES (ex. 20)
// avant la compilation : le sommeil dure alors ce nombre de secondes au lieu de 'minutes'.
// Laisser non défini pour le comportement réel.
// #define SLEEP_DEMO_SECONDES 20

void dormir(uint32_t minutes) {
  if (minutes == 0) minutes = 1;   // sécurité : un réglage à 0 ne doit pas faire boucler l'ESP32

#ifdef SLEEP_DEMO_SECONDES
  uint64_t us = (uint64_t)SLEEP_DEMO_SECONDES * 1000000ULL;
  Serial.printf("[ENERGIE] MODE DEMO : sommeil de %d s\n", SLEEP_DEMO_SECONDES);
#else
  uint64_t us = (uint64_t)minutes * 60ULL * 1000000ULL;
  Serial.printf("[ENERGIE] deep sleep pour %lu min\n", (unsigned long)minutes);
#endif

  // millis() repart de 0 à chaque réveil : c'est donc la durée d'éveil de ce cycle
  Serial.printf("[ENERGIE] duree d'eveil : %lu ms\n", (unsigned long)millis());
  Serial.flush();                       // laisser partir les derniers messages avant de couper
  WiFi.disconnect(true);                // coupe proprement le Wi-Fi
  WiFi.mode(WIFI_OFF);                  // la radio est le plus gros consommateur
  esp_sleep_enable_timer_wakeup(us);
  esp_deep_sleep_start();               // ne retourne jamais : au réveil, setup() repart
}
