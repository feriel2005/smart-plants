# Simulation sur Wokwi : principe et limites

## 1. Pourquoi simuler

Le simulateur Wokwi exécute le firmware de l’ESP32 virtuelle, avec un mode de démonstration pour le sommeil et la saisie série. Nous disposons uniquement de la carte ESP32 réelle ; les autres composants sont virtuels. Il permet à quatre personnes de développer et tester en parallèle,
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
2. **Saisie série `T H A`** (option `SIMULATION_SERIE = 1`) : à l’apparition de l’invite `[SIM]`, on a 5 s pour taper par exemple `35 50 80` ; les trois valeurs sont forcées. C'est le moyen de provoquer précisément une alerte, un retour à la normale ou un cas limite d'hystérésis.

## 4. Ce que la simulation permet de tester

| Fonction | Testable dans Wokwi ? |
|---|---|
| Lecture des capteurs, 3 essais du DHT22, invalidité si échec | Oui |
| Décision : zone, hystérésis, cumul hors zone, un seul message par alerte | Oui, avec le mode simulation du sommeil (§5) |
| Messages Telegram (alerte, retour à la normale) | Possible via HTTPS, sous réserve de réseau et d’un test avec secrets protégés (§6) |
| Wi-Fi (réseau `Wokwi-GUEST`) et heure NTP | Oui |
| Flash (réglages, historique de 20 lignes) | Oui, au sein d'une même exécution |
| MQTT et dashboard | Oui, via un broker public |

## 5. Limites (à dire clairement dans le rapport)

- **Deep sleep** : Wokwi le traite comme un redémarrage, sans économie d'énergie réelle ; la mémoire RTC peut être perdue. Pour tester la logique d'alerte, il faut intégrer un **mode simulation du sommeil** : la carte reste éveillée et attend quelques secondes avant de refaire un cycle. Le code réel (`esp_deep_sleep_start()`) doit être conservé pour la vraie carte, derrière un drapeau de compilation. Dans les archives examinées, ce drapeau n’est pas encore intégré.
- **Consommation** : aucune mesure possible. Les valeurs du rapport « Consommation » sont des estimations issues de la fiche technique ; la mesure réelle se fait sur la carte avec un multimètre.
- **Capteurs parfaits** : les réglages virtuels ne reproduisent pas nécessairement le bruit, la dérive ni les temps de réponse du matériel. La précision et la calibration réelles du DHT22 ne sont pas testées.
- **Capteur d'air** : un potentiomètre remplace le capteur ; un vrai MQ-135 (résistance chauffante, préchauffage) changerait le bilan énergétique.
- **Flash entre deux exécutions** : ne pas supposer qu'elle est conservée quand on arrête puis relance la simulation ; on teste la persistance avec un `ESP.restart()` dans la même exécution.

## 6. Telegram, réseau et sécurité

Le bot `@Smart_plants_bot` est créé ; le token BotFather et le `CHAT_ID` sont disponibles auprès de Feriel. Ils doivent être transmis à Ons par un canal privé sécurisé, et renseignés dans une copie locale de `firmware/secrets.h` à partir de `secrets.example.h`. Ne pas publier ce fichier, ni les valeurs dans Wokwi public ou dans les captures. Le bot ne répond pas aux commandes : le programme lui fait envoyer les alertes.

La passerelle publique de Wokwi peut surveiller le trafic. Pour un essai avec de vrais identifiants, préférer la carte réelle sur un réseau de confiance ou une simulation et une passerelle privées. Le prototype utilise `client.setInsecure()` : HTTPS est utilisé sans vérification de l’identité du serveur. C’est une limite de sécurité, à corriger par validation du certificat avant un déploiement réel ; utiliser au besoin un bot de test jetable et révoquer son token après l’essai. Ne jamais présenter une simulation sans envoi réel comme une validation de Telegram.

## 7. Protocole et résultats

Feriel fournit les scénarios et résultats attendus. Ons exécute les tests, recueille les preuves et renseigne le [protocole T2 à T9](../tests/feriel/README.md). Aucun résultat de test de Feriel n’est déclaré acquis sans preuve.

L’alerte repose sur un cumul discret : chaque mesure hors zone ajoute `periodeMin` minutes. Elle ne mesure pas exactement la durée réelle du dépassement entre deux réveils. Les marges d’hystérésis valent 1 °C, 3 points d’humidité et 5 points d’indice d’air.

## Sources techniques

- Réseau Wi-Fi et passerelles Wokwi : https://docs.wokwi.com/guides/esp32-wifi
- API des bots Telegram : https://core.telegram.org/bots/api
- Code du projet : `firmware/capteurs.cpp`, `firmware/decision.cpp`, `firmware/reseau.cpp`, `firmware/telegram.cpp`, `firmware/types.h`, `firmware/config.h`, `wokwi/diagram.json`.
