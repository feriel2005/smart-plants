# Consommation, tests et captures

## 1. Consommation

### 1.1 Principe
Un ESP32 qui reste allumé en Wi-Fi consomme de l'ordre de 100 mA en continu. Notre objet n'a besoin d'agir que toutes les `periodeMin` minutes (15 par défaut) : il se réveille, fait un cycle complet (environ 8 s), puis entre en **deep sleep**. Dans cet état, le processeur et la radio sont coupés ; seule l'horloge RTC reste active pour programmer le réveil, et la mémoire RTC (compteurs de `decision.cpp`) est conservée.

Le courant moyen se calcule ainsi :

> I_moyen = (Q_éveil + I_sommeil × t_sommeil) / T_cycle

avec `Q_éveil` la charge consommée pendant l'éveil (en mA·s), et `T_cycle = periodeMin × 60 s`.

### 1.2 Durée et charge d'un réveil
Les durées viennent de notre code (`capteurs.cpp`, `reseau.cpp`, `firmware.ino`). Les courants sont des **valeurs typiques de la fiche technique de l'ESP32**, arrondies : ce sont des estimations, pas des mesures (Wokwi ne mesure pas la consommation).

| Phase | Durée | Courant | Charge (mA·s) |
|---|---|---|---|
| Démarrage + initialisation (CPU seul) | 0,3 s | 50 mA | 15 |
| Connexion Wi-Fi (`connecterWiFi`) | 3,0 s | 120 mA | 360 |
| Réglages MQTT (`mqttRecevoirReglages`) | 1,0 s | 100 mA | 100 |
| Mesure : attente DHT22 de 2 s + 16 lectures ADC | 2,1 s | 60 mA | 126 |
| Heure NTP + publication MQTT | 1,5 s | 110 mA | 165 |
| **Total éveil** | **7,9 s** | **97 mA en moyenne** | **766** |

Cas particuliers qui rallongent l'éveil :
- **Envoi d'une alerte Telegram** : environ +1,5 s à 110 mA, soit +165 mA·s (+22 %), uniquement quand une alerte part.
- **DHT22 en échec** : jusqu'à 3 essais espacés de 2 s, soit environ +6 s.
- **Wi-Fi absent** : attente jusqu'à 15 s (timeout de `connecterWiFi`).
- **`SIMULATION_SERIE = 1`** : +5 s d'attente de saisie au clavier. Cette option ne sert qu'en simulation et doit être mise à 0 dans la version finale.

### 1.3 Courant moyen et autonomie (période de 15 min)
On compare trois situations, sur une batterie Li-ion 18650 de 2000 mAh dont on compte 80 % d'utilisables (1600 mAh), sans tenir compte du rendement du régulateur.

| Situation | Courant en sommeil | Courant moyen | Autonomie |
|---|---|---|---|
| Sans deep sleep (toujours éveillé, Wi-Fi) | : | ≈ 100 mA | ≈ 16 h |
| Deep sleep, carte dédiée (ESP32 seul + DHT22) | 0,06 mA (10 µA + 50 µA DHT22) | ≈ 0,91 mA | ≈ 73 jours |
| Deep sleep sur carte DevKit | ≈ 5 mA (régulateur et puce USB-série) | ≈ 5,9 mA | ≈ 11 jours |

Détail du calcul pour la carte dédiée : (766 + 892,1 × 0,06) / 900 = 0,91 mA, puis 1600 / 0,91 ≈ 1760 h ≈ 73 jours.

**Lecture :** le deep sleep divise la consommation moyenne par environ 110 sur une carte dédiée. Sur une carte DevKit, le gain est limité par les composants de la carte (régulateur AMS1117, convertisseur USB-série), qui consomment même quand l'ESP32 dort : le DevKit convient pour le prototype, pas pour un produit sur batterie.

### 1.4 Effet de la période de mesure (carte dédiée)

| `periodeMin` | Courant moyen | Autonomie (1600 mAh) |
|---|---|---|
| 5 min | ≈ 2,6 mA | ≈ 25 jours |
| 15 min | ≈ 0,91 mA | ≈ 73 jours |
| 30 min | ≈ 0,49 mA | ≈ 137 jours |
| 60 min | ≈ 0,27 mA | ≈ 245 jours |

La période est réglable à distance depuis le dashboard : l'utilisateur choisit lui-même son compromis entre réactivité de l'alerte et autonomie.

### 1.5 Leviers d'optimisation
- **Retirer l'attente de 5 s de simulation** (`SIMULATION_SERIE = 0`) : environ 40 % de charge d'éveil en moins.
- **Se connecter au Wi-Fi seulement quand c'est utile** : l'éveil le plus coûteux est celui de la radio. Un cycle sans besoin de publication pourrait l'éviter, mais cela changerait le cycle défini dans le README (à décider en équipe).
- **Réduire la fréquence du CPU** (80 MHz au lieu de 240 MHz) : gain modeste, mais gratuit pendant l'attente du DHT22.
- **Capteur d'air :** en simulation c'est un potentiomètre. Un vrai capteur de type MQ-135 a une résistance chauffante qui consomme environ 150 mA en continu : elle annulerait tout le gain du deep sleep. Il faudrait alors l'alimenter par un transistor, uniquement pendant la mesure (avec un temps de préchauffage à ajouter à l'éveil), ou choisir un capteur numérique basse consommation.

