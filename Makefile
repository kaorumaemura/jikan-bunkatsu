# ============================================================
# 時間分割処理（ATmega168P / 168 / 328P）
# Arduino Uno / Nano : make → make sim → make upload（USB ケーブルで書き込み）
# ATmega168 のチップ : make fuse（クロックを見る）→ make flash CHIP=168 MHZ=1（HIDaspx）
#   MHZ は 1（出荷時のまま）・8（内蔵 8MHz）・16（水晶）。ヒューズに合わせる
# ============================================================

CHIP   ?= 328p
MHZ    ?= 16
MCU     = atmega$(CHIP)
FREQ    = $(MHZ)000000
F_CPU   = $(FREQ)UL
TARGET  = main-$(CHIP)-$(MHZ)MHz
HIDSPX  = hidspx -ph -d4

# Nano は  make upload BOARD=nano  （書けないときは BOARD=nano:cpu=atmega328old）
BOARD  ?= uno
PORT   ?= $(firstword $(wildcard /dev/ttyACM* /dev/ttyUSB*))

CC      = avr-gcc
OBJCOPY = avr-objcopy
SIZE    = avr-size

CFLAGS  = -mmcu=$(MCU) -DF_CPU=$(F_CPU) -Os -g -Wall -Wextra -std=gnu11 \
          -ffunction-sections -fdata-sections
LDFLAGS = -mmcu=$(MCU) -Wl,--gc-sections

all: $(TARGET).hex size

$(TARGET).elf: main.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom -R .fuse -R .lock -R .signature $< $@

size: $(TARGET).elf
	$(SIZE) --format=avr --mcu=$(MCU) $<

# ---------- シミュレーター（simavr） ----------
# ボタンを「押す秒:離す秒」で押して、LED とブザーの時刻を調べる
SIM_TIME  ?= 5
SIM_PRESS ?= 1.2:1.4 3.0:3.01 3.3:3.6

sim-run: sim/run.c
	gcc -O2 -Wall -Wextra -o $@ $< -lsimavr /usr/lib/x86_64-linux-gnu/libelf.so.1

sim: $(TARGET).elf sim-run
	SIM_MCU=$(MCU) SIM_FREQ=$(FREQ) ./sim-run $< $(SIM_TIME) $(SIM_PRESS) | grep -v '^Loaded'

# Arduino に USB ケーブルで書く（Arduino に HIDaspx で書くとブートローダーが消える）
upload: $(TARGET).hex
	@test -n "$(PORT)" || { echo "Arduino が見つかりません。USB ケーブルでつないでください"; exit 1; }
	arduino-cli upload -b arduino:avr:$(BOARD) -p $(PORT) -i $<

# チップだけのとき。HIDaspx で書く（自動で照合）。MHZ を書き忘れないように確かめる
flash: $(TARGET).hex
	@test "$(origin MHZ)" = "command line" || { echo "MHZ=1 か 8 か 16 をつけてください"; exit 1; }
	$(HIDSPX) $<

# ヒューズを読む（読むだけ）
fuse:
	$(HIDSPX) -rf

clean:
	rm -f main-*.elf main-*.hex sim-run

.PHONY: all size sim upload flash fuse clean
