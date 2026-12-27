Name:           openvpn-pihc++
Version:        0.0.0
Release:        0
Summary:        OpenVPN with Protocol Independent Header Compression++ (PIhC + UTFC + LIC)
License:        GPL-2.0-only
URL:            https://github.com/carlos62/openvpn-pihc

BuildRequires:  autoconf
BuildRequires:  automake
BuildRequires:  libtool
BuildRequires:  pkgconfig
BuildRequires:  pkgconfig(libssl)
BuildRequires:  pkgconfig(libcrypto)
BuildRequires:  pkgconfig(lzo2)
BuildRequires:  pkgconfig(liblz4)
BuildRequires:  pkgconfig(libcap-ng)
BuildRequires:  pam-devel
BuildRequires:  pkgconfig(libnl-3.0)
BuildRequires:  pkgconfig(libnl-genl-3.0)
BuildRequires:  python3-docutils
BuildRequires:  libAiOC-devel
Requires:       libAiOC0

%description
OpenVPN-PIhC++ is an open source VPN daemon with three-stage real-time packet
compression (PIhC + UTFC + LIC via libAiOC) in TCP userspace mode.

%prep
%setup -c -T
cp -a %{_sourcedir}/. .
touch .gitignore .gitattributes .git-blame-ignore-revs .clang-format .mailmap .pre-commit-config.yaml tests/.gitignore

%build
autoreconf -i -v -f
%configure
%make_build

%install
%make_install
mv %{buildroot}%{_mandir}/man8/openvpn.8 %{buildroot}%{_mandir}/man8/openvpn-pihc++.8
mv %{buildroot}%{_mandir}/man5/openvpn-examples.5 %{buildroot}%{_mandir}/man5/openvpn-pihc++-examples.5
rm -rf %{buildroot}%{_includedir}
rm -rf %{buildroot}%{_libdir}/openvpn
rm -rf %{buildroot}%{_libexecdir}/openvpn-pihc++
rm -rf %{buildroot}%{_datadir}/doc/openvpn
rm -rf %{buildroot}%{_datadir}/doc/openvpn-pihc++

%files
%{_sbindir}/openvpn-pihc++
%{_mandir}/man5/openvpn-pihc++-examples.5*
%{_mandir}/man8/openvpn-pihc++.8*
%doc README COPYING
