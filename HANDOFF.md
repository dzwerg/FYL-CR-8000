WP1 erste Auswertung abgeschlossen. Offene Messfragen siehe DSP-RESEARCH.md.
WP2 C++ und WASM gebaut (Zig 0.13). g++ -O3 test.cpp erfolgreich bei 44.1/48/96 kHz. DFT einzelner Frequenzen, Transienten, Abklingen, Swing-Zyklus und 24 PPQN geprüft.
WP3/4 Chromium Linux lokal bestanden einschließlich Offline-Neustart, WAV-Aufnahme und Downloads, 960×600 und 1024×768 ohne Scrollen. Kein echter MIDI-Port getestet. Pages API POST 403.

WP5 Linux x86_64 DPF. JACK nur gebaut. CLAP eigener MIDI-Host und
clap-validator 33 bestanden, 10 übersprungen, Warnung bei zufälligen Zustandsbytes.
Unter 8 kHz bzw. über 768 kHz schaltet der Kern nach einem Validatorbefund stumm.
VST3 pluginval Stufe 5 SUCCESS mit DPF-Lebenszykluswarnungen.
Pedalboard 0.9.26 meldet Aktivierungsassertion, vor Freigabe prüfen.
WP6 ARM32 hardfloat und ARM64 nur ELF-Objekte, keine Hostintegration.
Keine Aussagen zu MPC, Move, Blackfin, Windows, macOS oder iOS auf Geräten.

Alpha 1 veröffentlicht unter https://github.com/dzwerg/FYL-CR-8000/releases/tag/v0.1.0-alpha.1
Assets-API 401, daher Downloadlinks auf Commit ecddf69. Alle drei Pakete
erneut heruntergeladen und SHA256SUMS erfolgreich geprüft.
Pedalboard bestand die Onset-Prüfung aller Stimmen bei 44,1 und 48 kHz mit
DPF-Warnungen. Gesamtlauf mit 96 kHz überschritt 120 s. Hardwarelatenz unbekannt.
Pages-Setup erfordert Pages-Schreibzugriff, Settings → Pages → GitHub Actions.
Workflow FYL builds manuell gestartet, Status vor Veröffentlichung kontrollieren.
Desktop candidates sind unbestätigte Builds. Keine iOS-App oder AUv3 vorhanden.
Nächste Schritte: DPF-Lebenszyklus prüfen, native Sequencer- und UI-Anbindung,
MIDI-Jitter an realen Ports messen, Klangvergleich an Originalhardware.

WP4 Update zu df5401d. Pages ist auf Workflow umgestellt, öffentliche URL
beim Abruf HTTP 404. verify und publish-web standen in der Warteschlange.
Der Pages-Job prüft nun sein eigenes Webverzeichnis vor dem Upload mit
Playwright. Lokaler Neubau und python browser_test.py erfolgreich.

WP5 Teilstand 0.2. Gemeinsame Werksrhythmen in patterns.hpp, Abruf in Web
über WASM und in DPF direkt. Hostparameter 57–64 ergänzen Sequencer,
Patternwahl, BPM, Swing und Schaltung. Linux CLAP-Hosttest schaltet alle
fünf Patterns per Parameter, prüft Ton und Stille nach Stop. CLAP 33/0/10
(bestanden/Fehler/übersprungen), Warnung für zufällige Zustandsbytes.
VST3 pluginval 5 SUCCESS mit bestehenden DPF-Freigabewarnungen.
Chromium lokal inklusive Offline-Neustart erfolgreich. Native Schrittbearbeitung,
Host-Sync und Song bleiben offen. JACK nicht im Host geprüft.

Pages liefert HTTP 200. Windows-Build 163452659663 erfolgreich (kein Hosttest).
Mac-Job 163452659930 scheiterte an -fno-gnu-unique durch DPF-Erkennung
mit zwei -arch-Flags. CLANG und MACOS nun explizit gesetzt. CI-Nachweis offen.

Move: Schwung Sound Generator v2 ohne eigene Grafik, 16 vorab reservierte Instanzen,
65 Parameter, Fokus per Schlag und serialisierter Zustand. Hosttest auf x86_64
plus ARM64 ELF-Prüfung, kein Move-Gerätetest. sh move/build.sh mit Zig 0.13.

