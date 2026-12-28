Name: harbour-keyfish
Version: 0.1.0
Release: 2
Summary: Offline authenticator for Sailfish OS
License: GPL-3.0-or-later
Source0: %{name}-%{version}.tar.bz2
BuildRequires: pkgconfig(sailfishapp) pkgconfig(Qt5Core) pkgconfig(Qt5Qml) pkgconfig(Qt5Quick) pkgconfig(openssl)
Requires: sailfishsilica-qt5
Requires: qr-filter-qml-plugin

%description
Beta release of an offline authenticator.

%prep
%setup -q

%build
%qmake5
%make_build

%install
make install INSTALL_ROOT=%{buildroot}

%files
%license COPYING
%{_bindir}/harbour-keyfish
%{_datadir}/harbour-keyfish/qml
%{_datadir}/applications/harbour-keyfish.desktop

%{_datadir}/icons/hicolor/86x86/apps/harbour-keyfish.png
%{_datadir}/icons/hicolor/108x108/apps/harbour-keyfish.png
%{_datadir}/icons/hicolor/128x128/apps/harbour-keyfish.png
%{_datadir}/icons/hicolor/172x172/apps/harbour-keyfish.png
