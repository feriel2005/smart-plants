# ESP-IDF : VS Code, création de projet et système de construction CMake

> Statut : partie **théorique** rédigée. Les étapes 1 à 4 sont à rejouer sur la carte réelle (point C, 1,75 pt)
> et à illustrer par des captures (`docs/tests/esp-idf/`) le jour de la séance sur carte.

**ESP-IDF** (*Espressif IoT Development Framework*) est le framework officiel d'Espressif pour programmer les puces ESP32.
Le core Arduino que nous utilisons dans Wokwi est lui-même construit au-dessus d'ESP-IDF : `Preferences`, `WiFi` ou
`esp_deep_sleep_start()` appellent en réalité des fonctions ESP-IDF. Travailler directement en ESP-IDF donne accès à
toute la configuration de la puce (partitions de la Flash, fréquence du CPU, modes d'économie d'énergie...) et c'est
l'environnement obligatoire pour les modèles d'IA (ESP-DL).

## 1. Installation de l'extension ESP-IDF dans VS Code

| Étape | Action |
|---|---|
| 1 | Installer **Visual Studio Code**. Sous Windows, l'assistant installe lui-même Python, Git et les outils (les *C++ Build Tools* de Microsoft peuvent être demandés). Sous Linux / macOS, installer d'abord les paquets listés dans la page « Prerequisites » d'Espressif (git, cmake, ninja, python3...). |
| 2 | Ouvrir la vue **Extensions** (`Ctrl+Shift+X`), chercher **ESP-IDF** (éditeur : Espressif Systems) et cliquer sur **Installer**. |
| 3 | Ouvrir la palette de commandes (`F1` ou **Affichage > Palette de commandes**) et lancer **ESP-IDF: Configure ESP-IDF Extension**. L'assistant de configuration s'ouvre. |
| 4 | Choisir **Express** : sélectionner une version **stable** d'ESP-IDF (par exemple v5.4), le dossier d'installation d'ESP-IDF et celui des outils (`.espressif`). L'assistant télécharge ESP-IDF, les compilateurs Xtensa / RISC-V, CMake, Ninja, OpenOCD et crée un environnement Python virtuel. |
| 5 | Attendre le message « All settings have been configured ». Vérifier dans un terminal ESP-IDF : `idf.py --version`. |

L'extension n'accepte que les versions publiées (*release*) d'ESP-IDF. En cas de problème, la section *Troubleshooting* de la
documentation de l'extension indique où se trouvent les journaux d'installation.

## 2. Création d'un projet

