"""Génère carrefour.rou.xml : trafic d'un carrefour urbain d'El Jadida (Av. Ben Badis x Av. Brahim Roudani).
Les débits sont des ESTIMATIONS (pas des comptages réels) : modifiez-les ici puis relancez  python gen_trafic.py
Ben Badis = axe Nord-Sud (axe 1, grande avenue) ; Brahim Roudani = axe Est-Ouest (axe 2)."""

# véhicules par heure, hors pointe, pour chaque route (arrivée -> sortie)
DEBITS = {
    "N_vers_S": 500, "S_vers_N": 450,        # tout droit sur Ben Badis
    "E_vers_W": 220, "W_vers_E": 200,        # tout droit sur Brahim Roudani
    "N_vers_W": 80,  "S_vers_E": 70,  "E_vers_N": 60, "W_vers_S": 55,     # tourne à droite
    "N_vers_E": 40,  "S_vers_W": 35,  "E_vers_S": 30, "W_vers_N": 30,     # tourne à gauche
}
EDGES = {"N": ("N2C", "C2N"), "S": ("S2C", "C2S"), "E": ("E2C", "C2E"), "W": ("W2C", "C2W")}

# profil de la journée simulée (secondes) : (début, fin, coefficient)
PROFIL = [(0, 600, 1.0),        # circulation normale
          (600, 1800, 1.7),     # heure de pointe
          (1800, 2400, 1.2),    # retour au calme
          (2400, 7200, 0.9)]    # creux

# mélange de véhicules : voitures (couleurs du parc marocain), motos (très présentes au Maroc), camions et bus
TYPES = """    <vTypeDistribution id="mix">
        <vType id="mix_blanche" probability="0.31" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="245,245,245" guiShape="passenger/sedan"/>
        <vType id="mix_grise" probability="0.18" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="170,175,182" guiShape="passenger/hatchback"/>
        <vType id="mix_noire" probability="0.12" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="35,37,40" guiShape="passenger/sedan"/>
        <vType id="mix_bleue" probability="0.07" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="40,75,140" guiShape="passenger/hatchback"/>
        <vType id="mix_rouge" probability="0.05" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="170,30,35" guiShape="passenger/hatchback"/>
        <vType id="mix_beige" probability="0.04" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="205,190,160" guiShape="passenger/wagon"/>
        <vType id="mix_utilitaire" probability="0.03" vClass="passenger" accel="2.6" decel="4.5" length="4.5" minGap="2.5" maxSpeed="13.89" sigma="0.5" color="230,230,230" guiShape="passenger/van"/>
        <vType id="mix_moto" probability="0.15" vClass="motorcycle" accel="3.5" decel="5.0" length="2.2" width="0.8" minGap="1.0" maxSpeed="15" sigma="0.6" color="200,40,40" guiShape="motorcycle"/>
        <vType id="mix_camion" probability="0.03" vClass="truck" accel="1.4" decel="4.0" length="9" width="2.5" minGap="3.0" maxSpeed="11" sigma="0.4" color="235,235,235" guiShape="truck"/>
        <vType id="mix_bus" probability="0.02" vClass="bus" accel="1.2" decel="4.0" length="12" width="2.5" minGap="3.0" maxSpeed="11" sigma="0.4" color="30,110,170" guiShape="bus/city"/>
    </vTypeDistribution>"""


def main():
    L = ['<?xml version="1.0" encoding="UTF-8"?>',
         "<!-- Trafic estimé d'El Jadida : heure de pointe entre 600 s et 1800 s. Généré par gen_trafic.py -->",
         "<routes>", TYPES, ""]
    for nom in DEBITS:
        a, b = nom.split("_vers_")
        L.append('    <route id="%s" edges="%s %s"/>' % (nom, EDGES[a][0], EDGES[b][1]))
    L.append("")
    for d, f, k in PROFIL:
        for nom, q in DEBITS.items():
            L.append('    <flow id="f_%s_%d" type="mix" route="%s" begin="%d" end="%d" period="exp(%.5f)"/>'
                     % (nom, d, nom, d, f, q * k / 3600.0))
    L.append("</routes>")
    open("carrefour.rou.xml", "w", encoding="utf-8").write("\n".join(L) + "\n")
    print(sum(DEBITS.values()), "véh/h hors pointe,", round(sum(DEBITS.values()) * 1.7), "véh/h en pointe")


if __name__ == "__main__":
    main()
