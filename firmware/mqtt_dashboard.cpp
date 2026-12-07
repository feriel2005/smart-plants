// ---- MODULE DE RANIM : MQTT (le Wi-Fi est déjà connecté par firmware.ino) ----
//
// Bibliothèques : PubSubClient (Nick O'Leary) + ArduinoJson 7 (déjà utilisée par telegram.cpp).
// Wokwi : ajouter "PubSubClient" dans wokwi/libraries.txt.
//
// Topics (définis dans config.h) :
//   TOPIC_MESURE      ESP32 -> dashboard, retained, JSON d'une mesure
//   TOPIC_ETAT        ESP32 -> dashboard, retained, "OK" ou "ALERTE"
//   TOPIC_HISTORIQUE  ESP32 -> dashboard, retained, JSON tableau (du plus récent au plus ancien)
//   TOPIC_REGLAGES    dashboard -> ESP32, retained, JSON de la zone
//
// Champs JSON : conformes à CONVENTIONS.md §4 (ts, t, h, air, etat) et à la page dashboard/.

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "mqtt_dashboard.h"

static WiFiClient   reseauTcp;
static PubSubClient mqtt(reseauTcp);

static const uint16_t TAILLE_BUFFER = 2560;   // 20 lignes d'historique en JSON ~ 1,5 Ko
static const uint32_t ATTENTE_REGLAGES_MS = 2000;

// ---------------------------------------------------------------------------------------------
// Réception des réglages : le callback remplit ces variables.
static bool recu = false;
static Zone zoneRecue;

static void surMessage(char* topic, byte* payload, unsigned int longueur) {
  if (strcmp(topic, TOPIC_REGLAGES) != 0) return;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, longueur);
  if (err) {
    Serial.printf("[MQTT] reglages : JSON invalide (%s)\n", err.c_str());
    return;
  }

  // Les champs absents gardent la valeur actuelle (zoneRecue est préremplie avant l'attente).
  Zone cand = zoneRecue;
  cand.tMin       = doc["tMin"]       | cand.tMin;
  cand.tMax       = doc["tMax"]       | cand.tMax;
  cand.hMin       = doc["hMin"]       | cand.hMin;
  cand.hMax       = doc["hMax"]       | cand.hMax;
  cand.airMax     = doc["airMax"]     | cand.airMax;
  cand.dureeMin   = doc["dureeMin"]   | cand.dureeMin;
  cand.periodeMin = doc["periodeMin"] | cand.periodeMin;

  // Le broker est public : n'importe qui peut écrire sur ce topic. On refuse ici les valeurs
  // absurdes (mêmes limites que zoneValide() dans stockage.cpp) pour ne jamais faire dormir
  // l'appareil 0 minute en boucle.
  bool valide = cand.tMin < cand.tMax && cand.hMin < cand.hMax &&
                cand.tMin >= -20 && cand.tMax <= 60 && cand.hMin >= 0 && cand.hMax <= 100 &&
                cand.airMax >= 0 && cand.airMax <= 100 &&
                cand.dureeMin <= 7 * 24 * 60 &&
                cand.periodeMin >= 1 && cand.periodeMin <= 24 * 60;
  if (!valide) {
    Serial.println("[MQTT] reglages refuses (valeurs hors limites)");
    return;
  }

  zoneRecue = cand;
  recu = true;
}

// ---------------------------------------------------------------------------------------------
// Connexion au broker (réutilisée si déjà connecté). Retourne true si prêt.
static bool assurerConnexion() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[MQTT] pas de Wi-Fi");
    return false;
  }
  if (mqtt.connected()) return true;

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(TAILLE_BUFFER);
  mqtt.setCallback(surMessage);
  mqtt.setSocketTimeout(5);

  // Identifiant client unique : le broker public refuse deux clients avec le même id.
  // Dans Wokwi, toutes les ESP32 simulées ont la même adresse MAC : on ajoute une part aléatoire.
  String id = "plantes-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" +
              String((uint32_t)esp_random() & 0xFFFF, HEX);

  for (int essai = 0; essai < 3; essai++) {
    if (mqtt.connect(id.c_str())) {
      Serial.printf("[MQTT] connecte a %s:%d\n", MQTT_HOST, MQTT_PORT);
      return true;
    }
    Serial.printf("[MQTT] echec connexion (rc=%d), essai %d/3\n", mqtt.state(), essai + 1);
    delay(1000);
  }
  return false;
}

