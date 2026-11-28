%global extension_uuid ghost-desktop@nas
%global extension_dir %{_datadir}/gnome-shell/extensions/%{extension_uuid}

Name:           hollow-companions
Version:        2.0.0
Release:        1%{?dist}
Summary:        Ghost and Hornet as switchable GNOME desktop companions
License:        MIT AND LicenseRef-Hollow-Knight-Character
Source0:        %{name}-%{version}.tar.gz
BuildArch:      noarch
Obsoletes:      ghost-desktop < 2.0.0
Obsoletes:      hornet-desktop < 2.0.0
Provides:       ghost-desktop = %{version}-%{release}
Provides:       hornet-desktop = %{version}-%{release}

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
An unofficial personal desktop companion featuring the Knight and Hornet from Hollow
Knight. It reacts to typing and pointer activity on Fedora Workstation.

%prep
%autosetup

%build
python3 fedora/export_art.py --theme companions generated
glib-compile-schemas --strict fedora/ghost/schemas
msgfmt --check -o hollow-companions.mo fedora/ghost/ar.po

%install
install -d %{buildroot}%{extension_dir}/sprites %{buildroot}%{extension_dir}/schemas
install -m 0644 fedora/extension.js %{buildroot}%{extension_dir}/deskExtension.js
install -m 0644 fedora/companions/extension.js fedora/ghost/arms.js fedora/ghost/activity.js fedora/companions/metadata.json generated/sprites.js %{buildroot}%{extension_dir}/
install -m 0644 fedora/ghost/extension.js %{buildroot}%{extension_dir}/ghostDesk.js
install -m 0644 fedora/activity.js %{buildroot}%{extension_dir}/baseActivity.js
install -m 0644 generated/sprites/*.png %{buildroot}%{extension_dir}/sprites/
install -m 0644 fedora/ghost/schemas/* %{buildroot}%{extension_dir}/schemas/
install -Dpm 0644 hollow-companions.mo %{buildroot}%{extension_dir}/locale/ar/LC_MESSAGES/hollow-companions.mo
install -Dpm 0755 fedora/miso-desktop %{buildroot}%{_bindir}/hollow-companions
install -Dpm 0644 generated/companions-desktop.png %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/hollow-companions.png
install -Dpm 0755 fedora/ghost/input.py %{buildroot}%{_libexecdir}/ghost-desktop-input
install -Dpm 0644 fedora/companions/ibus.xml %{buildroot}%{_datadir}/ibus/component/ghost-desktop.xml
desktop-file-install --dir=%{buildroot}%{_datadir}/applications fedora/companions/hollow-companions.desktop

%files
%license LICENSE fedora/companions/ATTRIBUTION.txt
%doc fedora/companions/README.txt
%{extension_dir}/
%{_bindir}/hollow-companions
%{_libexecdir}/ghost-desktop-input
%{_datadir}/ibus/component/ghost-desktop.xml
%{_datadir}/applications/hollow-companions.desktop
%{_datadir}/icons/hicolor/256x256/apps/hollow-companions.png

%changelog
* Sat Nov 28 2026 Desktop Companion - 2.0.0-1
- Combine both characters in one application and persist the selected companion.
