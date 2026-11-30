# PianoBooster Leerroute: werkafspraken

## Doel
PianoBooster uitbreiden met een leerroute van nieuweling tot gevorderd. De volledige specificatie staat in
`docs/leerschema.md` (Deel 1: leerroute en inhoud; Deel 2: architectuur, catalogus, fasen, interface).
Wat al gebouwd is en wat nog moet: `docs/IMPLEMENTATIE.md`.

## Regels
- Werk fase per fase volgens het uitvoeringsplan en noteer in `docs/IMPLEMENTATIE.md` wat af is.
- Kleine afgeronde stappen, een branch per onderdeel, kleine commits.
- Wijzig `CConductor`, `Tempo` en MIDI-code alleen met tests en met aandacht voor de timing.
- Blokkeer de real-time paden (`pianistInput`, `realTimeEngine`) nooit: geen database, geen bestanden,
  geen geheugen toewijzen. Schrijf profielgegevens na een oefening.
- Alle zichtbare tekst via `tr()`; broncode, commentaar en commitberichten in het Engels, inhoud in het Nederlands.
- Geen internetverbinding, telemetrie of accounts in de app.
- Kindvriendelijk: knoppen minstens 48 px, geen rode kruizen of straffen, kleur nooit het enige signaal.
- Liedjes: alleen rechtenstatus `vrij` meeleveren; twijfel is `onzeker`. Dit is geen juridisch advies.
- Raad niet bij rechten, vingerzettingen of notatie: markeer ze voor een mens (`docs/te-controleren.md`).
- Oude bestanden niet in bulk wijzigen; behoud de GPLv3-licentie en de auteursvermeldingen.

## Inhoud (Python, geen afhankelijkheden)
- `python -m pbtool build` (met `PYTHONPATH=tools/pbtool`) schrijft `content/` en `docs/te-controleren.md`.
- `python -m pbtool validate [--release]` en `python -m unittest discover -s tools/pbtool/tests`.
- `content/` en `docs/te-controleren.md` zijn gegenereerd: wijzig de bron in `tools/pbtool/pbtool/`.
- De regels in `tools/pbtool/pbtool/rules.py` zijn de referentie; `src/course/CourseRules.*` spiegelt ze en
  beide hebben dezelfde testwaarden.

## C++ bouwen en testen
- Programma: `cmake -S src -B build -DQT_PACKAGE_NAME=Qt6` (Qt 5 of 6, Qt Sql nodig voor de profielen).
- Tests: `cmake -S src -B build -DPB_BUILD_TESTS=ON`, dan `ctest --test-dir build --output-on-failure`.
- Zonder Qt: `tests/standalone/rules_check.cpp` controleert de regels en de lichtplanner met elke C++17-compiler.

## Definitie van klaar (per taak)
- Bouwt; tests toegevoegd of bijgewerkt en groen.
- Acceptatiecriterium uit het uitvoeringsplan aantoonbaar gehaald; noteer hoe.
- Documentatie en vertalingen bijgewerkt waar nodig.

## Als je vastloopt
Stop, beschrijf wat je geprobeerd hebt en wat je nodig hebt.
