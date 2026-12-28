# Kosten-Notizen „HOST"

## Rendern (Apple M5, gemessen 2026-12-27)
- Full HD, 64 Strahlen pro Pixel: 254 Bilder in 15:32 min (rund 3,7 s pro Bild). Ganzer Song (5.177 Bilder) hochgerechnet: gut 5 h.
- 4K-Standbild, 128 Strahlen: rund 30 s. Bewegungsvorschau 640x360, 24 Strahlen: 75 s.

## Was Zeit und Tokens spart
- Erst Kontaktbogen (`./sheet.sh`, mehrere Zeitpunkte in einem Lauf), dann Vorschau, dann Endrendering.
- Endrendering erst starten, wenn alle Einstellungen bei 1280x720 geprüft sind (ein Lauf musste abgebrochen werden).
- Änderungen am Host-Körper verschieben den Bewuchs: danach alle Einstellungen neu prüfen.

## Version 2 „Bett" (`host2/`, gemessen 2026-12-27)
- Full HD, 96 Strahlen: 329 Bilder in 16:43 min (rund 3 s pro Bild, zwei Hälften parallel). Ganzer Song (5.177 Bilder) hochgerechnet: rund 4,5 h.
- Vorschau 640x360 mit 14 Strahlen: ganzer Test in gut 1 min. 4K-Standbild mit 128 Strahlen: 15 bis 23 s.
- Regie, Licht und Kamera stehen nur in `src/regie.h`, die Gegenstände in `src/dinge.mm`, Mandy und Charly in `src/goo.cpp`.
- Stoffe liegen als Cache in `data/` (`bett.bin`, `jeans*.bin`, `shirt*.bin`). Nach Änderungen an Körper, Bett oder Kleidung löschen, sonst bleibt der alte Stand.
- Teuer waren Muster, die nach Computer aussehen (Spirale, Blattadern auf dem Laken). Vor dem Bauen prüfen: Gibt es das so in echt?

## Version 3 „Pulver, flüssige Masse, bewegter Körper" (`host2/`, gemessen 2026-12-27)
- Full HD, 64 Strahlen, zwei Hälften parallel: 329 Bilder in 36:20 min. Ein einzelner Prozess: 82 Bilder in 7:45 min (rund 5,7 s pro Bild). Parallel lohnt sich in Full HD nicht, nur bei kleinen Vorschauen. Ganzer Song (5.177 Bilder) hochgerechnet: rund 8 bis 9,5 h.
- Vorschau 640x360 mit 14 Strahlen: rund 4 min. 480x270 mit 10 Strahlen: 82 Bilder in 40 s. Blitzwert schon an dieser kleinen Vorschau messen, nicht erst am Endrendering (hat eine Nachrechnung gekostet).
- `--from` und `--to` sind Sekunden im Song, keine Bildnummern.
- `./nachtrag.sh name größe spp bild` ersetzt nur das Ende ab einem harten Schnitt.
- Bewegung des Körpers steht in `src/regie_bewegung.h`, die Formen kommen aus `tools/bewegung.py` (Blender, 7 s) nach `data/bewegung.bin`.
- Flüssigkeit geändert: `VER` in `src/fluid.cpp` erhöhen, sonst bleibt der alte Cache `data/masse.bin`.
- Teuer war Raten bei der orangen Linie an der Flanke (Spiegelung des Arms, kein Fehler). Bei rätselhaften Stellen sofort ein Diagnosebild mit eingefärbten Werten rendern.
- Farbstile nicht neu rendern: `./look/alle.sh ein.mp4 ordner` legt acht Stile über ein fertiges Video (13 s Full HD in gut 2 min). `FRAMES=30,100 ./look/look stil ein.mp4 aus.png` macht einen Kontaktbogen in wenigen Sekunden. Die Blitzbilder stehen fest in `look.cpp` (`blitz()`), bei neuem Schnitt anpassen.

## Version 4 „Schwarzweiß, Körner, Archivfilm" (`host2/`, gemessen 2026-12-27)
- Zimmer und Schnitt sind getrennt: `./zimmer.sh name 960x540 14` rechnet nur die Bilder im Zimmer (27,8 s Song in 9:52 min), `./schneiden out/_name.mkv out/x.mp4 960x540` legt Archivfilm, Blenden, Korn und Ton dazu (19 s).
- Andere Archivstelle, andere Blende, andere Helligkeit: nur `src/schnitt.h` ändern, `./schneiden.sh`, `./schneiden --holen`, neu schneiden. Das Zimmer nicht neu rechnen, solange die Zimmer-Einstellungen gleich bleiben.
- Übergänge prüfen ohne Video: `FRAMES=10,20 ./schneiden zimmer.mkv bogen.png 960x540`.
- Full HD, 64 Strahlen: rund 6 s pro Zimmerbild (zwei Standbilder gemessen). Etwa 60 % der Bilder sind Zimmer, ganzer Song hochgerechnet: 5 bis 6 h.
- Archivstellen vor dem Einbau als Bogen mit 2,5 Bildern pro Sekunde ansehen. Zwei Stellen lagen sonst eine Sekunde neben dem Motiv.
- Alte Skripte `render.sh` und `nachtrag.sh` liegen nur noch in `host2/alt/src_v3/` (inzwischen gelöscht).

