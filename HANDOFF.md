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
