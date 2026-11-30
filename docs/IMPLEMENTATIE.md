# Stand van de implementatie van het leerschema

Bron: `docs/leerschema.md`. Dit overzicht zegt eerlijk wat gebouwd is, wat getest is en wat nog moet.
Functie-ID's (A1, B1, ...) verwijzen naar de catalogus in het document. Bouwen en testen: `docs/BUILDING.md`.

**Gecontroleerd:** het volledige programma bouwt met Qt 6.8.3 + MinGW 13.1 (Windows 11, C++17). Er draaien
**85 Python-tests** en **6 Qt-testsuites** (`ctest`), allemaal groen, en het programma start zonder fout.
**Niet gecontroleerd:** de nieuwe schermen met de hand bekeken (geen scherm beschikbaar tijdens het werk),
een echt MIDI-toetsenbord (lichten, metronoomgeluid, timing), Linux, macOS en Qt 5.

## Gebouwd en getest

| Onderdeel | Waar | Test |
| --- | --- | --- |
| Document, schetsen, gids Pico | `docs/leerschema.md`, `docs/ui/` | n.v.t. |
| Curriculum: 8 fases, 8 voorbereidingslevels + levels 1-60, sublevels A/B/C, snel spoor (12) en ondersteund spoor (23) per level (A1, A2, A3, A10) | `tools/pbtool/pbtool/curriculum.py` -> `content/curriculum/curriculum.json` | `test_content.py`, `tst_curriculum` |
| JSON-schema en validatie (4.1) | `content/curriculum/schema.json`, `pbtool validate` | `test_content.py` |
| MIDI-schrijver (meerdere sporen, akkoorden) en -lezer, defensief tegen beschadigde bestanden (4.5) | `pbtool/midi.py` | `test_core.py` (afkappen, 2000 bitflips) |
| Liedjes met afgeleide vingerzetting, vergeleken met de vingers in het document (F2) | `songs.py`, `positions.py` | `test_core.py` |
| **Technische oefeningen voor levels 11-48:** toonladders in 12 toonsoorten, vijfvingerposities, chromatisch, intervallen, drieklanken, omkeringen, begeleidingspatronen, bourdon, ronde, spiegelbeweging, arpeggio's, twee octaven (F3) | `technique.py`, `technique_more.py` | `test_technique.py` (18 tests) |
| 147 liedjes/oefenstukken met bron en rechtenstatus (F5); 18 versies met melodie en 46 technische stukken met MIDI en annotatie | `library.py`, `content/` | `test_content.py` |
| Generators: leesreeks, ritme, echo, remedie-stappen (B1, B2, B3, B4) | `generators.py` | eigenschapstests met 100 seeds |
| Regels: sterren, tempo, tempotrap, hulpniveaus, schakelregels, weging, itemstatistiek, moeilijkheidsscore, Leitner, remedieplanner, opwarming, streak | `rules.py` en `src/course/CourseRules.*` | `test_rules.py`, `tst_courserules`, `tests/standalone/rules_check.cpp` |
| Niveau-analyse van een MIDI-bestand (F6) | `levelanalysis.py`, `pbtool analyze` | `test_core.py` |
| Lichtgevende toetsen alleen voor de gekozen hand, opruimen bij handwissel/stop/terugspoelen, instellingenvenster, `--lights`/`--no-lights` (G9, G10, M2-M6) | `KeyLightPlanner.h`, `Conductor.cpp`, `GuiLightsDialog.*` | `tst_keylightplanner` |
| SQLite-profielen met migraties, meerdere profielen strikt gescheiden, hervatten, itemstatistieken, export JSON/CSV (3.5, 3.7, A13, A16, A17, D10) | `src/course/ProfileStore.*` | `tst_profilestore` |
| **Sessie:** einde van een oefening scoren, sterren op de afsluitende oefening van een sublevel, levelbadge, hulpniveau afbouwen, spoor wisselen volgens de regels, nooit vast (onder 60 procent dezelfde oefening, na vijf keer aanbod om over te slaan), volgende oefening, hervatpunt (4.3, 4.4, 4.9, A17) | `src/course/CourseSession.*` | `tst_coursesession` |
| **Opwarming met het vorige level** met de regels voor 80/60 procent, langere afwezigheid, leveltest na 30 dagen, hoogstens twee rondes, overslaan (A18, P4-P6) | `CourseSession::prepareWarmup` | `tst_coursesession` |
| Menu *Leren > Leerroute*: profielkeuze, levelkaart met sterren, "Doorgaan", start van een oefening, vriendelijk resultaatvenster | `GuiCourseDialog.*`, `QtWindow.*` | bouwt; niet handmatig bekeken |
| **Metronoom** (menu Setup), accent op de eerste tel, keuze bewaard (C4) | `Bar.*` (beat-bit), `Conductor.*` | `tst_bar` (tellen en maten); geluid niet beluisterd |
| Nederlandse en Franse vertalingen van alle nieuwe tekst | `translations/`, `tools/add_translations.py` | `lrelease` compileert ze |
| Bugfixes uit het hoofdproject: #334, #356, #352, #364 | zie pull request #365 | `tst_bar` |
| Bouw: C++17, MinGW/Windows-botsing `std::byte` opgelost, `Qt Sql` toegevoegd | `src/CMakeLists.txt`, headers | volledige bouw |
| CI-workflow, `.editorconfig`, `.clang-format`, `CONTRIBUTING.md`, `docs/BUILDING.md` | `.github/workflows/learning-route.yml` | workflow nog niet gedraaid |