## Version 5 „Vorlage ernst nehmen, Material von heute" (`host2/`, gemessen 2026-12-27)
- Gibt der Nutzer ein Foto als Vorlage: erst Aufbau, Größen und Plätze abschreiben, dann nur Motive und Text tauschen. Frei erfundene Tattoos kosteten eine ganze Runde.
- Tattoos: `tools/flash.py <drucke> data/flash` macht aus gemeinfreien Stichen Tinte (3 s), Platzierung in `src/tattoo.mm`. Motive unter 60 mm und Schrift unter 7 mm gehen bei 960x540 im Korn unter.
- Haut und Haare immer zuerst ohne Korn und im neutralen Licht prüfen: `HELL=1 ./host2 --grain 0 --still ...` (gut 1 s pro Bild plus Start).
- Neue Filmstellen mit der alten Zimmerspur prüfen, während die neue rechnet: `./schneiden alt/_vorschau_zimmer_v4.mkv probe.mp4 640x360`.
- `./schneiden --holen 5 25` schneidet nur die genannten Clips neu. Clips mit Projektion (cam 4) nie anfassen, solange `zimmer.sh` läuft.
- Clubaufnahmen haben Stroboskop: Zeitlupe unter 1 schaltet Glättung ein. Immer Blitzwert messen, höchstens 3 pro Sekunde.
- `data/bett.bin` neu rechnen dauert gut 20 s, Decke liegt bei Versatz .945 flach.
- Kleine Vorschau komplett: 12:30 min (Version 6: 15:19 min). Nur eine Stelle ändern: `./stueck.sh vorschau_zimmer 960x540 14 94 202` rechnet Bild 94 bis 201 neu und setzt sie ein (108 Bilder in 3:18 min).
- Schnitt im Plan eingefügt: alle Clip-Nummern verschieben sich, danach `rm data/clips/c*.raw` und `./schneiden --holen`.
- Porträt-Einstellung 22 hat ein eigenes, versetztes Fensterlicht (`lights` in `src/regie.h`).

## Version 6 „Echter Körper, London, Schnitt auf dem Schlagmuster" (`host2/`, gemessen 2026-12-27)
- Körper: `tools/koerper.py` mit 865.678 Punkten, Knochen, Sehnen, Adern und Narben kommen aus `src/anatomie.cpp` (feste Höhe h0, Rippen h1 wachsen mit Atem und Bogen). Nach Änderung am Netz: `koerper.bin`, `bewegung.bin` neu und `bett.bin` löschen.
- Rippen sieht man nur im flachen Licht. Zuerst Lichtrichtung mit vier kleinen Bildern nebeneinander vergleichen (640x360, wenige Sekunden je Bild), erst dann an der Form drehen.
- Schnittplan: `z,cx,cy` ist der Ausschnitt, `st` die Machart (HAND, RUCK, NACHZUG, NEON, GLATT). Ausschnitt und Machart kosten kein Neurechnen des Zimmers, nur 20 s Schnitt.
- NACHZUG und Zeitlupe machen dunkle Clubclips zu Matsch. Höchstens bei hellen, klaren Motiven.
- Clubmenge mit Blitzlicht: GLATT, keine Überbelichtung am Anfang. Sonst 3,5 Blitze pro Sekunde.
- Neuer Schnittplan mit alter Zimmerspur geprüft, während die neue rechnete: hat drei Fehler ohne Wartezeit gefunden.
- Vorschau 27,8 s bei 960x540: Zimmer 15:19 min (feineres Netz, vorher 12:30), Schnitt rund 20 s.
- archive.org: Flickr-Bestand mit `identifier:Flickr* AND licenseurl:(*licenses\/by\/*)` durchsuchen, dort liegen echte Privatvideos. Wikimedia sperrt nach wenigen Anfragen (429).
- Korn in Haut-Nahaufnahmen halbiert (`schnitt.cpp`, vor `F.run`), sonst sieht man Poren und Narben nicht. Kostet nur den Schnitt.

