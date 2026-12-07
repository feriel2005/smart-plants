# Espace plantes connecté (ESP32) : mini-projet Smart Devices RT3 2026-27

Objet connecté ESP32 qui mesure température, humidité et qualité de l'air d'un espace de plantes,
décide (alerte si hors zone idéale pendant plus de X minutes), mémorise en Flash, communique à distance
(MQTT + dashboard, messages Telegram) et dort entre deux mesures (deep sleep).

**Plateforme retenue : ESP32 simple + simulation Wokwi.** Pas d'ESP32-S3 : pas de YOLO (point D).

## Équipe et responsabilités (mise à jour)

| Qui | Firmware | Diagramme | Compte rendu | **Simulation / tests** |
|---|---|---|---|---|
| Feriel | `capteurs`, `decision`, `telegram`, `reseau` | Activités du traitement | Besoins et public cible + **5. Simulation Wokwi : principe et limites** | Protocole T2 à T9 (capteurs, décision, Telegram, Wi-Fi), remis à Ons |
| Lina | `stockage` | Séquence « consulter l'historique » + cycle global | Modélisation (assemble tout) + **ESP-IDF** (à confirmer) + **Modèle IA, partie théorique** (à confirmer) | Scénarios et preuves existantes T10 et T11 (Flash) |
| Ranim | `mqtt_dashboard` (**.h + .cpp**) + `dashboard/` | Séquences « changer un réglage » et « alerte » | Présentation du device | Scénarios T12 et T13 (MQTT, réglage à distance) |
| Ons | `energie`, `firmware.ino` (assemblage) + **mode simulation du sommeil** | États veille / réveil | Consommation + tests et captures | **Propriétaire du projet Wokwi partagé**, exécution et collecte des preuves de tous les tests, intégration, mesure réelle de consommation sur carte |

Répartition convenue : chaque membre fournit ses modules, documents et scénarios ; Ons centralise l’exécution des tests, les captures dans `docs/tests/<module>/` et la synthèse. Protocole Feriel : [T2 à T9](docs/tests/feriel/README.md).

Fichiers PARTAGÉS (modification uniquement par PR + message à l'équipe) : `types.h`, `config.h`.

## Simulation Wokwi

Lien du projet Wokwi partagé : https://wokwi.com/projects/482654772177036289 (propriétaire : Ons)

### Ce que Wokwi valide, et ce qu'il ne valide pas

| Fonction | Dans Wokwi |
|---|---|
| Lecture capteurs (DHT22, potentiomètre, saisie série), décision, Telegram, Wi-Fi, NTP | Testables ; Telegram réel uniquement avec secrets et réseau protégés |
| Flash (`Preferences`), historique, limite de 20 lignes | Oui, **dans une même exécution** (voir ci-dessous) |
| MQTT et dashboard | Oui (broker public) |
| Deep sleep réel, mémoire RTC, cause de réveil | **Non fiable** : le deep sleep se comporte comme un redémarrage |
| Consommation en sommeil | **Impossible** : mesure sur la vraie carte |

### Mode simulation du sommeil (à ajouter par Ons)

Dans Wokwi, le deep sleep équivaut à un reset : la mémoire RTC (`RTC_DATA_ATTR`) peut être perdue, donc le cumul
hors zone de `decision.cpp` et le compteur de réveils ne sont pas testables tels quels. On ajoute un drapeau :

- `config.h` (fichier partagé, par PR) : `#define SIMULATION_WOKWI 1` (mettre 0 pour la vraie carte)
- `energie.cpp` : si `SIMULATION_WOKWI`, `dormir()` coupe le Wi-Fi puis attend `SLEEP_DEMO_SECONDES` avec `delay()` et **retourne** ; sinon deep sleep réel
- `firmware.ino` : le contenu de `setup()` passe dans `static void cycle()`, appelée par `loop()` en simulation et par `setup()` sur la carte

Ainsi les variables « RTC » se comportent comme des variables normales pendant la simulation, et le même code part sur la carte sans modification.

### Persistance Flash en simulation

Ne pas compter sur « arrêter puis relancer la simulation » pour tester la Flash (T10) : l'état de la Flash simulée n'est pas garanti
d'une exécution à l'autre. Utiliser le test de Lina (`ESP.restart()` dans une même exécution).

### Carte réelle (ESP32 simple)

Points visés : B (plateforme matérielle), C (VS Code + ESP-IDF) et la mesure de consommation en sommeil.
Voir `docs/rapport/04-consommation-tests-ons.md` pour la méthode.

## Démarrer

1. `git clone <url-du-depot>`
2. Dans `firmware/` : copier `secrets.example.h` en `secrets.h` et remplir (ce fichier n'est jamais commité).
3. Wokwi : ouvrir le projet partagé, ou créer un projet ESP32 et importer **tous** les fichiers de `firmware/` (avec un fichier `secrets.h` local contenant uniquement des valeurs fictives en environnement public),
   puis coller `wokwi/diagram.json` et `wokwi/libraries.txt`. Ne jamais importer de vrais secrets dans un projet ou une passerelle Wokwi publics ; privilégier un environnement privé ou la carte réelle.
4. Lancer la simulation. Dans le moniteur série, taper `35 50 80` dans les 5 s après l’invite `[SIM]` pour forcer T=35 °C, H=50 %, air=80.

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

## État du dépôt (archives comparées, 7 décembre 2026)

| Élément | Où | État |
|---|---|---|
| capteurs, decision, telegram, reseau, diagramme activités | `main` | Code et diagrammes présents ; rapports et protocole Feriel disponibles ; validation par Ons |
| stockage + test + 2 diagrammes + rapport 02 (partiel) | `main` et `feat/stockage-lina` | Contenu identique dans les archives |
| energie + `firmware.ino` + rapport 04 + diagramme états | `feat/energie-ons` | Prêt, **pas encore fusionné** |
| dashboard (page HTML) | `main` et `feat/dashboard-historique-ranim` | HTML identique ; `ranime-dashboard` contient une ancienne version |
| **`mqtt_dashboard.cpp`** | Absent des cinq archives | **Manquant : `firmware.ino` ne peut pas se lier sans lui** |

À corriger : le dashboard utilise `TOPIC_BASE = ".../ranimtest"` alors que `config.h` définit `".../equipeX"`.
Choisir UN identifiant d'équipe unique et l'écrire aux deux endroits.

## Avancement

- [x] capteurs / décision / Telegram / réseau (Feriel) : code dans `main`
- [x] Flash : réglages + historique (Lina) : présent dans main
- [ ] MQTT : firmware `mqtt_dashboard.cpp` (Ranim) ; dashboard HTML fait
- [x] Deep sleep + assemblage (Ons) : branche prête
- [ ] Mode simulation du sommeil (Ons)
- [ ] Intégration des fichiers encore manquants (Ons et Ranim), puis tests et captures par Ons
- [ ] Mesure de consommation sur carte réelle
- [ ] ESP-IDF sur carte réelle (C)
- [ ] Compte rendu
