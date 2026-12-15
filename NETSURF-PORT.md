# TajOS 1.1 — NetSurf port laboratory (not a public release)

This is a first partial native port, **not the NetSurf browser**. It integrates
NetSurf 3.11's unmodified upstream Hubbub HTML tokenizer and LibParserUtils
sources, including their original MIT licenses in `vendor/`. The full NetSurf
browser application, LibCSS, LibDOM, framebuffer frontend, HTTP fetch
library, and JavaScript engine are not integrated. The separate native BearSSL TLS integration is described in TLS-LAB.md. TajWeb still performs layout
and networking. For HTML input up to 16 KiB the adapter uses Hubbub first;
if it cannot finish parsing, the previous TajWeb parser is used. The browser
header identifies successful Hubbub parsing. UTF-8 is assumed, display font
support is ASCII-only, and this is a bounded tokenizer adapter, not the full
HTML5 tree builder. The arena is parser-scoped, not a general allocator.
Do not use this experimental browser for private data or untrusted sites.

Build: `make all iso test` (GCC with 32-bit freestanding support, GNU binutils,
Python 3; host sanitizer tests need ASan and UBSan). `port/build.sh` builds the
vendored libraries; generated entity/charset tables are included. The guest
has no libc dependency for these components. The optional host web mode from
the previous code remains separate; no helper is required to run the native
HTML tokenizer. Use the same QEMU/VirtualBox configuration as the native build.
An offline demo is `taj://demo`; successful parsing displays HUBBUB TOKENIZER.

Verified: 32-bit freestanding kernel link, host sanitizer regression tests,
explicit Hubbub entity/attribute/script suppression tests, and ISO structure.
A standalone Linux i386 test harness linked successfully to the exact guest
parser/runtime objects, but this environment rejected execution (Exec format
error). No QEMU or VirtualBox executable is available in the build container,
so guest boot, 32-bit runtime execution, and live networking remain unverified. Keep the
existing public release and back up documents before trying any lab build.

Remaining port work: general heap and runtime, DOM/CSS libraries and layout,
NetSurf's framebuffer frontend and events, filesystem/resource handling,
standard sockets or a native fetch backend, a maintained TLS stack with
certificate validation, and full boot/network integration tests. No promise
is made that a complete NetSurf port can fit a single 1.44 MB floppy.
