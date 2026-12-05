%define ovpn_major %(grep -oP 'define\\(\\[PRODUCT_VERSION_MAJOR\\],\\s*\\[\\K[^\\]]+' %{_sourcedir}/version.m4 2>/dev/null || echo 2)
%define ovpn_minor %(grep -oP 'define\\(\\[PRODUCT_VERSION_MINOR\\],\\s*\\[\\K[^\\]]+' %{_sourcedir}/version.m4 2>/dev/null || echo 8)


Name:           openvpn-pihc
Version:        %{ovpn_major}.%{ovpn_minor}
Release:        0
Summary:        OpenVPN with Protocol Independent Header Compression (PIhC)
License:        GPL-2.0-only
URL:            https://github.com/carlos62/openvpn-pihc
Source0:        %{name}-%{version}.obscpio



BuildRequires:  autoconf
BuildRequires:  automake
BuildRequires:  libtool
BuildRequires:  pkgconfig
BuildRequires:  pkgconfig(libssl)
BuildRequires:  pkgconfig(libcrypto)
BuildRequires:  pkgconfig(lzo2)
BuildRequires:  pkgconfig(liblz4)
BuildRequires:  pkgconfig(libcap-ng)
BuildRequires:  pkgconfig(libnl-3.0)
BuildRequires:  pkgconfig(libnl-genl-3.0)
BuildRequires:  python3-docutils

%description
OpenVPN-PIhC is an open source VPN daemon with Protocol Independent Header Compression (PIhC) in TCP userspace mode.

%prep
%setup -c -T
cp -a %{_sourcedir}/* .

%build
autoreconf -i -v -f
%configure 
%make_build

%install
%make_install
mv %{buildroot}%{_mandir}/man8/openvpn.8 %{buildroot}%{_mandir}/man8/openvpn-pihc.8
mv %{buildroot}%{_mandir}/man5/openvpn-examples.5 %{buildroot}%{_mandir}/man5/openvpn-pihc-examples.5

%files
%{_sbindir}/openvpn-pihc
%{_mandir}/man5/openvpn-pihc-examples.5*
%{_mandir}/man8/openvpn-pihc.8*
%doc README COPYING







