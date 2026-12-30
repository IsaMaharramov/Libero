# Changelog

## 3.8.1 (2026-12-30)

### Fixed

- Winks keep working when your eyes start to look narrower, as when you turn your head or lean back, or after a helper's face was in view. The eyes could then count as closed until the app was restarted, and auto-scroll stopped too. Now your next blink shows that they are open.
- Updating on Windows works while LiberoScroller runs. A silent update, such as winget's, left the old program with the new models. Now the installer closes the app, replaces it and opens it again. Uninstalling closes it too.
- The setup no longer takes natural blinks for winks. A single one could make every blink count afterwards. If you blink with both eyes to scroll, blink three times in a row when the setup asks.
- With `count_blinks: false`, a wink that the other eye joins for a moment is no longer counted twice.
- A wink that presses Escape no longer closes LiberoScroller itself. The preview has the keyboard right after the start, so the keys went to it. On Windows they now go to the window behind it, and on Linux and macOS the preview asks you to click the window that should get them.
- S and R work in the preview with a Russian keyboard layout.
- On Linux and macOS, winks press the right letters with a keyboard layout that has them on other keys, such as a French one.
- On Linux, an error that keeps the app from starting shows in a window. Before, only a terminal showed it.
- The preview says that an eye recording was saved only once all of it is in the file. If the disk is full, for example, it shows the error instead.

## 3.8.0 (2026-12-20)

### Added

- Winks can press keys of your choice, for what scrolling does not cover: Space to play or pause a video, Alt+Left to go back in a browser, or F5 to reload. Up to three wink counts, six to eight by default, each press a key with any of Ctrl, Alt, Shift and the Windows or Command key held. Choose them under **Keys** in the settings window on Windows or in the preview's settings list, or set `key_1` to `key_3` in `settings.yml`. They are off until chosen.
- The preview and the settings speak Azerbaijani, Turkish, Russian and French as well as English, and follow the language of the computer. Choose another under **Language** in the settings, or with `language` in `settings.yml`. The preview now writes with the DejaVu Sans font, which has their letters, in place of OpenCV's own, which had only English ones.
- A compact preview, for those who want it to take less room: tick **Compact preview** in the settings, or set `compact_preview: true`. A slim strip then shows the status and the help without the camera image, with a light for each eye that turns amber while it counts as closed.
- A Windows installer, beside the zip, puts LiberoScroller in Program Files and the Start menu, and replaces the last version when run again. Installed this way, the app keeps its settings in `%APPDATA%\LiberoScroller`. Each release also carries the manifests for winget.
- R in the preview records how open each eye is in every frame, with no image, to `eye-recording.csv` next to `settings.yml`. Attached to a bug report, the recording replays the problem exactly, and the tests replay recordings to keep the counting right.
- On Linux and macOS, pressing S lists the settings in the preview: the up and down arrows choose one, left and right change it, Enter saves and Esc cancels. It has every setting and **Run setup**, and names a mistake, such as two commands with the same wink count, before it saves. It replaces opening `settings.yml` in a text editor, which someone who cannot use a mouse could not do alone.
- Downloads for Linux on 64-bit Arm computers and for Macs with an Intel processor.
- The preview warns of light that makes tracking unreliable: in a dark room it asks for a light in front of you, and with a bright window behind you it asks to close the blinds. When it finds no face, it says which of the two is likely to blame.
- After the winks, the setup asks you to read the last line on your screen for a few seconds. Looking down narrows the eyes, so it keeps `eye_close_ratio` below how far they narrow then, as long as your winks stay apart from it.

### Changed

- The eyes are measured with the face mesh of MediaPipe, an open model under the Apache License 2.0, instead of an LBF landmark model trained on data for research only, so LiberoScroller can now be used commercially. The mesh follows a closing eyelid much more closely and holds steadier while the eyes stay still, including in dim, flat or uneven light. The model is 2.5 MB where the old one was 56 MB, and OpenCV no longer needs its contrib modules. Each frame takes about 6 ms more. Choose **Run setup** once after updating, so the eye ratios are fitted to the new measurements.
- Quick natural blinks no longer count. A blink with both eyes counts only if it lasts `shortest_blink_ms`, 100 ms by default, while winks with one eye count however quick. The setup fits it to how long your blinks last, and turns `count_blinks` off when you wink with one eye. To have both fitted after updating, choose **Run setup** in the settings.
- On Linux the preview stays above other windows, as `always_on_top` asks. Wayland lets no app keep its window on top, so under Wayland the preview opens through XWayland.
- The Windows settings window has **Shortest blink (ms)**.
- Building with the system's OpenCV needs one that reads TFLite models, which it does when built with FlatBuffers. Homebrew's does; Debian's does not, so on Debian build with OpenCV from vcpkg. CI checks that every OpenCV it builds with runs the face mesh, and runs the tests with the sanitizers on Debian on their own.

