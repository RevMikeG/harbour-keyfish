Name: harbour-keyfish
Version: 0.0.1
Release: 2
Summary: Offline authenticator for Sailfish OS
License: GPL-3.0-or-later
Source0: %{name}-%{version}.tar.bz2
BuildRequires: pkgconfig(sailfishapp) pkgconfig(Qt5Core) pkgconfig(Qt5Qml) pkgconfig(Qt5Quick) pkgconfig(openssl)
Requires: sailfishsilica-qt5

%description
Development preview of an offline authenticator.

%prep
%setup -q

%build
%qmake5
%make_build

%install
make install INSTALL_ROOT=%{buildroot}

%files
%{_bindir}/harbour-keyfish
%{_datadir}/harbour-keyfish/qml
%{_datadir}/applications/harbour-keyfish.desktop
