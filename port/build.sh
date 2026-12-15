#!/bin/sh
set -eu
mode=${1:-guest}
rm -rf port/obj-$mode
mkdir -p port/obj-$mode
D=port/obj-$mode
flags='-Os -ffunction-sections -fdata-sections -DNDEBUG -DWITHOUT_ICONV_FILTER -Dmalloc=taj_malloc -Drealloc=taj_realloc -Dfree=taj_free'
if [ "$mode" = guest ]; then flags="$flags -m32 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-builtin -mno-sse -mno-mmx -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2 -Iport/include"; else flags="$flags -DTAJ_RUNTIME_HOST -fsanitize=address,undefined -fno-pie -g"; fi
for f in $(find vendor/libparserutils/src -name '*.c') vendor/libhubbub/src/tokeniser/tokeniser.c vendor/libhubbub/src/tokeniser/entities.c port/ns_adapter.c; do
 case "$f" in vendor/libhubbub/*|port/*) inc='-Ivendor/libhubbub/src -Ivendor/libparserutils/src';; *) inc='-Ivendor/libparserutils/src';; esac
 gcc $flags $inc -Ivendor/libhubbub/include -Ivendor/libparserutils/include -c "$f" -o "$D/$(basename "$f" .c).o"
done
gcc $flags -c port/runtime.c -o "$D/runtime.o"
