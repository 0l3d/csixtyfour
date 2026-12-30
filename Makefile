CC      = cc
SOURCES = csixtyfour.c
OBJECTS = $(SOURCES:.c=.o)
TARGET  = csixtyfour.exe

CFLAGS  = -g
LDFLAGS = 

ifeq ($(OS),Windows_NT)
    LDFLAGS += -lgdi32
endif

.PHONY: all clean run ctest

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) -o $(TARGET) $(OBJECTS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET) rom/ROM.bin

clean:
	rm -f $(OBJECTS) $(TARGET) $(TEST_FILE) $(TEST_OBJ)
