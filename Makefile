CC ?= cc
CFLAGS ?= -O3 -march=native -Wall -Wextra
TARGET = subleq_vm
SRC = subleq_vm.c

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
	CFLAGS += -x objective-c
	LDFLAGS += -framework Cocoa
else
	LDFLAGS += -lX11 -lpthread
endif

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
