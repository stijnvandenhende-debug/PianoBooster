/*!
    @file           ExerciseMusic.h

    @brief          Makes the music of every exercise of the learning route: introduction of the new note, naming,
                    single note in rhythms, neighbour notes, jumps, reading sequences, rhythm, echo, repetition mix,
                    level test, and the preparation levels (phase 0). Songs have their own files.

    The notes come from the profile of the level (the notes learned so far), so an exercise never uses a note
    the student does not know. Same exercise, same music (the random generator is seeded from the exercise id).
    Fingers are added with the fingering assigner of the simplifier.

    Copyright (c)   2026, PianoBooster contributors, all rights reserved

    This file is part of the PianoBooster application

    PianoBooster is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    PianoBooster is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with PianoBooster.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef EXERCISEMUSIC_H
#define EXERCISEMUSIC_H

#include <QString>

#include "Curriculum.h"
#include "Simplifier.h"

namespace pbcourse {

/// Builds the notes of an exercise (right and left hand, with fingers). `result.ok` is false only if the
/// level is unknown. `bpm` is the tempo written in the file.
SimplifyResult buildExerciseMusic(const Curriculum& curriculum, const Exercise& exercise, double bpm);

/// Writes the music of an exercise (MIDI and fingering sidecar) into `folder` and returns the MIDI path,
/// or an empty string if it could not be made. An existing file is reused.
QString writeExerciseMusic(const Curriculum& curriculum, const Exercise& exercise, double bpm, const QString& folder);

} // namespace pbcourse

#endif // EXERCISEMUSIC_H
