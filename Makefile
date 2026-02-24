CC     = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -O2 \
         -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
LIBS   = -lncurses -lpthread -lrt

SRC_DIR   = src
BUILD_DIR = build

SRCS = $(SRC_DIR)/main.c  \
       $(SRC_DIR)/cpu.c   \
       $(SRC_DIR)/mem.c   \
       $(SRC_DIR)/proc.c  \
       $(SRC_DIR)/net.c   \
       $(SRC_DIR)/ui.c

OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
TARGET = sysmon

.PHONY: all clean install

all: $(BUILD_DIR) $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
	@echo ""
	@echo "[✓] Build successful → ./$(TARGET)"
	@echo ""

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/$(TARGET)
	@echo "[✓] Installed to /usr/local/bin/$(TARGET)"

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
	@echo "[✓] Cleaned"
