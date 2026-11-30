# pbtool

Content pipeline and reference implementation of the learning-route rules of
`docs/leerschema.md`. Pure Python 3 standard library.

    export PYTHONPATH=tools/pbtool
    python -m pbtool build              # write content/ (curriculum.json, MIDI, annotations)
    python -m pbtool validate           # schema + semantic checks
    python -m pbtool validate --release # also fail on songs that may not ship
    python -m pbtool report
    python -m pbtool analyze song.mid   # estimate the level of a MIDI file
    python -m unittest discover -s tools/pbtool/tests

`docs/te-controleren.md` is generated and lists what a human still has to check.
