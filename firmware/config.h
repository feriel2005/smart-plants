// FICHIER PARTAGÉ : broches, constantes, noms de topics.
#pragma once
#include "secrets.h"

// ---- Broches (ADC1 uniquement : l'ADC2 ne marche plus quand le Wi-Fi est actif) ----
#define PIN_DHT   15
#define PIN_AIR   34
#define TYPE_DHT  DHT22

// ---- Simulation : 1 = on peut forcer "T H A" au clavier (port série) au réveil ----
#define SIMULATION_SERIE 1

// ---- Hystérésis de la décision ----
constexpr float MARGE_T   = 1.0f;
constexpr float MARGE_H   = 3.0f;
constexpr int   MARGE_AIR = 5;

// ---- Nombre de lignes d'historique ----
#define HISTORIQUE_MAX 20

// ---- Topics MQTT : identifiant d'équipe unique (le broker est public et partagé) ----
#define TOPIC_BASE        "insat/rt3/plantes/plantes-rt3-7k2q"
#define TOPIC_MESURE      TOPIC_BASE "/mesure"        // retained, JSON d'une mesure
#define TOPIC_HISTORIQUE  TOPIC_BASE "/historique"    // retained, JSON tableau des 20 dernières
#define TOPIC_REGLAGES    TOPIC_BASE "/reglages"      // retained, JSON de la zone (dashboard -> ESP32)
#define TOPIC_ETAT        TOPIC_BASE "/etat"          // retained, "OK" ou "ALERTE"