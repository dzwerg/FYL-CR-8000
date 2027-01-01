# FYL CR-8000 · DATENZWERGS EDELSCHROTT
Kostenlose, unabhängige Interpretation zweier Rhythmusmaschinen von 1981.
Entwicklungsstand 0.3. Keine Samples, ROMs oder Online-Dienste im Instrument.

## [Web spielen](https://dzwerg.github.io/FYL-CR-8000/)
Im Projektordner `python3 -m http.server 8021 --directory web` starten und
http://localhost:8021/ aufrufen. Nach dem ersten vollständigen Laden offline nutzbar.
Start spielt das ausgewählte Pattern. Pads spielen und wählen die Stimme,
die beiden unteren Tastenreihen ändern die 32 Sechzehntel.
Accent und Flam wirken je Schritt. Song liest die Banknummern im Textfeld zyklisch.
Intro und Fill starten sofort und kehren nach 32 Schritten zurück.
Für MIDI eine Stimme wählen, MIDI Learn drücken und eine Note senden.
Clock wechselt zwischen aus, Eingang und Ausgang für alle verbundenen Ports.
REC erneut drücken, um die Aufnahme zu speichern. Presets sichern alle fünf Bänke.
MIDI-Import übernimmt die ersten 32 Schritte (SMF 0/1 mit PPQ, quantisiert).
WAV-Loop und Stems umfassen das aktuelle Pattern, Kit enthält Einzelschläge.

## Native Vorschau
DPF, 65 Klang- und Transportparameter, Stereo, MIDI Note On.
Im Host **Sequencer** einschalten, um ohne MIDI-Noten zu spielen.
Pattern 1 bis 5 wählt Kupfer, Nachtbus, Kieswerk, Intro oder Fill-in.
Alle fünf laufen als 32-Step-Schleifen mit eigener Uhr (33–375 BPM).
Tempo und Swing steuern das Timing, Tolerance, Age, Hum und Supply die Schaltung.
Beim Wechsel läuft die Schrittposition weiter. Aus- und Einschalten startet bei Schritt 1.
Die ersten 57 Parameter sind unverändert. Beim Öffnen einer neuen Instanz
ist der Sequencer ausgeschaltet. MIDI-Noten bleiben im laufenden Betrieb spielbar.
Der zusätzliche WebView-Editor verwendet HTML und CSS der Webversion.
Die fünf Pattern werden als 160 weitere Parameter gesichert. Seit dem Entwicklungsstand nach 0.3.0-alpha.1 läuft der Song im Audioprozessor.
Bis zu 32 Pattern-Nummern (1–5) werden zyklisch gespielt. Die Bankauswahl
bestimmt weiter, welches Pattern bearbeitet wird. Bei laufendem Sequencer
starten MIDI-Noten 24 und 25 Intro und Fill sofort für jeweils 32 Schritte.
Anschließend beginnt das unterbrochene Pattern von vorn. In 0.3.0-alpha.1
muss der Editor für Song und Rücksprung offen bleiben. Aufnahme, MIDI Learn,
externe MIDI-Clock und DAW-Sync fehlen in diesem Release. Dateidialoge sind hostabhängig.

Im Entwicklungsstand im Plugin „DAW on“ wählen und den Sequencer mit Start
scharfschalten. Der Host steuert Start, Stopp und Tempo. Die Tempoanzeige
behält den manuellen Wert für „DAW off“. Bei gültiger x/4-Zeitachse folgt
der Song auch Positionssprüngen ab Projektanfang. Ohne diese Angaben beginnt
er beim Start der Wiedergabe mit dem ersten Schritt. In Standalone ohne
Hosttransport „DAW off“ verwenden.
Der Linux-Editor benötigt eine verfügbare WebKitGTK- oder Qt-WebEngine-Laufzeit.
Für die einfache Version ohne WebView bleibt der Host-Editor verfügbar.

Stimmen in Parameterreihenfolge und MIDI-Noten:

    BD SD LT HT LC MC HC CB C  RS CY HH OH HCp
    36 38 45 50 64 63 62 56 75 37 49 42 46 39

## Bauen und prüfen
Zig 0.13.0 für WASM und ARM-Objekte, GNU C++ und Make für Linux.

    sh build.sh
    sh arm.sh
    git clone https://github.com/DISTRHO/DPF DPF
    git -C DPF checkout b2db699be0a10fb06690313ac5e097bfb4fe5d66
    make -C native -j4 all
    g++ -O3 test.cpp -o /tmp/fyl-test && /tmp/fyl-test
    sh package.sh

Paketbau benötigt clap-validator und pluginval im PATH. Für browser_test.py
Python Playwright mit Chromium bereitstellen.
Siehe HANDOFF.md für Prüfgrenzen, LICENSES.md für Herkunft und DSP-RESEARCH.md für Messwerte.


