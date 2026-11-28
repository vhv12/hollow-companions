%global extension_uuid ghost-desktop@nas
%global extension_dir %{_datadir}/gnome-shell/extensions/%{extension_uuid}

Name:           ghost-desktop
Version:        1.2.0
Release:        1%{?dist}
Summary:        The little Knight from Hollow Knight as a GNOME desktop companion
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

%description
An unofficial personal desktop companion featuring the Knight from Hollow
Knight. It reacts to typing and pointer activity on Fedora Workstation.

%prep
%autosetup

%build
python3 fedora/export_art.py --theme ghost generated
glib-compile-schemas --strict fedora/ghost/schemas
msgfmt --check -o ghost-desktop.mo fedora/ghost/ar.po

%install
install -d %{buildroot}%{extension_dir}/sprites %{buildroot}%{extension_dir}/schemas
install -m 0644 fedora/extension.js %{buildroot}%{extension_dir}/deskExtension.js
install -m 0644 fedora/ghost/extension.js fedora/ghost/arms.js fedora/ghost/activity.js fedora/ghost/metadata.json generated/sprites.js %{buildroot}%{extension_dir}/
install -m 0644 fedora/activity.js %{buildroot}%{extension_dir}/baseActivity.js
install -m 0644 generated/sprites/*.png %{buildroot}%{extension_dir}/sprites/
install -m 0644 fedora/ghost/schemas/* %{buildroot}%{extension_dir}/schemas/
install -Dpm 0644 ghost-desktop.mo %{buildroot}%{extension_dir}/locale/ar/LC_MESSAGES/ghost-desktop.mo
install -Dpm 0755 fedora/miso-desktop %{buildroot}%{_bindir}/ghost-desktop
install -Dpm 0644 generated/ghost-desktop.png %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/ghost-desktop.png
install -Dpm 0755 fedora/ghost/input.py %{buildroot}%{_libexecdir}/ghost-desktop-input
install -Dpm 0644 fedora/ghost/ibus.xml %{buildroot}%{_datadir}/ibus/component/ghost-desktop.xml
desktop-file-install --dir=%{buildroot}%{_datadir}/applications fedora/ghost/ghost-desktop.desktop

%files
%license fedora/ghost/ATTRIBUTION.txt
%doc fedora/ghost/README.txt
%{extension_dir}/
%{_bindir}/ghost-desktop
%{_libexecdir}/ghost-desktop-input
%{_datadir}/ibus/component/ghost-desktop.xml
%{_datadir}/applications/ghost-desktop.desktop
%{_datadir}/icons/hicolor/256x256/apps/ghost-desktop.png

%changelog
* Sat Nov 28 2026 Desktop Companion - 1.2.0-1
- Update the character, compact desk, facing keyboard, and arm movements.

* Fri Nov 27 2026 Ghost Desktop - 1.1.0-1
- Move the Knight with fixed-length arms, redraw the mouse and follow real letter keys.

* Fri Nov 27 2026 Ghost Desktop - 1.0.0-1
- Add the Knight as a standalone companion for GNOME 50.
