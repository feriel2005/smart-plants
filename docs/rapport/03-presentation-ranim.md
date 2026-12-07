# Présentation du Smart Device

## 1. Le produit en une phrase

« Espace plantes connecté » : un objet à base d'ESP32 qui mesure la température, l'humidité et la qualité de l'air autour de plantes,
décide si les conditions sont mauvaises depuis trop longtemps, prévient le propriétaire sur Telegram, affiche l'état et l'historique sur un dashboard,
et dort entre deux mesures pour économiser l'énergie.

## 2. Tâches réalisées par l'objet

Un réveil dure quelques secondes ; il se répète toutes les `periodeMin` minutes (15 par défaut). Dans l'ordre :

| # | Tâche | Module | Détail |
|---|---|---|---|
| 1 | Charger les réglages | `stockage` | Zone idéale lue en Flash, ou valeurs par défaut si la Flash est vide |
| 2 | Se connecter au Wi-Fi | `reseau` | Une seule fois par réveil ; un échec n'arrête pas le cycle (mode hors ligne) |
| 3 | Recevoir de nouveaux réglages | `mqtt_dashboard` | Lecture du message retenu sur `TOPIC_REGLAGES` ; sauvegarde en Flash s'il est valide et différent |
| 4 | Mesurer | `capteurs` | DHT22 (3 essais) et capteur d'air (moyenne de 16 lectures) |
| 5 | Décider | `decision` | Compare à la zone avec hystérésis ; cumule les minutes hors zone ; alerte après `dureeMin` minutes |
| 6 | Prévenir | `telegram` | Un message avec un conseil, un seul par alerte, puis un message de retour à la normale |
| 7 | Mémoriser | `stockage` | Historique daté de 20 lignes en Flash (tampon circulaire) |
| 8 | Publier | `mqtt_dashboard` | Mesure, état et historique sur le broker (messages retenus) |
| 9 | Dormir | `energie` | Deep sleep pendant `periodeMin` minutes |

Le propriétaire dispose de deux interfaces : **Telegram** (réception des alertes) et le **dashboard** (état en cours, historique, modification de la zone idéale).
L'objet ne commande aucun actionneur : il surveille et prévient, il n'arrose ni ne ventile.

Le cycle complet est détaillé dans le diagramme global de la partie Modélisation.

## 3. Architecture matérielle

| Élément | Rôle | Branchement |
|---|---|---|
| Carte ESP32 (DevKit, ESP32 simple, Wi-Fi 2,4 GHz) | Calcul, Wi-Fi, mémoire Flash, deep sleep | |
| Capteur DHT22 | Température et humidité de l'air | GPIO 15 (numérique) |
| Capteur de qualité de l'air (potentiomètre en simulation ; MQ-135 envisagé pour la version finale) | Indice de qualité de l'air, converti de 0 à 4095 en 0 à 100 | GPIO 34 (ADC1) |
| Moniteur série (USB) | Messages de diagnostic et saisie de valeurs en simulation | TX / RX |

Points de conception :

- **ADC1 uniquement** : sur l'ESP32, l'ADC2 devient inutilisable quand le Wi-Fi est actif ; le capteur d'air est donc sur le GPIO 34 (ADC1).
- **Mémoires** : la Flash (NVS) garde réglages et historique, même après coupure de courant ; la mémoire RTC garde les compteurs de décision pendant le deep sleep.
- **Prototype** : l'équipe dispose d'une carte ESP32 réelle ; les capteurs sont simulés dans Wokwi. Un vrai MQ-135 demande alimentation, préchauffage et calibration (voir la partie « Besoins »).

## 4. Communication sans fil

L'objet utilise le **Wi-Fi** (2,4 GHz) ; il est connecté seulement pendant l'éveil. Trois flux passent par cette liaison :

| Flux | Protocole | Destination | Sens |
|---|---|---|---|
| Alertes | HTTPS (API Bot Telegram) | `api.telegram.org` | ESP32 vers téléphone |
| Heure datée | NTP | `pool.ntp.org`, `time.google.com` | serveur vers ESP32 |
| Mesures, état, historique, réglages | **MQTT** sur TCP, port 1883 | `broker.emqx.io` (broker public gratuit) | dans les deux sens |

### 4.1 Pourquoi MQTT

L'ESP32 dort la plupart du temps et ne peut pas répondre à une requête du dashboard. MQTT résout ce problème grâce à un **broker** intermédiaire
et au drapeau **retained** : le broker garde le dernier message de chaque sujet et le rend à tout abonné qui se connecte.

- Le dashboard (WebSocket, port 8083, chemin `/mqtt`) affiche donc la dernière mesure et l'historique **même si l'ESP32 dort**.
- Un réglage envoyé depuis le dashboard attend sur le broker ; l'ESP32 le lit **à son prochain réveil**.

### 4.2 Sujets (topics) et formats

Préfixe commun : `insat/rt3/plantes/<identifiant-équipe>` (défini dans `config.h` et dans le dashboard, identique aux deux endroits).

| Sujet | Sens | Contenu |
|---|---|---|
| `/mesure` | ESP32 vers dashboard | `{"ts":…, "t":…, "h":…, "air":…, "etat":"OK"}` (retained) |
| `/etat` | ESP32 vers dashboard | `"OK"` ou `"ALERTE"` (retained) |
| `/historique` | ESP32 vers dashboard | tableau des 20 dernières lignes, la plus récente en premier (retained) |
| `/reglages` | dashboard vers ESP32 | `{"tMin":…, "tMax":…, "hMin":…, "hMax":…, "airMax":…, "dureeMin":…, "periodeMin":…}` (retained) |

Diagrammes de séquence associés : « changer un réglage » et « alerte » (partie Modélisation).

### 4.3 Choix de réalisation et limites

- **Bibliothèque** : PubSubClient côté ESP32, ArduinoJson pour le JSON, MQTT.js côté dashboard.
- **Identifiant client** : unique à chaque démarrage (adresse de la carte + nombre aléatoire), car le broker public refuse deux clients de même identifiant.
- **Réglages retenus** : le broker les renvoie à chaque réveil ; l'ESP32 ne les prend en compte que s'ils diffèrent de la zone actuelle, ce qui évite d'écrire en Flash à chaque cycle.
- **Validation côté ESP32** : le broker est public, donc n'importe qui connaissant le sujet pourrait y écrire. L'ESP32 refuse les valeurs hors limites
  (par exemple une période de 0 minute) en plus du contrôle fait par le dashboard.
- **Sécurité limitée, assumée** : la connexion MQTT n'est pas chiffrée (port 1883) et le broker est public. Aucune donnée personnelle ne circule : seulement des mesures
  et des réglages, sous un identifiant d'équipe difficile à deviner. Une version commerciale utiliserait un broker privé avec TLS et authentification.
- **Fiabilité** : si la connexion au broker échoue (3 essais), les fonctions renvoient `false` et le cycle continue vers le sommeil ; la mesure reste dans l'historique en Flash.
- **Qualité de service** : la bibliothèque PubSubClient publie en QoS 0 (sans accusé de réception) ; une publication perdue est remplacée au réveil suivant.

Sources :
- Protocole MQTT : https://mqtt.org/
- Bibliothèque PubSubClient : https://github.com/knolleary/pubsubclient
- Broker public EMQX : https://www.emqx.com/en/mqtt/public-mqtt5-broker
