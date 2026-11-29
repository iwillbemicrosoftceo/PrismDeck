# PrismDeck

**PrismDeck** is a custom Minecraft launcher built as a **fork** of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) (which is a fork of MultiMC), and is **not** endorsed by Prism Launcher or MultiMC.

## What PrismDeck Adds

- **Steam Library Integration**: Add or remove any Minecraft instance directly to Steam (`shortcuts.vdf`) with its icon, `--launch` & `--show-console` arguments (so the Java console pops up when launched from Steam), and a Heroic-style **Restart Steam** prompt.
- **Automatic Controller / Big Picture Mode**: Powered by SDL2 (`SDL_GameController`), automatically switches between a console-style Big Picture UI and Desktop Mode based on controller vs. keyboard/mouse input.
- **Cross-Controller Support & Onboarding**: Native SVG button prompts for **Xbox**, **PlayStation**, **Nintendo**, and **Steam Deck**, plus an automatic onboarding dialog for third-party controllers.
- **Controller-Friendly Popups & On-Screen Keyboard**: Spacious popup layouts, sidebar-to-content navigation, an integrated **On-Screen Keyboard** for text fields, and **Hold-to-Quit / Hold-to-Close** (`B` / `○` hold) to prevent accidental closes.
- **Modern UI Themes**: Built-in **Modern System** (adapts to your system palette such as Catppuccin Mocha / Breeze), **Modern Dark**, and **Modern Light** themes with rounded instance highlights and SVG dropdown/spinbox controls.
- **Faster Microsoft Authentication**: Skips redundant auth/profile steps when cached tokens are still valid.

## Building (Linux)

```bash
sudo apt install -y cmake ninja-build g++ extra-cmake-modules \
  qt6-base-dev qt6-5compat-dev qt6-networkauth-dev qt6-svg-dev \
  zlib1g-dev libquazip1-qt6-dev libtomlplusplus-dev \
  cmark libcmark-dev scdoc gamemode-dev libqrencode-dev libarchive-dev libsdl2-dev

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

## License

Licensed under the **GPL-3.0-only** license. See [LICENSE](LICENSE) and [COPYING.md](COPYING.md) for details.
