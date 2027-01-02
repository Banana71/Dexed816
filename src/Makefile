#
# Makefile
#
# Dexed816 - Circle application (boot test)
#
# Build (after the Circle libraries and the add-ons have been built):
#   cp config/circle-config.mk third_party/Circle/Config.mk
#   (cd third_party/Circle && ./makeall -j$(nproc))
#   make -C third_party/Circle/addon/display -j$(nproc)
#   make -C third_party/Circle/addon/fatfs -j$(nproc)
#   make -C third_party/Circle/addon/SDCard -j$(nproc)
#   make -C third_party/Circle/addon/Properties -j$(nproc)
#   (cd third_party/Circle/addon/wlan && ./makeall --nosample)
#   make -C src
#
# Result: kernel8.img (AARCH=64, RASPPI=3)
#

CIRCLEHOME = ../third_party/Circle

OBJS	= main.o kernel.o oscillator.o statusdisplay.o inputtest.o \
	  config/hardwareconfig.o config/ftpconfig.o \
	  input/ky040input.o input/inputtask.o input/inputmonitor.o \
	  net/netmanager.o net/nettask.o \
	  net/ftpserver.o net/ftpworker.o net/ftppath.o net/netlog.o net/netlogdev.o

LIBS	= $(CIRCLEHOME)/addon/display/libdisplay.a \
	  $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a \
	  $(CIRCLEHOME)/addon/wlan/libwlan.a \
	  $(CIRCLEHOME)/addon/fatfs/libfatfs.a \
	  $(CIRCLEHOME)/addon/SDCard/libsdcard.a \
	  $(CIRCLEHOME)/addon/Properties/libproperties.a \
	  $(CIRCLEHOME)/lib/sound/libsound.a \
	  $(CIRCLEHOME)/lib/net/libnet.a \
	  $(CIRCLEHOME)/lib/sched/libsched.a \
	  $(CIRCLEHOME)/lib/fs/libfs.a \
	  $(CIRCLEHOME)/lib/libcircle.a

include $(CIRCLEHOME)/sample/Rules.mk

-include $(DEPS)