## Version 7 „Mensch statt 3D-Figur, Übernahme, Schluss" (`host2/`, gemessen 2026-12-27)
- Zwei Zeitfenster: ohne Schalter der erste Drop (`PLAN_A`), mit `TEIL=ende` das Songende (`PLAN_E` in `src/schnitt.h`). Gilt für `host2`, `schneiden`, `zimmer.sh`, `stueck.sh`. Clips des Endes heißen `data/clips/e*.raw`.
- Nur EIN Prozess auf der Grafik. Zwei gleichzeitig mit über 30 Mio. Dreiecken brauchen 10 bis 48 s pro Bild, einer allein 1,5 bis 3,5 s.
- Haare: `src/schopf.cpp` (Leitsträhnen, Büschel, verschwitzte Strähnen). Der 3D-Eindruck kam vor allem von zu gleichmäßigen Haaren und einem symmetrischen Gesicht, nicht vom Licht.
- Augen: `data/lider.bin` aus `tools/lider.py`, Kurve `lidauf` in `src/regie_bewegung.h`. Augäpfel müssen der Haut folgen, auch ihrer Stauchung (`Motion::schaedel`). Prüfen mit `DBG=1`: Rest unter 0,3 mm.
- Neue Körperteile immer in ALLEN Kameras und bei stark gedrehtem Kopf ansehen. Im Porträt war alles gut, in der Mundeinstellung standen die Augäpfel heraus.
- Daten aus Blender liegen gut 5 cm höher als im Programm (`Body::hub`), weil der Körper in die Matratze sinkt.
- Vorschau komplett bei 960x540 und 14 Strahlen: Schluss (17,5 s Song) 12:55 min, Drop (27,8 s) 22:27 min, im Schnitt 2,6 s pro Zimmerbild. Schnitt und Prüfung beider Teile gleichzeitig: gut 1 min.
- `mk344` hat ab Sekunde 5 Stroboskop (4 Blitze pro Sekunde), nur sehr kurz verwenden. Gesicherter Stand dieser Version: `host2/alt/src_v7`, `host2/alt/data_v7`.

## Version 8 (27.12.2026): Gesicht dunkel, Rechenzeit gedrittelt
- Zeitfresser war der Geometriebaum je Bild, nicht das Licht. Über die Hälfte der Dreiecke waren Haare. `grob()` in `src/main.mm` nimmt jedes vierte Haar doppelt dick, außer in den Einstellungen 22, 23, 26. Dazu `PreferFastBuild`. Statt 2,6 s jetzt 0,7 bis 1,3 s je Bild in 960x540. `FEIN=1` erzwingt alle Haare, `ZEIT=1` zeigt, wo die Zeit bleibt.
- Dunkel und verwischt entsteht im Schnitt (`gx,gy,gr,gd,gz` in `src/schnitt.h`): ändern kostet Sekunden, kein neues Rendern.
- Nur geänderte Einstellungen rechnen: `./stueck.sh name größe spp a b`. Schluss (153 Bilder) in 2:14 min. Starten des Programms kostet jedes Mal 25 bis 40 s, also Stücke bündeln.
- Kontrolle vorab: Standbilder mehrerer Kameras in einem Aufruf (`--still t datei kamera` mehrfach) kosten je unter 1 s.

## Eigene Haltungen und Sub-Agents (27.12.2026)
- Szenen mit anderer Körperhaltung: `src/lage.h` (Schnittstelle), `tools/lage.py` (Skelett zu Daten), Start mit `LAGE=name`. Zeiten unter 20 s rechnen die Einstellung einzeln, `--cam` wählt sie.
- `host2` sperrt die Grafik selbst (`/tmp/host2_grafik.lock`): mehrere Prozesse dürfen gestartet werden, es rechnet immer nur einer.
- Je Agent eine Arbeitskopie (Quelltext kopiert, Daten verlinkt), gemeinsames Briefing in einer Datei, Einzelauftrag mit Zahlen und Abnahmepunkten.

## Anfang mit freiem Material und VFX (27.12.2026)
- Echtes Material freistellen ist billiger und echter als rendern: `schnitt/vfx.cpp` rechnet beide Übergabe-Clips in 10 s. Clips mit leerem Hintergrund am Anfang suchen, dann ist die Maske sauber.
- Pexels: Seiten nur normal im Browser öffnen, Abfragen per Skript blockt die Seite. Die Dateiadresse steht auf der Clip-Seite.
- `TEIL=anfang` rechnet 0:00 bis 0:24,5. `./schneiden --plan` zeigt, welche Bilder welche Einstellung braucht, `zimmer.sh name größe spp 47 48` rechnet nur diese Einstellungen neu.

