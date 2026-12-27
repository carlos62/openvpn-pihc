Protocol options
----------------
Options in this section affect features available in the OpenVPN wire
protocol.  Many of these options also define the encryption options
of the data channel in the OpenVPN wire protocol.  These options must be
configured in a compatible way between both the local and remote side.

--allow-compression mode
  As described in the ``--compress`` option, compression is a potentially
  dangerous option.  This option allows controlling the behaviour of
  OpenVPN when compression is used and allowed.

  The ``mode`` argument can be one of the following values:

  :code:`asym`
      OpenVPN will only *decompress incoming packets* but *not compress
      outgoing packets*.  This also allows migrating to disable compression
      when changing both server and client configurations to remove
      compression at the same time is not a feasible option.

  :code:`no`  (default)
      OpenVPN will refuse any compression.  If data-channel offloading
      is enabled, OpenVPN will additionally also refuse compression
      framing (stub).

  :code:`yes`
      **DEPRECATED** This option is an alias for :code:`asym`. Previously
      it did enable compression for outgoing packets, but OpenVPN never
      compresses packets on send now.

--auth alg
  Authenticate data channel packets and (if enabled) ``tls-auth`` control
  channel packets with HMAC using message digest algorithm ``alg``. (The
  default is ``SHA1`` ). HMAC is a commonly used message authentication
  algorithm (MAC) that uses a data string, a secure hash algorithm and a
  key to produce a digital signature.

  The OpenVPN data channel protocol uses encrypt-then-mac (i.e. first
  encrypt a packet then HMAC the resulting ciphertext), which prevents
  padding oracle attacks.

  If an AEAD cipher mode (e.g. GCM) is chosen then the specified ``--auth``
  algorithm is ignored for the data channel and the authentication method
  of the AEAD cipher is used instead. Note that ``alg`` still specifies
  the digest used for ``tls-auth``.

  The HMAC key is dynamically generated and shared between peers via the
  TLS control channel. If OpenVPN receives a packet with a bad HMAC it
  will drop the packet. HMAC usually adds 16 or 20 bytes per packet. Set
  ``alg=none`` to disable authentication.

  For more information on HMAC see
  https://tools.ietf.org/html/rfc2104

--cipher alg
  This option should not be used any longer in TLS mode and still
  exists for two reasons:

  * compatibility with old configurations still carrying it
    around;

  * allow users connecting to OpenVPN peers older than 2.6.0
    to have ``--cipher`` configured the same way as the remote
    counterpart. This can avoid MTU/frame size warnings.

  Before 2.4.0, this option was used to select the cipher to be
  configured on the data channel, however, later versions usually
  ignored this directive in favour of a negotiated cipher.
  Starting with 2.6.0, this option is always ignored in TLS mode
  when it comes to configuring the cipher.

  If you wish to specify the cipher to use on the data channel,
  please see ``--data-ciphers`` (for regular negotiation) and
  ``--data-ciphers-fallback`` (for a fallback option when the
  negotiation cannot take place because the other peer is old or
  has negotiation disabled).

  To see ciphers that are available with OpenVPN, use the
  ``--show-ciphers`` option.

  Set ``alg`` to :code:`none` to disable encryption.

