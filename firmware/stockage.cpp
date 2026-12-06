// ---- MODULE DE LINA : mémoire Flash (réglages + historique daté) ----
//
// Bibliothèque : Preferences (incluse dans le core ESP32, rien à installer).
// Elle écrit dans la partition NVS de la Flash, qui survit au deep sleep ET aux coupures de courant.
//
// Organisation en Flash (namespace "plantes") :
//   "zone" : la structure Zone (réglages) en un seul bloc
//   "hist" : l'historique = un tampon circulaire de HISTORIQUE_MAX lignes + 2 index
//
// Usure de la Flash : on écrit au plus 1 fois par réveil (toutes les periodeMin minutes),
// jamais dans une boucle. La NVS répartit déjà les écritures sur plusieurs pages.

#include <Preferences.h>
#include "config.h"
#include "stockage.h"

static const char*   NAMESPACE      = "plantes";
static const char*   CLE_ZONE       = "zone";
static const char*   CLE_HISTORIQUE = "hist";
static const uint8_t VERSION_FORMAT = 1;   // à incrémenter si Zone ou Enregistrement change (types.h)

// Ce qui est réellement écrit en Flash pour l'historique.
struct HistoriqueFlash {
  uint8_t        version;                  // VERSION_FORMAT au moment de l'écriture
  uint8_t        nombre;                   // lignes valides (0..HISTORIQUE_MAX)
  uint8_t        prochain;                 // case où sera écrite la prochaine ligne
  Enregistrement lignes[HISTORIQUE_MAX];
};

struct ZoneFlash {
  uint8_t version;
  Zone    zone;
};

// ---------------------------------------------------------------------------------------------
// Vérifie qu'une zone est cohérente (évite qu'un mauvais réglage MQTT bloque l'appareil :
// par exemple periodeMin = 0 ferait dormir 0 minute en boucle).
static bool zoneValide(const Zone& z) {
  if (!(z.tMin < z.tMax) || z.tMin < -20 || z.tMax > 60) return false;
  if (!(z.hMin < z.hMax) || z.hMin < 0   || z.hMax > 100) return false;
  if (z.airMax < 0 || z.airMax > 100) return false;
  if (z.periodeMin < 1 || z.periodeMin > 24 * 60) return false;
  if (z.dureeMin > 7 * 24 * 60) return false;
  return true;
}

static void lireHistoriqueFlash(HistoriqueFlash& h) {
  Preferences prefs;
  bool ok = prefs.begin(NAMESPACE, true);          // true = lecture seule
  size_t lu = ok ? prefs.getBytes(CLE_HISTORIQUE, &h, sizeof(h)) : 0;
  if (ok) prefs.end();

  // Vide, taille différente (types.h a changé) ou ancienne version : on repart d'un historique vide
  if (lu != sizeof(h) || h.version != VERSION_FORMAT ||
      h.nombre > HISTORIQUE_MAX || h.prochain >= HISTORIQUE_MAX) {
    memset(&h, 0, sizeof(h));
    h.version = VERSION_FORMAT;
  }
}

// ---------------------------------------------------------------------------------------------
Zone chargerZone() {
  Zone parDefaut;                                  // valeurs par défaut définies dans types.h
  ZoneFlash zf;

  Preferences prefs;
  if (!prefs.begin(NAMESPACE, true)) {             // namespace absent au tout premier démarrage
    Serial.println("[FLASH] aucun reglage enregistre : valeurs par defaut");
    return parDefaut;
  }
  size_t lu = prefs.getBytes(CLE_ZONE, &zf, sizeof(zf));
  prefs.end();

  if (lu != sizeof(zf) || zf.version != VERSION_FORMAT || !zoneValide(zf.zone)) {
    Serial.println("[FLASH] reglages absents ou invalides : valeurs par defaut");
    return parDefaut;
  }

  Serial.printf("[FLASH] zone chargee : T %.1f-%.1f C, H %.0f-%.0f %%, air<=%d, X=%lu min, periode=%lu min\n",
                zf.zone.tMin, zf.zone.tMax, zf.zone.hMin, zf.zone.hMax, zf.zone.airMax,
                (unsigned long)zf.zone.dureeMin, (unsigned long)zf.zone.periodeMin);
  return zf.zone;
}

void sauverZone(const Zone& z) {
  if (!zoneValide(z)) {
    Serial.println("[FLASH] zone refusee (valeurs incoherentes) : rien n'est ecrit");
    return;
  }

  ZoneFlash zf;
  memset((void*)&zf, 0, sizeof(zf));               // octets de remplissage à 0 : comparaison fiable
  zf.version = VERSION_FORMAT;
  zf.zone    = z;

  Preferences prefs;
  if (!prefs.begin(NAMESPACE, false)) {
    Serial.println("[FLASH] erreur : ouverture NVS impossible");
    return;
  }

  // On n'écrit que si quelque chose a changé (économise la Flash)
  ZoneFlash ancienne;
  if (prefs.getBytes(CLE_ZONE, &ancienne, sizeof(ancienne)) == sizeof(ancienne) &&
      memcmp(&ancienne, &zf, sizeof(zf)) == 0) {
    prefs.end();
    Serial.println("[FLASH] zone identique : pas d'ecriture");
    return;
  }

  size_t ecrit = prefs.putBytes(CLE_ZONE, &zf, sizeof(zf));
  prefs.end();
  Serial.println(ecrit == sizeof(zf) ? "[FLASH] zone sauvegardee" : "[FLASH] erreur d'ecriture de la zone");
}

void ajouterHistorique(const Enregistrement& e) {
  HistoriqueFlash h;
  lireHistoriqueFlash(h);

  h.lignes[h.prochain] = e;                        // écrase la plus ancienne quand c'est plein
  h.prochain = (h.prochain + 1) % HISTORIQUE_MAX;
  if (h.nombre < HISTORIQUE_MAX) h.nombre++;

  Preferences prefs;
  if (!prefs.begin(NAMESPACE, false)) {
    Serial.println("[FLASH] erreur : ouverture NVS impossible");
    return;
  }
  size_t ecrit = prefs.putBytes(CLE_HISTORIQUE, &h, sizeof(h));
  prefs.end();

  if (ecrit == sizeof(h))
    Serial.printf("[FLASH] historique : +1 ligne (ts=%lu, %s), %d/%d\n",
                  (unsigned long)e.ts, e.alerte ? "ALERTE" : "OK", h.nombre, HISTORIQUE_MAX);
  else
    Serial.println("[FLASH] erreur d'ecriture de l'historique");
}

int lireHistorique(Enregistrement* tab, int max) {
  if (tab == nullptr || max <= 0) return 0;

  HistoriqueFlash h;
  lireHistoriqueFlash(h);

  int n = (h.nombre < max) ? h.nombre : max;
  // La plus récente est juste avant "prochain" ; on remonte dans le temps.
  for (int i = 0; i < n; i++) {
    int idx = (h.prochain - 1 - i + HISTORIQUE_MAX) % HISTORIQUE_MAX;
    tab[i] = h.lignes[idx];
  }
  return n;
}

// Petit utilitaire pour les tests (non déclaré dans stockage.h pour ne pas changer l'interface) :
// déclarer "void effacerStockage();" dans le sketch de test pour l'utiliser.
void effacerStockage() {
  Preferences prefs;
  if (prefs.begin(NAMESPACE, false)) {
    prefs.clear();
    prefs.end();
  }
  Serial.println("[FLASH] stockage efface");
}