### Fixed

- On Linux, the right arrow key no longer opens the settings. OpenCV gave it the code of S.
- The app builds with OpenCV 5.1, which Homebrew now installs. It no longer has `cv::boundingRect` where the preview looked for it.

## 3.7.0 (2026-12-17)

### Added

- LiberoScroller runs on Linux and macOS, and releases have a download for each: an archive for 64-bit Linux, and an app for Macs with Apple silicon. On Linux it scrolls through a virtual mouse, which reaches apps under Wayland as well as X11 once `/dev/uinput` is allowed; on macOS it asks for Accessibility access. Pressing S opens `settings.yml` in a text editor there. The README explains the first start on each system.
- LiberoScroller can start whenever the user signs in, so nobody has to start it for them: tick **Start at sign-in** in the settings window, or set `start_at_login: true` in `settings.yml`. It shows among the startup apps of Windows, the autostart entries of the Linux desktop and the login items of macOS. A problem with it shows in the preview, even while the face models load. A shortcut in the Windows Startup folder, which the README used to suggest, is no longer needed and can be deleted.
- CI builds, tests and packages the app on Windows, Linux and macOS, and builds it with the OpenCV of Debian 13 and Homebrew as well. On Debian the tests run once more with AddressSanitizer and UndefinedBehaviorSanitizer, which `cmake --workflow --preset sanitize` runs locally. Compiler errors and failing tests show next to the code in pull requests.
- Each release download has a signed build provenance attestation, which `gh attestation verify` checks, besides its SHA-256 checksum.
- `SECURITY.md` says how to report a security problem privately, and what the app can reach on the computer.

### Fixed

- The CI badge no longer turns red when a push replaces a run that was still waiting for an earlier one.
- Settings load with OpenCV 5, which Homebrew now installs. It reads `true` and `false` as 1 and 0, so an app built on macOS as the README describes refused its own `settings.yml`.
- Pressing Esc while the face models load closes the window at once. It used to stay on screen, frozen, until they had loaded.

## 3.6.0 (2026-12-17)

### Added

- A short setup on the first start asks you to wink three times, then fits `eye_close_ratio`, `eye_open_ratio`, `wink_gap_ms` and `longest_wink_ms` to how far your winks close your eyes and how long they and the gaps between them last, and saves them. `run_setup: true`, or **Run setup** in the settings window, runs it again.
- Press S in the preview to change the settings in a window, so a helper no longer has to edit `settings.yml`. Saving changes only the values in the file and keeps its comments. If a value is wrong, the window says why and puts the cursor in that field.
- Scrolling on its own glides: the wheel turns a little at a time, so text in a browser moves smoothly instead of jumping a notch every few seconds. If an app does not move at all then, `smooth_auto_scroll: false` turns the wheel a whole notch at a time again.

### Changed

- Faces are found with YuNet, a small face detection network from the OpenCV model zoo, instead of a Haar cascade. It keeps finding a face that is close to the camera, turned or dimly lit, which the cascade often lost, and it does not take other things for a face. It takes a few more milliseconds per frame. OpenCV is now built with its dnn module, so the first build after updating takes longer, and the zip is about 5 MB larger.
- A `settings.yml` from an earlier version has no `run_setup` line, so the setup runs once after updating too and replaces the four settings it fits. To keep values you tuned by hand, add `run_setup: false` to the file first.
- The preview names the pace of scrolling on its own per notch or page, such as "Scrolling: 8.0 s per notch".

## 3.5.0 (2026-12-16)

### Added

- Five winks scroll down on its own, a notch every 8 seconds, so a long page can be read without winking for every move. While it runs, two winks make it faster and three slower, five winks stop it, and the preview shows the time between steps. It waits while you look away or close your eyes. `auto_scroll_winks` and `auto_scroll_interval_ms` set the count and the starting pace.

### Changed

- When two commands share a wink count, the error names both keys, such as "settings.yml: pause_winks and auto_scroll_winks are both 5". If you had given a command 5 winks, choose another count for it or for `auto_scroll_winks`.
- The help at the bottom of the preview lists the winks without the "Winks:" label, so all four commands fit on one line. A narrow preview wraps it between commands, where it used to split a count from its command.

## 3.4.0 (2026-12-16)

### Added

- `show_eye_openness: true` shows a bar for each eye at the preview's right edge, filled to how open the eye is, with marks at `eye_close_ratio` and `eye_open_ratio`. As settings apply while the app runs, a helper can tune the two ratios while watching where the bars fall.
- While paused, the preview turns grey, so the state shows at a glance.
- The README explains how to download and start a release, including the warning Windows shows the first time for an app that is not signed.

