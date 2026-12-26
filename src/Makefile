obj-m += mt7601u.o
mt7601u-y := main.o core.o mac.o phy.o tx.o usb.o mcu.o dma.o eeprom.o util.o init.o trace.o
ccflags-y += -I$(src) -include $(src)/compat310.h -Wno-declaration-after-statement
