// ASSEMBLAGE (Ons) : un réveil = un cycle complet, puis deep sleep.
// réveil -> réglages Flash -> Wi-Fi -> réglages MQTT -> mesure -> décision (+Telegram)
//        -> historique Flash -> publication MQTT -> deep sleep

#include "config.h"
#include "types.h"
#include "capteurs.h"
#include "decision.h"
#include "telegram.h"
#include "reseau.h"
#include "stockage.h"
#include "mqtt_dashboard.h"
#include "energie.h"

RTC_DATA_ATTR static uint32_t numeroReveil = 0;   // survit au deep sleep, remis à 0 à la coupure de courant

void setup() {
  Serial.begin(115200);
  delay(200);
  numeroReveil++;
  Serial.printf("\n[FIRMWARE] reveil n°%lu\n", (unsigned long)numeroReveil);

  // 1. Réglages en Flash (valeurs par défaut si vide)
  Zone zone = chargerZone();

  // 2. Wi-Fi : UNE seule fois par réveil. Un échec n'arrête pas le cycle.
  bool wifiOk = connecterWiFi();
  Serial.printf("[FIRMWARE] Wi-Fi : %s\n", wifiOk ? "OK" : "ECHEC (mode hors ligne)");

  // 3. Nouveaux réglages venus du dashboard (retained) -> sauvegarde en Flash
  if (wifiOk && mqttRecevoirReglages(zone)) {
    sauverZone(zone);
    Serial.println("[FIRMWARE] nouveaux reglages recus et sauvegardes");
  }

  // 4. Mesure
  Mesure m = lireCapteurs();

  if (!m.valide) {
    Serial.println("[FIRMWARE] mesure invalide : pas d'historique, retour au sommeil");
  } else {
    // 5. Décision (+ Telegram éventuel, géré dans decision.cpp)
    bool horsZone = traiterMesure(m, zone);

    // 6. Enregistrement : l'heure est connue seulement si le Wi-Fi/NTP a marché (sinon ts = 0)
    Enregistrement e;
    e.ts     = wifiOk ? maintenant() : 0;
    e.t      = m.temp;
    e.h      = m.hum;
    e.air    = m.air;
    e.alerte = horsZone;
    ajouterHistorique(e);          // une seule écriture Flash par réveil

    // 7. Publication MQTT (seulement si le Wi-Fi est là)
    if (wifiOk) {
      Enregistrement hist[HISTORIQUE_MAX];
      int n = lireHistorique(hist, HISTORIQUE_MAX);
      bool ok1 = mqttPublierMesure(e, horsZone);
      bool ok2 = mqttPublierHistorique(hist, n);
      Serial.printf("[FIRMWARE] publication MQTT : mesure=%s historique=%s\n",
                    ok1 ? "OK" : "ECHEC", ok2 ? "OK" : "ECHEC");
    }
  }

  // 8. Sommeil pendant la période choisie (ne retourne pas)
  dormir(zone.periodeMin);
}

void loop() {
  // Jamais atteinte : tout se fait dans setup(), puis deep sleep.
}
