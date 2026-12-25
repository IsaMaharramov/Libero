<p align="center">
  <img src="docs/logo.svg" width="104" alt="">
</p>

<h1 align="center">LiberoScroller</h1>

<p align="center">Scroll documents and web pages by winking, with only a webcam.</p>

<p align="center">
  <a href="https://github.com/IsaMaharramov/Libero/actions/workflows/ci.yml"><img src="https://github.com/IsaMaharramov/Libero/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="https://github.com/IsaMaharramov/Libero/releases/latest"><img src="https://img.shields.io/github/v/release/IsaMaharramov/Libero?color=2563eb" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/runs_on-Windows_%7C_Linux_%7C_macOS-2563eb" alt="Runs on Windows, Linux and macOS">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/IsaMaharramov/Libero?color=2563eb" alt="MIT License"></a>
</p>

<p align="center">
  <a href="https://github.com/IsaMaharramov/Libero/releases/latest"><b>Download</b></a> ·
  <a href="https://isamaharramov.github.io/Libero/">Website</a> ·
  <a href="#using-it">Using it</a> ·
  <a href="#how-it-works">How it works</a> ·
  <a href="#settings">Settings</a> ·
  <a href="#building">Building</a>
</p>

<p align="center">
  <img src="docs/demo.svg" width="800" alt="The preview counts two winks and the page beside it scrolls down; three winks scroll it back up">
</p>

LiberoScroller lets people who cannot use a mouse or keyboard scroll documents and web pages by winking. It needs only a webcam, and everything runs on your computer: no video is saved or sent anywhere.

- **The number of winks picks the command.** Two winks scroll down, three scroll up, four pause, and five start scrolling on its own, at a pace that further winks change. More winks can press keys you choose, such as Space to pause a video.
- **It fits itself to you.** A half-minute setup measures how you wink and blink, and each eye is compared with its own open size, so glasses and the camera angle matter little.
- **Natural blinks do nothing.** A single blink never runs a command, and quick blinks are not counted at all.
- **It speaks your language.** The preview and the settings are in English, Azerbaijani, Turkish, Russian and French, and follow the language of your computer.
- **It keeps going without help.** It can start when you sign in, reconnects to the camera after sleep, and applies new settings without a restart.
- **It runs on one CPU core,** fast enough for a 30 fps webcam, on Windows, on Linux under X11 or Wayland, and on macOS, with Intel or Arm processors.

## Using it

