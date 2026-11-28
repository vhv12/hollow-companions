%global extension_uuid hornet-desktop@nas
%global extension_dir %{_datadir}/gnome-shell/extensions/%{extension_uuid}

Name:           hornet-desktop
Version:        1.1.1
Release:        1%{?dist}
Summary:        Hornet from Hollow Knight as a GNOME desktop companion
License:        LicenseRef-Miso AND LicenseRef-Hollow-Knight-Character
Source0:        %{name}-%{version}.tar.gz
BuildArch:      noarch

BuildRequires:  desktop-file-utils
BuildRequires:  gettext
BuildRequires:  glib2
BuildRequires:  python3
BuildRequires:  python3-cairo
BuildRequires:  python3-pillow
BuildRequires:  python3-gobject
BuildRequires:  librsvg2
Requires:       gnome-shell >= 50
Requires:       libnotify
Requires:       ibus
Requires:       python3-gobject
Requires:       ibus-libs
Requires:       ghost-desktop >= 1.1.0

%description
An unofficial personal desktop companion featuring Hornet from Hollow
Knight. It reacts to typing and pointer activity on Fedora Workstation.

%prep
%autosetup
%build
python3 fedora/export_art.py --theme hornet generated
glib-compile-schemas --strict fedora/hornet/schemas
msgfmt --check -o hornet-desktop.mo fedora/hornet/ar.po

%install
install -d %{buildroot}%{extension_dir}/sprites %{buildroot}%{extension_dir}/schemas
install -m 0644 fedora/extension.js %{buildroot}%{extension_dir}/deskExtension.js
install -m 0644 fedora/ghost/extension.js %{buildroot}%{extension_dir}/ghostDesk.js
install -m 0644 fedora/hornet/extension.js fedora/ghost/arms.js fedora/ghost/activity.js fedora/hornet/metadata.json generated/sprites.js %{buildroot}%{extension_dir}/
install -m 0644 fedora/activity.js %{buildroot}%{extension_dir}/baseActivity.js
install -m 0644 generated/sprites/*.png %{buildroot}%{extension_dir}/sprites/
install -m 0644 fedora/hornet/schemas/* %{buildroot}%{extension_dir}/schemas/
install -Dpm 0644 hornet-desktop.mo %{buildroot}%{extension_dir}/locale/ar/LC_MESSAGES/hornet-desktop.mo
install -Dpm 0755 fedora/miso-desktop %{buildroot}%{_bindir}/hornet-desktop
install -Dpm 0644 generated/hornet-desktop.png %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/hornet-desktop.png
desktop-file-install --dir=%{buildroot}%{_datadir}/applications fedora/hornet/hornet-desktop.desktop

%files
%license fedora/hornet/ATTRIBUTION.txt
%doc fedora/hornet/README.txt
%{extension_dir}/
%{_bindir}/hornet-desktop
%{_datadir}/applications/hornet-desktop.desktop
%{_datadir}/icons/hicolor/256x256/apps/hornet-desktop.png

%changelog
* Sat Nov 28 2026 Desktop Companion - 1.1.1-1
- Refine the ivory mask, curved horns and eye openings.

* Sat Nov 28 2026 Desktop Companion - 1.1.0-1
- Update the character, compact desk, facing keyboard, and arm movements.

* Sat Nov 28 2026 Hornet Desktop - 1.0.0-1
- Add Hornet and her needle at the keyboard.
