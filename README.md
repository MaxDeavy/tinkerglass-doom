# Doom

Doom läuft auf den DJI Goggles 3, als tinkerglass-Programm. Das Bild liegt auf der Video-Plane (1920×1080, Doom intern 320×200, fünffach und zentriert). Der Stick und Zurück steuern, die Kopfbewegung zielt, wenn Steuerung auf **Kopf** steht.

## Steuerung

Kopf (Standard):

- Kopf drehen und nicken zielt. Yaw wird beim Start und über „Neu zentrieren“ genullt, weil die IMU seitlich driftet.
- Stick hoch/runter läuft, links/rechts geht seitlich.
- Zurück schießt, solange die Taste gedrückt ist.

Stick:

- Links/rechts dreht, hoch/runter läuft. Seitwärts gibt es in diesem Modus nicht.
- Zurück schießt.

Auswahlknopf (Stick drücken): kurzer Klick öffnet Türen und Schalter, Gedrückthalten öffnet die Pause (weiter, neu zentrieren, Steuerung, Empfindlichkeit, beenden). In der Pause geht Zurück eine Ebene zurück.

Episode und Schwierigkeit stehen auf dem Startbildschirm. Ton gibt es nicht.

## Bauen und auf die Brille

Dieses Repo ist nur die Mod. In einem [tinkerglass](https://github.com/tinkerglass-org/tinkerglass)-Checkout muss der Ordner `mods/maxde_doom` heißen, sonst findet `./tg` sie nicht. Node 24, pnpm, Android NDK und adb:

```sh
.\tg dev build --only=maxde_doom --experimental
.\tg dev push maxde_doom --experimental
```

Die Mod ist `experimental`, deshalb liegt sie nicht in einem Release-Paket. Der Menüeintrag heißt **Doom**. Ein RAM-Push ist nach einem Neustart der Brille weg.

tinkerglass selbst einmal über die Web-App installieren (Chrome oder Edge, USB, Firmware `01.00.1600`). Unter Windows braucht die BULK-Schnittstelle 4 oft WinUSB (Zadig), sonst sieht die App die Brille nicht.

## IWAD

`doom1.wad` ist die Shareware von id Software, nur Episode 1, und liegt in diesem Repo. Die Mod installiert sie mit und startet damit, ohne dass jemand etwas hochlädt. Eine Datei im Slot **IWAD** der App (dann `iwad.wad`) ersetzt die Shareware. Kommerzielle WADs (`doom.wad`, Doom II, Plutonia, TNT) gehören nicht hierher.

## Lizenz

Die Engine unter `engine/` ist [doomgeneric](https://github.com/ozkl/doomgeneric) (Chocolate-Doom-Basis). Die Dateiköpfe stehen unter GPL-2.0-or-later, der Text liegt in `LICENSE.doomgeneric`. Dieses Programm ist mit dem tinkerglass-UI (`tg_ui`, AGPL-3.0-or-later) zu einem Binary gebunden. Die Engine bleibt GPL-2.0-or-later, die Kombination folgt AGPL-3.0 Abschnitt 13. `doom1.wad` ist Shareware von id Software und steht nicht unter dieser Lizenz. Kommerzielle IWADs sind nicht enthalten.

Zwei Stellen in der Engine sind angepasst: `g_game.c` (Yaw wird zur Blickrichtung) und `r_main.c` (Pitch schiebt den Horizont, Y-Shear).
