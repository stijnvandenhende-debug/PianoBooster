# Bouwen en testen

Dit is de bouwwijze die op Windows 11 is uitgeprobeerd (Qt 6.8.3, MinGW 13.1, CMake 4.4, Ninja) en die in
`.github/workflows/learning-route.yml` voor Linux staat. De oorspronkelijke instructies staan in `BUILD.md`.

## Wat je nodig hebt

- Qt 6.5 of nieuwer (Core, Gui, Widgets, OpenGL, OpenGLWidgets, Xml, Sql, Core5Compat; LinguistTools als je
  vertalingen wilt bouwen). Qt 5 werkt ook (`-DQT_PACKAGE_NAME=Qt5`), maar is niet opnieuw geprobeerd.
- CMake 3.5 of nieuwer, Ninja, een C++17-compiler.
- Python 3.9 of nieuwer voor de inhoud (geen extra pakketten).
- Optioneel: FTGL (`-DUSE_FTGL=ON`, standaard aan) en FluidSynth (`-DWITH_INTERNAL_FLUIDSYNTH=ON`, standaard aan).
  Zonder beide: `-DUSE_FTGL=OFF -DWITH_INTERNAL_FLUIDSYNTH=OFF` (dan geen tekst op de notenbalk en geen intern geluid).

## Windows zonder beheerdersrechten (aqtinstall)

```powershell
python -m venv qt-build\venv
qt-build\venv\Scripts\pip install aqtinstall cmake ninja
qt-build\venv\Scripts\aqt install-qt windows desktop 6.8.3 win64_mingw -O qt-build\Qt -m qt5compat
qt-build\venv\Scripts\aqt install-tool windows desktop tools_mingw1310 qt.tools.win64_mingw1310 -O qt-build\Qt
```

Zet daarna `qt-build\venv\Scripts`, `qt-build\Qt\Tools\mingw1310_64\bin` en `qt-build\Qt\6.8.3\mingw_64\bin` in je `PATH`.

## Programma en tests

```sh
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DQT_PACKAGE_NAME=Qt6 \
      -DCMAKE_PREFIX_PATH=<pad naar Qt> -DUSE_FTGL=OFF -DWITH_INTERNAL_FLUIDSYNTH=OFF -DNO_LANGS=ON -DNO_DOCS=ON \
      -DPB_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

De tests (`tests/`) zijn Qt Test; `tests/standalone/rules_check.cpp` heeft geen Qt nodig:

```sh
c++ -std=c++17 -I src/course tests/standalone/rules_check.cpp src/course/CourseRules.cpp -o rules_check
```

## De leerroute starten

Het programma zoekt `content/curriculum/curriculum.json` via de omgevingsvariabele `PB_CONTENT_DIR`, naast het
programma (`content/`), in de gegevensmap en vanuit de huidige map. Tijdens het ontwikkelen:

```sh
PB_CONTENT_DIR=<repo>/content ./build/pianobooster      # menu Leren > Leerroute
PB_COURSE_DEV=1 ...                                    # laat ook liedjes met rechtenstatus "onzeker" toe (alleen voor ontwikkelaars)
```

Profielen staan in `profiles.sqlite` in de applicatiegegevensmap van de gebruiker; er wordt niets verstuurd.

## Inhoud bouwen

```sh
export PYTHONPATH=tools/pbtool
python -m pbtool build              # schrijft content/ en docs/te-controleren.md
python -m pbtool validate [--release]
python -m unittest discover -s tools/pbtool/tests
```

`content/` en `docs/te-controleren.md` zijn gegenereerd: pas de bron in `tools/pbtool/pbtool/` aan. CI controleert
dat de ingecheckte bestanden bij de bron passen.
