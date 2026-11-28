ZIPDIR = .
GPSP_MASTER = ../../gpsp-master

.PHONY: all patch

all: src

src:
	cp -r $(GPSP_MASTER) $@
	rm -rf $@/3ds $@/arm $@/jni $@/libretro $@/mips $@/x86 $@/tests $@/tools

patch: src
	patch -p1 -d src < gpsp.patch
