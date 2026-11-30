# Bijdragen

Welkom! Kort overzicht voor wie aan de leerroute (of aan PianoBooster) wil meewerken.

- **Bouwen en testen:** zie `docs/BUILDING.md`.
- **Specificatie:** `docs/leerschema.md`; de stand van de uitvoering staat in `docs/IMPLEMENTATIE.md`, de
  genomen besluiten in `docs/decisions.md`, wat een mens nog moet nakijken in `docs/te-controleren.md`.
- **Werkafspraken:** `CLAUDE.md` (gelden ook voor mensen): kleine stappen, een branch per onderdeel, tests
  schrijven, de real-time MIDI-paden niet blokkeren, zichtbare tekst via `tr()`, geen internet of telemetrie.
- **Stijl:** `.editorconfig` en `.clang-format` voor nieuwe code. Verander oude bestanden niet in bulk.
- **Talen:** broncode, commentaar en commitberichten in het Engels; inhoud en documentatie in het Nederlands.
  Nieuwe vertalingen: `tools/add_translations.py` voegt berichten toe zonder de rest van een `.ts` te herschrijven.
- **Liedjes:** alleen rechtenstatus `vrij` wordt meegeleverd; twijfel is `onzeker`. Zie het hoofdstuk over
  rechten in het document. Dat is geen juridisch advies.
- **Pull requests:** klein houden (een bugfix of een onderdeel per pull request), beschrijven hoe je het getest
  hebt, en vermelden wat je niet kon testen.

## Licenties

Software: GPLv3 of later (de oorspronkelijke auteursvermeldingen blijven staan). Nieuwe inhoud (oefeningen,
teksten, documentatie): CC BY 4.0. Een nieuwe afhankelijkheid, soundfont of lettertype kan alleen na een
licentiecontrole en vermelding in `THIRD_PARTY.md`.
