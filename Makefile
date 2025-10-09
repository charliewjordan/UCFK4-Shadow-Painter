# File: Makefile
# Auther: Naya Ghazzoul and Charles Jordan 
# Date: 9th October 2025
# Description: Makefile for game 




CC      = avr-gcc
OBJCOPY = avr-objcopy
SIZE    = avr-size
DEL     = rm

CFLAGS  = -mmcu=atmega32u2 -Os -Wall -Wstrict-prototypes -Wextra -g \
          -DF_CPU=8000000UL \
          -I. -I../../utils -I../../fonts -I../../drivers -I../../drivers/avr

# App sources in this folder:
APP_SRCS = game.c display.c field.c player.c
APP_OBJS = $(APP_SRCS:.c=.o)

# Driver sources from the repo:
DRV_OBJS = \
    system.o \
    navswitch.o \
    button.o \
    ledmat.o \
    pio.o

OBJ = $(APP_OBJS) $(DRV_OBJS)

all: game.out

# Pattern rule for local .c files
%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

# Driver compiles
system.o: ../../drivers/avr/system.c ../../drivers/avr/system.h
	$(CC) -c $(CFLAGS) $< -o $@

navswitch.o: ../../drivers/navswitch.c ../../drivers/navswitch.h
	$(CC) -c $(CFLAGS) $< -o $@

button.o: ../../drivers/button.c ../../drivers/button.h
	$(CC) -c $(CFLAGS) $< -o $@

display.o: ../../drivers.c../../drivers/avr/system.h../../display.h../../drivers/ledmat.h
	$(CC) -c $(CFLAGS) $< -o $@



ledmat.o: ../../drivers/ledmat.c ../../drivers/ledmat.h
	$(CC) -c $(CFLAGS) $< -o $@

pio.o: ../../drivers/avr/pio.c ../../drivers/avr/pio.h
	$(CC) -c $(CFLAGS) $< -o $@

game.out: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ -lm
	$(SIZE) $@

.PHONY: clean
clean:
	-$(DEL) *.o *.out *.hex

.PHONY: program
program: game.out
	$(OBJCOPY) -O ihex game.out game.hex
	dfu-programmer atmega32u2 erase; dfu-programmer atmega32u2 flash game.hex; dfu-programmer atmega32u2 start
