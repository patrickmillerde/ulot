# Gauntlet zur Vorschau des ganzen Songs (28.12.2026)

Acht unabhängige Kritiker (drei Opus, fünf Sonnet), keiner kannte die anderen. Material: `out/gauntlet/`. Ton konnte niemand hören.

| Stimme | Note |
|---|---|
| Schnitt | 7 |
| Regie UK, VFX/Kamera, Raverin, Streetworker (nüchtern) | je 6,5 |
| DnB-Label, YouTube/Rechte, Zuschauer ohne Vorwissen | je 6 |

## Selbst nachgeprüft und bestätigt
- **Hose fehlt** im weiten Rave (Einst. 46): 1:22,9 / 1:32,0 / 2:37,3. Bei 1:03,4 und 1:13,9 sitzt sie.
- **Türme stürzen zweimal ein:** 0:56,7 bis 0:58 fallen beide, ab 2:01 steht der mittlere wieder, bei 2:27,3 auch der linke, 2:54,7 fällt er noch einmal.
- **3:14,8:** Bass springt von rund −30 auf −7 dB, das Bild steckt mitten in einer Blende.
- **2:30,4:** Bild kommt ein Einzelbild (40 ms) nach dem Schlag. Am ersten Drop stimmt es (10 ms), da irrte der Schnitt-Kritiker.
- **Kamera 4** (1:28,5 / 1:33,2 / 2:53): freie Stelle am Hals liest sich als Nase oder Schnabel.
- **0:43:** Bahnsteig mit Uhr und Stadtbahn, nicht London.
- **Klo-Paar** (0:06 / 0:29 / 2:24 / 3:01): Kyrillisch an der Wand, erkennbare Gesichter direkt nach der Übergabe (Pexels-Lizenz).
- **Fenster von hinten** (2:16 / 3:17): `traum()` verbiegt auch Wände und Vorhang. Die Verzerrung ist gewollt, die Wände müssen gerade bleiben.
- **Korn:** in Hautnahen absichtlich halbiert (`schnitt.cpp`, Kameras 20, 22, 23, 24, 26, 27).

## Einig
- Letzter Drop wiederholt den ersten, ab 2:52 lässt es nach (5 von 8).
- Er im Rave wirkt wie im Paillettenhemd (4 von 8).
- Zu viele verschiedene Paare, teils Werbelächeln (4 von 8).
- Schluss ist dieselbe Einstellung wie „Face ID“ (3 von 8).

## Streit
- Röhrchen an der Line ab 0:13: für Regie und VFX einer der besten Momente, für YouTube und Streetworker raus (Altersbeschränkung, Auslösereiz).
- „LEFTOVER“: Vorschaubild oder zu erklärend.

## Nicht anfassen
Spiegel mit den zwei Linien (0:09), Aufbäumen und Hand am Drop (0:56), Stille „But who loves me?“ (2:27,6), er am Fenster (2:16), Griff zum Handy am Schluss (3:22).

## Umgesetzt in Fassung 16 (28.12.2026)
Entscheidung des Nutzers: Röhrchen bleibt („das ist Kunst“), „Face ID“ bleibt, der Schluss wird neu. Danach kam von ihm der Glitch-Streifen über den Augen dazu.
- Hose: Rave-Einstiege liegen jetzt vor dem Ende der Tanzbewegung. Türme: einer je Drop. Bass bei 3:14,85: harter Schnitt auf den Schlag.
- Klo-Paar, Bahnsteig, fremdes Profil bei 1:53, Kuss bei 3:10 und Liegen bei 3:21 sind raus. Lockenkopf mk1388 von neun auf fünf Stellen.
- Volle Bedeckung erst im letzten Drop, dort vier neue Blicke, ab 2:51 schneller geschnitten. Rave fünfmal statt zehnmal, Körner dort dunkler.
- `traum()`: Wände bleiben gerade, Ränder dunkel. Korn in Hautnahen .80 statt .50. Kamera 25: vorderes Drittel dunkel.

# Zweite Runde (28.12.2026, Fassung 16)
Vier strenge Kritiker ohne Vorwissen: Zuschauer 6, Schnitt 7,5, Regie/Label 7 („veröffentlichen ja, aber erst nach Punkt 1 bis 3“), VFX/Kamera 7 von 10.

## Umgesetzt
- **Schluss 3:14,8:** Bass setzt bei 194,800 s ein, das Bild kam 2 Bilder zu spät und zeigte fremde Füße. Jetzt: er liegt still und bedeckt von oben, auf den Bass reißen alle Körner auf einen Schlag ab (Schalter `RISS` in `goo.cpp`/`daemon.cpp`/`regie.h`, gilt nur im echten Schluss, Rückgriffe mit `um()` behalten die langsame Ablösung).
- **3:16 Arm:** Körner werden weniger statt mehr. **3:19:** statt der Straße der Turm, der als einziger noch steht.
- **Beide Drops** ein Bild früher. **0:57,5:** nur Staub, der Trümmerklumpen sah wie ein Gesicht aus.
- **Dritter Arm:** Der Pulverstrang vom Spiegel zur Hand las sich von oben als dürrer Arm. Jetzt lose Krümel nur auf dem Laken.
- **Projektion:** füllt jetzt alles, was die Kamera bis zum Schnitt sieht (schwarzer Balken bei 0:48 und 1:04).
- **Schlussbild:** Deckensaum lief genau von der Hand zur Bettkante und wirkte wie ein überlanger Arm, liegt jetzt tiefer.
- **Fenster:** abstehende Strähnen, 70 % davon dunkel (helles Haar ist im Gegenlicht weiß vor weiß).
- **Augenstreifen:** auf kleinen Gesichtern höchstens 30 Bildpunkte hoch (bei 960), auf großen 11,5 % der Streifenbreite, Fugen schwächer, verschwindet in Blitz und Nebel, bei 1:33 weg.
- **2:52 bis 3:03:** zwei lange Halte („They fall in love“ / „I fall apart“) statt vier gleicher Schnittmuster. Stockstellen 1:26,9, 2:07,2, 2:34,2 getauscht. Seitenansichten 1:27,8 und 3:05,5 getauscht. Drei weiche Blenden sind jetzt Körnerblende oder harter Schnitt.

- **Eigene Durchsicht danach:** Bildriss im Fenster läuft nicht mehr durch den Kopf (`ry` in `schnitt/schnitt.cpp`), Turm 2:01,5 ohne Trümmerklumpen (Quelle ab 59,7 s).

## Bewusst gelassen
- Rave-Totale („wie ausgeschnitten“, VFX): Regie und Zuschauer nennen sie unter den stärksten Stellen.
- Nackte Haut in der Handy-Szene zwischen zwei bedeckten Bildern (1:37,5).
- „Freies Auge“ in den Projektionen: ist meist das Gesicht des Jungen unter dem projizierten.