### 1.6 Limites de cette étude
Les courants sont des valeurs typiques de fiche technique et le temps de connexion Wi-Fi dépend du réseau. Pour la version finale, il faudrait mesurer avec un multimètre ou un analyseur de courant sur la vraie carte.

TODO : citer la fiche technique ESP32 d'Espressif (tableau de consommation) avec le lien, et la fiche du DHT22 pour le courant de repos.

---

## 2. Tests et captures

### 2.1 Méthode
- Simulation sur Wokwi avec les fichiers de `firmware/`.
- Pour forcer des valeurs, on tape `T H A` dans le moniteur série dans les 5 s qui suivent le réveil (ex. `35 50 80`).
- Pour ne pas attendre 15 minutes entre deux réveils, on active `SLEEP_DEMO_SECONDES` dans `energie.cpp` (sommeil de 20 s). Le cumul hors zone de `decision.cpp` ajoute quand même `periodeMin` à chaque réveil, donc la logique d'alerte se teste normalement.
- Zone par défaut : T 18 à 28 °C, H 40 à 70 %, air maximal 60, `dureeMin` = 30, `periodeMin` = 15, marges d'hystérésis 1 °C, 3 % et 5.
- Chaque capture est enregistrée dans `docs/tests/<module>/` et nommée comme dans la colonne « Capture ».

### 2.2 Cas de test

| N° | Module | Scénario | Entrée | Résultat attendu | Capture |
|---|---|---|---|---|---|
| T1 | energie / firmware | Cycle complet et retour au sommeil | aucune saisie | Messages `[FIRMWARE] reveil n°1`, puis `[ENERGIE] deep sleep`, puis après le réveil `reveil n°2` (le compteur RTC survit) | `firmware/t1-cycle.png` |
| T2 | decision | Valeurs normales | `24 55 30` | Aucune alerte, pas de message Telegram | `decision/t2-normal.png` |
| T3 | decision | Hors zone, durée pas encore atteinte | `35 50 80` au 1er réveil | Cumul à 15 min, pas de Telegram | `decision/t3-cumul.png` |
| T4 | decision / telegram | Hors zone, durée atteinte | `35 50 80` au 2e réveil | Un seul message Telegram avec les deux conseils (chaleur et air) | `telegram/t4-alerte.png` |
| T5 | decision | Pas de renvoi de l'alerte | `35 50 80` au 3e réveil | Aucun nouveau message | `decision/t5-pas-de-spam.png` |
| T6 | decision | Hystérésis | `27.5 50 30` après l'alerte | Toujours hors zone (27,5 > 28 − 1), pas de retour à la normale | `decision/t6-hysteresis.png` |
| T7 | decision / telegram | Retour à la normale | `24 55 30` | Message « Tout est revenu dans la zone idéale » | `telegram/t7-retour.png` |
| T8 | capteurs / firmware | DHT22 en échec (fil SDA débranché dans Wokwi, aucune saisie) | : | 3 messages `[DHT] lecture echouee`, puis mesure invalide, pas d'historique, retour au sommeil | `capteurs/t8-dht-ko.png` |
| T9 | reseau / firmware | Wi-Fi absent (mauvais SSID dans `secrets.h`) | : | `Wi-Fi : ECHEC`, le cycle continue, `ts = 0`, pas de publication MQTT | `reseau/t9-hors-ligne.png` |
| T10 | stockage | Persistance Flash | Arrêter puis relancer la simulation | Réglages et historique toujours présents | `stockage/t10-flash.png` |
| T11 | stockage | Limite de l'historique | 21 réveils ou plus | Au plus 20 lignes, la plus récente en premier | `stockage/t11-historique.png` |
| T12 | mqtt_dashboard | Mesure et historique publiés | Cycle complet avec Wi-Fi | Messages retained sur `/mesure`, `/etat`, `/historique` | `mqtt/t12-publication.png` |
| T13 | mqtt_dashboard / stockage | Réglage à distance | Publier `periodeMin` = 1 sur `/reglages` | `nouveaux reglages recus`, sauvegarde en Flash, réveil suivant avec la nouvelle période | `mqtt/t13-reglage.png` |
| T14 | energie | Durée d'éveil | Cycle normal | Ligne `[ENERGIE] duree d'eveil` proche de l'estimation de 7,9 s (hors attente de saisie de 5 s) | `energie/t14-duree-eveil.png` |

Les tests T10 à T13 dépendent des modules de Lina et de Ranim, et ne seront faisables que lorsque leurs fichiers seront dans le dépôt.

### 2.3 Résultats
À remplir après exécution : pour chaque test, indiquer réussi ou échoué, puis insérer la capture et un commentaire d'une ligne (écart éventuel, correction apportée).

| N° | Résultat | Commentaire |
|---|---|---|
| T1 | | |
| T2 | | |
| ... | | |