--compress algorithm
  Enable a compression algorithm for the VPN tunnel. In legacy OpenVPN
  releases, general-purpose stream compression was deprecated and eventually
  disabled for outgoing traffic because conventional compressors (such as LZO
  and LZ4) were susceptible to packet-length side-channel attacks, notably
  *VORACLE* on VPNs as well as *CRIME* and *BREACH* on TLS.

  ``OpenVPN-PIhC++`` re-introduces safe, high-efficiency packet compression by
  linking dynamically against ``libAiOC.so.0`` and providing two stateful,
  side-channel-hardened algorithms in TCP userspace mode alongside the legacy
  compatibility stubs:

  The ``algorithm`` parameter may be :code:`pihc++` *(default on TCP)*,
  :code:`pihc`, :code:`lzo`, :code:`lz4`, :code:`lz4-v2`, :code:`stub`,
  :code:`stub-v2`, :code:`migrate`, or empty.

  :code:`pihc++` *(Default on TCP)*
      Three-stage real-time packet compression (**PIhC -> UTFC -> LIC**) via
      ``libAiOC``:

      1. **PIhC (Protocol-Independent Header Compression):** Eliminates ~75% of
         Ethernet, IPv4/IPv6, and TCP header overhead via a 64-entry byte-level
         flow consensus table without protocol-specific parsers.
      2. **UTFC (UTF Pre-Compression & Normalization):** Detects and normalizes
         multi-byte UTF-8, UTF-16BE, and UTF-16LE character streams into dense
         single-byte sequences while isolating non-UTF framing.
      3. **LIC (Language Interdependent Compression):** Compresses compressible
         payloads (>= 256 bytes) using an ACK-synced 2nd/3rd-order adaptive
         Markov model with recursive SuperPack run-length encoding and
         ``Xoshiro128++`` anti-leak tail padding. High-entropy payloads (TLS,
         QUIC, SSH, video) and small packets (< 256 bytes, such as VoIP frames)
         are automatically routed through a 1-byte :code:`0x7F` pass-through.

  :code:`pihc`
      Protocol-Independent Header Compression only (Stage 1 of ``libAiOC``),
      compressing solely L2/L3/L4 protocol headers while leaving all
      application payloads untouched.

  :code:`lz4-v2` and :code:`stub-v2`
      Legacy framing variants that avoid adding an extra framing byte when a
      packet cannot be compressed. In particular, :code:`stub-v2` indicates IP
      version 5 in a ``tun`` setup and is used to negotiate uncompressed
      operation (see :code:`migrate` below).

  :code:`stub` or empty
      Turns off actual compression while keeping legacy framing enabled so a
      different setting can be pushed later. Also disables announcing
      ``lzo`` and ``lz4`` support via *IV_* peer-info variables. Not
      compatible with the legacy ``--comp-lzo no`` option.

  :code:`migrate`
      Legacy migration mode that disables compression for modern clients while
      pushing ``compress stub-v2`` (or ``comp-lzo no``) to legacy clients that
      still advertise ``comp-lzo`` via OCC.

  **Peer Negotiation & Upstream Compatibility**

  During the TLS handshake, ``OpenVPN-PIhC++`` advertises ``IV_PIHCPP=1`` and
  ``IV_PIHC=1``. When connecting to a legacy ``openvpn-pihc`` peer, it
  automatically negotiates :code:`pihc`. When connecting to an unmodified
  upstream OpenVPN peer that advertises neither capability, it automatically
  falls back to uncompressed operation (:code:`stub-v2`).

  **Security Considerations & Side-Channel Hardening**

  Historically, combining compression with encryption was hazardous because
  stream compressors like LZ77, DEFLATE, LZO, and LZ4 updated their internal
  dictionaries *within* a single packet. Whenever an attacker could inject
  chosen plaintext alongside a secret (such as a session cookie or token), a
  matching guess shrank that very packet immediately, creating a single-packet
  compression oracle (*CRIME* / *BREACH* / *VORACLE*). Furthermore, compressing
  small variable-bitrate voice packets leaked acoustic phoneme lengths.

  ``OpenVPN-PIhC++`` eliminates these classical length-leak vectors through
  five architectural safeguards built into ``libAiOC``:

  1. **Zero Intra-Packet Adaptation (CRIME / BREACH / VORACLE Mitigation):**
     Both PIhC and LIC encode each packet against a *frozen* state snapshot.
     State tables are updated strictly *after* transmission and acknowledgment,
     so injecting chosen plaintext into a packet causes zero dynamic
     intra-packet length reduction.
  2. **Small-Frame & VoIP Protection (< 256 Bytes Bypass):**
     All payloads smaller than 256 bytes bypass UTFC and LIC completely via
     the :code:`0x7F` fast-path, ensuring that VoIP audio frames and short
     interactive commands undergo no content-dependent length changes.
  3. **Multi-Stage Historical Dependency:**
     Compressed frame sizes depend on the cumulative session history across
     PIhC's 64-entry header consensus table, UTFC's codepage state, and LIC's
     102 KB Markov model—rendering offline single-packet length dictionaries
     infeasible.
  4. **Stochastic Anti-Leak Tail Padding (``Xoshiro128++``):**
     LIC appends 0 to 2 pseudo-random bytes after the end-of-buffer marker to
     align length parity (eliminating odd/even leaks) and inject stochastic
     jitter into observed ciphertext sizes.
  5. **Header-Only Option (:code:`pihc`):**
     For environments requiring strict payload size invariance on packets
     >= 256 bytes, :code:`--compress pihc` restricts compression exclusively
     to protocol headers.  
  6. **Censorship & Deep Packet Inspection (DPI) Evasion (Double-Header Masking):**
     In restrictive jurisdictions, automated censorship and DPI firewalls
     frequently identify and block conventional VPN tunnels by analyzing
     packet-length distributions. Encapsulating IP/TCP traffic inside an
     outer tunnel adds a second set of protocol headers (+40 to +80 bytes),
     shifting characteristic packet sizes—most notably empty TCP ACKs and
     handshake frames—into an unmistakable "double-header" length signature.
     By stripping ~75% of the inner header overhead via PIhC (often down to
     2–6 bytes), ``OpenVPN-PIhC++`` eliminates this double-header length
     anomaly and blends tunnel frame sizes back toward standard single-header
     TCP/TLS traffic profiles.

  

  **Empirical Live Performance Measurements**

  * **Mixed VPN Interface (``tap0``, 1,497,044 packets / 1.47 GB, 0 errors):**
    PIhC reduced protocol headers by **75.79%** (download) and **74.48%**
    (upload); LIC reduced compressible payloads by **60.75%** (-621.2 B/pkt),
    achieving **+27.82%** net uplink savings and **+4.65%** net downlink
    savings across traffic consisting of ~95% encrypted TLS/QUIC streams.
  * **Live Production Route 1 (Interactive & Mixed Tunnel Traffic):**
    Uplink compressed from 29,383 bytes to 12,885 bytes (**-56.1%**);
    downlink compressed from 425,255 bytes to 193,602 bytes (**-54.5%**).
  * **Live Production Route 2 (Heavy Traffic + YouTube HD Video Stream):**
    Uplink compressed from 9,998,435 bytes to 6,662,501 bytes (**-33.4%**,
    3.33 MB saved); downlink compressed from 65,801,143 bytes to 62,513,702
    bytes (**-5.0%**, 3.29 MB saved) with zero CPU bottleneck on encrypted
    video chunks.

    

