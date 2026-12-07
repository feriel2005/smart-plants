# Modèle IA et détection (YOLO nano)

> Statut : partie **théorique**. L'équipe a choisi un ESP32 simple et Wokwi : le point D (intégration de YOLO, 1,75 pt)
> n'est pas réalisé, car il exige une carte **ESP32-S3** réelle. Ce chapitre explique comment il serait intégré à notre
> objet, avec le code commenté et les conditions matérielles (2 pts du compte rendu).

## 1. Ce que demande le sujet, appliqué à notre objet

Plusieurs images sont enregistrées dans la mémoire Flash. L'utilisateur envoie le **nom d'un fichier image** ; l'ESP32 la traite
avec un modèle YOLO nano, reconnaît une **commande** dans l'image et l'exécute.

Pour notre espace plantes, les images seraient des photos de **cartes-pictogrammes** posées devant la caméra de l'espace :

| Classe détectée | Pictogramme | Commande exécutée |
|---|---|---|
| `arroser` | goutte d'eau | Message Telegram « Pensez à arroser » + ligne dans l'historique |
| `aerer` | fenêtre ouverte | Message « Aérez la pièce » |
| `rapport` | feuille de papier | Publication immédiate de la mesure et de l'historique sur MQTT |
| `veille` | lune | Passage de la période de mesure à 60 min (`sauverZone`) |

Déroulement : le dashboard publie `{"image": "carte_03.jpg"}` sur le topic `.../commande` → l'ESP32-S3 lit le fichier dans sa Flash →
décode le JPEG → YOLO détecte la carte → la commande associée est exécutée → le résultat est publié sur `.../commande/resultat`.

## 2. Le modèle : YOLO nano

**YOLO** (*You Only Look Once*) est une famille de détecteurs d'objets « à une passe » : le réseau lit l'image une seule fois et prédit
directement des **boîtes** (x1, y1, x2, y2), une **classe** et un **score de confiance** pour chaque objet.
Le **n** de YOLO11**n** signifie *nano* : c'est la plus petite variante de la famille, celle qu'Espressif a adaptée à ses puces.

Pour tourner sur un microcontrôleur, le modèle subit trois transformations (outils d'Espressif) :
1. **Entraînement** sur nos propres images (les 4 cartes), avec le projet **ESP-Detection** d'Espressif, basé sur YOLO11 d'Ultralytics.
2. **Export** en ONNX, puis **quantification en entiers 8 bits** avec **ESP-PPQ** : les poids passent de 32 à 8 bits, le modèle est 4 fois
   plus petit et les calculs entiers sont bien plus rapides sur l'ESP32-S3, au prix d'une petite perte de précision.
3. **Déploiement** : le fichier `.espdl` obtenu est exécuté sur la carte par la bibliothèque **ESP-DL** (composant ESP-IDF).

## 3. Code de détection commenté

Code pour ESP-IDF (C++), basé sur l'exemple officiel `yolo11_detect` d'ESP-DL. Pour la démonstration, la classe `COCODetect`
(modèle pré-entraîné sur les 80 classes du jeu COCO) remplace notre modèle personnalisé : l'interface est la même (`run(image)`
renvoie la liste des détections). Les noms exacts de l'API peuvent varier selon la version d'ESP-DL.