1. Download LiberoScroller for your computer from the [latest release](https://github.com/IsaMaharramov/Libero/releases/latest) and start it, as [the first start](#the-first-start) describes for Windows, Linux and macOS.
2. Sit facing the camera and keep your eyes open for a moment while it calibrates. On the first start a short setup follows: wink three times when the preview asks, the way you will wink to scroll, then read the last line on your screen for a few seconds. It fits the eye and wink settings to how you wink and how far your eyes narrow when you look down, and saves them. If you blink with both eyes rather than wink, blink three times in a row, so that the setup can tell these blinks from natural ones.
3. Click the page you want to read, or ask a helper to, and leave the mouse pointer over it.
4. Wink quickly a few times, then keep your eyes open. The number of winks picks the command:

| Winks | Command |
| --- | --- |
| 2 | scroll down |
| 3 | scroll up |
| 4 | pause or resume |
| 5 | scroll down on its own, or stop |

A wink with either eye counts, and so does a blink with both, so use whichever is easier. Natural blinks are quicker, so a blink counts only if it lasts a tenth of a second or more, and a single one does nothing anyway. The setup fits that time to your blinks. If you wink with one eye during the setup, it sets `count_blinks: false`, so that only winks with one eye count. The command runs once your eyes have stayed open for 0.7 seconds. Closing your eyes for more than a second cancels the count, so you can rest them. While paused, only four winks do anything.

Six, seven and eight winks can press keys you choose, for what scrolling does not cover: Space to play or pause a video, Alt+Left to go back in a browser, or F5 to reload. Choose the keys under **Keys** in the settings, or set `key_1` to `key_3` in `settings.yml`. They are off until you do, and they go to the window you last clicked. If that is the preview, as it is right after the start, they go to the window behind it on Windows, and on Linux and macOS the preview asks you to click the window that should get them.

Five winks start scrolling on its own, so a long page can be read without winking for every move: the page glides down by a notch every 8 seconds. While it runs, two winks make it faster and three slower, five winks stop it, and the preview shows the pace. It waits while you look away or close your eyes, and a pause stops it. With `scroll_by_page: true` it moves a whole page at a time instead, so set `auto_scroll_interval_ms` to about the time you need to read one.

The preview window shows the winks counted so far and the command they will run, and names the command for a moment after it runs. Each eye's outline turns amber while it counts as closed, and the whole image turns grey while paused. When it cannot find your face, or the light makes tracking unreliable, it says what may help, such as turning on a light or closing the blinds behind you. Press S to open the [settings](#settings), and Esc or close the window to quit.

If winks are missed or counted when they should not be, press R in the preview, look at the screen for a few seconds, then do what goes wrong, and press R again. That saves `eye-recording.csv` next to `settings.yml`, with how open each eye was in every frame and no image. Attach it to a [bug report](https://github.com/IsaMaharramov/Libero/issues/new/choose): it replays the problem exactly, and becomes a test that keeps it fixed.

The bottom-right corner shows the camera's frame rate. It turns amber below 15 fps, where a quick wink can fall between two frames and be missed. More light usually helps, because webcams slow down to expose a dim scene.

If the camera drops out, for example when the computer wakes from sleep or another app takes it, the preview says so and LiberoScroller reconnects by itself. On Windows, starting it a second time brings the running window to the front.

### The first start

<details>
<summary><b>Windows 10 or later</b></summary>

Run the `win64.exe` installer, which puts LiberoScroller in Program Files and the Start menu, and start it from there. If you would rather not install it, unzip the `win64` zip into a folder you can change, such as Documents, and run `liberoscroller.exe`. Neither is signed, so the first time Windows may warn that it protected your PC: choose **More info**, then **Run anyway**.

To update, run the installer of the new version. It closes LiberoScroller if it is running, replaces it and opens it again. Your settings stay.

</details>

<details>
<summary><b>Linux on a 64-bit PC or Arm computer</b></summary>

Download `linux-x86_64` for a PC and `linux-aarch64` for an Arm computer. Both run on Ubuntu 24.04, Debian 13, Fedora 40 and other distributions as recent, and use the GTK 3 that most desktops have. LiberoScroller scrolls through a virtual mouse, which reaches apps under Wayland as well as X11, and needs access to `/dev/uinput` for it. Allow it for whoever is signed in, then restart the computer:

```sh
echo 'KERNEL=="uinput", SUBSYSTEM=="misc", TAG+="uaccess", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/60-liberoscroller.rules
```

Then unpack the download in your home folder and start the app:

```sh
tar -xzf LiberoScroller-*-linux-*.tar.gz
LiberoScroller-*-linux-*/liberoscroller
```

If it cannot start, a window says why.

</details>

<details>
<summary><b>macOS 14 or later</b></summary>

Download `macos-arm64` for a Mac with Apple silicon and `macos-x86_64` for one with an Intel processor. Unzip it and move LiberoScroller to Applications. Apple has not notarized the app, so the first time macOS says it cannot check it for malware: close the message, then choose **Open Anyway** in System Settings > Privacy & Security. LiberoScroller then asks for Accessibility access, which it needs to scroll: allow it in System Settings > Privacy & Security > Accessibility and open the app again. The camera asks the first time it starts.

</details>

To have LiberoScroller start whenever you sign in, so that nobody has to start it for you, tick **Start at sign-in** in the settings, or set `start_at_login: true` in `settings.yml`. Before you delete the app, turn that off again, so that the computer does not keep trying to start it.

## How it works

```mermaid
flowchart LR
    frame["Camera frame"] --> yunet["YuNet<br/>finds the face"]
    yunet --> mesh["Face mesh<br/>478 points"]
    mesh --> ear["Eye aspect ratio<br/>of each eye"]
    ear --> eyes["Open or closed,<br/>against your own eyes"]
    eyes --> count["Wink count"]
    count --> scroll["Scroll"]
```

1. YuNet, a small face detection network from the OpenCV model zoo, finds the largest face in the camera frame. In the frames that follow it is first looked for around its last position, at about its last size, which takes a fraction of the time of searching the whole frame.
2. MediaPipe's face mesh places 478 points on that face, in a square cut around it and turned so that the eyes are level. Six of them outline each eye. Both networks run on the CPU with OpenCV's dnn module.
3. The eye aspect ratio (Soukupová and Čech, 2016) measures how open each eye is: the height of its opening relative to its width.
4. Each ratio is compared with that eye's own open value, the median of its last ten seconds, so the threshold suits your eyes, glasses and camera angle. After you have been away for longer than that, it calibrates again. When your eyes suddenly look narrower, for example because you lean back, they can seem closed at first. Your next blink shows that they are open, and the comparison starts again from there. The setup places the threshold between how far your winks close your eyes and how open they stay otherwise.
5. Quick closures are counted as winks. A closing with both eyes counts only if it lasts longer than a natural blink. Once your eyes stay open, the count picks the command, so you always see the page move.

<p align="center">
  <img src="docs/eye-aspect-ratio.svg" width="720" alt="Six points around an open eye give an eye aspect ratio of 0.30, and around a winking eye 0.05">
</p>

$$\mathrm{EAR} = \frac{\lVert p_2 - p_6 \rVert + \lVert p_3 - p_5 \rVert}{2 \lVert p_1 - p_4 \rVert}$$

Here p1 and p4 are the eye corners, p2 and p3 lie on the upper lid, and p5 and p6 on the lower lid. The ratio barely depends on how far you sit from the camera, since height and width shrink together.

## Settings

Press S in the preview to change the settings: in a window on Windows, and in a list in the preview on Linux and macOS, where the up and down arrows choose a setting, left and right change it, Enter saves and Esc cancels.

<p align="center">
  <img src="docs/settings-window.png" width="412" alt="The settings window on Windows">
  &nbsp;
  <img src="docs/settings-menu.png" width="400" alt="The settings listed in the preview on Linux and macOS">
</p>

Both save to `settings.yml`, which you can also edit yourself. It sits next to the executable, except where the app is installed: on Windows in `%APPDATA%\LiberoScroller`, and on macOS in `~/Library/Application Support/LiberoScroller`. Times are in milliseconds. Changes apply a moment after you save, without a restart, and the eye calibration and a pause carry over. Saving keeps the file's comments, and **Run setup** measures your winks again, as `run_setup: true` in the file does. If a change has a mistake, such as a misspelt key or a value of the wrong type, the preview names it and the app keeps its settings until the file is fixed. At startup the same mistake stops the app with a message that names it.

| Key | Default | Meaning |
| --- | --- | --- |
| `run_setup` | `true` | Run the setup now or on the next start. It fits the ratios, times and `count_blinks` to how you wink and blink, then sets this back to `false` |
| `camera` | `0` | Webcam index |
| `language` | `auto` | The language of the preview and the settings: `en` English, `az` Azerbaijani, `tr` Turkish, `ru` Russian or `fr` French. `auto` follows the computer's language, or English if it is none of these. Messages about mistakes in `settings.yml` stay in English, as they name its keys |
| `scroll_down_winks` | `2` | Winks that scroll down |
| `scroll_up_winks` | `3` | Winks that scroll up |
| `pause_winks` | `4` | Winks that pause or resume |
| `auto_scroll_winks` | `5` | Winks that start or stop scrolling on its own |
| `key_1_winks`, `key_2_winks`, `key_3_winks` | `6`, `7`, `8` | Winks that press each key |
| `key_1`, `key_2`, `key_3` | `""` | The key each presses, such as `space`, `enter`, `escape`, `up`, `pageup`, `home`, `f5` or a letter, after any keys to hold: `alt+left`, `ctrl+shift+tab`. `cmd` is the Windows key on a PC. Empty presses nothing |
| `count_blinks` | `true` | Count a blink with both eyes as a wink. With `false`, only winks with one eye count |
| `shortest_blink_ms` | `100` | A blink counts only if it lasts this long, so quick natural blinks are ignored. Winks with one eye count however quick |
| `wink_gap_ms` | `700` | How long the eyes stay open before the winks are counted |
| `longest_wink_ms` | `1000` | Closing the eyes for longer than this cancels the count |
| `scroll_notches` | `3` | Mouse-wheel notches per scroll |
| `scroll_by_page` | `false` | Press Page Down and Page Up instead, to move a whole screen at a time. The keys go to the window you last clicked, the wheel to the window under the pointer |
| `auto_scroll_interval_ms` | `8000` | Time to scroll a notch on its own or, with `scroll_by_page`, a page. Winks change it while it runs |
| `smooth_auto_scroll` | `true` | Turn the wheel a little at a time while scrolling on its own, so text glides. Set to `false` if an app does not move then: the wheel turns a whole notch at a time |
| `preview_width` | `400` | Preview window width in pixels |
| `compact_preview` | `false` | Show a slim strip with the status, the help and a light for each eye in place of the camera image, so the preview takes little room |
| `always_on_top` | `true` | Keep the preview above other windows |
| `start_at_login` | `false` | Start LiberoScroller whenever you sign in: Windows lists it among the startup apps, Linux desktops among the autostart entries and macOS among the login items. On macOS the app has to be in Applications |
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

`test` builds everything and runs the unit tests. `release` runs them again on the optimized build, then creates a portable zip in `build\dist` with the executable, its DLLs, the models, the font and all licenses, and an installer of the same files, for which [NSIS](https://nsis.sourceforge.io) must be installed.

vcpkg builds OpenCV, with only the modules the app needs, on the first configure. That takes a while, but vcpkg caches the result, so later builds are quick.

### Linux and macOS

You need a C++20 compiler, CMake 3.26 or later, Ninja, `pkg-config`, on Linux GTK 3, and [vcpkg](https://github.com/microsoft/vcpkg), which builds OpenCV into the app as for the downloads:

```sh
# Debian or Ubuntu
sudo apt install g++ cmake ninja-build pkg-config libgtk-3-dev git curl zip unzip tar
# macOS, with Homebrew
brew install cmake ninja pkg-config

export VCPKG_ROOT=/path/to/vcpkg
cmake --workflow --preset linux   # or macos
```

This builds the app, runs the unit tests and puts the download in `build/dist`. The first run builds OpenCV, which takes a while; vcpkg caches it for later builds. On an Arm computer with Linux, add the triplets of the Arm download as the [CI workflow](.github/workflows/ci.yml) does.

A Mac can build with Homebrew's OpenCV instead, which installs in minutes:

```sh
brew install cmake ninja opencv freetype googletest
cmake --workflow --preset unix
```

The app then ends up in `build/unix/src` with its models, its font and `settings.yml`. This works with any OpenCV 4.8 or later that reads TFLite models, which it does when built with FlatBuffers. Debian's and Ubuntu's packages are built without, so use vcpkg there.

## Continuous integration

Every push to `main` and every pull request runs [the CI workflow](.github/workflows/ci.yml): a clang-format check; builds of the Windows download and of the Linux and macOS ones for Intel and Arm processors, which each run the unit tests and attach the download to the run; a build with Homebrew's OpenCV 5, the way a Mac builds it above; and the tests with GCC, AddressSanitizer and UndefinedBehaviorSanitizer on Debian 13, which stop at a memory error, a leak or undefined behaviour. vcpkg packages are cached between runs, so OpenCV is only rebuilt when the dependencies or the compiler change.

To publish a release, set the version in `vcpkg.json`, describe it under a heading with that version in `CHANGELOG.md`, and push a tag such as `v3.0.0`. The workflow then creates a GitHub release with the six downloads, their SHA-256 checksums and those notes, and with the manifests that [winget](https://learn.microsoft.com/en-us/windows/package-manager/) needs for the installer. To bring a release to winget, unzip those into `manifests/i/IsaMaharramov/LiberoScroller/<version>` in a fork of [winget-pkgs](https://github.com/microsoft/winget-pkgs) and open a pull request there. Each download also gets a signed [build provenance attestation](https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations), so anyone can check that this workflow built it from the tagged commit:

```sh
gh attestation verify LiberoScroller-3.8.0-win64.zip --repo IsaMaharramov/Libero
```

## Project layout

| Path | Contents |
| --- | --- |
| `src/core` | Eye measurement, calibration, the setup, wink counting, the commands and keys they make, where to look for the face, judging the light, the settings menu, reading and saving settings, and the translations. No camera or UI; covered by unit tests. |
| `src/app` | Camera loop, face tracking, and the preview window and its keys |
| `src/platform` | Mouse and keyboard input, file paths, keeping the preview on top and starting at sign-in on each OS, the Windows settings window and version resource, and the macOS Info.plist and icon |
| `tests` | GoogleTest unit tests, and in `tests/recordings` the eye recordings they replay |
| `models` | The face detector and the face mesh |
| `fonts` | The font the preview writes with, which has the letters of every language the app speaks |
| `config` | Default `settings.yml` |
| `cmake` | Packaging and the Windows installer, and for vcpkg the port that uses the system's GTK on Linux and the triplets for macOS |
| `docs` | The website, which GitHub Pages serves from here, the logo, figures and screenshots of this README, and the image GitHub shows when the repository is shared |
| `.github` | CI workflow and its problem matchers, the winget manifests, Dependabot settings, issue forms and the pull request template |

## Limitations

- Under Wayland, the Linux preview stays above other windows through XWayland, which most desktops include. Without it, the preview can fall behind.
- Tracking needs some light on your face. The preview says when the light is poor, but in a very dark room or against a bright window it can still miss winks.
- Looking far down narrows the eyes. The setup measures how far, but where your eyes nearly close then, winks come first, and looking that far down can still count as closing them.
- A slow natural blink, such as when your eyes are tired, still counts. If two of them scroll down now and then, set `count_blinks: false` so that only winks with one eye count, or raise the counts in `settings.yml`, for example to 3, 4 and 5.

## Contributing

Bug reports and pull requests are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) explains how to build, test and format a change.

## License

The code is released under the [MIT License](LICENSE). The bundled models keep their own terms, the MIT License for the face detector and the Apache License 2.0 for the face mesh; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
