#!/usr/bin/env python3
"""cmake/ResxOverlay.cmake: a rule of an overlay folder runs again when a file is added, changed or removed.

    python tests/test_resx_overlay_depends.py <repository root> <cmake> <generator> [<make program>]
"""
import pathlib
import subprocess
import sys
import tempfile
import time

PROJECT = """cmake_minimum_required(VERSION 3.25)
project(Probe NONE)
include("@module@")
mu_resx_overlay_depends("${CMAKE_CURRENT_SOURCE_DIR}/overlay" "${CMAKE_BINARY_DIR}/files.txt" depends)
add_custom_command(OUTPUT generated.txt
  COMMAND "${CMAKE_COMMAND}" "-DOVERLAY=${CMAKE_CURRENT_SOURCE_DIR}/overlay" -P "${CMAKE_CURRENT_SOURCE_DIR}/join.cmake"
  DEPENDS ${depends}
  VERBATIM)
add_custom_target(generate ALL DEPENDS generated.txt)
"""

# Stands in for ResxGen: the output holds the text of every file of the overlay.
JOIN = """file(GLOB files "${OVERLAY}/*.resx")
set(text "")
foreach(file IN LISTS files)
  file(READ "${file}" content)
  string(APPEND text "${content}")
endforeach()
file(WRITE generated.txt "${text}")
"""


def main():
    root, cmake, generator = pathlib.Path(sys.argv[1]).resolve(), sys.argv[2], sys.argv[3]
    options = [f'-DCMAKE_MAKE_PROGRAM={sys.argv[4]}'] if len(sys.argv) > 4 else []
    with tempfile.TemporaryDirectory() as temp:
        source, build = pathlib.Path(temp) / 'source', pathlib.Path(temp) / 'build'
        overlay = source / 'overlay'
        overlay.mkdir(parents=True)
        module = (root / 'cmake' / 'ResxOverlay.cmake').as_posix()
        (source / 'CMakeLists.txt').write_text(PROJECT.replace('@module@', module))
        (source / 'join.cmake').write_text(JOIN)

        def run(*command):
            result = subprocess.run([cmake, *command], capture_output=True, text=True, errors='replace')
            if result.returncode != 0:
                raise SystemExit(result.stdout + result.stderr)

        def build_and_expect(expected, message):
            run('--build', str(build))
            found = (build / 'generated.txt').read_text()
            if found != expected:
                raise SystemExit(f'FAIL: {message}: expected {expected!r}, found {found!r}')
            time.sleep(1.1)  # The next change gets a later time stamp, also with a coarse clock.

        (overlay / 'A.resx').write_text('a')
        (overlay / 'B.resx').write_text('b')
        run('-S', str(source), '-B', str(build), '-G', generator, *options)
        build_and_expect('ab', 'the first build')
        (overlay / 'B.resx').unlink()
        build_and_expect('a', 'a removed file')
        (overlay / 'C.resx').write_text('c')
        build_and_expect('ac', 'an added file')
        (overlay / 'A.resx').write_text('A')
        build_and_expect('Ac', 'a changed file')
        (overlay / 'A.resx').unlink()
        (overlay / 'C.resx').unlink()
        build_and_expect('', 'an emptied folder')
    print('ResxGen overlay dependencies: ok')


if __name__ == '__main__':
    main()
