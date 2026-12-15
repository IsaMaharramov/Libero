# Changelog

## 3.0.0 (unreleased)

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
