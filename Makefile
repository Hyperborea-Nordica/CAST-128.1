# Makefile for CAST-128 CLI utility
# Supports Windows (MinGW/MSVC) and Unix-like systems

# Detect OS
ifeq ($(OS),Windows_NT)
    # Windows
    CC = gcc
    CFLAGS = -O2 -Wall -Wextra
    LDFLAGS = 
    RM = del /Q
    EXE = .exe
    TARGET = cast128$(EXE)
else
    # Unix-like
    CC = gcc
    CFLAGS = -O2 -Wall -Wextra
    LDFLAGS = 
    RM = rm -f
    EXE =
    TARGET = cast128$(EXE)
endif

# Source files
SRCS = cast128_cli.c Cast128.c
OBJS = $(SRCS:.c=.o)
HEADERS = Cast128.h Cast128_sboxes.h

# Default target
all: $(TARGET)

# Link
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)
	@echo.
	@echo Build successful! Executable: $(TARGET)

# Compile
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
ifeq ($(OS),Windows_NT)
	-$(RM) *.o 2>nul
	-$(RM) $(TARGET) 2>nul
else
	$(RM) $(OBJS) $(TARGET)
endif
	@echo Clean complete

# Test encryption/decryption
test: $(TARGET)
	@echo Creating test file...
	@echo This is a test file for CAST-128 encryption. > test.txt
	@echo.
	@echo Encrypting test.txt...
	./$(TARGET) -e -k 0123456789ABCDEF0123456789ABCDEF -i test.txt -o test.enc
	@echo.
	@echo Decrypting test.enc...
	./$(TARGET) -d -k 0123456789ABCDEF0123456789ABCDEF -i test.enc -o test_decrypted.txt
	@echo.
	@echo Comparing files...
ifeq ($(OS),Windows_NT)
	@fc /b test.txt test_decrypted.txt
else
	@diff test.txt test_decrypted.txt && echo "Files match - test passed!"
endif

# Install (Unix-like systems only)
install: $(TARGET)
ifndef OS
	install -m 755 $(TARGET) /usr/local/bin/
	@echo Installed to /usr/local/bin/
endif

# Uninstall (Unix-like systems only)
uninstall:
ifndef OS
	$(RM) /usr/local/bin/$(TARGET)
	@echo Uninstalled from /usr/local/bin/
endif

# Help
help:
	@echo CAST-128 CLI Utility - Makefile
	@echo.
	@echo Available targets:
	@echo   all        - Build the executable (default)
	@echo   clean      - Remove build artifacts
	@echo   test       - Run a simple encryption/decryption test
	@echo   install    - Install to /usr/local/bin (Unix only)
	@echo   uninstall  - Remove from /usr/local/bin (Unix only)
	@echo   help       - Show this help message
	@echo.
	@echo Usage:
	@echo   make           - Build the program
	@echo   make test      - Run tests
	@echo   make clean     - Clean build files

.PHONY: all clean test install uninstall help

