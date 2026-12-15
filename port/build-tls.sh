#!/bin/sh
set -eu
rm -rf port/obj-tls port/bearssl.a
mkdir -p port/obj-tls
flags='-m32 -Os -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-builtin -fno-asynchronous-unwind-tables -fno-unwind-tables -ffunction-sections -fdata-sections -mno-sse -mno-mmx -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2 -DBR_USE_UNIX_TIME=0 -DBR_USE_URANDOM=0 -DBR_USE_WIN32_TIME=0 -DBR_USE_WIN32_RAND=0 -DBR_RDRAND=0 -DBR_AES_X86NI=0 -DBR_SSE2=0 -Iport/include -Ivendor/bearssl/inc -Ivendor/bearssl/src'
# Unique names for separate source files; library is linked with section GC.
export flags
find vendor/bearssl/src -name '*.c' -print0 | xargs -0 -P 8 -I '{}' sh -c 'f="$1"; o=$(echo "$f" | tr / _); gcc $flags -c "$f" -o "port/obj-tls/$o.o"' _ '{}'
ar rcs port/bearssl.a port/obj-tls/*.o
