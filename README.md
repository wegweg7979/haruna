<!--
SPDX-FileCopyrightText: 2020 George Florea Bănuș <georgefb899@gmail.com>

SPDX-License-Identifier: CC-BY-4.0
-->

### [Read before reporting a bug or requesting a feature](./bugs_and_feature_requests.md)

----

#### Donate: [GitHub Sponsors](https://github.com/sponsors/g-fb) | [Liberapay](https://liberapay.com/gfb/) | [PayPal](https://paypal.me/georgefloreabanus)

# Haruna

Haruna is an open source media player built with Qt/QML and libmpv.

![Haruna main window](./data/screenshots/haruna-dark.png)
For more screnshots go to [Haruna's website](https://haruna.kde.org)

![Haruna in the huru house style](./docs/screenshot.png)

## Theme

Haruna follows the live Omarchy theme like the other huru apps: the palette
from `~/.local/state/omarchy/current/theme/colors.toml` (mapped onto Qt Quick,
Kirigami and the window palettes), the shell font from
`~/.config/omarchy/shell.toml` (monospace fallback) and Hyprland's window
rounding. The header wordmark uses the HuruPixel font when it is installed.
Theme switches apply while the window is open; without Omarchy a dark palette is
used. Overrides for development: `HARUNA_THEME_DIR`, `HARUNA_SHELL_TOML`. The
*Color scheme* setting defaults to "Omarchy"; a KDE colour scheme can still be
chosen and takes over the palette. `haruna --shot FILE` renders the window to an
image and exits.

# Install

<a href='https://flathub.org/en/apps/org.kde.haruna'><img width='190px' alt='Download on Flathub' src='https://flathub.org/assets/badges/flathub-badge-en.png'/></a>

```
flatpak install flathub org.kde.haruna
flatpak run org.kde.haruna
```

[Flatpak setup guide](https://flatpak.org/setup/)

# Features

these are just some features that set Haruna apart from others players

- video preview on seek/progress bar

- play online videos, through youtube-dl

- toggle playlist with mouse-over, playlist overlays the video

- auto skip chapter containing certain words

- configurable shortcuts and mouse buttons

- quick jump to next chapter by middle click on progress bar

- custom mpv commands, can be run at start up or on keyboard shortcut

# Dependencies
Dependencies will be printed by `cmake` when building.

# Build

```bash
git clone https://invent.kde.org/multimedia/haruna.git
cd haruna
cmake -B build -G Ninja
cmake --build build
cmake --install build
```