## Desktop-Editor bauen
DPF wie oben auschecken, dann im Projektordner ausführen.

    git -C DPF submodule update --init --recursive
    make -C native EDITOR_WEB=1 -j3 all
    python3 native/editor.py
    python3 native/test_editor.py

Unter bin/editor liegen die Bundles samt lokalen Ressourcen. Den vollständigen
Ordner behalten. Der Chromium-Test simuliert die JavaScript-Schnittstelle des
Hosts. Für den Standalone-Build wird JACK benötigt.

## Hardware-Kandidaten
**MPC** · Der Reiter GROOVE spielt die 14 Instrumente per Fingertipp.
KIT A–D steuern Pegel, Panorama, Ton und Decay. In STEPS eine der
16 Spuren wählen und über den Pattern-Fader eine der fünf Bänke bearbeiten.
Alle 32 Schritte inklusive Accent und Flam werden je Bank gespeichert. Die Tasten werden aus dem Web-DOM
gerendert, die Fader und Q-Links stammen aus dem inMusic-SDK.
Für den Build das [SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk)
auf die Revision aus LICENSES.md setzen. MPC_SDK auf dessen absolutes Verzeichnis
und ZIG auf Zig 0.17.1 setzen, dann `sh mpc/build.sh`. Das ZIP in mpc/dist
enthält beide Architekturen. Bei Designänderungen vor dem Build
`python hardware.py` und `python mpc/steps.py` mit Playwright, Chromium
und Pillow ausführen.

**Move** · Schwung Sound Generator v2 ohne eigene Grafik. Die Hauptseite
enthält Transport, Pattern 1–5 und Klangcharakter. Ein Treffer fokussiert
die Seite der Stimme mit vier Reglern. Die Schrittfolgen sind fest.
`sh move/build.sh` mit Zig 0.13 erzeugt build/fyl-cr-8000-move.tar.gz.

Beide Kandidaten sind ohne Gerätetest. Datei- und Songfunktionen der Webversion
sind auf diesen Geräten noch offen. iOS und OP-1 sind zurückgestellt.

## [Downloads 0.3.0 Alpha 1](https://github.com/dzwerg/FYL-CR-8000/releases/tag/v0.3.0-alpha.1)
| Paket | Inhalt | Nachweis |
|---|---|---|
| FYL-windows-x64.zip | VST3 | pluginval Stufe 5 |
| FYL-mac-universal.zip | VST3 und AUv2, Intel und Apple Silicon | lipo, pluginval Stufe 5 und auval auf Apple Silicon |
| FYL-linux-x64.tar.gz | VST3, CLAP und Standalone | pluginval, clap-validator, CLAP-Testhost und Xvfb mit virtuellem Audiogerät |
| FYL-windows-app.zip | Standalone x64 | DPF-Selbsttest |
| FYL-mac-app.zip | Standalone Universal | lipo und DPF-Selbsttest |
| FYL-web.zip | Web inklusive WASM | Chromium mit Offline-Neustart |

Die Mac-Bundles tragen lokale Ad-hoc-Signaturen und sind nicht notarisiert.
Die Standalone-Selbsttests prüfen Initialisierung und einen leeren Audioblock.
Beim Entpacken den resources-Ordner neben der Anwendung belassen.
Für die beiden App-ZIPs gilt APPS-SHA256SUMS, für die übrigen Archive SHA256SUMS.

### MPC-Vorschau aus dem SDK
[Groove und Pads](docs/MPC-Groove.png) · [32-Step-Editor](docs/MPC-Steps.png)

### MIDI Learn im Desktop-Entwicklungsstand

Pad auswählen, MIDI Learn drücken und eine einzelne Note am Host-Eingang
spielen. Der Editor übernimmt den zuletzt gemeldeten Anschlag. Ab dem
nächsten Anschlag gilt die Zuordnung auch bei geschlossenem Editor.
Bereits belegte Noten werden getauscht. Undo macht den Tausch rückgängig.
Die Zuordnung gehört zum Preset und wird für MIDI-Dateien verwendet.
24 und 25 sind beim Lernen für Intro und Fill gesperrt. Bei Web-Presets
mit diesen Noten haben im laufenden Sequencer Intro und Fill Vorrang.

### MIDI-Clock im Linux-CLAP ab dem Entwicklungsstand

Der Sync-Schalter wechselt zwischen internem Tempo („DAW off“), DAW,
Clock In und Clock Out. Mit Start den Sequencer aktivieren. Clock In
erwartet sechs Pulse pro Sechzehntel und folgt MIDI Start, Stop und
Continue. Clock Out sendet Start, 24 Pulse pro Viertelnote und Stop.
Der Host muss MIDI-Echtzeitnachrichten weiterleiten. Bei gleichzeitiger
Automation hat DAW-Sync Vorrang. Für VST3 und AU den DAW-Modus verwenden.
