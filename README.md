# Espace plantes connecté (ESP32) : mini-projet Smart Devices RT3 2026-27

Objet connecté ESP32 qui mesure température, humidité et qualité de l'air d'un espace de plantes,
décide (alerte si hors zone idéale pendant plus de X minutes), mémorise en Flash, communique à distance
(MQTT + dashboard, messages Telegram) et dort entre deux mesures (deep sleep).

## Équipe et responsabilités

| Qui | Fichiers du firmware | Diagramme | Partie du compte rendu |
|---|---|---|---|
| Feriel | `capteurs`, `decision`, `telegram`, `reseau` | Activités du traitement | Besoins et public cible |
| Lina | `stockage` | Séquence « consulter l'historique » | Modélisation (assemble tout) |
| Ranim | `mqtt_dashboard` + dossier `dashboard/` | Séquences « changer un réglage » et « alerte » | Présentation du device |
| Ons | `energie`, `firmware.ino` (assemblage) | États veille / réveil | Consommation + tests et captures |

Fichiers PARTAGÉS (modification uniquement par PR + message à l'équipe) : `types.h`, `config.h`.

## Démarrer

1. `git clone <url-du-depot>`
2. Dans `firmware/` : copier `secrets.example.h` en `secrets.h` et remplir (ce fichier n'est jamais commité).
3. Wokwi : créer un projet ESP32, importer **tous** les fichiers de `firmware/` (y compris ton `secrets.h`),
   puis coller `wokwi/diagram.json` et `wokwi/libraries.txt`.
4. Lancer la simulation. Dans le moniteur série, taper `35 50 80` dans les 5 s pour forcer T=35 °C, H=50 %, air=80.

Lien du projet Wokwi partagé : https://wokwi.com/projects/482654772177036289
## Cycle complet

réveil → charger réglages (Lina) → Wi-Fi → nouveaux réglages MQTT (Ranim) → mesure (Feriel) →
décision + Telegram (Feriel) → historique en Flash (Lina) → publication MQTT (Ranim) → deep sleep (Ons)

## Règles de travail

Voir **CONVENTIONS.md** (noms, formats JSON, topics MQTT, workflow Git).

## Broker MQTT

| | |
|---|---|
| Broker | `broker.emqx.io` (public, gratuit) |
| Port ESP32 (TCP) | `1883` |
| Port dashboard (WebSocket) | `8083`, chemin `/mqtt` |
| Préfixe des topics | `insat/rt3/plantes/<nom-equipe>` (défini dans `config.h`) |

Dans `firmware/secrets.h` : `MQTT_HOST "broker.emqx.io"` et `MQTT_PORT 1883`.
Le broker est public : aucune donnée personnelle dans les messages.
## Avancement

- [ ] capteurs / décision / Telegram (Feriel)
- [ ] Flash : réglages + historique (Lina)
- [ ] MQTT + dashboard (Ranim)
- [ ] Deep sleep + assemblage (Ons)
- [ ] Tests ensemble + captures
- [ ] Compte rendu
