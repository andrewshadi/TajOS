CC = gcc
AS = as
LD = ld
OBJCOPY = objcopy
CFLAGS = -Os -ffunction-sections -fdata-sections -Iport/include -Ivendor/bearssl/inc -m32 -std=c99 -ffreestanding -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -mno-sse -mno-mmx -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2 -Wall -Wextra
.PHONY: all clean run
all: TajOS.img
boot.o: boot.S
	$(AS) --32 $< -o $@
boot.bin: boot.o
	$(LD) -m elf_i386 -Ttext 0x7c00 --oformat binary -e _start $< -o $@
stage2.o: stage2.S
	$(AS) --32 $< -o $@
stage2.bin: stage2.o
	$(LD) -m elf_i386 -Ttext 0x8000 --oformat binary -e _start $< -o $@
entry.o: entry.S
	$(AS) --32 $< -o $@
switch.o: switch.S
	$(AS) --32 $< -o $@
kernel.o: kernel.c Makefile css_basic.h image_extra.h jpeg_native.h jpeg_demo.h tests/web_host.h tests/more_host.h font.h browser.h port/ns_adapter.h port/tls_client.h port/tls_roots.h native_png.h gzip.h native_demo.h net.h scheduler.h desktop.h classic.h settings.h usb.h web_nav.h web_tools.h arcade.h type_hd.h font_hd.h wallpaper.h clock.h render.h shell.h launcher.h games.h e1000.h office.h office_storage.h block.h ahci.h fat32.h fat_write.h sound.h tajvm.h native_app.h paging.h hardware.h net_diag.h
	$(CC) $(CFLAGS) -O2 -c $< -o $@
port/ns-guest.o: $(wildcard port/*.c port/*.h port/include/*.h port/build.sh) $(shell find vendor/libhubbub vendor/libparserutils -type f)
	sh port/build.sh guest
	$(LD) -m elf_i386 -r -o $@ port/obj-guest/*.o
port/bearssl.a: port/build-tls.sh port/include/limits.h $(shell find vendor/bearssl -type f)
	sh port/build-tls.sh
jpeg.o: vendor/tjpgd/tjpgd.c vendor/tjpgd/tjpgd.h vendor/tjpgd/tjpgdcnf.h
	$(CC) $(CFLAGS) -fwrapv -c $< -o $@
kernel.elf: entry.o switch.o kernel.o jpeg.o kernel.ld port/ns-guest.o port/bearssl.a
	$(LD) -m elf_i386 --gc-sections -T kernel.ld -o $@ entry.o switch.o kernel.o jpeg.o port/ns-guest.o port/bearssl.a
kernel.bin: kernel.elf
	$(OBJCOPY) -O binary $< $@
TajOS.img: boot.bin stage2.bin kernel.bin build_image.py
	python3 build_image.py
run: TajOS.img
	sh run.sh
clean:
	rm -f *.o *.bin *.elf TajOS.img TajOS.iso TajOS-USB.img test_gui *.ppm
	rm -rf port/obj-guest port/obj-host port/ns-guest.o port/test32 port/test32.o port/obj-tls port/bearssl.a

.PHONY: test
test: css_basic.h image_extra.h jpeg_native.h jpeg_demo.h tests/web_host.h tests/more_host.h tests/fat_host.h tests/storage_v2_host.h tests/max_host.h make_fat_disk.py test_gui.c kernel.c desktop.h classic.h settings.h usb.h web_nav.h web_tools.h arcade.h type_hd.h font_hd.h wallpaper.h scheduler.h browser.h native_png.h gzip.h native_demo.h net.h font.h clock.h render.h shell.h launcher.h games.h e1000.h office.h office_storage.h block.h ahci.h fat32.h fat_write.h sound.h tajvm.h native_app.h paging.h hardware.h net_diag.h
	sh port/build.sh host
	$(CC) -O1 -g -fwrapv -fsanitize=address,undefined -fno-pie -no-pie -fno-omit-frame-pointer test_gui.c vendor/tjpgd/tjpgd.c port/obj-host/*.o -o test_gui
	rm -f TajImport-test.img
	python3 make_fat_disk.py TajImport-test.img
	./test_gui
	rm -f TajImport-test.img

.PHONY: smoke smoke-http
smoke: TajOS.img
	python3 tests/smoke_qemu.py TajOS.img
smoke-http: TajOS.img
	python3 tests/smoke_qemu.py TajOS.img --http

.PHONY: legacy
legacy: TajOS.img
	python3 build_legacy.py

.PHONY: usb
usb: TajOS-USB.img
TajOS-USB.img: TajOS.img build_usb.py
	python3 build_usb.py

.PHONY: iso
iso: TajOS.iso
TajOS.iso: TajOS.img build_iso.py
	python3 build_iso.py

# Optional native Linux i386 harness; host must permit 32-bit ELF execution.
.PHONY: test-parser32
test-parser32: port/ns-guest.o
	$(CC) -m32 -Os -ffreestanding -fno-pie -fno-stack-protector -c port/test_guest32.c -o port/test32.o
	$(LD) -m elf_i386 -e _start -o port/test32 port/test32.o port/ns-guest.o
	./port/test32

.PHONY: test-js-host
test-js-host:
	$(CC) -O2 tests/js_host.c vendor/duktape/duktape.c -lm -o test_js_host
	timeout 15 ./test_js_host
	rm -f test_js_host