// Laisse à la pile TCP le temps d'envoyer avant un éventuel deep sleep.
static void vider() {
  for (int i = 0; i < 5; i++) { mqtt.loop(); delay(20); }
}

// ---------------------------------------------------------------------------------------------
bool mqttPublierMesure(const Enregistrement& e, bool horsZone) {
  if (!assurerConnexion()) return false;

  JsonDocument doc;
  doc["ts"]     = e.ts;
  doc["t"]      = serialized(String(e.t, 1));   // 1 décimale
  doc["h"]      = serialized(String(e.h, 1));
  doc["air"]    = e.air;
  doc["etat"]   = horsZone ? "ALERTE" : "OK";
  String corps;
  serializeJson(doc, corps);

  bool ok1 = mqtt.publish(TOPIC_MESURE, corps.c_str(), true);                // retained
  bool ok2 = mqtt.publish(TOPIC_ETAT, horsZone ? "ALERTE" : "OK", true);     // retained
  vider();

  Serial.printf("[MQTT] mesure %s, etat %s\n", ok1 ? "publiee" : "ECHEC", ok2 ? "publie" : "ECHEC");
  return ok1 && ok2;
}

bool mqttPublierHistorique(const Enregistrement* tab, int n) {
  if (tab == nullptr || n < 0) return false;
  if (!assurerConnexion()) return false;

  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["ts"]     = tab[i].ts;
    o["t"]      = serialized(String(tab[i].t, 1));
    o["h"]      = serialized(String(tab[i].h, 1));
    o["air"]    = tab[i].air;
    o["etat"]   = tab[i].alerte ? "ALERTE" : "OK";
  }
  String corps;
  serializeJson(doc, corps);

  if (corps.length() + strlen(TOPIC_HISTORIQUE) + 8 > TAILLE_BUFFER) {
    Serial.println("[MQTT] historique trop gros pour le buffer : augmenter TAILLE_BUFFER");
    return false;
  }

  bool ok = mqtt.publish(TOPIC_HISTORIQUE, (const uint8_t*)corps.c_str(), corps.length(), true);
  vider();
  Serial.printf("[MQTT] historique %s (%d lignes, %u octets)\n",
                ok ? "publie" : "ECHEC", n, (unsigned)corps.length());
  return ok;
}

// Le message de réglages est "retained" : le broker le renvoie à CHAQUE réveil.
// On ne retourne donc true que si les valeurs reçues diffèrent de celles de z.
bool mqttRecevoirReglages(Zone& z) {
  if (!assurerConnexion()) return false;

  recu = false;
  zoneRecue = z;                                  // base : les champs absents du JSON restent inchangés

  if (!mqtt.subscribe(TOPIC_REGLAGES)) {
    Serial.println("[MQTT] abonnement aux reglages impossible");
    return false;
  }

  unsigned long debut = millis();
  while (!recu && millis() - debut < ATTENTE_REGLAGES_MS) {
    mqtt.loop();
    delay(20);
  }
  mqtt.unsubscribe(TOPIC_REGLAGES);

  if (!recu) {
    Serial.println("[MQTT] aucun reglage recu");
    return false;
  }

  bool change = zoneRecue.tMin != z.tMin || zoneRecue.tMax != z.tMax ||
                zoneRecue.hMin != z.hMin || zoneRecue.hMax != z.hMax ||
                zoneRecue.airMax != z.airMax ||
                zoneRecue.dureeMin != z.dureeMin || zoneRecue.periodeMin != z.periodeMin;

  if (!change) {
    Serial.println("[MQTT] reglages identiques : rien a faire");
    return false;
  }

  z = zoneRecue;
  Serial.println("[MQTT] NOUVEAUX reglages recus");
  return true;
}
