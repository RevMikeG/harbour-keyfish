Name: harbour-keyfish
Version: 0.1.0
Release: 7
Summary: Offline authenticator for Sailfish OS
License: GPLv3+
URL: https://github.com/RevMikeG/harbour-keyfish
Source0: %{name}-%{version}.tar.bz2
BuildRequires: pkgconfig(sailfishapp) pkgconfig(Qt5Core) pkgconfig(Qt5Qml) pkgconfig(Qt5Quick) pkgconfig(Qt5Multimedia) pkgconfig(openssl)
Requires: sailfishsilica-qt5

%description
Beta release of an offline authenticator.

%prep
%setup -q

%build
%qmake5
%make_build

%install
make install INSTALL_ROOT=%{buildroot}
install -Dm644 COPYING %{buildroot}%{_datadir}/harbour-keyfish/COPYING
install -Dm644 vendor/quirc/LICENSE %{buildroot}%{_datadir}/harbour-keyfish/QUIRC-LICENSE

%files
%{_datadir}/harbour-keyfish/COPYING
%{_datadir}/harbour-keyfish/QUIRC-LICENSE
%{_bindir}/harbour-keyfish
%{_datadir}/harbour-keyfish/qml
%{_datadir}/applications/harbour-keyfish.desktop

%{_datadir}/icons/hicolor/86x86/apps/harbour-keyfish.png
%{_datadir}/icons/hicolor/108x108/apps/harbour-keyfish.png
%{_datadir}/icons/hicolor/128x128/apps/harbour-keyfish.png
%{_datadir}/icons/hicolor/172x172/apps/harbour-keyfish.png

%changelog
* Thu Dec 31 2026 Keyfish contributors - 0.1.0-7
- Bundle QR decoding and support changing the vault password.

* Mon Dec 28 2026 Keyfish contributors - 0.1.0-3
- Prepare beta packaging and standard Downloads paths.

