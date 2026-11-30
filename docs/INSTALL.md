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

## Linux: bouwen en installeren

Er is nog geen kant-en-klaar Linux-pakket (geen AppImage, Flatpak of `.deb`); je bouwt het programma zelf. Dat duurt
een paar minuten. De stappen hieronder zijn gebaseerd op Debian/Ubuntu en op de CI-workflow
(`.github/workflows/learning-route.yml`, Ubuntu + Qt 6.8); op een echte Linux-machine met een MIDI-toetsenbord zijn ze
nog niet door ons uitgeprobeerd.

### 1. Pakketten installeren

Debian, Ubuntu, Linux Mint (Qt 6):

```sh
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config git python3     qt6-base-dev qt6-base-dev-tools libqt6opengl6-dev libqt6sql6-sqlite libqt6core5compat6-dev     qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools     libgl1-mesa-dev libxkbcommon-dev libasound2-dev     librtmidi-dev libftgl-dev libfluidsynth-dev fluid-soundfont-gm
```

- `libqt6sql6-sqlite` is nodig voor de leerlingprofielen (SQLite-stuurprogramma van Qt Sql).
- `librtmidi-dev` en `libasound2-dev` zijn voor MIDI via ALSA; `libftgl-dev` voor de letters op de notenbalk;
  `libfluidsynth-dev` en `fluid-soundfont-gm` voor intern geluid zonder extern keyboard of synthesizer.
- Andere distributies (namen kunnen verschillen):
  - Fedora: `sudo dnf install gcc-c++ cmake ninja-build pkgconf qt6-qtbase-devel qt6-qt5compat-devel qt6-qttools-devel rtmidi-devel ftgl-devel fluidsynth-devel alsa-lib-devel mesa-libGL-devel libxkbcommon-devel fluid-soundfont-gm`
  - Arch: `sudo pacman -S base-devel cmake ninja qt6-base qt6-5compat qt6-tools rtmidi ftgl fluidsynth soundfont-fluid`
- Qt 5 kan ook (`-DQT_PACKAGE_NAME=Qt5`, pakketten `qtbase5-dev`, `qttools5-dev`, `libqt5sql5-sqlite`); dit is niet
  opnieuw geprobeerd. Zie `BUILD.md` voor de oorspronkelijke lijst.
- Geen FTGL of FluidSynth beschikbaar? Voeg `-DUSE_FTGL=OFF -DWITH_INTERNAL_FLUIDSYNTH=OFF` toe aan het cmake-commando.

### 2. Downloaden en bouwen

```sh
git clone https://github.com/stijnvandenhende-debug/PianoBooster.git
cd PianoBooster
git checkout feature/leerroute

cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DQT_PACKAGE_NAME=Qt6
cmake --build build
```

Zonder Ninja: laat `-G Ninja` weg en gebruik `cmake --build build -j$(nproc)`.

### 3. Starten zonder te installeren

```sh
PB_CONTENT_DIR="$PWD/content" ./build/pianobooster
```

`PB_CONTENT_DIR` vertelt het programma waar de leerroute-inhoud staat (menu **Leren**). Zonder die variabele zoekt het
naast het programma, in de gegevensmap en in de huidige map.

### 4. Installeren (optioneel)

```sh
sudo cmake --install build --prefix /usr/local
```

Dat zet het programma in `/usr/local/bin`, de inhoud in `/usr/local/share/games/pianobooster/content`, en het
startmenu-item en de pictogrammen in `/usr/local/share`. Daarna start je `pianobooster` vanuit het menu of de terminal.
Zonder root: gebruik `--prefix "$HOME/.local"` en zonder `sudo`; zet dan `~/.local/bin` in je `PATH`.

Verwijderen: er is geen `uninstall`-opdracht; `build/install_manifest.txt` bevat alle geïnstalleerde bestanden:

```sh
xargs sudo rm -v < build/install_manifest.txt
```

Wil je een pakket om door te geven? `cd build && cpack -G TGZ` maakt een `.tgz`.

### 5. MIDI en geluid instellen

1. Sluit het USB-keyboard aan **voor** je het programma start. Controleer dat het gezien wordt: `aconnect -l`
   (pakket `alsa-utils`).
2. Kies bij het eerste gebruik *Set up > MIDI Setup*: kies je keyboard als invoer.
3. Voor geluid: kies als uitvoer je keyboard, of de ingebouwde FluidSynth (alleen als het programma daarmee gebouwd
   is; kies in hetzelfde scherm een soundfont, bijvoorbeeld `/usr/share/sounds/sf2/FluidR3_GM.sf2` uit
   `fluid-soundfont-gm`), of een softsynth zoals QSynth die een ALSA-poort aanbiedt.
4. Rechten: de gebruiker moet in de groep `audio` zitten (`sudo usermod -aG audio $USER`, daarna opnieuw inloggen).

### Problemen oplossen

- **Geen leerroute in het menu / "inhoud niet gevonden"**: start met `PB_CONTENT_DIR=<map>/content`, of installeer met
  `cmake --install`.
- **Geen profielen of "QSQLITE driver not loaded"**: installeer `libqt6sql6-sqlite` (Qt 5: `libqt5sql5-sqlite`).
- **Wayland: venster of OpenGL-problemen**: probeer `QT_QPA_PLATFORM=xcb ./build/pianobooster`.
- **Geen MIDI-apparaat zichtbaar**: controleer `aconnect -l`, de groep `audio` en of een andere toepassing (bijvoorbeeld
  een DAW) het apparaat niet vasthoudt.
- **cmake vindt Qt niet**: geef het pad mee met `-DCMAKE_PREFIX_PATH=/pad/naar/Qt/6.8.3/gcc_64`.
- **Tests draaien** (optioneel): voeg `-DPB_BUILD_TESTS=ON` toe bij het configureren en run
  `ctest --test-dir build --output-on-failure`.

## macOS

Er is nog geen kant-en-klaar pakket. Bouwen kan met Homebrew (zie `BUILD.md` en `docs/BUILDING.md`); `cpack` in de
bouwmap maakt een `.dmg`. De CI-workflow bouwt en test op Linux; Windows en macOS staan er als experimenteel in.

## Wat nog niet is gecontroleerd

- Het programma is getest op Windows 11 (bouw, start, unit tests). **Geen echt MIDI-toetsenbord** is uitgeprobeerd:
  lichtgevende toetsen, metronoomgeluid en timing moeten jullie zelf testen.
- Zonder FTGL (zoals in het pakket) staan er geen letters op de notenbalk; de vallende balken tonen de notennamen wel.
- Zonder FluidSynth is er geen intern geluid: Windows gebruikt de ingebouwde synthesizer of je toetsenbord.
- Het pakket is niet ondertekend en er is geen installer met verwijderprogramma.

Problemen of ideeën? Maak een *issue* aan in deze repository en zeg erbij welke Windows-versie, welk toetsenbord en wat
je deed.
