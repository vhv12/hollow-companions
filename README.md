# Hollow Companions

An unofficial desktop companion for Fedora Workstation and Windows. Choose Ghost or Hornet from the right-click menu. The app remembers your choice and reacts to keyboard and mouse input.

## Download

[![Download for Fedora 44](https://img.shields.io/badge/Download%20for%20Fedora%2044-RPM-294172?style=for-the-badge&logo=fedora&logoColor=white)](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/hollow-companions-2.0.0-1.fc44.noarch.rpm)
[![Download for Windows x64](https://img.shields.io/badge/Download%20for%20Windows%20x64-ZIP-0969da?style=for-the-badge)](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/Hollow-Companions-Windows-x64-2.0.0.zip)

[**Fedora 44 (.rpm)**](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/hollow-companions-2.0.0-1.fc44.noarch.rpm) · [**Windows x64 (.zip)**](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/Hollow-Companions-Windows-x64-2.0.0.zip) · [All releases](https://github.com/vhv12/hollow-companions/releases)

## Preview

![Ghost and Hornet reacting to typed keys on the GNOME desktop](docs/desktop-preview.png)

Ghost and Hornet each type along with you on a miniature keyboard. Choose either character from the app’s right-click menu. Both poses above were captured in Hollow Companions on Fedora.

## Install

### Fedora Workstation 44

Install the downloaded RPM from your downloads folder:

```sh
sudo dnf install ./hollow-companions-2.0.0-1.fc44.noarch.rpm
```

Sign out of GNOME and sign back in, then open **Hollow Companions** from Applications. This package replaces the standalone Ghost Desktop and Hornet Desktop packages.

### Windows x64

Extract the downloaded ZIP and run **HollowCompanions.exe**. The build targets 64-bit Windows 10 (version 1703 or later) and Windows 11.

## Controls

Right-click the companion and open **Character** to choose Ghost or Hornet. Drag the companion to move it. The menu also controls size, head tilt while typing, and keyboard and mouse reactions.

On Fedora, use **Match keys inside apps** to select the companion's English or Arabic input source. On Windows, **Keyboard preview** can follow the active window or use a layout you select.

## Build from source

Run the commands from the repository root on Fedora. Both builds use Python with Pycairo, Pillow, PyGObject, and librsvg.

- **Fedora RPM** — Install the RPM build tools, gettext, GLib tools, and desktop-file-utils. Run `./build-fedora.sh companions`.
- **Windows ZIP** — Use an x86-64 MinGW-w64 toolchain with `gcc`, `g++`, and `windres`. Install Fontconfig and the Noto Sans and Noto Sans Arabic fonts. Run `python3 build_windows.py companions`. Set `MINGW_PREFIX` to use a toolchain with a different command prefix.

## License and credits

The source code and documentation are available under the [MIT License](LICENSE). The license excludes the character artwork and third-party character rights. Hollow Knight, the Knight, and Hornet belong to Team Cherry. The character illustrations were made for this unofficial fan project. See [artwork attribution](fedora/companions/ATTRIBUTION.txt).