1. Palette de commandes : **ESP-IDF: New Project** (ou **ESP-IDF: Show Examples Projects** pour partir d'un exemple, comme `get-started/sample_project`).
2. Renseigner le nom du projet (`smart_plants`), le dossier, la carte (*ESP32 chip (via ESP-USB bridge)* pour un DevKit ESP32) et le port série (`COM5` par exemple).
3. L'extension génère l'arborescence minimale suivante :

```
smart_plants/
├── CMakeLists.txt          # CMakeLists du PROJET
├── sdkconfig               # configuration du projet (générée par menuconfig)
├── main/                   # composant principal (obligatoire)
│   ├── CMakeLists.txt      # CMakeLists du COMPOSANT main
│   └── main.c              # contient app_main()
└── .vscode/                # réglages VS Code (IntelliSense, port, cible)
```

Pour notre objet, on ajouterait un dossier `components/` avec un composant par module (même découpage que dans le firmware Arduino) :

```
components/
├── stockage/   (stockage.c, include/stockage.h, CMakeLists.txt)
├── capteurs/   ...
└── energie/    ...
```

## 3. Configuration

La barre d'état en bas de VS Code donne accès aux commandes principales (icônes). Équivalents en ligne de commande :

| Commande | Rôle |
|---|---|
| `idf.py set-target esp32` | Choisir la puce cible (`esp32`, `esp32s3`...). Recrée la configuration. |
| `idf.py menuconfig` (icône engrenage, **SDK Configuration Editor**) | Menu de configuration : taille de la Flash (4 MB), table des partitions, fréquence CPU, niveau de log, Wi-Fi... Le résultat est écrit dans `sdkconfig`. |
| `idf.py build` | Compiler le bootloader, la table des partitions et l'application. |
| `idf.py -p COM5 flash` | Écrire le binaire dans la Flash de la carte. |
| `idf.py -p COM5 monitor` | Ouvrir le moniteur série (`Ctrl+]` pour quitter). |

Réglages utiles pour notre projet dans `menuconfig` :
- **Component config > ESP System Settings** : fréquence CPU à 80 MHz pour réduire la consommation pendant l'éveil ;
- **Partition Table** : garder une partition `nvs` (utilisée par notre module `stockage`) ;
- **Log output** : niveau `Info` en développement, `Warning` pour la version finale (moins de temps passé à écrire sur le port série).

Exemple : notre module `stockage` en ESP-IDF utiliserait directement l'API NVS (celle que `Preferences` appelle en Arduino) :

```c
#include "nvs_flash.h"
#include "nvs.h"

void sauverZone(const Zone *z) {
    nvs_handle_t h;
    if (nvs_open("plantes", NVS_READWRITE, &h) != ESP_OK) return;   // namespace "plantes"
    nvs_set_blob(h, "zone", z, sizeof(Zone));                       // même clé que dans stockage.cpp
    nvs_commit(h);                                                  // écriture réelle en Flash
    nvs_close(h);
}
// Au démarrage, dans app_main() : nvs_flash_init(); (Arduino le fait automatiquement)
```

## 4. Le concept de méta-système de construction (CMake)

### 4.1 Construire ou « faire construire »

Un **système de construction** (*build system*) comme **Make** ou **Ninja** lit une liste de règles (« pour obtenir `main.o`,
compiler `main.c` avec telle commande ») et lance les compilations nécessaires, uniquement pour les fichiers modifiés.

**CMake** ne compile rien lui-même : c'est un **méta-système de construction** (*meta-build system*). On décrit le projet à un
niveau élevé (« ce composant contient ces sources, dépend de ce composant, exporte ce dossier d'en-têtes ») dans des fichiers
`CMakeLists.txt`, et CMake **génère** les fichiers de règles pour un vrai outil de construction : ici des fichiers **Ninja**
(`build/build.ninja`), ou des Makefiles. On écrit la description une seule fois, et elle marche sous Windows, Linux et macOS,
avec n'importe quel générateur ou IDE.

```
   CMakeLists.txt (projet + composants)          sdkconfig (menuconfig)
                    \                               /
                     ---------> CMake (configuration) <---------
                                      |
                                      v   génère
                               build/build.ninja
                                      |
                                      v   exécute
                          Ninja -> compilateur xtensa-esp32-elf-gcc
                                      |
                                      v
                    bootloader.bin + partition-table.bin + smart_plants.bin
```

`idf.py` est une **surcouche** (*wrapper*) qui enchaîne ces outils : `idf.py build` revient à lancer `cmake -G Ninja ..` dans `build/`
puis `ninja`. `idf.py flash` appelle ensuite `esptool.py` pour écrire les binaires dans la carte.

### 4.2 Les deux niveaux de CMakeLists.txt

**CMakeLists du projet** (racine) : trois lignes, toujours les mêmes.

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)   # importe tout le système de construction d'ESP-IDF
project(smart_plants)                               # nom de l'application -> smart_plants.bin
```

**CMakeLists d'un composant** : il déclare ses sources, ses en-têtes publics et ses dépendances.

```cmake
# components/stockage/CMakeLists.txt
idf_component_register(
    SRCS         "stockage.c"
    INCLUDE_DIRS "include"          # dossier exporté vers les composants qui en dépendent
    REQUIRES     nvs_flash          # dépendance vers le composant ESP-IDF qui gère la NVS
)
```

### 4.3 Ce que fait CMake pendant la configuration

1. **Recherche des composants** : dans ESP-IDF (`$IDF_PATH/components` : `freertos`, `esp_wifi`, `nvs_flash`...), dans `components/` du projet,
   et dans `managed_components/` (composants téléchargés par le gestionnaire de composants depuis le registre Espressif, déclarés dans
   un fichier `idf_component.yml`, comme `espressif/esp-dl` pour l'IA).
2. **Résolution des dépendances** (`REQUIRES`, `PRIV_REQUIRES`) : seuls les composants réellement nécessaires sont compilés.
3. **Configuration Kconfig** : chaque composant décrit ses options dans un fichier `Kconfig`. `menuconfig` les présente dans un menu
   et enregistre les choix dans `sdkconfig`. CMake en génère `build/config/sdkconfig.h`, que le code lit (`#if CONFIG_...`).
4. **Génération des règles** Ninja : chaque composant devient une bibliothèque statique (`libstockage.a`), puis toutes sont liées en un
   seul exécutable ELF, converti en `.bin`.

### 4.4 Pourquoi c'est utile

- **Modularité** : un composant = un module réutilisable, avec une interface publique (`include/`) et des dépendances explicites,
  exactement l'organisation de notre firmware (un module par personne).
- **Reconstruction incrémentale** : Ninja ne recompile que ce qui a changé, ce qui accélère les cycles « modifier, compiler, flasher ».
- **Configuration centralisée** : une seule source de vérité (`sdkconfig`) pour la puce, la Flash, le Wi-Fi ou le niveau de log.
- **Portabilité** : la même description fonctionne en ligne de commande, dans VS Code ou dans tout IDE compatible CMake.

## Sources

- Documentation de l'extension ESP-IDF pour VS Code : https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/installation.html
- Guide du système de construction ESP-IDF : https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/build-system.html
