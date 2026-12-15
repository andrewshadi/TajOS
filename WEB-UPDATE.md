# TajWeb image update (TajOS 1.0)

This build includes the supplied upstream TJpgDec R0.03 in the actual freestanding kernel. Baseline RGB and grayscale JPEG are supported, with a source dimension limit of 4096 and 8 million pixels. Progressive JPEG, WebP, AVIF, SVG and JavaScript are not supported. The output is a small 240 x 120 maximum thumbnail in the existing palette, not a full-resolution photograph.

Up to 12 images per page are queued; image URLs can be up to 511 characters (subject to path/host bounds). Image redirects use the image's own URL as the base, with a limit of five redirects and no HTTPS downgrade. Basic data-src attributes are supported. Direct JPEG, PNG, GIF and BMP image responses can be previewed. The PNG/GIF/BMP dimension limit is 768; PNG compressed data limit is 384 KiB. Scroll using arrow keys while loading images. Requests remain sequential and bounded, and modern pages may still not work.

## Testing in VirtualBox
Use the same settings as the working Integrated build, 128 MB RAM. Open TajWeb, type `taj://images` and press Enter. A colored JPEG thumbnail should appear without networking. Then try `taj://demo` and the same sites that previously had missing pictures. Direct image URLs may also work. Report exact URL, error text, and whether the offline image appears. No external browser helper is needed in native mode.

## Duktape status
The uploaded Duktape 2.7.0 source and license are in vendor/duktape. `make test-js-host` runs an isolated host-only prototype with a 2 MiB allocation cap, interpreter timeout and a document.write text binding. The guest compile probe failed at missing sys/types.h in the generated configuration. A freestanding runtime port (including nonlocal jumps, floating point/math and context preservation) and DOM integration are still required. This prototype is NOT linked into the ISO and website JavaScript remains disabled. Do not enable untrusted scripts in kernel space.

Host ASan/UBSan regression tests and image structure checks do not substitute for guest or live website tests. Keep the known working Integrated ISO as backup.
