# Hollow Companions

Put Ghost or Hornet on your desktop. They have a tiny keyboard and mouse of their own, and use them while you use yours.

[**Download for Fedora 44 (.rpm)**](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/hollow-companions-2.0.0-1.fc44.noarch.rpm) · [**Download .deb (GNOME 50)**](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/hollow-companions_2.0.0-1_all.deb) · [**Download for Windows x64 (.zip)**](https://github.com/vhv12/hollow-companions/releases/download/v2.0.0/Hollow-Companions-Windows-x64-2.0.0.zip)

## Preview

![Ghost and Hornet typing on their keyboards and reaching for their mice](docs/desktop-preview.gif)

## Install

**Fedora Workstation 44 (GNOME 50).** Open a terminal in the folder where you saved the RPM and run:

```sh
sudo dnf install ./hollow-companions-2.0.0-1.fc44.noarch.rpm
```

Sign out and back in, then open **Hollow Companions** from Applications. The RPM replaces the old standalone Ghost Desktop and Hornet Desktop packages.

**Debian or Ubuntu with GNOME Shell 50.** From the folder containing the download, run:

```sh
sudo apt install ./hollow-companions_2.0.0-1_all.deb
```

Sign out and back in, then open **Hollow Companions** from Applications.

**Windows x64.** Unzip the download and double-click `HollowCompanions.exe`. It runs on Windows 10 (1703 or later) and Windows 11.

## On the desktop

Drag your companion to move it. Right-click and open **Character** to switch between Ghost and Hornet. The app remembers your pick.

Use **Match keys inside apps** on Fedora to select English or Arabic. On Windows, **Keyboard preview** follows your active window by default. You can also pick a layout yourself.

## Build from source

Build from the repo root on Fedora. Both builds need Python, Pycairo, Pillow, PyGObject, and librsvg.

- **Fedora RPM.** Install the RPM build tools, gettext, GLib tools, and desktop-file-utils. Run `./build-fedora.sh companions`.
- **Debian package.** With the artwork dependencies above, install `dpkg-deb`, `glib-compile-schemas`, and `msgfmt`, then run `./build-deb.sh`.
- **Windows ZIP.** Install an x86-64 MinGW-w64 toolchain with `gcc`, `g++`, and `windres`, plus Fontconfig, Noto Sans, and Noto Sans Arabic. Run `python3 build_windows.py companions`. Set `MINGW_PREFIX` if your toolchain uses a different command prefix.

## Credits

HK Digital Source releases the code and docs under the [MIT License](LICENSE). The character artwork is outside that license. Hollow Knight, the Knight, and Hornet belong to Team Cherry. [Artwork credits](fedora/companions/ATTRIBUTION.txt)
