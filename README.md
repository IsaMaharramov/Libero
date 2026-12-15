# LiberoScroller

> **Libero** *(adjective)*: free, independent, unrestricted.

LiberoScroller lets people who cannot use a mouse or keyboard scroll documents and web pages by closing their eyes on purpose. It needs only a webcam. Everything runs on your computer: no video is saved or sent anywhere.

## Using it

1. Run `liberoscroller.exe` and sit facing the camera. Keep your eyes open for a moment while it calibrates.
2. Click the page you want to read, or ask a helper to, and leave the mouse pointer over it.
3. Close your eyes and count the beeps, then open them to choose:

| Beeps | Opening your eyes |
| --- | --- |
| 1 | scrolls down |
| 2 | scrolls up |
| 3 | pauses or resumes |

Normal blinks are ignored. A hold longer than 9 seconds is cancelled, so you can rest your eyes without scrolling. While paused, only the three-beep hold does anything.

The preview window shows what the tracker sees. Press Esc or close the window to quit.

## How it works

1. A Haar cascade finds the largest face in the camera frame.
2. An LBF model fits 68 landmarks to that face.
3. The eye aspect ratio (Soukupová and Čech, 2016) measures how open both eyes are.
4. The ratio is compared with your own open-eye value, learned over the last few seconds, so the threshold suits your eyes, glasses and camera angle.
5. How long your eyes stay closed picks the command. It runs when you open them, so you always see the page move.

$$\mathrm{EAR} = \frac{\lVert p_2 - p_6 \rVert + \lVert p_3 - p_5 \rVert}{2 \lVert p_1 - p_4 \rVert}$$

Here p1 and p4 are the eye corners, p2 and p3 lie on the upper lid, and p5 and p6 on the lower lid.

## Settings

`settings.yml` sits next to the executable. Times are in milliseconds.

| Key | Default | Meaning |
| --- | --- | --- |
| `camera` | `0` | Webcam index |
| `scroll_down_hold_ms` | `1200` | Hold time for one beep |
| `scroll_up_hold_ms` | `2700` | Hold time for two beeps |
| `pause_hold_ms` | `4500` | Hold time for three beeps |
| `cancel_hold_ms` | `9000` | Holds longer than this do nothing |
| `scroll_notches` | `3` | Mouse-wheel notches per scroll |
| `sound` | `true` | Beep at each step of a hold |
| `preview_width` | `400` | Preview window width in pixels |
| `always_on_top` | `true` | Keep the preview above other windows |
| `eye_close_ratio` | `0.65` | Eyes count as closed below this share of your open-eye value |
| `eye_open_ratio` | `0.80` | Eyes count as open again above this share |

## Building

You need Windows 10 or later, Visual Studio 2022 with the "Desktop development with C++" workload, CMake 3.26 or later and [vcpkg](https://github.com/microsoft/vcpkg).

```powershell
$env:VCPKG_ROOT = "C:\path\to\vcpkg"
cmake --workflow --preset test
cmake --workflow --preset release
```

`test` builds everything and runs the unit tests. `release` creates a portable zip in `build\dist` with the executable, its DLLs, the models and all licenses.

vcpkg installs OpenCV with its contrib modules on the first configure. Building it from source takes a long time, but vcpkg caches the result, so later builds are quick.

## Project layout

| Path | Contents |
| --- | --- |
| `src/core` | Eye measurement, calibration, gestures and settings. No camera or UI; covered by unit tests. |
| `src/app` | Camera loop, face tracking and the preview window |
| `src/platform` | Windows mouse input, sound and file paths |
| `tests` | GoogleTest unit tests |
| `models` | Face detector and landmark model |
| `config` | Default `settings.yml` |

## Limitations

- Windows only for now.
- Tracking needs even light. A bright window behind you or a dark room makes it unreliable.
- Looking far down narrows the eyes and can count as closing them.
- The landmark model has no license of its own and was trained on research-only data, so do not use it commercially. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

The code is released under the [MIT License](LICENSE). The bundled models keep their own terms; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