## Zusammenführen mehrerer Agents (28.12.2026)
- Sehr lange Zeilen machen `git merge-file` unbrauchbar. Vorher nach `;`, `{` und `,` umbrechen (Marke \x01), mischen, Marken wieder entfernen: aus zwei ganzen Dateien wurden so fünf kleine Konflikte.
- Jeder Agent nennt belegte Shader-Werte. Doppelt belegt war `F.pj[2].w` (unter 1 = Makro `fein`, ab 1 = Aussicht vor dem Fenster).
- Nach dem Zusammenführen ein Standbild je Einstellung in einem Bogen: dauert rund 1 min und zeigt Lichtfehler sofort (Hand vor zu dunkler Scheibe, `Lage::fenster`).
- `$1:e...` und `$sz:r` sind in zsh Dateinamen-Kürzungen: in Skripten immer `${1}` schreiben.

## Ganzer Song als Vorschau (28.12.2026)
- Mitte des Songs (0:24 bis 0:39 und 1:07 bis 3:09) in 960x540 mit 14 Strahlen: 3424 Filmbilder, 79 min Rechenzeit am Stück (`./alle_teile.sh`). Schneiden aller vier großen Teile gleichzeitig: 80 s, Messung des ganzen Films: rund 1 min.
- Vorher je Einstellung ein Probebild (`./probe.sh`), das fand die meisten Fehler für wenige Minuten Rechenzeit. Was es nicht zeigt: Flackern und projizierte Filmbilder in Bewegung. Projektionen deshalb mit zwei Bildern je Einstellung prüfen.
- Die Blitzmessung mit schwarzem Zimmer war zu optimistisch (13 % statt 41 %), weil Projektionen fehlen. Projizierte Clips vorher einzeln auf Stroboskop messen.
- Nachrechnen nach Stücknummer (`n5 n16`) statt nach Kamera: 155 statt 317 Bilder.

## Zweite Kritikrunde und Nachbesserung (28.12.2026)
- Rechenzeit in 960x540 mit 14 Strahlen: 1 bis 1,4 s je Bild, bei voller Körnermasse rund 2,4 s.
- Neue Effekte (Explosion, Strähnen, Deckensaum) erst als Standbild mit `--still` prüfen, dann die Einstellung rechnen. Fast jeder erste Versuch war falsch (Körper im Schatten, helles Haar unsichtbar vor hellem Himmel).
- Änderungen nur im Schluss über einen Schalter (`RISS`), damit Rückgriffe mit `um()` nicht mitgerechnet werden müssen.
- Kontrollbögen erst nach dem Ende der Rechnung ziehen, sonst zeigen sie die alte Spur.
- Streifen, Bildriss und Clip-Einstiege kosten kein Rendern: alle acht Teile neu schneiden, messen und Ansicht erzeugen dauert zusammen unter 10 min.
- Clips vor dem Einbau als Bogen mit 4 Bildern je Sekunde ansehen: Staub und Trümmer ergeben sonst zufällige Gesichter.

## 28.12.2026, Fassung 18
- Drei Opus-Agents parallel (Innenwelt, zwei Haltungen), rund 45 min: 5-h-Fenster von 31 auf 59 %. Fertigmeldung nach dem Hinweis „nur noch echte Fehler, höchstens 5 Aufrufe“ kam in wenigen Minuten: Aufrufgrenze gleich in den Auftrag schreiben.
- Lange Rechnung in einer Kopie des Projekts (`cp -c`, kostet keinen Platz) starten, während die Agents bauen. Warten kostet nichts, wenn ein einziger Hintergrundlauf alles verkettet (`fertig18.sh`).
- Kameraproben selbst mit vier Standbildern entscheiden, bevor ein Agent an einer schlechten Kamera weiterfeilt.

## Fassung 19 und Übergabe (28.12.2026)
- Echter Mann statt 3D-Figur: freistellen mit macOS Vision (`tools/mann.sh`, unter 1 min) und als dunklen Umriss einsetzen. Billiger und glaubwürdiger als jede weitere Runde am Körper.
- Pulverkuss: rund 35 min Arbeit und 350.000 Tokens eines Agents, danach vom Nutzer abgelehnt. Eine neue Bildidee zuerst als Satz oder als ein einziges Standbild zeigen, bevor ein Agent Clips baut.
- Neue Euphorie- und Duschbilder erst als Standbild geprüft; ganze Zimmerrechnung (rund 3.000 Bilder) geschätzt 90 bis 120 min.
- Fassungen 1 bis 12, rund 7.600 Prüfbilder und zwei Arbeitskopien gelöscht. Ein vollständiger Bau läuft jetzt über `film.sh`.