## 3.3.0 (2026-12-16)

### Added

- Edits to `settings.yml` apply a moment after you save the file, without a restart, which someone who scrolls hands-free may not manage alone. The eye calibration and a pause carry over. If an edit has a mistake, the preview names it and the app keeps its settings until the file is fixed.
- `scroll_by_page: true` scrolls with Page Down and Page Up, a whole screen at a time, instead of the mouse wheel.

### Changed

- Long help in the preview, such as a settings error, wraps onto more lines instead of shrinking until it is hard to read.

### Fixed

- A syntax error in `settings.yml` is reported with its line, such as "settings.yml line 3: Tabs are prohibited in YAML!". The message used to name a function inside OpenCV instead.
- A `settings.yml` that cannot be opened is reported instead of being read as empty, which silently reset every setting to its default.

## 3.2.0 (2026-12-16)

### Added

- When no face is found, the preview says what may help: more light if the image is dark, otherwise sitting in front of the camera.

### Changed

- What the preview says is worked out in one place and covered by unit tests.

### Fixed

- The preview is drawn at the screen's own resolution, so its text and eye outlines are sharp at 125%, 150% or any other display scaling. Windows used to stretch it, which blurred them. After the update, the preview may open once at a slightly different place.

## 3.1.0 (2026-12-16)

### Added

- When the camera stops sending frames, for example after the computer wakes from sleep or while another app holds it, the preview says so and the app reconnects by itself instead of quitting. A camera that is missing at startup is waited for in the same way.
- The preview names each command for a moment after it runs, such as "Scrolled down" or "Resumed".
- Starting a second copy brings the running one to the front instead of fighting it for the camera.
- `count_blinks: false` in `settings.yml` counts only winks with one eye, so natural blinks, which close both eyes, never run a command.
- Release notes include the SHA-256 checksum of the zip.
- The executable carries its name, version and an icon, shown in Explorer, its Properties, Task Manager and the preview's title bar.
- The preview opens at once and says "Starting" while the face models load: on a test machine after half a second instead of three. The models load while the camera opens instead of before it.
- `CONTRIBUTING.md`, issue forms for bug reports and feature requests, and a pull request template.

### Changed

- The face is looked for around its last position before the whole frame is searched, and OpenCV runs on one thread. In a benchmark on 640x480 frames, following a face takes about 8 ms per frame instead of 21 ms, uses about a tenth of the CPU time, and its eye measurements jitter less while the head moves.
- While no face is in view, the whole frame is searched five times a second instead of in every frame, so the app uses little CPU while you are away.
- `settings.yml` rejects unknown keys and values of the wrong type with a message that names the key, instead of silently ignoring them.
- The version is read from `vcpkg.json`, so a release changes it in one place.
- Wink counting and the face-lost timeout moved out of the camera loop into a `Controller` class with its own unit tests.
- Where to look for the face, and when to search the whole frame, is decided by a `FaceSearch` class in `core` with its own unit tests.

### Fixed

- No console window opens next to the preview. Closing it used to quit the app.

## 3.0.0 (2026-12-15)

### Changed

- Closing the eyes no longer scrolls while they are closed. The user winks a few times instead: the number of winks picks the command, which runs once the eyes are open again, so the user sees the page move.
- The closed-eye threshold adapts to each user and each eye instead of using a fixed value of 0.20. It follows the last ten seconds at any camera frame rate, and calibrates again after the face has been away for longer.
- Scrolling sends whole mouse-wheel notches, so the distance no longer depends on the camera's frame rate and works in apps that ignore partial notches.
- When several faces are visible, the largest one is tracked.
- Sources are split into `core`, `app` and `platform` modules.
- OpenCV is built with only the modules the app uses, so the release zip ships 19 DLLs instead of 31.

### Added

- Scroll up, and pause or resume, by wink count. A wink with either eye or a blink with both counts.
- A preview that shows the winks counted so far, which eye is closed and the camera's frame rate.
- `settings.yml` for wink counts, timings, scroll distance, camera and preview.
- Unit tests, CMake presets, a vcpkg manifest and a release zip with all DLLs and licenses.
- Third-party notices for the bundled models.
- Continuous integration that checks formatting, builds, tests and packages every change to `main` and every pull request, and publishes a GitHub release for each version tag.

### Fixed

- Closing the preview window quits the app instead of reopening it.
- Models and settings load from the executable's folder, whatever the working directory.
- Folder names with non-English characters no longer break model loading.
- Errors show a message box instead of a console window that closes at once.

## 2.0.0

- Eye tracking with 68-point facial landmarks and the eye aspect ratio.
