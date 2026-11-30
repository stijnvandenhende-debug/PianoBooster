# Unit tests of the learning route (Qt Test). Enable with -DPB_BUILD_TESTS=ON, run with ctest.
# They only need Qt Core, Sql and Test: no OpenGL, MIDI or GUI.
#
#   cmake -S src -B build -DPB_BUILD_TESTS=ON && cmake --build build && ctest --test-dir build --output-on-failure
#
# They use content/curriculum/curriculum.json: run `python -m pbtool build` (tools/pbtool) first if it is missing.

if(NOT QT_PACKAGE_NAME)
    set(QT_PACKAGE_NAME Qt6)
endif()
find_package(${QT_PACKAGE_NAME} REQUIRED COMPONENTS Core Sql Test)

set(COURSE_DIR ${CMAKE_CURRENT_LIST_DIR}/../src/course)
set(COURSE_SRCS ${COURSE_DIR}/CourseRules.cpp ${COURSE_DIR}/Curriculum.cpp ${COURSE_DIR}/ProfileStore.cpp ${COURSE_DIR}/CourseSession.cpp ${COURSE_DIR}/SmfReader.cpp ${COURSE_DIR}/FallingBarsModel.cpp ${COURSE_DIR}/Simplifier.cpp ${COURSE_DIR}/Duo.cpp ${COURSE_DIR}/ExerciseMusic.cpp)
set(CONTENT_DIR ${CMAKE_CURRENT_LIST_DIR}/../content)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

function(pb_add_test name)
    add_executable(${name} ${name}.cpp ${COURSE_SRCS})
    target_include_directories(${name} PRIVATE ${COURSE_DIR})
    target_compile_definitions(${name} PRIVATE PB_CONTENT_DIR="${CONTENT_DIR}")
    target_link_libraries(${name} PRIVATE ${QT_PACKAGE_NAME}::Core ${QT_PACKAGE_NAME}::Sql ${QT_PACKAGE_NAME}::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

pb_add_test(tst_courserules)
pb_add_test(tst_keylightplanner)
pb_add_test(tst_curriculum)
pb_add_test(tst_profilestore)
pb_add_test(tst_coursesession)
pb_add_test(tst_smf)
pb_add_test(tst_fallingbars)
pb_add_test(tst_simplifier)
pb_add_test(tst_duo)
pb_add_test(tst_exercisemusic)

# tst_bar needs the real bar counter and the MIDI file classes (static pulses-per-quarter-note)
find_package(${QT_PACKAGE_NAME} REQUIRED COMPONENTS Gui Widgets)
set(SRC_DIR ${CMAKE_CURRENT_LIST_DIR}/../src)
add_executable(tst_bar tst_bar.cpp ${SRC_DIR}/Bar.cpp ${SRC_DIR}/MidiFile.cpp ${SRC_DIR}/MidiTrack.cpp
               ${SRC_DIR}/Util.cpp ${SRC_DIR}/Cfg.cpp ${SRC_DIR}/Merge.cpp ${SRC_DIR}/StavePosition.cpp)
target_include_directories(tst_bar PRIVATE ${SRC_DIR})
target_link_libraries(tst_bar PRIVATE ${QT_PACKAGE_NAME}::Core ${QT_PACKAGE_NAME}::Gui ${QT_PACKAGE_NAME}::Widgets
                      ${QT_PACKAGE_NAME}::Test)
add_test(NAME tst_bar COMMAND tst_bar)

# the theme code uses QColor/QPalette (Qt Gui)
add_executable(tst_theme tst_theme.cpp ${COURSE_DIR}/Theme.cpp)
target_include_directories(tst_theme PRIVATE ${COURSE_DIR})
target_link_libraries(tst_theme PRIVATE ${QT_PACKAGE_NAME}::Core ${QT_PACKAGE_NAME}::Gui ${QT_PACKAGE_NAME}::Test)
add_test(NAME tst_theme COMMAND tst_theme)

# Pico is drawn with QPainter onto a QImage (Qt Gui, no window needed)
add_executable(tst_pico tst_pico.cpp ${COURSE_DIR}/PicoArt.cpp)
target_include_directories(tst_pico PRIVATE ${COURSE_DIR})
target_link_libraries(tst_pico PRIVATE ${QT_PACKAGE_NAME}::Core ${QT_PACKAGE_NAME}::Gui ${QT_PACKAGE_NAME}::Test)
add_test(NAME tst_pico COMMAND tst_pico)

# screenshots of the new screens per theme (not a test): tests/screenshots <folder>
find_package(${QT_PACKAGE_NAME} REQUIRED COMPONENTS Widgets)
add_executable(screenshots screenshots.cpp ${SRC_DIR}/GuiHomeDialog.cpp ${SRC_DIR}/GuiFallingBars.cpp ${COURSE_DIR}/PicoArt.cpp
               ${COURSE_DIR}/Theme.cpp ${COURSE_DIR}/FallingBarsModel.cpp ${COURSE_DIR}/SmfReader.cpp)
target_include_directories(screenshots PRIVATE ${SRC_DIR} ${COURSE_DIR})
target_link_libraries(screenshots PRIVATE ${QT_PACKAGE_NAME}::Core ${QT_PACKAGE_NAME}::Gui ${QT_PACKAGE_NAME}::Widgets)
set_target_properties(screenshots PROPERTIES AUTOMOC ON)