```cpp
#include <cstdio>
#include "esp_log.h"
#include "esp_littlefs.h"          // système de fichiers dans la Flash (images)
#include "dl_image_jpeg.hpp"       // décodage JPEG d'ESP-DL
#include "coco_detect.hpp"         // modèle YOLO11n quantifié (composant espressif/coco_detect)

static const char *TAG = "[IA]";

// Table de correspondance : classe détectée -> commande de notre objet.
// Avec un modèle entraîné sur nos cartes, les indices seraient 0..3 (arroser, aerer, rapport, veille).
enum Commande { CMD_AUCUNE, CMD_ARROSER, CMD_AERER, CMD_RAPPORT, CMD_VEILLE };
static Commande classeVersCommande(int categorie) {
    switch (categorie) {
        case 0:  return CMD_ARROSER;
        case 1:  return CMD_AERER;
        case 2:  return CMD_RAPPORT;
        case 3:  return CMD_VEILLE;
        default: return CMD_AUCUNE;
    }
}

// 1. Lire un fichier image de la Flash (partition LittleFS montée sur /images) vers la PSRAM.
static bool lireFichier(const char *nom, uint8_t **data, size_t *taille) {
    char chemin[64];
    snprintf(chemin, sizeof(chemin), "/images/%s", nom);   // nom reçu par MQTT, ex. "carte_03.jpg"
    FILE *f = fopen(chemin, "rb");
    if (!f) { ESP_LOGE(TAG, "image introuvable : %s", chemin); return false; }
    fseek(f, 0, SEEK_END); *taille = ftell(f); fseek(f, 0, SEEK_SET);
    // L'image ne tient pas dans les 512 Ko de SRAM interne avec le modèle : on l'alloue en PSRAM.
    *data = (uint8_t *)heap_caps_malloc(*taille, MALLOC_CAP_SPIRAM);
    if (!*data) { fclose(f); return false; }
    fread(*data, 1, *taille, f);
    fclose(f);
    return true;
}

// 2. Détecter la commande présente dans une image. Retourne la commande de plus haut score.
Commande detecterCommande(const char *nomImage) {
    uint8_t *jpeg; size_t taille;
    if (!lireFichier(nomImage, &jpeg, &taille)) return CMD_AUCUNE;

    // Décodage JPEG -> image brute RGB888 (3 octets par pixel)
    dl::image::jpeg_img_t jpegImg = { .data = jpeg, .data_len = taille };
    dl::image::img_t img = dl::image::sw_decode_jpeg(jpegImg, dl::image::DL_IMAGE_PIX_TYPE_RGB888);
    heap_caps_free(jpeg);                                   // le JPEG n'est plus utile

    // Chargement du modèle (poids .espdl stockés en Flash). Le constructeur choisit le modèle
    // configuré dans menuconfig (ex. version 320x320, plus rapide sur ESP32-S3).
    COCODetect *detecteur = new COCODetect();

    // Inférence : prétraitement (redimensionnement, normalisation), réseau, post-traitement (NMS).
    // Sur ESP32-S3, compter de 1 à plusieurs secondes par image.
    std::list<dl::detect::result_t> &resultats = detecteur->run(img);

    Commande meilleure = CMD_AUCUNE;
    float meilleurScore = 0.5f;                             // seuil : on ignore les détections peu sûres
    for (const auto &r : resultats) {
        ESP_LOGI(TAG, "classe=%d score=%.2f boite=(%d,%d)-(%d,%d)",
                 r.category, r.score, r.box[0], r.box[1], r.box[2], r.box[3]);
        if (r.score > meilleurScore) {
            meilleurScore = r.score;
            meilleure = classeVersCommande(r.category);
        }
    }

    delete detecteur;                                       // libère la PSRAM utilisée par le modèle
    heap_caps_free(img.data);
    return meilleure;
}

// 3. Exécuter la commande détectée (fonctions existantes de notre firmware).
void executerCommande(Commande c, Zone &zone) {
    switch (c) {
        case CMD_ARROSER: envoyerTelegram("💧 Commande : pensez à arroser"); break;
        case CMD_AERER:   envoyerTelegram("🪟 Commande : aérez la pièce");   break;
        case CMD_RAPPORT: /* lireHistorique() puis mqttPublierHistorique() */ break;
        case CMD_VEILLE:  zone.periodeMin = 60; sauverZone(zone);            break;
        default:          ESP_LOGW(TAG, "aucune commande reconnue");          break;
    }
}
```

Points importants du code :
- **Mémoire** : l'image décodée (une image 320×320 en RGB888 = 307 Ko) et les activations du réseau sont placées en **PSRAM**.
  La SRAM interne est réservée au Wi-Fi, à FreeRTOS et aux tampons rapides.
