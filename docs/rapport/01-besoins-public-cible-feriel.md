# Besoins et public cible

## 1. Le problème

Un espace de plantes n'est pas un environnement naturel : la température et l'air sec d'une maison, d'un local ou d'une petite serre
s'écartent vite de ce que les plantes supportent, et les dégâts arrivent **sans que personne ne soit là pour les voir**.

Chiffres sourcés (extension universitaire, Université du Nebraska-Lincoln, guide G2205 sur les plantes d'intérieur) :

- la plupart des plantes d'intérieur (hors succulentes) sont **endommagées quand l'humidité relative passe sous 20 %** ;
- l'intervalle conseillé est **40 à 60 %**, et les symptômes de l'air trop sec sont le dessèchement et l'enroulement des feuilles ;
- la même source conseille des températures de jour autour de 21 à 24 °C plutôt que dans les 27 °C et plus.

Une deuxième source (Purdue Extension) explique le mécanisme : une chaleur associée à un air sec fait perdre de l'eau aux feuilles plus vite que les racines
n'en absorbent, si bien que les feuilles s'affaissent et brunissent sur les bords **même quand la terre est humide**. L'arrosage seul ne suffit donc pas :
il faut surveiller l'air.

Sources :
- https://extensionpubs.unl.edu/publication/g2205/na/html/view
- https://www.purdue.edu/hla/sites/yardandgarden/thirst-aid-for-houseplants/

Notre zone par défaut (T 18 à 28 °C, H 40 à 70 %) reprend ces ordres de grandeur ; elle est réglable pour s'adapter à l'espèce.

> Limite honnête : nous n'avons pas trouvé de chiffre en dinars sur le coût des plantes perdues. Les chiffres ci-dessus donnent le **seuil de dégât**, pas son coût.

### 1.1 Pourquoi ce besoin est réel (et à quel point)

Trois faits se combinent :

1. **Le dégât peut passer inaperçu** : une pièce fermée en plein été ou un air chauffé en hiver peuvent sortir de la zone de confort des plantes pendant l'absence du propriétaire.
2. **Le dégât est invisible à l'arrosage** : la terre peut être humide pendant que les feuilles se dessèchent (source Purdue). Un simple « rappel d'arrosage » ne répond donc pas au problème.
3. **Les produits existants mesurent mais n'expliquent pas** : d'après sa fiche, le Sonoff notifie un dépassement de seuil, sans mention de durée cumulée ni de conseil (voir §4).

## 2. Le public précis

**Le propriétaire d'un coin de plantes sensibles** : plantes d'intérieur d'une maison ou d'un appartement, petite serre familiale, ou local qui accueille des plantes
(bureau, boutique, pépinière de petite taille). Pourquoi lui :

- il n'est **pas toujours présent** (travail, voyages, week-ends) alors que la chaleur d'été ou un chauffage peut dégrader les conditions ambiantes ;
- il a un smartphone et utilise déjà Telegram ;
- il n'a ni l'envie ni le budget d'une installation de serre professionnelle.

## 3. Besoins identifiés

- Être **prévenu sur le téléphone**, sans être spammé (un seul message par alerte, pas une notification à chaque mesure).
- **Zone idéale réglable** selon l'espèce, depuis le téléphone ou le dashboard.
- **Surveillance sans présence** : mesure automatique, historique consultable à distance.
- Recevoir **un conseil concret** (aérer, ombrager, arroser, brumiser) et pas seulement un chiffre.
- Ne pas changer de pile ou recharger tous les jours : d'où le sommeil profond entre deux mesures.

## 4. Existant et notre différence

Deux produits du commerce, de natures différentes :

| | Sonoff SNZB-02P | Xiaomi Mi Flora | Notre objet |
|---|---|---|---|
| Ce qu'il mesure | Température et humidité de l'**air** (±0,2 °C, ±2 % HR d'après la fiche) | Humidité et fertilité du **sol**, lumière, température | Température, humidité et qualité de l'**air** |
| Alerte | Notification quand un seuil est dépassé | Application « Flower Care » qui indique l'état de la plante | Alerte lorsque le cumul estimé des périodes de mesure hors zone atteint X minutes |
| Conseil | Non mentionné sur la fiche | Application avec base d'espèces et conseils d'entretien | Message avec conseil adapté à la grandeur concernée |
| Connexion | Zigbee : nécessite une **passerelle** | **Bluetooth** à portée limitée | **Wi-Fi** direct vers le routeur |
| Alimentation | Pile (jusqu'à 4 ans d'après la fiche) | Pile bouton CR2032 (jusqu'à un an d'après les revendeurs) | Alimentation USB (le sommeil profond réduit la consommation) |
| Prix | 16,90 $ sur le site du fabricant, passerelle en plus | Prix non relevé en Tunisie (produit vendu à l'étranger) | Environ 114 à 132 TND (voir §5) |

Sources :
- Sonoff : https://sonoff.tech/product/gateway-and-sensors/snzb-02p/
- Mi Flora : https://github.com/emericg/WatchFlower/blob/master/docs/ropot-ble-api.md (mesures, Bluetooth à portée limitée) et
  https://next.openhab.org/addons/bindings/bluetooth.miflora/ (grandeurs mesurées : température, éclairement, humidité et conductivité du sol)

**Les deux produits sont complémentaires de notre objet, pas identiques.** Le Mi Flora regarde le **sol** ; le Sonoff regarde l'**air** mais sans conseil mentionné sur sa fiche.
Notre objet surveille l'**air** (température, humidité, qualité) et prévient à distance par Wi-Fi.
Le Mi Flora mesure en revanche des choses que nous ne mesurons pas (humidité du sol, lumière, fertilité) : c'est une limite de notre version,
et une évolution possible serait d'ajouter un capteur d'humidité du sol.

Notre apport : **la durée cumulée hors zone** (estimée à partir des mesures successives, sans surveillance continue entre deux réveils), le **conseil concret** dans le message,
le **réglage à distance** de la zone par plante, et une connexion **Wi-Fi** (suivi à distance sans passerelle ni portée Bluetooth).
Un objet du commerce reste plus abouti sur la précision et la durée de pile ; nous le disons clairement.

## 5. Coût et prix en dinars

Budget indicatif en dinars tunisiens, à partir des prix affichés sur les fiches des vendeurs consultées le 7 décembre 2026. Les promotions et disponibilités peuvent changer ; certains articles sont hors stock. Livraison, alimentation secteur et adaptations éventuelles non incluses. Le coût est celui du **produit final** (avec les vrais capteurs), même si notre prototype simule les capteurs
dans Wokwi et n'utilise pas ces achats.

| Composant | Prix (TND) | Source |
|---|---|---|
| Carte ESP32-WROOM-32 (CP2102), prix promo | 28,500 | [Tuni Smart Innovation](https://tuni-smart-innovation.com/products/carte-de-developpement-esp-wroom-32-wifi-plus-bluetooth-dual-core-cp2102) |
| Capteur DHT22 (température + humidité) | 15,000 | [Souilah Électronique](https://souilah-electronique.tn/modules-et-capteurs/60-module-capteur-dht22-temperature-et-humidite.html) |
| Capteur de qualité de l'air MQ-135, prix promo | 9,900 | [2B Trading](https://2btrading.tn/capteurs/1794-module-mq-135-mq135-pour-arduino.html) |
| Kit prototype : plaque d'essai 830 points + module d'alimentation + 65 fils | 19,475 | [Electronic Shop](https://es-online.tn/index.php/produit/kit-breadboard-830-65-fils-module-alimentation) (hors stock) |
| Câble USB de données (exemple micro-USB, selon la carte) | 5,900 | [Tunisianet](https://www.tunisianet.com.tn/chargeurs-et-cables-pour-telephones/36310-cable-remax-usb-vers-micro-usb-noir.html) (hors stock) |
| Boîtier plastique 21×13×11 cm | 9,000 | [Didactico](https://didactico.tn/produit/boitier-plastique-mm-21x13x11/) |
| **Total** | **87,775** | |

**Estimation de prix de vente** = total des composants × (1 + marge) :

> marge de 30 à 50 % pour l'assemblage et le service (le boîtier est déjà compté).

Avec un coût de 87,775 TND : 87,775 × 1,3 ≈ **114 TND** et 87,775 × 1,5 ≈ **132 TND**.
Estimation de prix de vente : **environ 114 à 132 TND**. À comparer au Sonoff (16,90 $) **plus** sa passerelle Zigbee, qu'il faut acheter en plus.

## 6. Ce que l'objet fait, et ne fait pas

L'objet **surveille, décide et prévient automatiquement**, mais il **n'agit pas** sur l'environnement : il n'arrose pas, n'humidifie pas l'air et ne refroidit pas.
L'action reste à l'utilisateur, guidée par le conseil du message (« aérer », « ombrager », « brumiser »).

Évolution possible (non réalisée dans ce projet) : ajouter des **actionneurs** pilotés par l'ESP32 via un relais (pompe d'arrosage, ventilateur, humidificateur),
avec les mêmes décisions que celles qui déclenchent l'alerte. Ce choix de rester sur l'alerte garde le dispositif simple, sans risque lié à un actionneur d'arrosage ou de chauffage autonome et relativement simple à prototyper.

## Note sur l'énergie
La consommation et l'autonomie sont traitées dans la partie « Consommation » (Ons).

**Périmètre matériel :** l’équipe dispose d’une carte ESP32 ; les capteurs sont simulés dans Wokwi. Le budget concerne une version matérielle envisagée, pas les achats effectivement réalisés. Un vrai MQ-135 nécessite alimentation, préchauffage, calibration et adaptation de la tension de sortie à l’ADC de l’ESP32. L’indice 0–100 du prototype ne constitue pas une mesure réglementaire de qualité de l’air.
