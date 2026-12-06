# Modélisation

Ce chapitre rassemble les diagrammes du projet. Chaque diagramme a sa source PlantUML (`.puml`)
et son export (`.png`) dans `docs/diagrammes/`. Il commence par une vue d'ensemble du cycle,
puis détaille chaque partie : traitement d'une mesure, mémoire Flash, échanges à distance et énergie.

| # | Diagramme | Type | Auteure | Fichier |
|---|---|---|---|---|
| 1 | Cycle global d'un réveil | Activités (couloirs) | Lina | `cycle-global` |
| 2 | Traitement d'une mesure | Activités | Feriel | `activites-traitement` |
| 3 | Consulter l'historique | Séquence | Lina | `sequence-consulter-historique` |
| 4 | Changer un réglage depuis le dashboard | Séquence | Ranim | _à venir_ |
| 5 | Alerte | Séquence | Ranim | _à venir_ |
| 6 | Veille / réveil | États | Ons | _à venir_ |

## 1. Vue d'ensemble : le cycle global d'un réveil

![Cycle global](../diagrammes/cycle-global.png)

L'ESP32 ne tourne pas en continu : il fait un **cycle court puis se rendort**. Chaque couloir du diagramme
est un module du firmware et indique qui l'a réalisé, ce qui montre comment les quatre parties s'assemblent.

1. **Réveil** : à la fin du deep sleep, le programme repart de zéro (`setup()`), car la RAM a été effacée.
2. **Chargement des réglages** depuis la Flash (`chargerZone()`). Au premier démarrage, les valeurs par défaut sont utilisées.
3. **Connexion Wi-Fi** une seule fois, puis lecture de l'heure par NTP pour horodater la mesure.
4. **Réglages à distance** : si le dashboard a publié une nouvelle zone sur MQTT, elle est enregistrée en Flash (`sauverZone()`).
5. **Mesure** (DHT22 + capteur d'air), puis **décision** : alerte Telegram si une grandeur reste hors zone plus de X minutes.
6. **Mémorisation** de la mesure dans l'historique en Flash, puis **publication MQTT** de la mesure, de l'état et des 20 dernières lignes.
7. **Deep sleep** pendant `periodeMin` minutes.

Deux mémoires survivent au sommeil : la **mémoire RTC** garde les compteurs de la décision (ils changent à chaque réveil),
la **Flash** garde les réglages et l'historique (ils doivent aussi survivre à une coupure de courant).

## 2. Traitement d'une mesure (Feriel)

![Activités du traitement](../diagrammes/activites-traitement.png)

_Explication à reprendre de la partie de Feriel : hystérésis, durée cumulée hors zone, un seul message par alerte._

## 3. Mémoire Flash et consultation de l'historique (Lina)

### 3.1 Ce qui est stocké

Le module `stockage` utilise la bibliothèque **Preferences** du core ESP32. Elle écrit dans la partition
**NVS** (*Non-Volatile Storage*) de la Flash, sous le namespace `plantes`.

| Clé | Contenu | Taille | Écrit quand |
|---|---|---|---|
| `zone` | Réglages : zone idéale T / H / air, durée X, période de mesure | ~32 octets | seulement si un nouveau réglage arrive et qu'il est différent |
| `hist` | Historique : 20 lignes `{ts, t, h, air, alerte}` + 2 index | ~404 octets | une fois par réveil |

**Tampon circulaire.** L'historique garde au plus 20 lignes (`HISTORIQUE_MAX`). Un index `prochain` indique
la case à écrire ; quand le tableau est plein, la nouvelle mesure remplace la plus ancienne. À la lecture,
`lireHistorique()` remonte à partir de la case la plus récente : les lignes sortent donc **de la plus récente à la plus ancienne**,
dans l'ordre attendu par le dashboard.

**Horodatage.** Chaque ligne porte `ts`, l'heure en secondes depuis 1970 (UTC), obtenue par NTP. Si l'heure
n'a pas pu être obtenue, `ts = 0` et le dashboard affiche « heure inconnue » au lieu d'une date fausse.

### 3.2 Robustesse

- **Réglages incohérents refusés** : `sauverZone()` vérifie la zone avant d'écrire (tMin < tMax, humidité entre 0 et 100 %,
  période entre 1 et 1440 minutes...). Un mauvais réglage envoyé depuis le dashboard, comme une période de 0 minute
  qui ferait réveiller l'ESP32 en boucle, ne peut donc pas bloquer l'appareil.
- **Données absentes ou d'un ancien format** : chaque bloc contient un numéro de version et sa taille est contrôlée.
  Si `types.h` change, l'ancien contenu est ignoré et le programme repart des valeurs par défaut au lieu de lire des octets décalés.
- **Usure de la Flash** : une cellule Flash supporte environ 100 000 cycles d'effacement. On écrit au plus une fois par réveil
  (soit 96 écritures par jour avec une période de 15 minutes), jamais dans une boucle, et les réglages ne sont réécrits
  que s'ils ont changé. De plus, la NVS répartit elle-même les écritures sur plusieurs pages.

### 3.3 Séquence « consulter l'historique »

![Séquence consulter l'historique](../diagrammes/sequence-consulter-historique.png)

Un ESP32 en deep sleep ne peut pas répondre à une requête. La consultation passe donc par le **broker MQTT** :

- à chaque réveil, l'ESP32 ajoute la mesure en Flash, relit les 20 dernières lignes et les publie sur `TOPIC_HISTORIQUE`
  avec le drapeau **retained** ; le broker garde ce dernier message ;
- quand le propriétaire ouvre le dashboard, la page s'abonne au topic et reçoit aussitôt le message retenu,
  **même si l'ESP32 dort** ;
- si l'ESP32 se réveille pendant que la page est ouverte, la nouvelle liste arrive en direct.

La Flash est la mémoire de référence (elle survit à une coupure de courant), le broker n'en garde qu'une copie pour l'affichage.

### 3.4 Tests du module

Le sketch `docs/tests/stockage/test_stockage.ino` vérifie, sur deux démarrages séparés par un redémarrage de l'ESP32 (RAM effacée) :
zone par défaut si la Flash est vide, refus d'une zone incohérente, conservation des réglages et de l'historique après le redémarrage,
ordre « plus récente en premier », limite de 20 lignes et écrasement des plus anciennes.
Capture du moniteur série : `docs/tests/stockage/capture-test-stockage.png`.

## 4. Changer un réglage depuis le dashboard (Ranim)

_Diagramme et explication à ajouter par Ranim._

## 5. Alerte (Ranim)

_Diagramme et explication à ajouter par Ranim._

## 6. États veille / réveil (Ons)

_Diagramme et explication à ajouter par Ons._
