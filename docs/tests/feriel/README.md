# Protocole de validation — modules Feriel (T2 à T9)

**Exécution et captures : Ons.** Scénarios préparés par Feriel. Statut initial : à exécuter, aucun résultat inventé.

## Préparation

- [Projet Wokwi partagé](https://wokwi.com/projects/482654772177036289). Utiliser le firmware intégré : vérifier `firmware.ino`, `energie.cpp`, `mqtt_dashboard.cpp` et les bibliothèques. Dans les archives fournies, l’intégration n’est pas complète ; Ons et Ranim doivent confirmer leur version courante.
- Activer `SIMULATION_SERIE = 1` et le mode simulation du sommeil (sans reset entre les cycles T2–T7). Le mode doit rappeler le cycle en boucle ; accélérer le délai de démonstration sans changer `periodeMin`. Dans l’archive d’Ons, un sommeil court utilise encore le deep sleep réel et ne garantit pas la conservation RTC dans Wokwi.
- Réinitialiser l’état de décision avant T2 ; vérifier que la zone Flash et les réglages MQTT correspondent aux valeurs par défaut : T 18–28 °C, H 40–70 %, air ≤60, `periodeMin=15`, `dureeMin=30`. Éviter un réglage MQTT retenu d’un autre groupe. Préfixe MQTT identique côté dashboard et firmware (à coordonner avec Ranim).
- Entrer les valeurs `T H A` quand l’invite `[SIM]` apparaît dans le moniteur série (115200 bauds). Attendre le cycle suivant pour la ligne suivante. Ne pas relancer la simulation entre T2 et T7.

## Paramètres Telegram

Le bot `@Smart_plants_bot` est créé. Feriel possède le token et le chat ID ; Ons doit les recevoir par un canal privé sécurisé. Copier `firmware/secrets.example.h` vers `firmware/secrets.h` **localement**. Exemple sans aucune valeur réelle :

```cpp
#define WIFI_SSID "Wokwi-GUEST"  // uniquement en simulation
#define WIFI_PASS ""
#define BOT_TOKEN "A_REMPLIR_EN_PRIVE"
#define CHAT_ID "A_REMPLIR_EN_PRIVE"
#define MQTT_HOST "broker.emqx.io"
#define MQTT_PORT 1883
```

Pour la vraie carte, remplacer le SSID et le mot de passe par ceux du réseau 2,4 GHz de confiance. Aucun secret ne doit figurer dans GitHub, Wokwi public, captures ou messages de groupe. La passerelle publique Wokwi surveille les connexions ; ne pas l’utiliser avec un vrai token. Le firmware actuel désactive la vérification du certificat TLS (`setInsecure()`), donc réserver tout essai à un environnement contrôlé, idéalement avec un token jetable révoqué après l’essai. Corriger la validation TLS avant déploiement.

Si la simulation privée n’est pas disponible, faire les tests de logique avec un transport Telegram simulé explicitement identifié (retour `true` ou `false` selon le scénario), puis tester l’envoi réel séparément sur la vraie ESP32. Une trace simulée n’est pas une preuve d’envoi réel. Avec uniquement la carte, le mode série peut forcer les mesures sans DHT22 physique ; les tests capteurs restent sur Wokwi.

## Séquence principale (T2 à T7, une seule exécution)

| Test | Entrée série | Attendu | Preuve à recueillir | Résultat |
|---|---|---|---|---|
| T2 Normal | `24 55 30` | État OK, aucune notification | Mesure/état et moniteur | À exécuter |
| T3 Premier dépassement | `35 50 80` | Hors zone (T et air), cumul 15 min par grandeur, pas de Telegram | Mesure/état et absence d’envoi | À exécuter |
| T4 Durée atteinte | `35 50 80` | Cumul 30 min par grandeur, un message contenant les conseils chaleur et air ; `[TG] HTTP 200` si envoi réel réussi | Moniteur et message Telegram (ou trace simulée identifiée) | À exécuter |
| T5 Anti-répétition | `35 50 80` | Si T4 a réussi, aucun nouveau message | Cycle et conversation | À exécuter |
| T6 Hystérésis | `27.5 50 30` | Température encore hors zone car >27 °C ; air normal car ≤55 ; aucune nouvelle notification si T4 a réussi | Mesure/état ALERTE | À exécuter |
| T7 Retour normal | `24 55 30` | Tous les cumuls remis à zéro ; état OK et un message « Tout est revenu dans la zone idéale » si une alerte réelle/simulée réussie était active | Moniteur et message de retour | À exécuter |

Le code ne journalise pas directement le compteur de cumul. Les valeurs 15 et 30 sont les attentes déduites de `decision.cpp` ; utiliser une trace de diagnostic temporaire ou l’état publié et le moment de l’envoi pour les confirmer. `ALERTE` dans l’historique signifie hors zone, même si aucun Telegram n’a encore été envoyé.

## Tests indépendants

| Test | Manipulation | Attendu | Résultat |
|---|---|---|---|
| T8 DHT22 invalide | Dans Wokwi, déconnecter SDA du DHT22 avant de lancer. Ne saisir aucune valeur série. | Trois messages `[DHT]`, puis mesure invalide, pas de décision ni d’historique, retour au sommeil/cycle suivant. Si le simulateur ne reproduit pas la panne, le signaler. | À exécuter |
| T9 Wi-Fi indisponible | Configurer un SSID inexistant, redémarrer, forcer `24 55 30`. | `[FIRMWARE] Wi-Fi : ECHEC`, décision et historique maintenus, `ts=0`, pas de publication MQTT ni de Telegram. Rétablir le SSID après le test. | À exécuter |
| Complément : échec Telegram | Transport simulé retournant `false` au premier envoi (ou environnement privé sans accès API), puis `true` au cycle suivant ; maintenir les valeurs hors zone. | L’alerte n’est marquée envoyée qu’après succès ; nouvelle tentative au cycle suivant. | À exécuter |

## Dépôt des preuves

Nommer les captures `t2-normal.png`, `t3-cumul.png`, `t4-telegram.png`, `t5-antirepetition.png`, `t6-hysteresis.png`, `t7-retour.png`, `t8-dht.png`, `t9-wifi.png` dans `docs/tests/feriel/` (ou liens vers les sous-dossiers de modules déjà utilisés par Ons). Remplir le résultat (réussi/échoué/non exécuté), indiquer si Telegram est simulé ou réel, et ajouter un commentaire. Masquer tous les secrets et données personnelles.

Ne pas considérer le protocole comme un rapport de tests exécutés. Le bilan des essais est rédigé par Ons.
