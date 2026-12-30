<p align="center"><img src="logo/logo-horizontal.svg" alt="Carrefour intelligent" width="340"></p>

# Feu rouge intelligent : ESP32 + SUMO + DQN

Carrefour à 4 feux commandé par un **ESP32**, relié à une simulation **SUMO** du vrai carrefour
**Av. Ben Badis × Rue Brahim Roudani (El Jadida)**, avec un agent d'apprentissage par renforcement (**DQN**).

```
Page web de l'ESP32  ⇄  ESP32 (LED réelles)  ⇄  pont Python  ⇄  SUMO (voitures, piétons)
     (commande)            (feux)               (traduction)        (carrefour réel)
                               ⇅ (facultatif)
                        courtier MQTT (Mosquitto)  ⇄  Node-RED, Grafana, téléphone…
```

- **Une seule interface** : la page web de l'ESP32. Sans carte, `python pont_sumo_esp32.py --web` lance un
  ESP32 virtuel qui sert exactement la même page.
- La **page web de l'ESP32** est le poste de commande : modes Automatique, Intelligent, DQN, Manuel, Nuit, Stop.
- **SUMO** envoie à l'ESP32 le nombre de voitures en attente sur chaque axe ; l'ESP32 renvoie la couleur des feux, appliquée dans SUMO.
- Quand SUMO est connecté, la page affiche le carrefour SUMO en direct à la place de l'animation.
- Le **tableau de bord** de la page suit le trafic en direct (voir plus bas).
- L'ESP32 et le pont peuvent aussi communiquer par **MQTT**, le protocole standard de l'IoT.

Axe 1 = Av. Ben Badis (feux **A** et **C**, toujours de la même couleur).
Axe 2 = Rue Brahim Roudani et rue en face (feux **B** et **D**).

## Architecture

![Architecture animée : les blocs apparaissent un par un (maquette, ESP32, navigateur, pont Python, SUMO, agent DQN, courtier MQTT, Node-RED, n8n, WhatsApp) et des pointillés défilent dans le sens des données](docs/architecture_animee.gif)

Les pointillés défilent dans le sens des données ; deux voies côte à côte = échange dans les deux sens.
Couleurs : rouge, maquette et ESP32 · violet, pont Python et SUMO · orange, agent DQN · vert, MQTT et supervision.

**Schéma détaillé :**

