# Stand van de implementatie van het leerschema

Bron: `docs/leerschema.md`. Dit overzicht zegt eerlijk wat gebouwd is, wat getest is en wat nog moet.
Functie-ID's (A1, B1, ...) verwijzen naar de catalogus in het document.

**Testomgeving van deze ronde:** Windows zonder Qt, CMake of C++-compiler. De Python-delen zijn volledig getest
(67 tests). De Qt-vrije C++-delen (`CourseRules`, `KeyLightPlanner`) zijn apart gecompileerd en gecontroleerd met
`tests/standalone/rules_check.cpp`. **De Qt-delen (Curriculum, ProfileStore, dialogen, aanpassing in `Conductor`)
zijn nog nooit gecompileerd of gedraaid.** Bouw ze eerst met Qt 5 of 6 en draai `ctest` voor je ze vertrouwt.

## Gebouwd en getest

| Onderdeel | Waar | Test |
| --- | --- | --- |
| Document, schetsen, gids Pico | `docs/leerschema.md`, `docs/ui/` | n.v.t. |
| Curriculum: 8 fases, 8 voorbereidingslevels + levels 1-60, sublevels A/B/C, snel spoor (12) en ondersteund spoor (23) per level (A1, A2, A3 data, A10) | `tools/pbtool/pbtool/curriculum.py` -> `content/curriculum/curriculum.json` | `tools/pbtool/tests/test_content.py` |
| JSON-schema en validatie (4.1) | `content/curriculum/schema.json`, `pbtool validate` | idem |
| MIDI-schrijver en -lezer (4.5), defensief tegen beschadigde bestanden | `pbtool/midi.py` | `test_core.py` (afkappen, 2000 bitflips) |
| Liedjes met afgeleide vingerzetting, geverifieerd tegen de vingers in het document; MIDI en annotaties voor 27 versies (levels 1-6, 8, 9, 12, 16, 17, 21, 22) (F2, E1 data) | `pbtool/songs.py`, `positions.py`, `content/midi`, `content/annotaties` | `test_core.py::SongsTest` |
| Liedjesbibliotheek met bron en rechtenstatus, 103 titels uit lijst A-G (F5) | `pbtool/library.py` | `test_content.py` |
| Leesreeksgenerator, ritmegenerator, echo, remedie-stappen (B1, B2, B3, B4 stappen) | `pbtool/generators.py` | eigenschapstests met 100 seeds |
| Regels: sterren, tempo, tempotrap, hulpniveaus, schakelregels, weging, itemstatistiek, moeilijkheidsscore, Leitner, remedieplanner, opwarming, streak (4.3, 4.4, 6.4, 6.5 regels, 9.1, 9.3) | `pbtool/rules.py` en `src/course/CourseRules.*` | `test_rules.py`, `tests/standalone/rules_check.cpp` |
| Automatische niveau-analyse van een MIDI-bestand (F6) | `pbtool/levelanalysis.py`, `pbtool analyze` | `test_core.py` |
| Lichtgevende toetsen alleen voor de gekozen hand, met lijst van aangezette noten (M2-M4, G10) | `src/course/KeyLightPlanner.h`, `Conductor.cpp` | `tests/tst_keylightplanner.cpp`, `rules_check.cpp` |

## Geschreven, nog niet gecompileerd (Qt)

| Onderdeel | Waar |
| --- | --- |
| Curriculum-lader (A1) | `src/course/Curriculum.*`, `tests/tst_curriculum.cpp` |
| SQLite-profielen met migraties, meerdere profielen, hervatten, itemstatistieken, export JSON/CSV (3.5, 3.7, A13, A16, A17, D10) | `src/course/ProfileStore.*`, `tests/tst_profilestore.cpp` |
| Menu Leren > Leerroute: profielkeuze, levelkaart met sterren, "Doorgaan", start van een oefening | `src/GuiCourseDialog.*` |
| Menu Setup > Keyboard Lights: aan/uit, kanaal, testknop, bewaard, `--lights`/`--no-lights` gaan voor (G9, M5, M6) | `src/GuiLightsDialog.*`, `QtWindow.cpp`, `Cfg.*` |
| Lichten in `CConductor`: hand-filter, opruimen bij hand-wissel, stop, rewind | `src/Conductor.cpp` |

## Nog niet gedaan

Volgorde volgens het uitvoeringsplan. Niets hiervan is begonnen.

| Fase | Wat |
| --- | --- |
| 0, 1 | Qt 6 als enige doel, CMake 3.21 met presets, CI-matrix, soundfont, clang-tidy, sanitizers |
| 2 | Hotplug, latentiekalibratie, jittermeting, fuzz-test van de C++-parser (de Python-lezer heeft die wel) |
| 3 | `IScoreSink`, `EventLogger` en haken in `pianistInput`: **er worden nog geen noten of scores bewaard**; het resultaat van een oefening komt dus nog niet in de profielen |
| 4 | Doorstroming en schakelen in het programma zelf (de regels bestaan, ze zijn nog niet aangesloten), leveltest, mini-concert |
| 5 | Qt Quick-schermen, resultaatscherm, thema's, kindermodus, knopgroottes, ouderscode, toegankelijkheid |
| 6 | Doorspeelmodus, loop slepen, metronoom, automatisch tempo in de engine, hulpniveaus in de weergave |
| 7 | Vingers, rusten, notennamen, handzetting op het toetsenbord, vallende balken, lyrics |
| 8 | Levels 7, 10, 11, 13-15, 18-20 en 23-60 hebben structuur maar (bijna) geen melodieen (zie `docs/te-controleren.md`); import van een eigen MIDI met vereenvoudigen (alleen de niveau-analyse bestaat) |
| 9 | Remedie-oefeningen in het programma, 5-minutentraining, opwarming, badges, feedback in gewone taal |
| 10, 11 | Rest van de catalogus, duo/split met `Player`-klasse, vertalingen, installers, handleiding, proefgroep |

## Wat een mens moet doen (uit het document)

Zie ook `docs/te-controleren.md` (gegenereerd). Samengevat: elk level op melodie, ritme en vingers nakijken,
rechtenstatus van elk liedje controleren, timing testen met een echt toetsenbord, proeftests met kinderen,
besluiten G1-G7 bevestigen (`docs/decisions.md`), soundfont en gids-figuur kiezen.
