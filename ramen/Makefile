# ラーメンタイマー（ボタン 1・LED 1）ATmega168P 内蔵 1MHz
#   make → make sim（PC で試す）→ make flash（本番）
#   make test-flash … 1 分を 1 秒にしたもの（すぐチャルメラまで試せる）。本番にもどすのは make flash
MCU     = atmega168p
FREQ   ?= 1000000
HIDSPX  = hidspx -ph -d4
CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(FREQ)UL -Os -g -Wall -Wextra -std=gnu11

all: ramen.hex ramen-test.hex
	avr-size --format=avr --mcu=$(MCU) ramen.elf

ramen.elf: main.c
	avr-gcc $(CFLAGS) -o $@ $<
ramen-test.elf: main.c
	avr-gcc $(CFLAGS) -DMINUTE=1 -o $@ $<
%.hex: %.elf
	avr-objcopy -O ihex -R .eeprom $< $@

sim-run: sim/run.c
	gcc -O2 -Wall -Wextra -o $@ $< -lsimavr /usr/lib/x86_64-linux-gnu/libelf.so.1
sim: ramen.elf sim-run
	./sim-run ramen.elf 200 1:1.1

flash: ramen.hex
	$(HIDSPX) $<
test-flash: ramen-test.hex
	$(HIDSPX) $<
fuse:
	$(HIDSPX) -rf
clean:
	rm -f ramen.elf ramen.hex ramen-test.elf ramen-test.hex sim-run

.PHONY: all sim flash test-flash fuse clean
.PRECIOUS: %.elf
