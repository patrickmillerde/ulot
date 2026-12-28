# Mandy ❤️ Charly

Musikvideo zum Song, gebaut als Programm: Ein eigener Path Tracer in C++ und Metal rechnet das Zimmer, ein zweites Programm schneidet echtes Filmmaterial dazu und legt Korn, Blenden und Ton darüber. Schwarzweiß, 25 Bilder je Sekunde, 5.177 Bilder (3:27).

**Zuerst lesen:** [UEBERGABE.md](UEBERGABE.md) (Stand, Wünsche des Auftraggebers, was verworfen ist, nächste Schritte), dann [host2/DREHBUCH.md](host2/DREHBUCH.md) (Szenen und Regeln).

## Voraussetzungen
- Mac mit Apple-Chip, Xcode Command Line Tools, `ffmpeg`, `python3`
- `python3 -m venv .venv && .venv/bin/pip install -r requirements.txt` (nur für die Filmprüfung und einige Vorarbeiten)
- Blender mit der Erweiterung MPFB nur, wenn Körperhaltungen neu entstehen sollen

## Was nicht im Repository liegt
Song, Filmclips und große Rechendaten. `host2/material.txt` nennt jede Datei.

```bash
host2/material.sh pruefen
```

Das Paket liegt vorübergehend online (8,2 GB, entpackt 13 GB). Die Adresse bekommst du vom Auftraggeber:

```bash
host2/material.sh holen https://…
```

Auf dem Rechner, der schon alles hat, packt `host2/material.sh packen ziel.tar` das Material ein. Auf dem anderen Rechner im Hauptordner mit `tar xf ziel.tar` auspacken. Der Song muss als `Mandy & Charly Mastered.wav` im Hauptordner liegen.

Ohne dieses Paket entstehen die Daten so:

| Daten | Woher |
|---|---|
| `archiv/neu/mk*.mp4`, `px*.mp4` und andere Clips | herunterladen, Quellen in `host2/archiv/QUELLEN.md` und `host2/archiv/neu/QUELLEN_v19.md` |
| `archiv/neu/innen_*.mp4` | `host2/innen/alle.sh` |
| `archiv/neu/vfx_*.mp4` | `host2/vfx.sh` |
| `data/clips/` | `TEIL=x ./schneiden --holen`, danach `./augen` für die Streifen über den Augen |
| `data/*/koerper.bin`, `bewegung.bin` | Blender-Skripte `host2/tools/lage_*.py`, Aufruf steht jeweils in der zweiten Zeile |
| `data/dusche/mann.raw`, `data/euphorie/mann.raw` | `host2/tools/mann.sh` |
| `bett.bin`, `stoff.bin`, `hose.bin`, `masse.bin`, `menge.bin` | Zwischenspeicher, entstehen beim ersten Start |
| `data/spiegel/klo_*.png` | Standbilder der Klotür und Kabinen aus Pexels-Clips; nur im Materialpaket |

## Film bauen
Alles in `host2/`:

```bash
cd host2 && ./film.sh v19 960x540 14
```

Das baut die Programme, rechnet die Zimmerszenen (auf einem M5 rund 100 Minuten), schneidet, erzeugt eine Ansichtsfassung und prüft Bildzahl, Blitze und Ton. Ein abgebrochener Lauf macht beim nächsten Start weiter.

Einzelne Schritte:

| Befehl | Zweck |
|---|---|
| `./bau.sh`, `./schneiden.sh`, `./werkzeuge.sh` | Programme bauen |
| `python3 tools/standbild.py test "roller:64.6 final:313"` | Standbilder genau wie im Schnitt, nach `out/standbild/` |
| `./probe.sh name` | ein Bild je Einstellung |
| `TEIL=x ./zimmer.sh x 960x540 14 n5 n16` | nur einzelne Einstellungen neu rechnen (Nummern aus `./schneiden --plan`) |
| `TEIL=x ./schneiden --holen 3 9` | Filmclips für Schnitt-Einträge neu ausschneiden (Nummern: `tools/nummern.py`) |
| `./ganz.sh ziel.mp4 960x540 [Teile]` | schneiden und zusammensetzen |
| `python tools/pruef_film.py film.mp4` | fertigen Film prüfen (braucht numpy) |

Die Teile heißen `anfang strophe1 drop roller strophe2 bruecke final ende`. Für `drop` bleibt `TEIL` leer, die Spur heißt dann `vorschau_zimmer`, die von `ende` heißt `vorschau_ende`. Für den Film gehört immer `MASKE=1` dazu (`film.sh` setzt es selbst).

## Wo steht was
| Datei | Inhalt |
|---|---|
| `src/schnitt.h`, `src/plan_mitte.h` | Schnittpläne, jede Zeile mit Schlag, Clip oder Kamera |
| `src/regie.h` | Kameras und Licht im Zimmer |
| `src/lage_*.cpp` | eigene Szenen (Euphorie, Dusche, Rauchen, Rave, Handy …) |
| `src/goo.cpp`, `src/daemon.cpp` | die beiden Pulver |
| `src/maske.cpp` | Sturmhaube und Mund |
| `src/shader.metal` | Path Tracer, wird beim Start gelesen |
| `schnitt/schnitt.cpp`, `src/film.h` | Schnitt, Blenden, Korn |
| `innen/` | Blutbahn, Synapse, Hirn |
| `optimize_cost.md` (Hauptordner) | gemessene Zeiten und Fallen |

## Rechte
- Song und Sturmhaubenmotiv gehören dem Auftraggeber.
- Clips: Mixkit Free License, Pexels License, einzelne unter CC BY. **Vier Clips verlangen eine Nennung**, der fertige Text für die Videobeschreibung steht in `host2/archiv/QUELLEN.md`.
- Pexels: erkennbare Personen nicht in schlechtem Licht zeigen. Im Drogenteil deshalb nur Hände, Rücken und Silhouetten.
- Körper aus MakeHuman/MPFB, Tattoo-Vorlagen vom Cleveland Museum of Art, beides CC0.