Desktop 0.3. make -C native EDITOR_WEB=1 all, dann python native/editor.py.
Eigenständiges HTML mit Web-CSS, Pad-MIDI und 5 × 16 × 32 editierbaren Bits.
226 Parameter inklusive 160 versteckter 16-Bit-Hälften und Ausgabe Step.
Songwechsel und Fill-Rücksprung hängen am geöffneten Editor. Kein DAW-Sync.
Linux-Build, CLAP-Host, Chromium-Brückentest mit Testhost und CLAP-Validator
bestanden (33/0/10, Warnung bei Zustandsbytes). pluginval 5 meldete SUCCESS,
aber der DPF-Editorprozess fand keine systemweit installierte WebView.
Damit ist die GUI im echten Host hier nicht abgenommen. Keine Releasefreigabe.

MPC 0.3. Beide ARM-Bibliotheken und Linux-Testbibliothek mit SDK 1.2
und Zig 0.17.1 gebaut. host_sim 19/19, Zustand mit 591 Parametern
bytegleich wiederhergestellt. SDK --strict ohne Fehler/Warnungen.
6 Reiter, 16 lokale Spuransichten im Steps-Reiter. SDK-Vorschau ohne Befund.
Move und MPC auf Hardware ungeprüft, keine Installation und kein Hardware-Release.
Pages-Abruf mit curl: alle zehn Dateien bytegleich zum lokalen Webtest.
Chromium in der Cloud meldete beim direkten HTTPS-Aufruf ERR_CERT_AUTHORITY_INVALID.

Windows-Job 163612289183 kompilierte, scheiterte danach an cp1252 beim
Einlesen der Webressourcen. Der Generator verwendet jetzt explizit UTF-8.

Windows-Editor-Build 163613334933 erfolgreich. Mac 163613335383 baute
die drei Bundles, danach Fehler bei lipo (Eingabepfad vor -verify_arch
erforderlich). CI prüft nun jede Architektur, Ad-hoc-Signatur, AUv2
und Desktop-VST3. Linux prüft die Standalone-Transporttaste mit Xvfb und
Dummy-Audio. Hardware-CI 52852366964 erfolgreich, kein physischer Test.

Mac Universal und pluginval 5 VST3 bestanden in 163614215634.
auval fand die frisch kopierte Komponente noch nicht. Runner aktualisiert
jetzt den AU-Registrar vor dem Test. Windows verwendet Python statt des auf
Git Bash fehlenden unzip. Linux Standalone unter Xvfb mit virtuellem Audiogerät
und Prüfung der Transportfarbe erfolgreich (163614216471).
Pages-Test 163614217133 zeigte einen Startfehler bei schnellem REC/Play.
Ein gemeinsames Initialisierungs-Promise schützt parallele Worklet-Aufrufe.
Lokaler Regressionstest mit beiden Aufrufen im selben Ereignis bestanden.

Release v0.3.0-alpha.1 veröffentlicht (52853272104), alle vier Archive
erneut geladen und SHA-256 geprüft. 52853036067 besteht Windows VST3,
macOS VST3 und AUv2. Mac Universal ad hoc signiert, nicht notarisiert.
52853035959 besteht Linux und Pages. Standalone-Kandidaten für macOS und
Windows separat über workflow_dispatch prüfen. DPF selftest erstellt
eine Instanz und öffnet die GUI, wechselt die Samplerate und rendert
einen leeren Block. Er testet weder Audiohardware noch hörbare Ausgabe.

Windows und macOS Standalone 52853572856 (DPF selftest) erfolgreich,
beide ZIPs per 52853794846 dem Release hinzugefügt. Nach Download
APPS-SHA256SUMS, Programm und resources/index.html bzw. Contents/Resources
geprüft. Keine Notarisierung, keine physische Audiolatenz gemessen.
Move-Test erweitert auf 14 Stimmen, Clap-Sperre und 16 parallele Slots.
Erfolgreich auf Linux x86_64. Echte Move- und MPC-Tests ausstehend.

