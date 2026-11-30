# Besluiten (G1 tot G7 en interface)

Deze lijst komt uit `docs/leerschema.md` (Deel 2, "Beslispunten" en "Besluiten die ik voorstel").
**Alles hieronder is nog een voorstel uit het document, tenzij er "bevestigd" staat.** De eigenaar van de fork
bevestigt of past aan; werk niet door op een punt dat nog open staat zonder dat te noteren.

| Nr. | Vraag | Voorstel in het document | Stand |
| --- | --- | --- | --- |
| G1 | Fork of bijdragen aan het oorspronkelijke project | Eigen fork; losse verbeteringen als pull request | **Bevestigd**: werken in de fork `stijnvandenhende-debug/PianoBooster`, daarna voorstellen aan `pianobooster/PianoBooster` |
| G2 | Interfacetechnologie nieuwe schermen | Qt Quick (QML) na een prototype; terugval Widgets | Open. De eerste schermen (Leerroute, Lichten) zijn Qt Widgets, zodat ze in de bestaande Qt 5-bouw werken |
| G3 | Notenweergave | OpenGL en FTGL eerst behouden | Open (niet gewijzigd) |
| G4 | Soundfont | Vrij soundfont met duidelijke licentie meeleveren | Open, nog niets meegeleverd |
| G5 | Opslag | SQLite met versie-migraties | Gevolgd: `src/course/ProfileStore` (tabel `schema_version`) |
| G6 | Taal broncode en interface | Bron Engels, vertalingen NL/FR via `tr()` | Gevolgd voor nieuwe code; inhoud (`content/`) is Nederlands |
| G7 | Naam en logo | Werknaam "PianoBooster Leerroute" | Open, aan de eigenaar |

## Besluiten over de interface (voorstel)

Zie het hoofdstuk "Voorbereiding interface" in `docs/leerschema.md`; schetsen staan in `docs/ui/`.

- Desktop eerst, knoppen minstens 48 px (kindermodus 72 px).
- Standaardweergave: kind en beginner vallende balken; terugkeerder notenbalk. (Nog niet gebouwd.)
- Gids "Pico" uitschakelbaar in drie standen (Veel, Weinig, Uit). (Nog niet gebouwd.)
- Beloningen: sterren en stickers die je houdt; geen verlies, geen tijdsdruk, geen aankopen.

## Beslissingen die nog aan de eigenaar zijn (einde van het document)

1. Tellen duo-oefeningen mee voor de sterren van een level, of alleen solo? Voorstel: alleen solo, met aparte duo-sterren.
2. Wacht het stuk standaard op de langzaamste speler of op beide? Voorstel: op beide.
3. Is de opwarming verplicht voor kinderen? Voorstel: ja, als spelletje en kort.

## Keuzes die bij het bouwen zijn gemaakt (niet in het document)

- **Rechtenstatus is conservatief.** "Traditioneel" of "Vrij" zonder "controleren" wordt `vrij`; alles met
  "controleren", "onzeker", "waarschijnlijk" of "naar verwachting" wordt `onzeker` en gaat niet mee
  (`levert_mee = false`). Daardoor ontbreken nu o.a. *Happy Birthday* en *Alle eendjes* in een release.
- **Remedieselectie:** het document selecteert op moeilijkheidsscore > 0,25 maar definieert "moeilijk" als meer
  dan 25 procent fouten; die twee spreken elkaar tegen (45 procent fouten geeft score 0,225). Een item wordt gekozen
  als het "moeilijk" is **of** de score boven 0,25 ligt.
- **Snel en ondersteund spoor:** 12 en 23 oefeningen als twee eigen lijsten; het document zegt ook dat het snelle
  spoor 7 van de 23 overslaat (dat zou 16 geven). Zie `docs/te-controleren.md`.
