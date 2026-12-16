# LiberoScroller

[![CI](https://github.com/IsaMaharramov/Libero/actions/workflows/ci.yml/badge.svg)](https://github.com/IsaMaharramov/Libero/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/IsaMaharramov/Libero)](https://github.com/IsaMaharramov/Libero/releases/latest)

LiberoScroller lets people who cannot use a mouse or keyboard scroll documents and web pages by winking. It needs only a webcam and runs on Windows, Linux and macOS. Everything runs on your computer: no video is saved or sent anywhere.

## Using it

1. Download the zip from the [latest release](https://github.com/IsaMaharramov/Libero/releases/latest) and unzip it into a folder you can change, such as Documents, so that `settings.yml` can be edited later.
2. Run `liberoscroller.exe` and sit facing the camera. The app is not signed, so the first time Windows may warn that it protected your PC: choose **More info**, then **Run anyway**.
3. Keep your eyes open for a moment while it calibrates. On the first start a short setup follows: wink three times when the preview asks, the way you will wink to scroll. It fits the eye and wink settings to how you wink and saves them.
4. Click the page you want to read, or ask a helper to, and leave the mouse pointer over it.
5. Wink quickly a few times, then keep your eyes open. The number of winks picks the command:

| Winks | Command |
| --- | --- |
| 2 | scroll down |
| 3 | scroll up |
| 4 | pause or resume |
| 5 | scroll down on its own, or stop |

A wink with either eye counts, and so does a blink with both, so use whichever is easier. A single blink does nothing, so normal blinking is ignored. If you can wink and natural blinks still run commands now and then, set `count_blinks: false` in `settings.yml`: then only winks with one eye count. The command runs once your eyes have stayed open for 0.7 seconds. Closing your eyes for more than a second cancels the count, so you can rest them. While paused, only four winks do anything.

Five winks start scrolling on its own, so a long page can be read without winking for every move: the page glides down by a notch every 8 seconds. While it runs, two winks make it faster and three slower, five winks stop it, and the preview shows the pace. It waits while you look away or close your eyes, and a pause stops it. With `scroll_by_page: true` it moves a whole page at a time instead, so set `auto_scroll_interval_ms` to about the time you need to read one.

The preview window shows the winks counted so far and the command they will run, and names the command for a moment after it runs. Each eye's outline turns amber while it counts as closed, and the whole image turns grey while paused. When it cannot find your face, it says what may help, such as turning on a light. Press S to open the settings, and Esc or close the window to quit.

The bottom-right corner shows the camera's frame rate. It turns amber below 15 fps, where a quick wink can fall between two frames and be missed. More light usually helps, because webcams slow down to expose a dim scene.

If the camera drops out, for example when the computer wakes from sleep or another app takes it, the preview says so and LiberoScroller reconnects by itself. On Windows, starting it a second time brings the running window to the front.

To start LiberoScroller whenever you sign in, press Win+R, type `shell:startup` and put a shortcut to `liberoscroller.exe` in the folder that opens.

### Linux and macOS

There is no download for Linux or macOS yet: [build it](#linux-and-macos-1), then run `build/unix/src/liberoscroller`. Each needs a permission before it can scroll:

- **Linux.** LiberoScroller scrolls through a virtual mouse, which reaches apps under Wayland as well as X11, and needs access to `/dev/uinput` for it. Allow it for whoever is signed in, then restart the computer:

  ```sh
  echo 'KERNEL=="uinput", SUBSYSTEM=="misc", TAG+="uaccess", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/60-liberoscroller.rules
  ```

- **macOS.** The first start asks for Accessibility access. Allow LiberoScroller, or the terminal you start it from, in System Settings > Privacy & Security > Accessibility, then start it again. The camera asks the same way.

There is no settings window on these systems: pressing S opens `settings.yml` in your text editor, and the changes apply once you save.

## How it works

1. YuNet, a small face detection network from the OpenCV model zoo, finds the largest face in the camera frame. In the frames that follow it is first looked for around its last position, at about its last size, which takes a fraction of the time of searching the whole frame.
2. An LBF model fits 68 landmarks to that face.
3. The eye aspect ratio (Soukupová and Čech, 2016) measures how open each eye is.
4. Each ratio is compared with that eye's own open value, the median of its last ten seconds, so the threshold suits your eyes, glasses and camera angle. After you have been away for longer than that, it calibrates again. The setup places the threshold between how far your winks close your eyes and how open they stay otherwise.
5. Quick closures are counted as winks. Once your eyes stay open, the count picks the command, so you always see the page move.

$$\mathrm{EAR} = \frac{\lVert p_2 - p_6 \rVert + \lVert p_3 - p_5 \rVert}{2 \lVert p_1 - p_4 \rVert}$$

Here p1 and p4 are the eye corners, p2 and p3 lie on the upper lid, and p5 and p6 on the lower lid.

## Settings

Press S in the preview to change the settings in a window, or edit `settings.yml`, which sits next to the executable. Times are in milliseconds. Changes apply a moment after you save, without a restart, and the eye calibration and a pause carry over. The window keeps the file's comments, and **Run setup** in it measures your winks again. If a change has a mistake, such as a misspelt key or a value of the wrong type, the preview names it and the app keeps its settings until the file is fixed. At startup the same mistake stops the app with a message that names it.

| Key | Default | Meaning |
| --- | --- | --- |
| `run_setup` | `true` | Run the setup now or on the next start. It fits `eye_close_ratio`, `eye_open_ratio`, `wink_gap_ms` and `longest_wink_ms` to how you wink, then sets this back to `false` |
| `camera` | `0` | Webcam index |
| `scroll_down_winks` | `2` | Winks that scroll down |
| `scroll_up_winks` | `3` | Winks that scroll up |
| `pause_winks` | `4` | Winks that pause or resume |
| `auto_scroll_winks` | `5` | Winks that start or stop scrolling on its own |
| `count_blinks` | `true` | Count a blink with both eyes as a wink. With `false`, only winks with one eye count |
| `wink_gap_ms` | `700` | How long the eyes stay open before the winks are counted |
| `longest_wink_ms` | `1000` | Closing the eyes for longer than this cancels the count |
| `scroll_notches` | `3` | Mouse-wheel notches per scroll |
| `scroll_by_page` | `false` | Press Page Down and Page Up instead, to move a whole screen at a time. The keys go to the window you last clicked, the wheel to the window under the pointer |
| `auto_scroll_interval_ms` | `8000` | Time to scroll a notch on its own or, with `scroll_by_page`, a page. Winks change it while it runs |
| `smooth_auto_scroll` | `true` | Turn the wheel a little at a time while scrolling on its own, so text glides. Set to `false` if an app does not move then: the wheel turns a whole notch at a time |
| `preview_width` | `400` | Preview window width in pixels |
| `always_on_top` | `true` | Keep the preview above other windows |
| `eye_close_ratio` | `0.65` | An eye counts as closed below this share of its open value |
| `eye_open_ratio` | `0.80` | It counts as open again above this share |
| `show_eye_openness` | `false` | Show a bar for each eye, filled to how open it is, with marks at the two ratios above, to help tune them |

## Building

### Windows

You need Windows 10 or later, Visual Studio 2022 or later with the "Desktop development with C++" workload, CMake 3.26 or later and [vcpkg](https://github.com/microsoft/vcpkg).

```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
cmake --workflow --preset test
cmake --workflow --preset release
```

`test` builds everything and runs the unit tests. `release` runs them again on the optimized build, then creates a portable zip in `build\dist` with the executable, its DLLs, the models and all licenses.

vcpkg builds OpenCV, with only the modules the app needs, on the first configure. That takes a while, but vcpkg caches the result, so later builds are quick.

### Linux and macOS

You need a C++20 compiler, CMake 3.26 or later, Ninja, GoogleTest, and OpenCV 4.8 or later with its contrib modules: older versions cannot read the face detector's model. Debian 13 has it, Ubuntu 24.04 does not.

```sh
# Debian
sudo apt install g++ cmake ninja-build libopencv-dev libopencv-contrib-dev libgtest-dev
# macOS, with Homebrew
brew install cmake ninja opencv googletest

cmake --workflow --preset unix
```

This builds in `build/unix` and runs the unit tests. The app, its models and `settings.yml` end up in `build/unix/src`.

## Continuous integration

Every push to `main` and every pull request runs [the CI workflow](.github/workflows/ci.yml): a clang-format check, then a Windows build that runs the unit tests and attaches the release zip to the run, and builds on Debian and macOS that run the tests as well. vcpkg packages are cached between runs, so OpenCV is only rebuilt when the dependencies or the compiler change.

To publish a release, set the version in `vcpkg.json`, describe it under a heading with that version in `CHANGELOG.md`, and push a tag such as `v3.0.0`. The workflow then creates a GitHub release with the zip and those notes.

## Project layout

| Path | Contents |
| --- | --- |
| `src/core` | Eye measurement, calibration, the setup, wink counting, the commands they make, where to look for the face, and reading and saving settings. No camera or UI; covered by unit tests. |
| `src/app` | Camera loop, face tracking and the preview window |
| `src/platform` | Mouse and keyboard input, file paths and windows on each OS, and the Windows settings window and version resource |
| `tests` | GoogleTest unit tests |
| `models` | Face detector and landmark model |
| `config` | Default `settings.yml` |
| `.github` | CI workflow, Dependabot settings, issue forms and the pull request template |

## Limitations

- Downloads are for Windows only. On Linux and macOS you build it yourself, settings are edited in the file, and on Linux the preview cannot stay above other windows.
- Tracking needs even light. A bright window behind you or a dark room makes it unreliable.
- Looking far down narrows the eyes and can count as closing them. With `show_eye_openness: true` you can see how far the bars drop, then set `eye_close_ratio` below that.
- Two natural blinks in a row can now and then scroll down. If that happens often, set `count_blinks: false` so only winks with one eye count, or raise the counts in `settings.yml`, for example to 3, 4 and 5.
- The landmark model has no license of its own and was trained on research-only data, so do not use it commercially. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Contributing

Bug reports and pull requests are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) explains how to build, test and format a change.

## License

The code is released under the [MIT License](LICENSE). The bundled models keep their own terms; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
