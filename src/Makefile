#
# Makefile
#
# Dexed816 - Circle application (boot test)
#
# Build (after the Circle libraries and the display add-on have been built):
#   cp config/circle-config.mk third_party/Circle/Config.mk
#   (cd third_party/Circle && ./makeall -j$(nproc))
#   make -C third_party/Circle/addon/display -j$(nproc)
#   make -C src
#
# Result: kernel8.img (AARCH=64, RASPPI=3)
#

CIRCLEHOME = ../third_party/Circle

OBJS	= main.o kernel.o oscillator.o

LIBS	= $(CIRCLEHOME)/addon/display/libdisplay.a \
	  $(CIRCLEHOME)/lib/sound/libsound.a \
	  $(CIRCLEHOME)/lib/libcircle.a

include $(CIRCLEHOME)/sample/Rules.mk

-include $(DEPS)
