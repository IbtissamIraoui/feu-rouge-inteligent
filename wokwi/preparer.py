#!/usr/bin/env python3
"""
Prépare la maquette Wokwi à partir du vrai firmware (carrefour_esp32/).

  python wokwi/preparer.py            # copie le firmware : sketch.ino, page.h, feux.h
  python wokwi/preparer.py --compiler # en plus, compile pour l'extension Wokwi de VS Code

Les fichiers à mettre dans un projet ESP32 sur wokwi.com sont ensuite dans le dossier wokwi/ :
sketch.ino, page.h, feux.h, secrets.h, diagram.json, libraries.txt.
"""
import argparse
import os
import shutil
import subprocess
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
FIRMWARE = os.path.join(os.path.dirname(ICI), "carrefour_esp32")


def arduino_cli():
    """arduino-cli du PATH, sinon celui livré avec l'IDE Arduino 2 sous Windows."""
    trouve = shutil.which("arduino-cli")
    if trouve:
        return trouve
    ide = os.path.join(os.environ.get("LOCALAPPDATA", ""), "Programs", "Arduino IDE", "resources", "app",
                       "lib", "backend", "resources", "arduino-cli.exe")
    return ide if os.path.exists(ide) else None


def main():
    p = argparse.ArgumentParser(description="Prépare la maquette Wokwi")
    p.add_argument("--compiler", action="store_true", help="compile aussi le firmware pour Wokwi dans VS Code")
    args = p.parse_args()

    shutil.copyfile(os.path.join(FIRMWARE, "carrefour_esp32.ino"), os.path.join(ICI, "sketch.ino"))
    for f in ("page.h", "feux.h"):
        shutil.copyfile(os.path.join(FIRMWARE, f), os.path.join(ICI, f))
    print("Copiés dans wokwi/ : sketch.ino, page.h et feux.h (depuis carrefour_esp32/)")

    if not args.compiler:
        print("Sur wokwi.com : nouveau projet ESP32, puis remplacer/ajouter sketch.ino, page.h, feux.h, secrets.h,"
              " diagram.json et libraries.txt.")
        return

    cli = arduino_cli()
    if not cli:
        sys.exit("arduino-cli introuvable : installez l'IDE Arduino 2 ou arduino-cli.")
    # arduino-cli veut un dossier dont le nom est celui du croquis
    dossier = os.path.join(ICI, "build", "sketch")
    os.makedirs(dossier, exist_ok=True)
    for f in ("page.h", "feux.h", "secrets.h"):
        shutil.copyfile(os.path.join(ICI, f), os.path.join(dossier, f))
    shutil.copyfile(os.path.join(ICI, "sketch.ino"), os.path.join(dossier, "sketch.ino"))
    sortie = os.path.join(ICI, "build")
    r = subprocess.run([cli, "compile", "--fqbn", "esp32:esp32:esp32", "--output-dir", sortie, dossier])
    if r.returncode:
        sys.exit("La compilation a échoué.")
    print("Firmware compilé dans wokwi/build/. Dans VS Code : ouvrir le dossier wokwi/, puis « Wokwi: Start Simulator ».")


if __name__ == "__main__":
    main()
