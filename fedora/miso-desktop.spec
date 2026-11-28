%global extension_uuid miso-desktop@nas
%global extension_dir %{_datadir}/gnome-shell/extensions/%{extension_uuid}

Name:           miso-desktop
Version:        1.1.0
Release:        1%{?dist}
Summary:        Animated desktop cat for GNOME 50
License:        LicenseRef-Miso
Source0:        %{name}-%{version}.tar.gz
BuildArch:      noarch

BuildRequires:  desktop-file-utils
BuildRequires:  gettext
BuildRequires:  glib2
BuildRequires:  python3
BuildRequires:  python3-cairo
BuildRequires:  python3-pillow
Requires:       gnome-shell >= 50
Requires:       libnotify

%description
Miso is an animated desktop companion for Fedora Workstation. It reacts to
session activity and pointer movement and can be repositioned and resized.

%prep
%autosetup

%build
python3 fedora/export_art.py generated
glib-compile-schemas --strict fedora/schemas
msgfmt -o miso-desktop.mo fedora/po/ar.po

%install
install -d %{buildroot}%{extension_dir}/sprites %{buildroot}%{extension_dir}/schemas
install -m 0644 fedora/extension.js fedora/activity.js fedora/metadata.json generated/sprites.js %{buildroot}%{extension_dir}/
install -m 0644 generated/sprites/*.png %{buildroot}%{extension_dir}/sprites/
install -m 0644 fedora/schemas/* %{buildroot}%{extension_dir}/schemas/
install -Dpm 0644 miso-desktop.mo %{buildroot}%{extension_dir}/locale/ar/LC_MESSAGES/miso-desktop.mo
install -Dpm 0755 fedora/miso-desktop %{buildroot}%{_bindir}/miso-desktop
install -Dpm 0644 generated/miso-desktop.png %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/miso-desktop.png
desktop-file-install --dir=%{buildroot}%{_datadir}/applications fedora/miso-desktop.desktop

%files
%doc fedora/README.txt
%{extension_dir}/
%{_bindir}/miso-desktop
%{_datadir}/applications/miso-desktop.desktop
%{_datadir}/icons/hicolor/256x256/apps/miso-desktop.png

%changelog
* Thu Nov 26 2026 Miso Desktop - 1.1.0-1
- Redraw the cat and keyboard with connected paw animations.

* Thu Nov 26 2026 Miso Desktop - 1.0.1-1
- Fix initialization of image content in GNOME Shell.

* Thu Nov 26 2026 Miso Desktop - 1.0.0-1
- Add the Fedora Workstation build for GNOME 50.
