# Compte rendu : un fichier par partie

Lina assemble le document final à partir de ces fichiers (ordre du compte rendu = ordre du tableau).
Barème du compte rendu (30 % de la note, sur 20) : voir la colonne « Points ».

| Ordre | Fichier | Responsable | Contenu | Points |
|---|---|---|---|---|
| 1 | `01 besoins public cible` | Feriel | Besoins et public cible | 3,5 |
| 2 | `03-presentation-ranim.md` _(à créer)_ | Ranim | Présentation du Smart Device : tâches, architecture matérielle, communication sans fil | 3,5 |
| 3 | `02-modelisation-lina.md` | Lina | Modélisation : tous les diagrammes + diagramme global du cycle | 5 |
| 4 | `04-consommation-tests-ons.md` _(branche `feat/energie-ons`)_ | Ons | Optimisation de la consommation + tests et captures | 3 |
| 5 | `07-modele-ia-lina.md` | Lina | Modèle IA et détection (YOLO nano), partie théorique | 2 |
| 6 | `06-esp-idf-lina.md` | Lina | ESP-IDF : extension VS Code, création de projet, CMake | 3 |
| Annexe | `05 simulation wokwi` | Feriel | Simulation Wokwi : principe et limites | (soutient tous les chapitres) |

Les numéros des fichiers suivent l'ordre de création, pas l'ordre du compte rendu.

## Règles

- Un fichier Markdown par partie, nommé `NN-sujet-prenom.md` (minuscules, sans espaces ni accents, extension `.md`).
- Les images de diagrammes vont dans `docs/diagrammes/` (source `.puml` + export `.png`), les captures de tests dans `docs/tests/<module>/`.
- Toute source citée (chiffre, fiche technique, documentation) a son lien en fin de partie.
- Relecture finale de l'équipe avec la grille du sujet avant l'export en PDF.

## À faire pour l'assemblage

- [ ] Renommer `01 besoins public cible` en `01-besoins-public-cible-feriel.md` et `05 simulation wokwi` en `05-simulation-wokwi-feriel.md` (Feriel)
- [ ] Rédiger `03-presentation-ranim.md` (Ranim)
- [ ] Ajouter les séquences « changer un réglage » et « alerte » dans `docs/diagrammes/` (Ranim), puis les sections 4 et 5 de la modélisation
- [ ] Fusionner `feat/energie-ons` (chapitre consommation)
- [ ] Confirmer en équipe que Lina garde les chapitres ESP-IDF et IA
- [ ] Assembler et exporter le PDF final (Lina)