## Beperkingen van wat er nu is

- **De score is een grove maat:** het percentage noten dat niet te laat was (`CRating::rating`), gemeten aan het einde
  van het liedje. Er worden nog geen noten, timing of aarzeling per noot bewaard; dus nog geen zwakke-puntenanalyse,
  geen remedie-oefeningen in het programma en geen herhalingsdozen (de regels en de opslag bestaan wel).
- **Oefeningen zonder muziek:** van de 12/23 oefeningen per level hebben alleen de oefeningen met een liedje of een
  vooraf gegenereerde leesreeks een bestand. Quiz, echo, ritme klappen, tempotrap en de herhalingsmix hebben nog
  geen eigen weergave; die tonen "nog geen muziek".
- **Het tempo van een oefening** wordt bewaard en voorgesteld, maar nog niet automatisch in de speler ingesteld.
- **Liedjes met status "onzeker"** (*Happy Birthday*, *Alle eendjes*) zitten wel in de gegevens, maar worden niet
  meegeleverd (alleen met `PB_COURSE_DEV=1`).

## Nog niet gedaan

| Fase | Wat |
| --- | --- |
| 0, 1 | Qt 5 en macOS/Linux bouw controleren, `CMakePresets.json`, clang-tidy, sanitizers, soundfont meeleveren |
| 2 | Hotplug, latentiekalibratie, jittermeting, fuzz-test van de C++-parser (de Python-lezer heeft die wel) |
| 3 | `IScoreSink`, `EventLogger` en haken in `pianistInput` voor gebeurtenissen per noot |
| 4 | Oefentypes met eigen weergave: quiz, echo, ritme klappen, tempotrap; leveltest met drie onbekende melodieen; mini-concert |
| 5 | Qt Quick-schermen (levelkaart als pad), resultaatscherm met gekleurde partituur, thema's licht/donker/hoog contrast, kindermodus, knopgroottes, ouderscode, schermlezer |
| 6 | Doorspeelmodus, loop slepen, automatisch tempo in de engine, hulpniveaus in de weergave, voortellen, BPM-weergave |
| 7 | Vingers boven de noten, rusten, notennamen, handzetting op het toetsenbord, vallende balken, lyrics |
| 8 | Melodieen voor levels 7, 10, 18-20 en 49-60; import van een eigen MIDI met vereenvoudigen en vingerzetting |
| 9 | Remedie-oefeningen, 5-minutentraining, badges en streaks in de interface, feedback in gewone taal |
| 10, 11 | Rest van de catalogus, Pico, duo/split met `Player`-klasse, installers, handleiding, proefgroep |

## Wat een mens moet doen (uit het document)

Zie ook `docs/te-controleren.md` (gegenereerd). Samengevat: elk level op melodie, ritme en vingers nakijken,
rechtenstatus van elk liedje controleren, timing en lichten testen met een echt toetsenbord, de nieuwe schermen
bekijken, proeftests met kinderen, besluiten G1-G7 bevestigen (`docs/decisions.md`), soundfont en gids-figuur kiezen.

## Bijgewerkt: tweede ronde (thema's, Pico, vallende balken, import, duo, pakket)

Gebouwd en getest (12 Qt-testsuites en 99 Python-tests, schone release-bouw met Qt 6.8.3 + MinGW):

| Onderdeel | Waar | Test |
| --- | --- | --- |
| Oefenmateriaal voor alle levels 1-60 (ook 7, 10, 18-20 en 49-60: pedaal, swing, 6/8, septiemakkoorden, blues, blad lezen, gehoor) | `tools/pbtool/pbtool/technique*.py` | `test_technique*.py` |
| Thema's licht, donker, twee hoog-contrast, vier knopgroottes, contrastcontrole (vond en herstelde twee kleuren) | `src/course/Theme.*` | `tst_theme` |
| Pico in zeven uitdrukkingen (QPainter), gidsstand veel/weinig/uit, startscherm, kindervariant, Pico in het resultaatvenster | `PicoArt.*`, `GuiHomeDialog.*` | `tst_pico`, schermafbeeldingen |
| Vallende balken met vingers, notennamen, rusten, handkleur met patroon, toetsen lichten op | `FallingBarsModel.*`, `GuiFallingBars.*` | `tst_fallingbars`, schermafbeeldingen |
| MIDI-lezer en -schrijver in C++ | `SmfReader.*` | `tst_smf` (afkappen, 3000 bitflips) |
| Import en vereenvoudigen: handen, transpositie, ritme, akkoorden, sprongen, vingerzetting, deel van het stuk | `Simplifier.*`, `GuiImportDialog.*` | `tst_simplifier` (180 willekeurige liedjes, binnen het profiel) |
| Duo: verdeling van noten (splitspunt, twee toetsenborden), wachtbeleid, samen-in-de-maat, geen levelsterren, sessies in de database | `Duo.*`, `GuiDuoDialog.*`, `ProfileStore` | `tst_duo` |
| Windows-pakket (zip, SHA256) en `docs/INSTALL.md` | `tools/package-windows.ps1` | start zonder Qt op het PATH |

Nog niet gedaan (zie ook de lijst hierboven): per-noot-gebeurtenissen en alles wat daarop steunt, doorspeelmodus en andere spelmodi,
vingers en rusten op de OpenGL-notenbalk, partituurweergave, lyrics, Qt Quick, ouderscode, beloningen, duo in de engine
(`Player`-klasse), pianorol-editor, latentiekalibratie, echte installer en ondertekening, handleiding en proefgroep.
