// TEST ISOLE DU MODULE mqtt_dashboard (Ranim) : aucun autre module n'est necessaire.
//
// Wokwi : creer un projet ESP32, remplacer sketch.ino par ce fichier, et importer :
//   mqtt_dashboard.h, mqtt_dashboard.cpp, types.h, config.h, secrets.h
// libraries.txt : PubSubClient, ArduinoJson
//
// Commandes a taper dans le moniteur serie (puis Entree) :
//   a  publier une mesure en ALERTE   (T=35, H=50, air=80)
//   o  publier une mesure OK          (T=22, H=55, air=20)
//   h  publier un historique de 3 lignes
//   r  recevoir les reglages du dashboard (affiche la zone, dit si elle a change)
//   ?  rappeler les commandes

#include <WiFi.h>
#include "config.h"
#include "types.h"
#include "mqtt_dashboard.h"

static Zone zone;   // valeurs par defaut de types.h

static void aide() {
  Serial.println("\n[TEST] a=mesure ALERTE | o=mesure OK | h=historique | r=recevoir reglages | ?=aide");
}

static void afficherZone(const Zone& z) {
  Serial.printf("[TEST] zone : T %.1f-%.1f, H %.0f-%.0f, air<=%d, duree=%lu, periode=%lu\n",
                z.tMin, z.tMax, z.hMin, z.hMax, z.airMax,
                (unsigned long)z.dureeMin, (unsigned long)z.periodeMin);
}

static Enregistrement fausseLigne(float t, float h, int air, bool alerte, uint32_t decalageS) {
  Enregistrement e;
  e.ts = 1764500000UL + millis() / 1000 - decalageS;
  e.t = t; e.h = h; e.air = air; e.alerte = alerte;
  return e;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[TEST] test isole de mqtt_dashboard");
  Serial.printf("[TEST] TOPIC_BASE = %s\n", TOPIC_BASE);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long debut = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - debut < 15000) delay(250);
  Serial.println(WiFi.status() == WL_CONNECTED ? "[TEST] Wi-Fi OK" : "[TEST] Wi-Fi ECHEC");
  afficherZone(zone);
  aide();
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();

  if (c == 'a') {
    bool ok = mqttPublierMesure(fausseLigne(35.0, 50.0, 80, true, 0), true);
    Serial.printf("[TEST] mqttPublierMesure(ALERTE) -> %s\n", ok ? "true" : "false");
  } else if (c == 'o') {
    bool ok = mqttPublierMesure(fausseLigne(22.0, 55.0, 20, false, 0), false);
    Serial.printf("[TEST] mqttPublierMesure(OK) -> %s\n", ok ? "true" : "false");
  } else if (c == 'h') {
    Enregistrement tab[3] = {                       // du plus recent au plus ancien
      fausseLigne(22.0, 55.0, 20, false, 0),
      fausseLigne(35.0, 50.0, 80, true, 900),
      fausseLigne(24.5, 52.0, 30, false, 1800)
    };
    bool ok = mqttPublierHistorique(tab, 3);
    Serial.printf("[TEST] mqttPublierHistorique(3) -> %s\n", ok ? "true" : "false");
  } else if (c == 'r') {
    bool nouveau = mqttRecevoirReglages(zone);
    Serial.printf("[TEST] mqttRecevoirReglages -> %s\n", nouveau ? "true (nouveaux)" : "false (rien de nouveau)");
    afficherZone(zone);
  } else if (c == '?') {
    aide();
  }
}
