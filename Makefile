CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -pedantic -O2
CONSOLE_SRCS = $(filter-out gui.c,$(wildcard *.c))
CONSOLE_OBJS = $(CONSOLE_SRCS:.c=.o)
GUI_SRCS = $(filter-out main.c,$(wildcard *.c))
GUI_OBJS = $(GUI_SRCS:.c=.gui.o)
TARGET  = emergency_system
GUI_TARGET = emergency_gui.exe

all: $(TARGET)

$(TARGET): $(CONSOLE_OBJS)
	$(CC) $(CFLAGS) $(CONSOLE_OBJS) -o $(TARGET) -lm

%.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@

%.gui.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@

gui: $(GUI_TARGET)

$(GUI_TARGET): $(GUI_OBJS)
	$(CC) $(CFLAGS) $(GUI_OBJS) -o $(GUI_TARGET) -mwindows -lm

run: $(TARGET)
	./$(TARGET)

run-gui: $(GUI_TARGET)
	./$(GUI_TARGET)

test: $(TARGET)
	./$(TARGET) --test

bench: $(TARGET)
	./$(TARGET) --bench

clean:
	rm -f *.o $(TARGET) $(GUI_TARGET) *.tmp tst_* benchmark_report.txt

.PHONY: all gui run run-gui test bench clean
