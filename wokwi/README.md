# Maquette Wokwi

Simulation en ligne de la maquette : ESP32 DevKit, 4 feux (A, B, C, D) de 3 LED, une résistance de 220 Ω par feu,
sur les **mêmes broches** que `carrefour_esp32.ino`. Le programme qui tourne est le vrai firmware.

| Axe 1 au vert (A et C) | Axe 2 au vert (B et D) |
|---|---|
| ![Wokwi : axe 1 au vert](../docs/captures/wokwi_axe1_vert.png) | ![Wokwi : axe 2 au vert](../docs/captures/wokwi_axe2_vert.png) |

Les deux feux d'un même axe changent toujours ensemble ; entre les deux axes, il y a l'orange puis au moins 2 s de tout rouge.

| Feu | Vert | Orange | Rouge | Place |
|---|---|---|---|---|
| A | D19 | D18 | D4 | haut gauche |
| B | D26 | D14 | D13 | haut droite |
| C | D32 | D33 | D25 | bas droite |
| D | D21 | D22 | D23 | bas gauche |

## Sur wokwi.com (navigateur)

1. `python wokwi/preparer.py` : copie le firmware dans ce dossier (`sketch.ino`, `page.h` et `feux.h`).
2. Ouvrir <https://wokwi.com/projects/new/esp32>.
3. Menu ▾ à gauche des onglets → **Upload file(s)…** → choisir les 6 fichiers de ce dossier :
   `sketch.ino`, `page.h`, `feux.h`, `secrets.h`, `diagram.json`, `libraries.txt` (remplacer ceux qui existent).
4. Lancer la simulation ▶. Le moniteur série affiche les changements de mode et la connexion au Wi-Fi virtuel
   `Wokwi-GUEST`.
5. **Save** (compte Wokwi gratuit) pour garder le projet et obtenir un lien à partager.

Sur wokwi.com, la page web de l'ESP32 n'est pas joignable depuis ton navigateur : pour la voir, utiliser VS Code.

## Dans VS Code (avec la page web)

1. Installer l'extension **Wokwi Simulator** et activer la licence gratuite (`F1` → *Wokwi: Request a New License*).
2. `python wokwi/preparer.py --compiler` (compile avec `arduino-cli`).
3. Ouvrir le dossier `wokwi/` dans VS Code, puis `F1` → *Wokwi: Start Simulator*.
4. La page de commande de l'ESP32 simulé s'ouvre sur <http://localhost:8180> (voir `wokwi.toml`).

## MQTT dans Wokwi

Désactivé par défaut. Pour l'essayer, mettre `test.mosquitto.org` dans `SECRET_MQTT_HOST` (`wokwi/secrets.h`).
C'est un courtier public : n'importe qui peut lire et envoyer des messages sur `carrefour/...`.
