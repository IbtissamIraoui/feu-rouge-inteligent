# Feu rouge intelligent : ESP32 + SUMO + DQN

Carrefour à 4 feux commandé par un **ESP32**, relié à une simulation **SUMO** du vrai carrefour
**Av. Ben Badis × Rue Brahim Roudani (El Jadida)**, avec un agent d'apprentissage par renforcement (**DQN**).

```
Page web de l'ESP32  ⇄  ESP32 (LED réelles)  ⇄  pont Python  ⇄  SUMO (voitures, piétons)
     (commande)            (feux)               (traduction)        (carrefour réel)
```

- La **page web de l'ESP32** est le poste de commande : modes Automatique, Intelligent, DQN, Manuel, Nuit, Stop.
- **SUMO** envoie à l'ESP32 le nombre de voitures en attente sur chaque axe ; l'ESP32 renvoie la couleur des feux, appliquée dans SUMO.
- Quand SUMO est connecté, la page affiche le carrefour SUMO en direct à la place de l'animation.

Axe 1 = Av. Ben Badis (feux **A** et **C**, toujours de la même couleur).
Axe 2 = Rue Brahim Roudani et rue en face (feux **B** et **D**).

## Installation

```
pip install eclipse-sumo traci sumolib numpy
```

Arduino IDE avec la carte **ESP32 Dev Module**.

## Montage

Sur la maquette : A en haut à gauche, B en haut à droite, C en bas à droite, D en bas à gauche.
Les feux opposés en diagonale (A et C, B et D) changent ensemble.

| Feu | Vert | Orange | Rouge |
|---|---|---|---|
| A | D19 | D18 | D4 |
| B | D21 | D22 | D23 |
| C | D13 | D27 | D26 |
| D | D32 | D25 | D33 |

