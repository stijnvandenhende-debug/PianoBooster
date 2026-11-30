# Installeren en uitproberen

PianoBooster met de leerroute is nog in ontwikkeling. Er is nog geen installer met een wizard: er is een
**draagbaar pakket voor Windows** (uitpakken en starten) en er zijn bouwinstructies voor Windows, Linux en macOS.

## Windows: het pakket gebruiken

1. Download `PianoBooster-Leerroute-<versie>-win64.zip` (en `.sha256` om te controleren) van de pagina *Releases*
   van deze repository, of maak het zelf (zie onder).
2. **Pak het zip-bestand helemaal uit** in een map naar keuze, bijvoorbeeld `C:\PianoBooster`. Start het programma
   niet vanuit het zip-bestand zelf, en verplaats `pianobooster.exe` niet los: de mappen `content`, `translations`
   en de Qt-bibliotheken moeten ernaast blijven staan.
3. Sluit een USB-MIDI-keyboard of digitale piano aan **voor** je het programma start.
4. Dubbelklik op `pianobooster.exe`. Kies bij het eerste gebruik *Set up > MIDI Setup* en selecteer je toetsenbord
   (invoer) en een geluid (uitvoer, bijvoorbeeld *Microsoft GS Wavetable Synth*).
5. De leerroute zit in het menu **Leren**: *Startscherm*, *Leerroute*, *Samen spelen*. Eigen MIDI-bestanden:
   *File > Importeren en vereenvoudigen*. Weergave, thema en knopgrootte: menu *View*.

**Foutmelding "Qt6Gui.dll niet gevonden"?** Dan start je het programma uit een bouwmap of buiten het pakket. Een kale
build heeft de Qt-bibliotheken niet naast zich. Gebruik het pakket, of voeg de `bin`-map van Qt toe aan je `PATH`
(bijvoorbeeld `C:\Qt\6.8.3\mingw_64\bin`), of maak het pakket met `tools\package-windows.ps1`.

**Windows SmartScreen** kan waarschuwen omdat het pakket niet ondertekend is: kies *Meer info > Toch uitvoeren*.
Controleer eerst de SHA256-som met `Get-FileHash <bestand> -Algorithm SHA256`.

Verwijderen: gewoon de map verwijderen. Je profielen en geïmporteerde liedjes staan apart in
`%APPDATA%\pianobooster\` (of `%LOCALAPPDATA%`); verwijder die map ook als je alles wilt wissen.

## Het Windows-pakket zelf maken

Zie `docs/BUILDING.md` voor Qt, CMake en Ninja. Daarna, na een gewone release-bouw:

```powershell
powershell -ExecutionPolicy Bypass -File tools\package-windows.ps1 `
    -BuildDir <bouwmap> -QtBin <Qt>\6.8.3\mingw_64\bin -MingwBin <Qt>\Tools\mingw1310_64\bin -OutDir dist
```

Het script kopieert het programma, laat `windeployqt` de Qt-bibliotheken en plug-ins toevoegen, voegt `content`,
vertalingen, documentatie en licentie toe en maakt het zip-bestand met een SHA256-som.

## Linux en macOS

Er is nog geen kant-en-klaar pakket. Bouwen kan (zie `docs/BUILDING.md`); `cpack` in de bouwmap maakt een `.tgz`
(Linux) of `.dmg` (macOS). Zet de map `content/` naast het programma, of laat `cmake --install` hem in
`<prefix>/share/games/pianobooster/content` zetten. De CI-workflow `.github/workflows/learning-route.yml` bouwt en
test op Linux; Windows en macOS staan er als experimenteel in.

## Wat nog niet is gecontroleerd

- Het programma is getest op Windows 11 (bouw, start, unit tests). **Geen echt MIDI-toetsenbord** is uitgeprobeerd:
  lichtgevende toetsen, metronoomgeluid en timing moeten jullie zelf testen.
- Zonder FTGL (zoals in het pakket) staan er geen letters op de notenbalk; de vallende balken tonen de notennamen wel.
- Zonder FluidSynth is er geen intern geluid: Windows gebruikt de ingebouwde synthesizer of je toetsenbord.
- Het pakket is niet ondertekend en er is geen installer met verwijderprogramma.

Problemen of ideeën? Maak een *issue* aan in deze repository en zeg erbij welke Windows-versie, welk toetsenbord en wat
je deed.
