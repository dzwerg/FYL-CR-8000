# Schaltungsanalyse
Quelle https://synthfool.com/docs/Roland/Roland_CR8000ServiceManual.pdf (48 PDF-Seiten). Auswertung läuft.

## Befund · Service Notes 8.12.1981
PDF 20–21, Voice Generator Board, und 24–25, Adjustments.
Spätere Tabelle ab CR-5000 Nr. 101400 / CR-8000 Nr. 101300.
Werte typisch am Prüfpunkt in Hz und am heißen Pegelstelleranschluss in ms.

| Stimme | Signalweg | Hz | Decay ms |
|---|---|---|---|
|BD|C3 22 nF, D15, zwei IC2-Resonatoren|88 + 57|96|
|SD|C22 27 nF, D27/D50, IC6 und Rauschzweig IC10/Q12|333 + 227|72|
|LT / HT|IC3, Dioden in Rückkopplung|106 / 152|200 / 150|
|LC / MC / HC|IC9 bzw. IC8, Zusammenführung über IC5|200 / 294 / 690|170 / 100 / 15|
|CB|zwei IC4-Zweige, TP1/2, RC-Netz vor IC5|800 + 555|36|
|C|Q9 Kollektor, gemeinsamer Pegel mit CB|2330|14|
|RS|Q38 schaltet Oszillatorgruppe|CP1–6|30|
|CY / HH / OHH|getrennte Trigger Q21 / Q14 / Q13, aktive Filter IC13, IC14|CP1–6|380 / 74 / 300|
|HCP|nur 8000, Trigger 23, IC16, IC15, VR10|Impulsfolge plus Fahne|90|

IC12 Schmitt-Oszillatoren teilen sich die Metallstimmen. CP1–6 typisch
794/647/524/444/368/283 Hz. Beispiel R221 390 kΩ mit C131 10 nF.
VR11 stellt am TP3 Rauschen auf 2 Vss ein. ACC über C137, Q41/Q25
und IC7 BA662 beeinflusst den Summenpfad. Tabelle nennt +12 dB bei Maximum.
Tempo = 2500 / Periodendauer in ms, entsprechend 24 Takten pro Viertel.
Frühere SD-Hochstimme 263 Hz und 64 ms statt 333 Hz und 10 ms am IC.
HCP am Ausgang vor/nach Änderung 1/2 Vss.

## Modellgrenzen
Impulsangeregte gedämpfte Schwingungen ersetzen die aktiven Rückkopplungen.
Decay als Zeit bis ca. −40 dB interpretiert (Messschwelle offen).
Gemeinsame Rechteckbank und Pseudozufallsrauschen, vereinfachte Hochpässe,
Clap-Abstände geschätzt. Accent pro Anschlag, keine Simulation der VCA-Kennlinie.
Stereo, Alterung, Toleranzverteilung und Versorgungseffekte sind freie Erweiterungen.
Keine Messung am Original, keine vollständige Netzliste oder Revisionsumschaltung.