Patte longue de chaque LED vers la broche ; les pattes courtes d'un même feu reliées ensemble, puis une
résistance de 220 Ω (100 Ω si les LED vertes sont trop faibles) vers GND.
**Ne pas utiliser** D34, D35, D36, D39 (entrée seulement sur l'ESP32) ni D12 (broche de démarrage).

## Firmware ESP32

1. Copier `carrefour_esp32/secrets.example.h` en `carrefour_esp32/secrets.h` et y mettre le Wi-Fi.
   `secrets.h` n'est jamais publié (voir `.gitignore`).
2. Ouvrir `carrefour_esp32/carrefour_esp32.ino` dans l'IDE Arduino (onglets `page.h` et `secrets.h` à côté), téléverser.
3. Moniteur série à 115200 bauds : l'adresse de la page s'affiche (`Connecte. Ouvrir : http://…`).
   Sans Wi-Fi, l'ESP32 crée son propre réseau `Carrefour-ESP32` : page sur `http://192.168.4.1`.

`#define MODE_TEST true` allume les LED une par une et affiche la broche testée : utile pour vérifier le câblage.

## Lancer SUMO avec la carte

Le PC doit être sur le même Wi-Fi que l'ESP32 (ou sur son réseau `Carrefour-ESP32`) :
```
python pont_sumo_esp32.py --esp 192.168.4.1 --port 8765 --gui
```
Remplacer l'adresse par celle du moniteur série. La page de l'ESP32 passe à « SUMO connecté ».
Laisser la fenêtre SUMO ouverte : la fermer arrête le pont (l'ESP32 repasse alors seul en mode Intelligent).
Sans `--gui`, la simulation tourne en arrière-plan et se voit seulement dans la page.
Windows peut demander d'autoriser Python sur le réseau : accepter pour les réseaux privés.

Autres usages :

| Commande | Rôle |
|---|---|
| `python pont_sumo_esp32.py --local smart --gui` | SUMO seul, sans carte (`auto`, `smart`, `aleatoire`, `dqn`) |
| `python pont_sumo_esp32.py --local smart --web` | jumeau numérique dans le navigateur, sans carte |
| `python esp32_simule.py 8080` puis `python pont_sumo_esp32.py --esp 127.0.0.1:8080` | tester le pont avec un ESP32 simulé |
| `python pont_sumo_esp32.py --comparer --duree 1800 --graines 3` | comparer les 4 modes avec les mêmes voitures |
| `python dqn_feux.py --episodes 100 --duree 1800` | entraîner l'agent DQN |

## Le carrefour réel dans SUMO (« real world »)

Le réseau vient d'OpenStreetMap et est converti avec les outils officiels de SUMO :

| Étape | Outil | Fichier |
|---|---|---|
| Carte (zone ≈ 400 m × 400 m) | API OpenStreetMap | `reel/carrefour_eljadida.osm` |
| Routes, voies, double chaussée de Ben Badis, trottoirs, passages piétons, carrefour à feux | `netconvert` | `reel/eljadida.net.xml` |
| Bâtiments, verdure, parkings | `polyconvert` | `reel/eljadida.poly.xml` |
| Trafic : 12 mouvements, piétons, heure de pointe (600 s à 1 800 s) | `construire_reel.py` | `reel/eljadida.rou.xml` |
| Description lue par le code (feu, arrivées par axe, feux A/B/C/D) | `construire_reel.py` | `reseau.json` |

Reconstruire après avoir changé les débits dans `gen_trafic.py` :
```
python construire_reel.py
```
Le pont, le DQN et le jumeau lisent `reseau.json` (module `reseau.py`). Pour revenir au carrefour simple
dessiné à la main (`carrefour.*.xml`), supprimer `reseau.json` ou lancer avec la variable `RESEAU=simple`.

Les débits de voitures et de piétons sont des **estimations**, pas des comptages réels.

**Photo satellite (facultative).** Les captures Google Maps ne sont pas publiées (droits de Google).
Pour en ajouter une : capture nord en haut, carrefour au centre, enregistrée en `reel/fond_reel.png`
(≈ 56 m de large), puis `python construire_reel.py`. SUMO et le jumeau l'affichent sous les routes.

## Le DQN

Agent écrit avec numpy seulement, d'après Mali et Bousmah (2021).

| Élément | Choix |
|---|---|
| Réseau | 7 entrées, 2 couches de 64 neurones (ReLU), 2 sorties |
| État | voitures arrêtées et présentes par axe, axe au vert, durée du vert |
| Action | axe 1 (A et C) ou axe 2 (B et D) au vert, décision toutes les 5 s |
| Récompense | moins l'attente cumulée des voitures arrêtées (÷ 100) |
| Entraînement | 100 épisodes de 1 800 s sur le carrefour réel, trafic de 0,4 à 2 fois le trafic normal |

En mode DQN (bouton de la page), l'agent tourne sur le PC et choisit l'axe ; l'ESP32 gère l'orange et le tout-rouge.

## Résultats (simulation, carrefour réel)

3 essais de 30 minutes avec piétons et heure de pointe, mêmes voitures pour chaque mode :

| Mode | Véhicules arrivés | Attente moyenne | Trajet maximal |
|---|---|---|---|
| Automatique (cycle fixe) | 1 171 | 11,2 s | 360 s |
| **Intelligent (règle)** | **1 180** | **10,6 s** | 313 s |
| Aléatoire | 1 111 | 14,9 s | 376 s |
| DQN | 1 069 | 11,1 s | 276 s |

Sur ce réseau, la règle Intelligente est la meilleure. Le DQN égale le cycle fixe sur l'attente moyenne
mais laisse passer moins de véhicules : son état (comptage sur des tronçons jusqu'à 1,3 km) reste à améliorer.
Ce sont des résultats de simulation, pas des mesures sur la maquette.

## Fichiers

| Fichier | Rôle |
|---|---|
| `carrefour_esp32/` | firmware ESP32 (`carrefour_esp32.ino`, page web `page.h`, modèle `secrets.example.h`) |
| `pont_sumo_esp32.py` | pont SUMO ⇄ ESP32, modes locaux, comparaison, serveur du jumeau |
| `reseau.py`, `reseau.json` | description du réseau actif (réel ou simple) |
| `construire_reel.py`, `gen_trafic.py` | construction du scénario réel, débits et profil horaire |
| `reel/` | carte OSM et fichiers SUMO du carrefour réel |
| `dqn_feux.py`, `dqn_modele.npz`, `entrainement.csv` | agent DQN, modèle entraîné, historique |
| `jumeau.html` | jumeau numérique (carte réelle, voitures, feux) |
| `esp32_simule.py` | ESP32 simulé pour les tests |
| `carrefour.*.xml`, `decor.py` | ancien carrefour simple dessiné à la main |
| `resultats_comparaison.csv` | détail de la dernière comparaison |

## Licences et sources

Données cartographiques © les contributeurs d'OpenStreetMap, sous licence
[ODbL](https://opendatacommons.org/licenses/odbl/) (`reel/carrefour_eljadida.osm` et les fichiers SUMO qui en dérivent).