![Architecture du projet : maquette ESP32, réseau Wi-Fi et MQTT, PC avec le pont, SUMO et l'agent DQN, extensions Node-RED et n8n](docs/architecture.svg)

Traits pleins : le cœur du projet. Pointillés violets : **Node-RED** et **n8n**, abonnés au courtier MQTT
(`carrefour/#`) pour la supervision, l'historique et les alertes WhatsApp (voir [Node-RED et n8n](#node-red-et-n8n)).

## Captures d'écran

**Interface** : en-tête, état des deux axes, simulation SUMO sur images satellite réelles (circulation colorée comme
Google Maps), et modes dans la barre de droite.

![Interface du carrefour intelligent](docs/captures/interface.jpg)

**Indicateurs en direct**, files d'attente des deux axes, dernière décision de l'agent DQN et journal des feux.

![Indicateurs, files d'attente et agent DQN](docs/captures/indicateurs.jpg)

<table>
<tr>
<td width="62%"><b>Thème sombre</b><br><img src="docs/captures/theme_sombre.jpg" alt="Thème sombre"></td>
<td width="38%"><b>Sur téléphone</b> (modes en bas de l'écran)<br><img src="docs/captures/telephone.jpg" alt="Interface sur téléphone"></td>
</tr>
<tr>
<td><b>Entraînement du DQN</b> : courbe d'apprentissage et résultats<br><img src="docs/captures/entrainement_dqn.jpg" alt="Entraînement du DQN"></td>
<td><b>Fenêtre SUMO</b> avec le fond satellite<br><img src="docs/captures/sumo_gui_satellite.png" alt="sumo-gui avec fond satellite"></td>
</tr>
</table>

**Vidéo de démonstration** (5 min, voix off et sous-titres en français) : [`demo/demo_carrefour_intelligent.mp4`](demo/demo_carrefour_intelligent.mp4)

La vidéo a été tournée avant la correction de la mesure : les chiffres à jour sont ceux de la partie [Résultats](#résultats-simulation-carrefour-réel).

Réalisé par Ibtissam Iraoui, Rajae Elkamili, Houda Riad et Safaa Ouard.

| Moment | Partie |
|---|---|
| 0:00 | Titre, le problème, l'architecture, le vrai carrefour dans SUMO (OpenStreetMap) |
| 0:53 | L'interface : SUMO sur images satellite, modes, indicateurs, entraînement DQN, thème sombre |
| 2:19 | L'agent DQN : ce qu'il mesure, décide et optimise ; courbe d'apprentissage |
| 2:53 | La maquette réelle (ESP32, 4 feux) et la maquette simulée sur Wokwi |
| 3:32 | Supervision Node-RED (tableau de bord, modes envoyés par MQTT, flux) et alertes WhatsApp avec n8n |
| 4:15 | Comparaison des modes, résultats, bilan et perspectives |

Images satellite © Esri, Maxar, Earthstar Geographics · Réseau routier © contributeurs OpenStreetMap.

## Installation

```
pip install -r requirements.txt
```

Arduino IDE avec la carte **ESP32 Dev Module** et la bibliothèque **PubSubClient** (Nick O'Leary),
à installer depuis le gestionnaire de bibliothèques.
`paho-mqtt` et un courtier MQTT ne servent que si on utilise MQTT.

## Montage

Sur la maquette : A en haut à gauche, B en haut à droite, C en bas à droite, D en bas à gauche.
Les feux opposés en diagonale (A et C, B et D) changent ensemble.

| Feu | Vert | Orange | Rouge |
|---|---|---|---|
| A | D19 | D18 | D4 |
| B | D26 | D14 | D13 |
| C | D32 | D33 | D25 |
| D | D21 | D22 | D23 |

Patte longue de chaque LED vers la broche ; les pattes courtes d'un même feu reliées ensemble, puis une
résistance de 220 Ω (100 Ω si les LED vertes sont trop faibles) vers GND.
**Ne pas utiliser** D34, D35, D36, D39 (entrée seulement sur l'ESP32) ni D12 (broche de démarrage).

Pour tester sans matériel, la même maquette existe en simulation sur **Wokwi** : voir [`wokwi/README.md`](wokwi/README.md).

<table>
<tr>
<td align="center"><img src="docs/captures/wokwi_axe1_vert.png" alt="Wokwi : axe 1 au vert" width="380"><br><b>Axe 1 au vert</b> : feux A et C verts, B et D rouges</td>
<td align="center"><img src="docs/captures/wokwi_axe2_vert.png" alt="Wokwi : axe 2 au vert" width="380"><br><b>Axe 2 au vert</b> : feux B et D verts, A et C rouges</td>
</tr>
</table>

## Firmware ESP32

1. Copier `carrefour_esp32/secrets.example.h` en `carrefour_esp32/secrets.h` et y mettre le Wi-Fi.
   `secrets.h` n'est jamais publié (voir `.gitignore`).
2. Ouvrir `carrefour_esp32/carrefour_esp32.ino` dans l'IDE Arduino (onglets `feux.h`, `page.h` et `secrets.h` à côté), téléverser.
3. Moniteur série à 115200 bauds : l'adresse de la page s'affiche (`Connecte. Ouvrir : http://…`).
   Sans Wi-Fi, l'ESP32 crée son propre réseau `Carrefour-ESP32` : page sur `http://192.168.4.1`.

`#define MODE_TEST true` allume les LED une par une et affiche la broche testée : utile pour vérifier le câblage.

## Sécurité des feux

La carte applique ces règles elle-même, quoi que demandent la page, MQTT ou l'agent DQN :

| Règle | Valeur |
|---|---|
| Vert minimal, dans tous les modes (sauf Stop et Nuit) | 5 s |
| Vert maximal, dans tous les modes | 60 s, puis l'autre axe passe au vert |
| Orange | 3 s au moins |
| Tout-rouge | 2 s au moins : le temps de traverser les 27 m du carrefour à 50 km/h |
| Stop et Nuit | passent par l'orange puis le tout-rouge avant de s'arrêter ou de clignoter |

Cette logique tient dans [`carrefour_esp32/feux.h`](carrefour_esp32/feux.h), sans rien d'Arduino. Les tests exécutent
ce même fichier sur le PC. `feux.py` est la même logique en Python, pour l'ESP32 virtuel et SUMO : un test vérifie que
les deux donnent exactement les mêmes feux.

**Limite :** la page et l'API n'ont pas de mot de passe. Toute personne sur le même Wi-Fi peut changer de mode ;
les règles ci-dessus restent appliquées, mais c'est une maquette, pas un contrôleur à installer dans la rue.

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
| `python pont_sumo_esp32.py --web` | **sans carte** : un ESP32 virtuel sert la même interface sur `http://localhost:8000`, SUMO s'y connecte (`--local smart --web` choisit le mode de départ) |
| `python esp32_simule.py 8080` puis `python pont_sumo_esp32.py --esp 127.0.0.1:8080` | tester le pont avec un ESP32 simulé |
| `python pont_sumo_esp32.py --comparer` | comparer les 4 modes avec les mêmes voitures (10 essais de 30 min) |
| `python dqn_feux.py --episodes 100 --duree 1800` | entraîner l'agent DQN |
| `python pont_sumo_esp32.py --mqtt 192.168.1.20 --gui` | comme `--esp`, mais par le courtier MQTT |
| `python esp32_simule.py 8080 --mqtt 127.0.0.1` | ESP32 simulé qui parle aussi MQTT ; sa page est sur `http://127.0.0.1:8080` |

## MQTT

MQTT est facultatif : sans courtier, tout marche comme avant par HTTP.

1. Installer un courtier sur le PC, par exemple [Mosquitto](https://mosquitto.org/download/).
   Pour qu'il accepte la carte, mettre dans `mosquitto.conf` les lignes `listener 1883` et `allow_anonymous true`
   (sur un réseau de confiance uniquement), puis le lancer : `mosquitto -c mosquitto.conf -v`.
2. Dans `carrefour_esp32/secrets.h`, mettre l'adresse IP du PC dans `SECRET_MQTT_HOST`
   (voir `secrets.example.h`), puis téléverser. La page affiche « MQTT connecté ».
3. Lancer le pont par MQTT : `python pont_sumo_esp32.py --mqtt 192.168.1.20 --gui`.

| Sujet | Sens | Contenu |
|---|---|---|
| `carrefour/etat` | ESP32 → | même JSON que `/api/status`, à chaque changement de feu et chaque seconde (retenu) |
| `carrefour/dispo` | ESP32 → | `en ligne` / `hors ligne` (testament : publié par le courtier si la carte disparaît) |
| `carrefour/cmd/mode` | → ESP32 | `auto`, `smart`, `manual`, `night`, `stop`, `dqn` |
| `carrefour/cmd/manuel` | → ESP32 | `0` ou `1` : axe au vert en mode Manuel ou DQN |
| `carrefour/cmd/trafic` | → ESP32 | `n1,n2` : véhicules en attente sur l'axe 1 et l'axe 2 |
| `carrefour/cmd/sumo` | → ESP32 | `1` ou `1\|http://ip:port` (présence de SUMO), `0` à l'arrêt |
| `carrefour/cmd/sim` | → ESP32 | `1` ou `0` : trafic simulé par la carte |
| `carrefour/cmd/config` | → ESP32 | `vert,orange,toutrouge` en secondes, par exemple `15,3,2` ; ramenés dans les limites de sécurité |
| `carrefour/sumo/stats` | pont → | véhicules dans le réseau, arrivés, attente et trajet moyens |

Pour suivre les messages : `mosquitto_sub -h 192.168.1.20 -t "carrefour/#" -v`.
Pour changer de mode depuis le PC : `mosquitto_pub -h 192.168.1.20 -t carrefour/cmd/mode -m smart`.

Sur l'ESP32, MQTT tourne dans une tâche séparée (cœur 0) : si le courtier ne répond pas, les feux ne se figent
pas, et la carte réessaie de se connecter toutes les 2 à 30 s.

**Courtier avec Docker** (le plus simple) : `mqtt/mosquitto.conf` est prêt, et ce script lance (ou relance) le
conteneur `mosquitto-carrefour` sur le port 1883, puis affiche l'adresse à mettre dans `SECRET_MQTT_HOST` :
```
powershell -ExecutionPolicy Bypass -File mqtt\demarrer-mosquitto.ps1
```

## Node-RED et n8n

```
ESP32 ⇄ Mosquitto (carrefour/#) ⇄ Node-RED : tableau de bord, historique CSV, détection des alertes
                                        └─► n8n (webhook) ─► WhatsApp (API Cloud de Meta)
```

**Node-RED** (`node-red/carrefour_flux.json`, avec `node-red-dashboard`) :
- tableau de bord `http://localhost:1880/ui`, onglet **Carrefour El Jadida** : feux et mode, files d'attente
  (jauges et courbe sur 10 min), attente moyenne SUMO, boutons de mode (publiés sur `carrefour/cmd/mode`),
  santé de la carte, de MQTT et de SUMO ;
- historique : `carrefour_historique.csv` (date, mode, couleur des 2 axes, files d'attente, SUMO), écrit dans le
  dossier d'où Node-RED est lancé ;
- alertes envoyées à n8n :
  - **bouchon** : au moins 10 véhicules arrêtés sur un axe pendant 60 s (une alerte par axe toutes les 10 min au plus) ;
  - **ESP32 hors ligne**, puis **de nouveau en ligne** (testament MQTT `carrefour/dispo`) ;
  - le nœud *Tester l'alerte WhatsApp* envoie une alerte d'essai.

Installation : Node-RED → menu ☰ → *Import* → `node-red/carrefour_flux.json` → *Deploy*. Le flux se connecte à
Mosquitto sur `localhost:1883` et appelle n8n sur `127.0.0.1:5678` (pas `localhost` : sous Windows, WSL peut
occuper le même port en IPv6).

**n8n** (`n8n/carrefour_alertes_whatsapp.json`) : webhook `POST /webhook/carrefour-alerte` → mise en forme du
message → WhatsApp par l'API Cloud de Meta, avec le modèle approuvé `alerte_iot`
(« Alerte IoT : {{1}}. Détail : {{2}}. … »), le même que le projet de température LM35.
1. n8n → *Import from file* → `n8n/carrefour_alertes_whatsapp.json`.
2. Nœud **WhatsApp** : remplacer `VOTRE_PHONE_NUMBER_ID` dans l'URL et `VOTRE_NUMERO_SANS_PLUS` dans le corps,
   puis choisir l'identifiant **Header Auth** « WhatsApp Meta » (`Authorization: Bearer <jeton Meta>`).
3. Activer (publier) le workflow.

WhatsApp ne permet d'écrire en premier qu'avec un **modèle approuvé** par Meta : les alertes utilisent donc
`alerte_iot`, et non un message libre.

## Vue satellite en direct (comme Google Maps)

La carte SUMO, affichée dans l'interface de l'ESP32 dès que SUMO est connecté, montre le carrefour sur de
**vraies images satellite** (Esri World Imagery), avec :

- les voitures de SUMO qui roulent sur les vraies routes, à leur position réelle ;
- les 4 feux A, B, C, D et leurs lignes d'arrêt, de la couleur réelle de l'ESP32 ;
- la **circulation en temps réel** colorée comme sur Google Maps : vert fluide, orange ralenti, rouge lent,
  rouge foncé bouché (vitesse moyenne des voitures sur chaque tronçon, comparée à la vitesse permise) ;
- le nom des rues (OpenStreetMap).

Le passage des mètres de SUMO aux coordonnées GPS se fait avec la projection UTM du réseau (zone 29), calculée
dans `pont_sumo_esp32.py` sans bibliothèque supplémentaire. La page choisit seule le zoom le plus fin disponible
(niveau 18 pour El Jadida). Il faut Internet sur le PC qui affiche la page ; sans Internet, la carte OpenStreetMap
dessinée reste visible dessous. Les images Google Maps ne sont pas utilisées : leurs conditions l'interdisent.

### Dans la fenêtre SUMO (sumo-gui)

```
pip install pillow
python satellite_sumo.py
python pont_sumo_esp32.py --local smart --gui
```

`satellite_sumo.py` télécharge une fois les images Esri (zoom 18, environ 770 m × 770 m autour du carrefour),
les assemble dans `reel/satellite.jpg` et les place dans `reel/eljadida.view.xml` à leur position exacte
(projection UTM du réseau). Avec ce fond, le pont n'affiche plus les bâtiments dessinés d'OpenStreetMap : la photo
les montre déjà. Les images ne sont pas publiées avec le projet (`.gitignore`) : chacun lance le script.
`--taille 900` agrandit la zone.

## Tableau de bord

La page de l'ESP32 affiche, en plus des feux :

- le **débit** (véhicules par minute), l'**attente moyenne** mesurée dans SUMO, la file la plus longue,
  les cycles et leur durée moyenne, le signal Wi-Fi et la durée de fonctionnement de la carte ;
- une **courbe des files d'attente** des deux axes sur 3 minutes, avec une bande qui montre l'axe au vert,
  et la part du temps de vert de chaque axe ;
- en mode DQN, la **dernière décision de l'agent** : ses valeurs Q pour chaque axe et ce qu'il a mesuré ;
- un bouton **Exporter CSV** (10 dernières minutes, une ligne par seconde) pour le rapport.

Les statistiques SUMO et l'agent sont lus sur le PC du pont (`/api/resume`) : ils n'apparaissent que si SUMO est connecté.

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
| Réseau | 9 entrées, 2 couches de 64 neurones (ReLU), 2 sorties, **Double DQN** (γ = 0,95) |
| État | mesuré **près de la ligne d'arrêt**, comme des capteurs : par axe, voitures arrêtées à moins de 100 m, voitures présentes à moins de 150 m, attente de la voiture qui attend depuis le plus longtemps ; plus l'axe au vert et la durée du vert |
| Action | axe 1 (A et C) ou axe 2 (B et D) au vert, décision toutes les 5 s |
| Récompense | moins le temps passé à l'arrêt par toutes les voitures depuis la dernière décision (÷ 100) : c'est l'attente mesurée à la fin. Une décision qui change d'axe dure 10 s au lieu de 5, et l'apprentissage en tient compte |
| Sécurité | vert maximal de 60 s, puis l'autre axe passe au vert quoi que décide l'agent |
| Entraînement | 100 épisodes de 1 800 s sur le carrefour réel, trafic de 0,4 à 2 fois le trafic normal ; 4 agents entraînés, le meilleur choisi sur les essais 200 à 203 |

Avant, l'agent comptait les voitures sur des routes d'arrivée allant jusqu'à 1,3 km : une voiture loin du
carrefour pesait autant qu'une voiture devant le feu. Un modèle entraîné avec l'ancien état (7 entrées) est refusé :
il faut le réentraîner.

En mode DQN (bouton de la page), l'agent tourne sur le PC et choisit l'axe ; l'ESP32 gère l'orange et le tout-rouge.

## Résultats (simulation, carrefour réel)

10 essais de 30 minutes avec piétons et heure de pointe, mêmes voitures pour chaque mode. Toutes les voitures comptent,
y compris celles qui sont encore en route ou bloquées à la fin :

| Mode | Véhicules arrivés | Attente moyenne | Attente la plus longue |
|---|---|---|---|
| Automatique (cycle fixe de 10 s) | 1 165 | 14,6 s | 161 s |
| Intelligent (règle) | 1 157 | 16,8 s | 196 s |
| Aléatoire | 1 138 | 22,5 s | 231 s |
| **DQN** | 1 165 | **14,5 s** | 144 s |

Écart d'attente moyenne du DQN, avec sa marge à 95 % :

| Trafic | Contre le cycle fixe | Contre la règle |
|---|---|---|
| Faible (moitié du normal) | **−0,6 s ± 0,3** | **−0,7 s ± 0,3** |
| Normal | 0,0 s ± 2,3 | −2,3 s ± 2,7 |
| Fort (+20 %) | −1,7 s ± 2,5 | **−5,6 s ± 3,8** |

En gras, les écarts prouvés. **À trafic normal, le DQN fait jeu égal avec un cycle fixe bien réglé.** Il fait mieux que
lui à trafic faible, et mieux que la règle à trafic faible et fort, avec un seul modèle pour tous les trafics.

Trois points ont changé la mesure par rapport aux premières versions du projet :
- **Les voitures bloquées comptent.** La moyenne ne portait que sur les voitures arrivées : un carrefour bloqué
  paraissait bon, puisque les voitures coincées n'y figuraient pas.
- **Le carrefour ne se bloque plus.** Des voitures des deux axes restaient coincées au milieu. L'orange dure
  maintenant 3 s et le tout-rouge 2 s, et deux voitures qui s'attendent mutuellement se débloquent après 30 s
  (`ignore-junction-blocker` dans SUMO).
- **Le cycle fixe est réglé.** Ses 10 s de vert, comme les durées de la règle, ont été choisies sur les essais 200 à 203,
  jamais sur les 10 essais du tableau. Avec un cycle fixe mal réglé, n'importe quel agent paraît bon.

Pour refaire ces mesures : `python pont_sumo_esp32.py --comparer`, puis avec `--scale 0.5` et `--scale 1.2`
(et `--sortie` pour choisir le fichier). `python actualiser_page.py` recopie ensuite les chiffres dans la page de la carte.

Ce sont des résultats de simulation, sur des débits estimés, pas des mesures dans la rue ni sur la maquette.

## Fichiers

| Fichier | Rôle |
|---|---|
| `carrefour_esp32/` | firmware ESP32 (`carrefour_esp32.ino`, logique des feux `feux.h`, page web `page.h`, modèle `secrets.example.h`) |
| `pont_sumo_esp32.py` | pont SUMO ⇄ ESP32, modes locaux, comparaison, serveur de la carte SUMO |
| `feux.py` | la logique de `feux.h` en Python |
| `simulateur.py` | choisit libsumo (rapide) ou TraCI |
| `actualiser_page.py` | recopie les résultats mesurés dans la page de l'ESP32 |
| `tests/` | tests automatiques |
| `reseau.py`, `reseau.json` | description du réseau actif (réel ou simple) |
| `construire_reel.py`, `gen_trafic.py` | construction du scénario réel, débits et profil horaire |
| `reel/` | carte OSM et fichiers SUMO du carrefour réel |
| `dqn_feux.py`, `dqn_modele.npz`, `entrainement.csv` | agent DQN, modèle entraîné, historique |
| `jumeau.html` | carte SUMO en direct (satellite, voitures, feux, circulation), intégrée dans l'interface |
| `esp32_simule.py` | ESP32 simulé pour les tests |
| `carrefour.*.xml`, `decor.py` | ancien carrefour simple dessiné à la main |
| `resultats_comparaison.csv`, `resultats_trafic_*.csv` | détail des comparaisons, essai par essai |
| `satellite_sumo.py` | fond satellite de la fenêtre SUMO (images Esri, téléchargées une fois) |
| `logo/` | logo du projet (`logo.svg` icône, `logo-horizontal.svg` avec le nom) |
| `docs/architecture.svg` | schéma d'architecture |
| `docs/architecture_animee.gif` | architecture animée (20 s, en boucle), tirée de la vidéo de démonstration |
| `docs/captures/` | captures d'écran du README |
| `demo/` | vidéo de démonstration |
| `wokwi/` | maquette simulée sur Wokwi (schéma, secrets Wokwi, script de préparation) |
| `mqtt/` | courtier Mosquitto : configuration et script de lancement Docker |
| `node-red/carrefour_flux.json` | flux Node-RED : tableau de bord, historique, alertes |
| `n8n/carrefour_alertes_whatsapp.json` | workflow n8n : alertes WhatsApp (API Cloud de Meta) |

## Tester

```
pip install -r requirements-dev.txt
python -m pytest
```

Les tests couvrent la sécurité des feux, la mesure de l'attente, l'essai qui bloquait le carrefour, et l'accord entre
le programme, le README, la page et la maquette Wokwi. Sur GitHub, le programme est aussi compilé pour l'ESP32.

## Licences et sources

Données cartographiques © les contributeurs d'OpenStreetMap, sous licence
[ODbL](https://opendatacommons.org/licenses/odbl/) (`reel/carrefour_eljadida.osm` et les fichiers SUMO qui en dérivent).