--comp-noadapt
  **DEPRECATED** This option does not have any effect anymore since current
  versions of OpenVPN never compress outgoing packets.

--key-direction
  Alternative way of specifying the optional direction parameter for the
  ``--tls-auth`` option. Useful when using inline files
  (See section on inline files).

--data-ciphers cipher-list
  Restrict the allowed ciphers to be negotiated to the ciphers in
  ``cipher-list``. ``cipher-list`` is a colon-separated list of ciphers,
  and defaults to :code:`AES-256-GCM:AES-128-GCM:CHACHA20-POLY1305` when
  Chacha20-Poly1305 is available and otherwise :code:`AES-256-GCM:AES-128-GCM`.

  For servers, the first cipher from ``cipher-list`` that is also
  supported by the client will be pushed to clients that support cipher
  negotiation.

  For more details see the chapter on `Data channel cipher negotiation`_.
  *Especially* if you need to support clients with OpenVPN versions older
  than 2.4!

  Starting with OpenVPN 2.6 a cipher can be prefixed with a :code:`?` to mark
  it as optional. This allows including ciphers in the list that may not be
  available on all platforms.
  E.g. :code:`AES-256-GCM:AES-128-GCM:?CHACHA20-POLY1305` would only enable
  Chacha20-Poly1305 if the underlying SSL library (and its configuration)
  supports it.

  Starting with OpenVPN 2.7 the special keyword :code:`DEFAULT` can be used
  in the string and is replaced by the default ciphers.  This can be used to
  add an additional allowed cipher to the allowed ciphers, e.g.
  :code:`DEFAULT:AES-192-CBC` to use the default ciphers but also allow
  :code:`AES-192-CBC`.

  Cipher negotiation is enabled in client-server mode only. I.e. if
  ``--mode`` is set to ``server`` (server-side, implied by setting
  ``--server`` ), or if ``--pull`` is specified (client-side, implied by
  setting ``--client``).

  If no common cipher is found during cipher negotiation, the connection
  is terminated. To support old clients/old servers that do not provide any
  cipher negotiation support see ``--data-ciphers-fallback``.

  If ``--compat-mode`` is set to a version older than 2.5.0 the cipher
  specified by ``--cipher`` will be appended to ``--data-ciphers`` if
  not already present.

  This list is restricted to be 127 chars long after conversion to OpenVPN
  ciphers.

  This option was called ``--ncp-ciphers`` in OpenVPN 2.4 but has been renamed
  to ``--data-ciphers`` in OpenVPN 2.5 to more accurately reflect its meaning.

--data-ciphers-fallback alg
  Configure a cipher that is used to fall back to if we could not determine
  which cipher the peer is willing to use.

  This option should only be needed to
  connect to peers that are running OpenVPN 2.3 or older versions, and
  have been configured with ``--enable-small``
  (typically used on routers or other embedded devices).

--tran-window n
  Transition window -- our old key can live this many seconds after a new
  a key renegotiation begins (default :code:`3600` seconds). This feature
  allows for a graceful transition from old to new key, and removes the key
  renegotiation sequence from the critical path of tunnel data forwarding.

--force-tls-key-material-export
  This option is only available in --mode server and forces to use
  Keying Material Exporters (RFC 5705) for clients. This can be used to
  simulate an environment where the cryptographic library does not support
  the older method to generate data channel keys anymore. This option is
  intended to be a test option and might be removed in a future OpenVPN
  version without notice.