Weiterarbeit: DAW-Transport, fehlende Datei-/MIDI-Funktionen. Hardware erst nach realer
Prüfung als Geräte-Release kennzeichnen. iOS und OP-1 bleiben ausgenommen.

Desktop-Arrangement nach 0.3.0-alpha.1. Parameter 0–225 bleiben stabil.
226 Song, 227 Länge, 228–259 Reihenfolge, 260 laufende Bank (Ausgang).
Linux-CLAP mit und ohne WebView-Bundle ohne UI instanziiert. Bei 48 kHz,
240 BPM und 25 % Swing bleiben genau 750 Blöcke à 128 Frames stumm,
danach erklingt Bank 2. Schleife, wiederholte Automation, MIDI 24/25 und
Rücksprung geprüft. Chromium prüft den Editor mit nachgebildeter DPF-Brücke.
Echte DAW-Projektrestauration und gleichzeitiger Start per Intro im Host
noch prüfen. Keine neue Veröffentlichung.

HostSync (Parameter 261, standardmäßig aus). DPF-Zeitposition je Audioblock,
Start/Stopp und Tempo, Sprünge bei gültiger x/4-Position mit Swing.
Linux-CLAP in beiden Builds mit Testhost geprüft (120 statt manuell 240 BPM,
Stopp, Neustart, Position 16 und 8 Viertel). WebView-Brücke in Chromium,
VST3 pluginval Stufe 5 erfolgreich, CLAP 33 bestanden, 1 Warnung, 10 übersprungen.
Offen sind reale DAW-Projekte, andere Taktarten, Vorlauf und Tempo-Rampen
innerhalb eines Blocks. Nächste Schritte MIDI Learn und externe MIDI-Clock.

MIDI Learn im Desktop-Entwicklungsstand. Parameter 262–275 sind MIDI-Noten,
276 meldet den letzten Anschlag mit umlaufendem Zähler. Linux-CLAP mit und
ohne WebView-Bundle prüft Stummschaltung der alten Note, Anschlag auf neuer
Note, Velocity null und Wiederholung. Chromium mit DPF-Testbrücke prüft
Notentausch, Undo, reservierte Tasten und vom Host geänderte Zuordnung.
DSP-Tests, pluginval Stufe 5 und CLAP-Validator bestanden (1 Warnung, 10
übersprungen). Kein physisches MIDI-Gerät getestet. Nächster Schritt Clock.

MIDI-Clock (277, aus/ein/ausgehend) im Linux-CLAP-Testhost mit beiden
Plugin-Builds geprüft. Eingang Start, Stop, Continue, 192 Pulse bis zum
Patternwechsel, Anschlag ab Frame 37. Ausgang bei 48 kHz und 120 BPM:
Start und 48 Pulse mit 1000 Frames Abstand, Stop nach einer Sekunde.
CLAP-Validator 33 bestanden, 1 Warnung, 10 übersprungen. VST3 pluginval
Stufe 5 bestanden. Nur der CLAP-Editor bietet Clock In/Out an. Der
DPF-VST3-Adapter überträgt keine MIDI-Realtime-Bytes. AU und Standalone
benötigen noch Routingtests. Keine physische Verbindung getestet.

MPC STEPS nach 0.3.0-alpha.1. Fünf Bänke mit je 16 × 32 Schaltern,
bestehende IDs für Bank 1 unverändert. Der Audiopfad übernimmt geänderte
Zeilen einzeln, beim Bankwechsel alle 16. SDK-State-Rundlauf mit 80
geänderten Zeilen, Live-Änderung von Flam 32 und Bankwechsel bestanden.
Beide ARM-Binaries gebaut, SDK-Testhost 19/19, strikte Validierung sauber.
Das Verhalten von 2639 Parametern und die Touch-Latenz auf dem Gerät sind
offen. Weiterarbeit MPC-Songsteuerung und Move-Patternbearbeitung.

Die STEPS-Oberfläche filtert nach Stimme und Pattern. Der Build vergleicht
für jede Bank alle 32 Bassdrum-Tasten im SDK-Rendering mit den Webgrafiken.
Alle 160 Vergleiche erfolgreich. Keine Gerätefreigabe.
