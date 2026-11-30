# Te controleren door een mens

Gegenereerd door `python -m pbtool build`. Pas dit bestand niet met de hand aan; los de punten op in de
brondata (`tools/pbtool/pbtool/`) en bouw opnieuw.

## Algemeen

- Elke melodie, elk ritme en elke vingerzetting in `content/` is overgenomen uit `docs/leerschema.md`
  en nog niet nagekeken door een leraar (het document zegt hetzelfde).
- De ritmes van de liedjes zijn waar het document ze niet uitschrijft, gekozen volgens de gangbare melodie:
  controleer ze aan de hand van een betrouwbare bron.
- Het document noemt 12 oefeningen in het snelle spoor en ongeveer 23 in het ondersteunde spoor; het
  voorbeeld van level 3 zegt dat het snelle spoor 7 oefeningen *overslaat* (23 - 7 = 16, niet 12).
  Hier staan beide sporen als eigen lijst (12 en 23); het veld `optioneel_voor_snel_spoor` markeert de 7.
- Rechtenstatus is niet juridisch getoetst. Alleen `vrij` gaat mee (`levert_mee`).

## Liedjes met melodie maar zonder status 'vrij' (worden niet meegeleverd)

- **Alle eendjes zwemmen in het water** (`alle-eendjes`): Traditioneel, controleren
- **Happy Birthday** (`happy-birthday`): Vrij in de EU naar verwachting (auteurs overleden in 1916 en 1946), controleren

## Levels waarvan de melodieen nog geschreven moeten worden (skelet)

- Level 49: Frasering, legato, portato, staccato en het sustainpedaal
- Level 50: Syncope, swingritme, punt-achtste met zestiende
- Level 51: Zestiende noten, triolen en 6/8-maat
- Level 52: Septimeakkoorden
- Level 53: Leadsheet spelen
- Level 54: Klassiek repertoire I
- Level 55: Tweestemmigheid en polyfonie
- Level 56: Octaven, grote sprongen en handpositie over twee octaven
- Level 57: Vom blad lezen
- Level 58: Spelen op gehoor
- Level 59: Improvisatie
- Level 60: Eindexamen

## Liedjes uit het document zonder melodie in de bibliotheek

87 titels staan met metadata en rechtenstatus in `content/curriculum/curriculum.json`; de melodie ontbreekt nog.

## Overige punten

- Joy to the World (level 12): vereenvoudigde dalende toonladder in kwartnoten; het echte ritme ontbreekt.
- Fur Elise thema (level 16): genoteerd in 3/4 met achtste noten; in de bron staat 3/8.
- Twinkle Twinkle LH-akkoordenschema (level 29): voorstel in het document, controleren bij opname.
- Frere Jacques slot C G C: komt in level 10 (lage G), nog niet opgenomen.
- Alle eendjes: het document vraagt zelf om controle tegen de bladmuziek.

## Technische oefeningen (levels 11-48, `tools/pbtool/pbtool/technique*.py`)

Opgebouwd uit noten en vingerzettingen die het document zelf uitschrijft (eigen werk, status `vrij`).
Keuzes die het document niet vastlegt en die een leraar moet bevestigen:

- Level 15, chromatisch begin: vingers 1-3-1-3-1 (document zegt alleen "vinger 1-2-3").
- Level 37, omkeringen LH op B D G: vingers 5-2-1 (voorstel; het document geeft alleen RH 1-2-5).
- Level 46, chromatische toonladder: witte toets duim, zwarte toets vinger 3, ook in de linkerhand.
- Level 27, bourdon bij Ode to Joy: G in maat 4 en 8, C in de andere maten (het document noemt alleen de eerste zin).
- Level 28, ronde: de linkerhand begint twee maten later, een octaaf lager; totale lengte 6 maten.
- Level 30, 3/4-bas: eigen oefening (LH tel 1, RH tikt 1-2-3); *Happy Birthday* zit er niet in (rechten).
- Levels 49-60 (pedaal, swing, 6/8, 7e-akkoorden, repertoire, blad lezen, gehoor, improvisatie, examen) hebben nog geen oefenmateriaal.
