# Contributing

Bug reports, ideas from people who use LiberoScroller every day and pull requests are all welcome.

## Reporting a problem

Open an issue with the bug report form. Tracking depends a lot on light, the camera and how you sit, so describe those, and list any settings you changed. A screenshot of the preview helps, but it shows your face: crop it, or describe what you see instead.

## Building and testing

[Building](README.md#building) in the README lists what to install. Then:

```powershell
cmake --workflow --preset test
```

builds everything and runs the unit tests. To try a change with a camera, run `build\windows\src\Debug\liberoscroller.exe`; the models and `settings.yml` are copied next to it.

On Linux, `cmake --workflow --preset linux` does the same with OpenCV from vcpkg, and the app is `build/linux/src/liberoscroller`. On a Mac, `cmake --workflow --preset unix` builds with Homebrew's OpenCV, and the app is `build/unix/src/LiberoScroller.app`.

`cmake --workflow --preset sanitize` runs the tests with AddressSanitizer and UndefinedBehaviorSanitizer, as CI does: a memory error or undefined behaviour then fails the test, even where the plain build happens to pass. It uses the system's OpenCV. Debian's cannot read the face mesh, so there leave out the one test that runs it:

```sh
cmake --preset sanitize
cmake --build --preset sanitize
ctest --preset sanitize --exclude-regex RunsTheFaceMesh
```

## Making a change

- Keep camera, window and OS code out of `src/core`: everything there is plain logic covered by unit tests, and a change to it should come with a test. Code for one OS goes in its own file under `src/platform`.
- Format the code with clang-format 19 and the repository's `.clang-format`. CI fails on any difference:

  ```powershell
  pipx run --spec clang-format==19.1.5 clang-format -i (git ls-files '*.cpp' '*.hpp')
  ```

- Keep functions short and names plain. Comments explain why the code does something, not what it does.
- A recording that shows winks being missed or miscounted goes in `tests/recordings`, with the commands it should make in `tests/replay_test.cpp`. Fix the counting until it makes them, and the test keeps it that way. The recordings there now were generated to look like real ones, and say so at their top.
- To add a language, copy one of the files in `src/core/translations`, translate the second text of each line, then declare it in `translations.hpp`, list it in `src/CMakeLists.txt`, and add the language to `Language` and `kLanguages` in `src/core/language.hpp` and to `translations()` in `language.cpp`. A test fails until the new file translates every text the app shows. Keep the labels of the settings about as long as the English ones, so that they fit the Windows settings window.
- Write commit messages in the conventional style, for example `fix: keep the count when the camera reconnects`.
- Keep one change per pull request, and say how you tested it, in particular whether you tried it with a real camera.
