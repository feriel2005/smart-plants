# Protocole de validation — module MQTT (T12 et T13)

**Responsable : Ranim.** Scénarios prêts ; statut initial : **à exécuter**, aucun résultat n'est écrit avant d'avoir été observé.
Captures à déposer dans ce dossier (`docs/tests/mqtt/`) ; ne jamais montrer `secrets.h` sur une capture.

## Préparation

1. Projet Wokwi **séparé** (ne pas toucher au projet partagé d'Ons) : ESP32 simple, `sketch.ino` remplacé par [`test_mqtt.ino`](test_mqtt.ino).
2. Importer `mqtt_dashboard.h`, `mqtt_dashboard.cpp`, `types.h`, `config.h` et un `secrets.h` local (`MQTT_HOST "broker.emqx.io"`, `MQTT_PORT 1883`, SSID `Wokwi-GUEST`).
   Les autres modules ne sont pas nécessaires : le sketch fournit des mesures fictives.
3. `libraries.txt` : `PubSubClient` et `ArduinoJson`.
4. Ouvrir `dashboard/index.html` dans un navigateur. Son `TOPIC_BASE` doit être **identique** à celui de `config.h`
   (le sketch l'affiche au démarrage). Le broker est public : garder l'identifiant d'équipe unique.
5. Moniteur série à 115200 bauds. Commandes (une lettre puis Entrée) : `a` mesure en ALERTE, `o` mesure OK, `h` historique de 3 lignes,
   `r` réception des réglages, `?` aide.

## T12 — Publication MQTT (ESP32 vers dashboard)

| Étape | Action | Attendu (moniteur série) | Attendu (dashboard) | Résultat |
|---|---|---|---|---|
| 1 | `a` | `[MQTT] connecte a broker.emqx.io:1883`, `mesure publiee, etat publie`, `-> true` | T = 35 °C, air = 80 en rouge, état ALERTE | À exécuter |
| 2 | `o` | `mesure publiee, etat publie`, `-> true` | T = 22 °C, état OK, cartes vertes | À exécuter |
| 3 | `h` | `historique publie (3 lignes, … octets)`, `-> true` | tableau de 3 lignes, la plus récente en premier, la ligne ALERTE en rouge | À exécuter |
| 4 | Fermer puis rouvrir la page du dashboard (le sketch reste inactif) | rien | les dernières valeurs réapparaissent aussitôt : messages **retained** | À exécuter |
| 5 | Mauvais `MQTT_HOST` dans `secrets.h`, puis `a` | 3 × `echec connexion (rc=…)`, `-> false`, le sketch ne se bloque pas | sans objet | À exécuter |

## T13 — Réglage à distance (dashboard vers ESP32)

| Étape | Action | Attendu (moniteur série) | Résultat |
|---|---|---|---|
| 1 | `r` sans rien changer sur le dashboard (valeurs par défaut) | `reglages identiques : rien a faire` ou `aucun reglage recu`, `-> false (rien de nouveau)` | À exécuter |
| 2 | Dashboard : `tMax` = 30, bouton d'envoi, puis `r` | `NOUVEAUX reglages recus`, `-> true (nouveaux)`, zone affichée `T 18.0-30.0` | À exécuter |
| 3 | `r` une deuxième fois | `reglages identiques`, `-> false` : le message retenu ne déclenche pas une nouvelle écriture à chaque réveil | À exécuter |
| 4 | Valeur absurde envoyée à la main (client MQTTX Web, WebSocket `broker.emqx.io`, port 8083, chemin `/mqtt`) sur `<TOPIC_BASE>/reglages` : `{"tMin":18,"tMax":28,"hMin":40,"hMax":70,"airMax":60,"dureeMin":30,"periodeMin":0}`, puis `r` | `reglages refuses (valeurs hors limites)`, `aucun reglage recu`, `-> false`, zone inchangée | À exécuter |
| 5 | Remettre des réglages valides depuis le dashboard | `NOUVEAUX reglages recus` au `r` suivant | À exécuter |

Le dashboard refuse déjà ces valeurs dans le formulaire (étape 4 sert à prouver que **l'ESP32 se protège aussi**, car le broker est public).
La sauvegarde en Flash après réception (`sauverZone`) appartient au module de Lina : elle est vérifiée en test d'intégration avec `firmware.ino`.

## Captures à fournir

`t12-serie.png`, `t12-dashboard.png`, `t13-serie.png`, `t13-dashboard.png` (noms à adapter), puis remplacer « À exécuter » par « Réussi » ou « Échec : … ».
