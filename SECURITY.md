# Security

## Reporting a problem

Please report a security problem privately, with **Report a vulnerability** on the [Security tab](https://github.com/IsaMaharramov/Libero/security), and not in a public issue, so that it can be fixed before others learn of it. Fixes go into the next release; older releases are not updated.

## What the app can reach

LiberoScroller sees through the camera and acts as the user's mouse, so these are the parts worth a close look:

- **The camera.** Frames stay in memory while the app looks for a face in them. Nothing is recorded, and the app makes no network connections.
- **Input to other apps.** The app scrolls with the mouse wheel or the Page Up and Page Down keys: with `SendInput` on Windows, a virtual input device made through `/dev/uinput` on Linux and CoreGraphics events on macOS, where it needs Accessibility access.
- **Files.** It reads and rewrites its own `settings.yml`. With `start_at_login` it adds itself to the apps that start at sign-in: the `Run` key under `HKEY_CURRENT_USER` on Windows, `~/.config/autostart` on Linux and `~/Library/LaunchAgents` on macOS.

Each download has a SHA-256 checksum in the release notes and, from 3.7.0 on, a signed build attestation, as [the README](README.md#continuous-integration) describes, so a copy from somewhere else can be checked against the release.
