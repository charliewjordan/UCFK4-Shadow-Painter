# Tools
CC      = avr-gcc
OBJCOPY = avr-objcopy
SIZE    = avr-size
DEL     = rm

# Flags
CFLAGS  = -mmcu=atmega32u2 -Os -Wall -Wstrict-prototypes -Wextra -g \
          -DF_CPU=8000000UL \
          -I. -I../../utils -I../../fonts -I../../drivers -I../../drivers/avr

# Objects
OBJ = \
    game.o \
    system.o \
    navswitch.o \
    button.o \
    ledmat.o \
    pio.o

# Default target
all: game.out

# Compile
game.o: game.c ../../drivers/avr/system.h
	$(CC) -c $(CFLAGS) $< -o $@

system.o: ../../drivers/avr/system.c ../../drivers/avr/system.h
	$(CC) -c $(CFLAGS) $< -o $@

navswitch.o: ../../drivers/navswitch.c ../../drivers/navswitch.h
	$(CC) -c $(CFLAGS) $< -o $@

button.o: ../../drivers/button.c ../../drivers/button.h
	$(CC) -c $(CFLAGS) $< -o $@

ledmat.o: ../../drivers/ledmat.c ../../drivers/ledmat.h
	$(CC) -c $(CFLAGS) $< -o $@

pio.o: ../../drivers/avr/pio.c ../../drivers/avr/pio.h
	$(CC) -c $(CFLAGS) $< -o $@

# Link
game.out: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ -lm
	$(SIZE) $@

# Clean
.PHONY: clean
clean:
	-$(DEL) *.o *.out *.hex

# Program
.PHONY: program
program: game.out
	$(OBJCOPY) -O ihex game.out game.hex
	dfu-programmer atmega32u2 erase; dfu-programmer atmega32u2 flash game.hex; dfu-programmer atmega32u2 start
