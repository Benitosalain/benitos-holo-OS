CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Isrc -Iinclude

SRCS = src/main.c src/kernel/kernel.c src/drivers/display_driver.c src/drivers/sensor_driver.c src/mm/memory.c src/drivers/ambient_sensor_driver.c src/drivers/hci_sensor_driver.c
OBJS = $(SRCS:.c=.o)
TARGET = holo_os

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)