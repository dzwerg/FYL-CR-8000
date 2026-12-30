# FYL CR-8000 · DATENZWERGS EDELSCHROTT
Kostenlose, unabhängige Interpretation zweier Rhythmusmaschinen von 1981.
Entwicklungsstand 0.2. Keine Samples, ROMs oder Online-Dienste im Instrument.

## Web spielen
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
Linux x86_64, Host-Editor mit 65 Parametern, Stereo, MIDI Note On.
Im Host **Sequencer** einschalten, um ohne MIDI-Noten zu spielen.
Pattern 1 bis 5 wählt Kupfer, Nachtbus, Kieswerk, Intro oder Fill-in.
Alle fünf laufen als 32-Step-Schleifen mit eigener Uhr (33–375 BPM).
Tempo und Swing steuern das Timing, Tolerance, Age, Hum und Supply die Schaltung.
Beim Wechsel läuft die Schrittposition weiter. Aus- und Einschalten startet bei Schritt 1.
Die ersten 57 Parameter sind unverändert. Beim Öffnen einer neuen Instanz
ist der Sequencer ausgeschaltet. MIDI-Noten bleiben im laufenden Betrieb spielbar.
Schritteditor, Song, automatischer Fill-Rücksprung und Dateioperationen gibt es bisher
nur im Web. Eine Synchronisierung zum DAW-Transport fehlt noch.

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
