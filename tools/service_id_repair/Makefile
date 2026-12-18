PS5_PAYLOAD_SDK ?= /opt/ps5-payload-sdk

include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

CFLAGS += -Wall -Wextra -Werror -Os
LDFLAGS += -L$(PS5_PAYLOAD_SDK)/target/user/homebrew/lib
LDLIBS += -lkernel -lsqlite3

all: service-id-repair.elf

service-id-repair.elf: repair.c Makefile
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ repair.c $(LDLIBS) -Wl,-s

clean:
	rm -f service-id-repair.elf

.PHONY: all clean
