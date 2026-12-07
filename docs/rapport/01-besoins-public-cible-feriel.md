# Simulation sur Wokwi : principe et limites

## 1. Pourquoi simuler

Le simulateur Wokwi exécute **le même firmware** que la carte, sur une ESP32 virtuelle. Il permet à quatre personnes de développer et tester en parallèle,
sans attendre la carte réelle ni abîmer de matériel. Les capteurs sont des composants virtuels : on règle leur valeur à la souris.

## 2. Circuit simulé

| Composant | Broche | Rôle |
|---|---|---|
| DHT22 | GPIO 15 | Température et humidité |
| Potentiomètre | GPIO 34 (ADC1) | Indice de qualité de l'air (0 à 4095 converti en 0 à 100) |
| Moniteur série | TX/RX | Messages `[DHT]`, `[DECISION]`, `[TG]`… et saisie `T H A` |

Le GPIO 34 est sur l'ADC1 : l'ADC2 est inutilisable quand le Wi-Fi est actif.

## 3. Comment on fait varier les capteurs

1. **Curseurs Wokwi** : on clique sur le DHT22 et le potentiomètre pour régler leur valeur.
2. **Saisie série `T H A`** (option `SIMULATION_SERIE = 1`) : au réveil, on a 5 s pour taper par exemple `35 50 80` ; les trois valeurs sont forcées. C'est le moyen de provoquer précisément une alerte, un retour à la normale ou un cas limite d'hystérésis.

## 4. Ce que la simulation valide

| Fonction | Validée dans Wokwi ? |
|---|---|
| Lecture des capteurs, 3 essais du DHT22, invalidité si échec | Oui |
| Décision : zone, hystérésis, cumul hors zone, un seul message par alerte | Oui, avec le mode simulation du sommeil (§5) |
| Messages Telegram (alerte, retour à la normale) | Oui (HTTPS via la passerelle réseau de Wokwi) |
| Wi-Fi (réseau `Wokwi-GUEST`) et heure NTP | Oui |
| Flash (réglages, historique de 20 lignes) | Oui, au sein d'une même exécution |
| MQTT et dashboard | Oui, via un broker public |

## 5. Limites (à dire clairement dans le rapport)

- **Deep sleep** : Wokwi le traite comme un redémarrage, sans économie d'énergie réelle ; la mémoire RTC peut être perdue. Pour tester la logique d'alerte, on utilise un **mode simulation du sommeil** : la carte reste éveillée et attend quelques secondes avant de refaire un cycle. Le code réel (`esp_deep_sleep_start()`) est conservé pour la vraie carte, derrière un drapeau de compilation.
- **Consommation** : aucune mesure possible. Les valeurs du rapport « Consommation » sont des estimations issues de la fiche technique ; la mesure réelle se fait sur la carte avec un multimètre.
- **Capteurs parfaits** : une valeur simulée est stable, sans bruit, sans dérive, sans temps de réponse. La précision et la calibration réelles du DHT22 ne sont pas testées.
- **Capteur d'air** : un potentiomètre remplace le capteur ; un vrai MQ-135 (résistance chauffante, préchauffage) changerait le bilan énergétique.
- **Flash entre deux exécutions** : ne pas supposer qu'elle est conservée quand on arrête puis relance la simulation ; on teste la persistance avec un `ESP.restart()` dans la même exécution.

## 6. Tests de ma partie (à exécuter, captures dans `docs/tests/`)

| N° | Scénario | Saisie | Attendu |
|---|---|---|---|
| T2 | Valeurs normales | `24 55 30` | Aucune alerte |
| T3 | Hors zone, durée pas atteinte | `35 50 80` (1er réveil) | Cumul à 15 min, pas de Telegram |
| T4 | Durée atteinte | `35 50 80` (2e réveil) | Un message Telegram avec conseils chaleur et air |
| T5 | Pas de renvoi | `35 50 80` (3e réveil) | Aucun nouveau message |
| T6 | Hystérésis | `27.5 50 30` | Toujours hors zone |
| T7 | Retour à la normale | `24 55 30` | Message « revenu dans la zone idéale » |
| T8 | DHT22 en échec | fil SDA débranché | 3 messages `[DHT]`, mesure invalide |
| T9 | Wi-Fi absent | mauvais SSID | `Wi-Fi : ECHEC`, cycle poursuivi, `ts = 0` |

Résultats : _à remplir après exécution (réussi / échoué, capture, commentaire d'une ligne)._
