// Exécute feux.h sur le PC. Entrée : une ligne par action « heure action a b c » ; sortie : l'état après chaque ligne.
#include <cstdio>
#include "../carrefour_esp32/feux.h"
int main() {
  Carrefour c;
  unsigned long t; char q; int x, y, z;
  while (scanf("%lu %c %d %d %d", &t, &q, &x, &y, &z) == 5) {
    uint32_t h = (uint32_t)t;
    if (q == 'd') c.demarrer(h);
    if (q == 'm') c.changerMode(x, h);
    if (q == 'v') c.vouloir(x);
    if (q == 't') c.trafic(x, y);
    if (q == 's') c.signalSumo(x == 1, h);
    if (q == 'r') c.regler(x, y, z);
    c.mettreAJour(h);
    printf("%d %d %d %d %ld %lu %lu %lu %d %d\n", c.mode, c.phase, c.etat[0], c.etat[1], (long)c.tempsRestant(h),
           (unsigned long)c.cycles, (unsigned long)c.passes[0], (unsigned long)c.passes[1], c.voitures[0], c.voitures[1]);
  }
}
