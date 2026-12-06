// Test du module stockage (Lina) — à lancer SEUL dans un projet Wokwi ESP32.
// Fichiers à mettre dans le projet Wokwi : ce fichier (dans sketch.ino),
// stockage.h, stockage.cpp, types.h, config.h, secrets.h (copie de secrets.example.h).
// Aucune bibliothèque à ajouter (Preferences fait partie du core ESP32).
//
// Le test fait DEUX démarrages : à la fin du démarrage 1, l'ESP32 redémarre (ESP.restart()).
// La RAM est alors effacée : si les réglages et l'historique sont encore là au démarrage 2,
// c'est qu'ils ont bien été lus depuis la Flash.
// (Le deep sleep lui-même est testé dans le module énergie d'Ons.)

#include <Preferences.h>
#include "config.h"
#include "stockage.h"

void effacerStockage();                  // défini dans stockage.cpp (utilitaire de test)

static int echecs = 0;

static void verifier(bool ok, const char* nom) {
  Serial.printf("  %s  %s\n", ok ? "[OK]   " : "[ECHEC]", nom);
  if (!ok) echecs++;
}

// Numéro d'étape du test, rangé dans un AUTRE namespace que celui du module
// (effacerStockage() ne l'efface donc pas).
static int lireEtape() {
  Preferences p; p.begin("test_stock", false);
  int e = p.getInt("etape", 1);
  p.end();
  return e;
}
static void ecrireEtape(int e) {
  Preferences p; p.begin("test_stock", false);
  p.putInt("etape", e);
  p.end();
}

static void afficherHistorique() {
  Enregistrement tab[HISTORIQUE_MAX];
  int n = lireHistorique(tab, HISTORIQUE_MAX);
  Serial.printf("  Historique (%d lignes, plus recente en premier) :\n", n);
  for (int i = 0; i < n; i++)
    Serial.printf("    #%02d ts=%lu T=%.1f H=%.1f air=%d %s\n", i, (unsigned long)tab[i].ts,
                  tab[i].t, tab[i].h, tab[i].air, tab[i].alerte ? "ALERTE" : "OK");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  int etape = lireEtape();
  Serial.printf("\n===== TEST STOCKAGE : demarrage %d =====\n", etape);

  if (etape == 1) {
    effacerStockage();
    Zone z = chargerZone();
    verifier(z.tMin == 18 && z.tMax == 28 && z.periodeMin == 15, "Flash vide -> zone par defaut");
    Enregistrement tab[HISTORIQUE_MAX];
    verifier(lireHistorique(tab, HISTORIQUE_MAX) == 0, "Flash vide -> historique vide");

    z.tMin = 20; z.tMax = 26; z.periodeMin = 1;
    sauverZone(z);
    Zone mauvaise = z; mauvaise.periodeMin = 0;
    sauverZone(mauvaise);                              // doit être refusée
    verifier(chargerZone().periodeMin == 1, "zone incoherente refusee");

    for (int i = 1; i <= 5; i++) {
      Enregistrement e = { (uint32_t)(1764500000 + i * 60), 20.0f + i, 50.0f, 30, i == 5 };
      ajouterHistorique(e);
    }

    Serial.printf("Resultat demarrage 1 : %s\n", echecs == 0 ? "TOUT OK" : "ECHECS");
    Serial.println("Redemarrage de l'ESP32 (la RAM est effacee, la Flash est conservee)...");
    ecrireEtape(2);
    Serial.flush();
    delay(1000);
    ESP.restart();
  }

  // ----- Démarrage 2 -----
  Zone z = chargerZone();
  verifier(z.tMin == 20 && z.tMax == 26 && z.periodeMin == 1, "zone conservee apres redemarrage");
  Enregistrement tab[HISTORIQUE_MAX];
  int n = lireHistorique(tab, HISTORIQUE_MAX);
  verifier(n == 5, "5 lignes conservees apres redemarrage");
  verifier(n > 0 && tab[0].ts == 1764500300 && tab[0].alerte, "ordre : la plus recente en premier");

  for (int i = 6; i <= 25; i++) {                      // 20 de plus : le tampon déborde
    Enregistrement e = { (uint32_t)(1764500000 + i * 60), 22.0f, 50.0f + i, 30, false };
    ajouterHistorique(e);
  }
  n = lireHistorique(tab, HISTORIQUE_MAX);
  verifier(n == HISTORIQUE_MAX, "jamais plus de HISTORIQUE_MAX lignes");
  verifier(tab[0].ts == 1764501500 && tab[HISTORIQUE_MAX - 1].ts == 1764500360,
           "tampon circulaire : les plus anciennes sont ecrasees");
  afficherHistorique();

  ecrireEtape(1);                                      // pour pouvoir relancer le test
  Serial.printf("Resultat demarrage 2 : %s\n", echecs == 0 ? "TOUT OK" : "ECHECS");
  Serial.println("===== FIN DU TEST : faire une capture du moniteur serie =====");
}

void loop() {}
