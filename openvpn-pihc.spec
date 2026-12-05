Name:           openvpn-pihc
Version:        2.8.0
Release:        0
Summary:        OpenVPN with Protocol Independent Header Compression (PIhC)
License:        GPL-2.0-only
URL:            https://github.com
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
BuildRequires:  cpio

%description
OpenVPN-PIhC is an open source VPN daemon with Protocol Independent Header Compression (PIhC) in TCP userspace mode.

%prep
%autosetup -n %{name}-%{version}


%build
autoreconf -i -v -f
%configure --disable-dco
%make_build

%install
%make_install

%files
%{_sbindir}/openvpn-pihc
%{_mandir}/man5/openvpn-examples.5*
%{_mandir}/man8/openvpn.8*
%doc README COPYING