- **Seuil de confiance** : une détection sous 0,5 est ignorée ; mieux vaut ne rien faire qu'exécuter une mauvaise commande.
- **Libération mémoire** : le détecteur est créé puis détruit à chaque requête. Comme l'objet dort entre deux mesures, il n'a pas
  besoin de garder le modèle en mémoire.
- **Énergie** : l'inférence peut durer plusieurs secondes à pleine puissance. Elle ne s'exécute que sur demande, jamais à chaque réveil.

## 4. Conditions pour faire tourner le modèle

### 4.1 Pourquoi un ESP32-S3 (et pas notre ESP32)

| Critère | ESP32 (notre carte) | ESP32-S3 |
|---|---|---|
| Processeur | Xtensa LX6, 240 MHz | Xtensa LX7 double cœur, 240 MHz |
| **Instructions vectorielles (SIMD) pour l'IA** | Non | **Oui** : accélèrent les produits de matrices des réseaux de neurones |
| SRAM interne | 520 Ko | 512 Ko |
| PSRAM externe | jusqu'à 4 Mo (8 Mo partiellement adressables) | jusqu'à 16 Mo, bus **octal** rapide |
| Flash | jusqu'à 16 Mo | jusqu'à 32 Mo, bus octal |
| Support par ESP-DL / YOLO11n | Non | **Oui** (avec l'ESP32-P4) |

Les instructions vectorielles traitent plusieurs entiers 8 bits en une seule opération : c'est ce qui rend utilisable un modèle quantifié.
L'ESP32-S3 n'a cependant **pas de NPU** (accélérateur neuronal dédié) : c'est pourquoi l'inférence reste lente.

### 4.2 Besoins en mémoire et en temps

| Ressource | Besoin de YOLO11n (ESP32-S3) | Pourquoi |
|---|---|---|
| **Flash** | ≈ 8 Mo, donc une carte de **16 Mo** recommandée | Modèle `.espdl` d'environ 2,7 Mo + application + partition des images |
| **PSRAM** | **8 Mo minimum** | Activations intermédiaires du réseau (environ 6 Mo) + image décodée |
| **SRAM interne** | 512 Ko | Ne contient ni le modèle ni l'image : pile Wi-Fi, FreeRTOS, tampons |
| **Temps d'inférence** | de 1 à 8 s environ (entrée 320×320) et jusqu'à 26 s (640×640) par image, selon la version d'ESP-DL | Pas de NPU sur l'ESP32-S3 |
| **Précision (mAP50-95 sur COCO)** | ≈ 0,28 (320×320) à 0,37 (640×640) | La quantification 8 bits et la petite entrée réduisent la précision |

Carte typique : **ESP32-S3-DevKitC-1 N16R8** (16 Mo de Flash, 8 Mo de PSRAM octale) ou **ESP32-S3-EYE** (caméra intégrée).

Conséquence pour notre projet : le modèle ne peut tourner ni sur un ESP32 classique (pas d'instructions vectorielles, PSRAM trop petite),
ni dans Wokwi (le sujet le précise). Pour reconnaître 4 cartes-pictogrammes, un modèle encore plus léger entraîné avec ESP-Detection
(entrée 224×224) suffirait et serait bien plus rapide que le modèle COCO à 80 classes.

## Sources

- Espressif, page produit ESP32-S3 (instructions vectorielles, PSRAM octale) : https://www.espressif.com/en/products/socs/esp32-s3
- Espressif, atelier « Edge-AI with ESP32-S3 », exercice 6 (YOLO11n, temps et mémoire) : https://developer.espressif.com/workshops/edge-ai-with-esp32-s3/assignment-6/
- Composant `espressif/coco_detect` (API `COCODetect`, tableau Flash / PSRAM) : https://components.espressif.com/components/espressif/coco_detect
- ESP-DL, déploiement de YOLO11n : https://docs.espressif.com/projects/esp-dl/en/latest/tutorials/how_to_deploy_yolo11n.html
- ESP-Detection (entraînement de modèles légers) : https://github.com/espressif/esp-detection
