# TajOS Native TLS Lab — experimental, not a public release

This build integrates the supplied upstream BearSSL 0.6 library (MIT license)
into the freestanding 32-bit TajOS kernel and retains the upstream Hubbub HTML
tokenizer from NetSurf. It is not a complete NetSurf port. No host browser,
server or helper is needed for the native mode. The boot image remains a
1.44 MB floppy image. The separate optional host mode is unchanged.

## Try it

Keep the previous working ISO. Boot the new ISO in VirtualBox with 128 MB RAM,
legacy BIOS, VBoxVGA, PS/2 mouse, NAT and Intel PRO/1000 MT Desktop. In System >
Motherboard enable Hardware Clock in UTC Time if available, and ensure the
host clock is correct. The guest must expose CPUID RDRAND; if it does not,
HTTPS refuses to start. Do not use fake entropy or disable validation. QEMU
launcher requests `-cpu max` and UTC RTC, but actual CPU feature exposure and
VM boot remain unverified. Test `taj://demo`, `http://info.cern.ch/`, then
`https://example.com/`. Use no logins or personal information.

## Scope

The profile uses TLS 1.2 ECDHE with AES-GCM or ChaCha20-Poly1305, BearSSL X.509
minimal validation, DNS hostname matching, validity checking, and a 2048-bit
minimum RSA public key length. Forty-five selected public root certificates
from the build host's system CA store are included in port/roots, with a
reproducible public-key conversion script. The store is limited and static;
revocation checking, automatic trust store updates and TLS 1.3 are absent.
RDRAND is the only guest entropy source; no fallback to timer values. The
UTC hardware clock is required; the OS has no authenticated time service.
Guest TCP is a small single-connection implementation, not a general-purpose
network stack. Requests and responses are bounded; a missing TLS close_notify,
unsupported cipher or certificate, server timing, or oversized content may
cause failures. Only HTTPS port 443 with a DNS hostname is accepted. No
HTTPS-to-HTTP redirect downgrade or mixed HTTP images on HTTPS pages.
Do not use this experimental kernel/browser for sensitive data or as a
production security boundary. BearSSL 0.6 is an older library version and
has not undergone a security audit in this integration.

## Validation

- Freestanding i386 build, link and floppy/ISO structure checks.
- Host ASan/UBSan GUI and TCP receive-buffer regression tests.
- Host local TCP/TLS handshake using the same TLS profile and a generated
  fixture CA: valid cert succeeded; wrong hostname, untrusted CA and expired
  certificate rejected. The fixture root is not in the guest trust store.
- No guest VM boot, native TCP/TLS handshake, live website or physical PC
  test was performed in the build environment. QEMU/VirtualBox unavailable.

Build with `make all iso test`. Host-only test harness requires a separately
built host BearSSL archive and Python cryptography:
`python3 tests/test_tls_profile.py /path/to/host/libbearssl.a`.
No claim of complete browser or secure production readiness is made.

## Response framing update

HTTPS now requests HTTP/1.1 and stops once an authenticated HTTP response has
complete Content-Length or chunked framing. Close-delimited responses still
require clean TLS closure. Incomplete bodies and conflicting lengths fail.
Certificate and hostname verification are unchanged. Regression tests cover
framing, truncation and chunk termination; live site compatibility is unverified.

## Larger response compatibility update

The HTTP(S) response buffer is now 2 MiB in RAM (including headers), previously 256 KiB. The PNG compressed-data budget remains 256 KiB. Large HTML pages may use the legacy renderer because Hubbub is still bounded at 16 KiB. Added 31 selected roots from the build host public CA store and more descriptive TLS errors; the TLS read timeout is now 25 seconds. Certificate verification remains enabled. Host framing tests accept a complete 1 MiB response, reject truncation and report over-budget responses. Live VM testing is pending.
