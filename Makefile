# Makefile for Arduino chimes project using arduino-cli

# Configuration
SKETCH_DIR = .
SKETCH = chimes.ino
FQBN = arduino:avr:uno
# PORT can be set via command line: PORT=/dev/ttyUSB0 make upload
# If not set, will auto-detect
BAUD = 9600

# Arduino CLI command
ARDUINO_CLI = arduino-cli

# Default target
.PHONY: all
all: build upload

# Build the sketch
.PHONY: build
build:
	@echo "Building $(SKETCH)..."
	$(ARDUINO_CLI) compile --fqbn $(FQBN) $(SKETCH_DIR)

# Auto-detect port (first connected Arduino Uno board)
AUTO_PORT = $(shell $(ARDUINO_CLI) board list 2>/dev/null | grep -E 'arduino:avr:uno|Arduino Uno' | head -1 | awk '{print $$1}')

# Upload to board
.PHONY: upload
upload:
	@echo "Uploading $(SKETCH) to board..."
	@if [ -n "$(PORT)" ]; then \
		echo "Using specified port: $(PORT)"; \
		$(ARDUINO_CLI) upload -p $(PORT) --fqbn $(FQBN) $(SKETCH_DIR); \
	elif [ -n "$(AUTO_PORT)" ]; then \
		echo "Auto-detected port: $(AUTO_PORT)"; \
		$(ARDUINO_CLI) upload -p $(AUTO_PORT) --fqbn $(FQBN) $(SKETCH_DIR); \
	else \
		echo "Error: No board found. Run 'make boards' to list connected boards."; \
		exit 1; \
	fi

# Monitor serial output
.PHONY: monitor
monitor:
	@echo "Starting serial monitor at $(BAUD) baud..."
	@if [ -n "$(PORT)" ]; then \
		echo "Using specified port: $(PORT)"; \
		$(ARDUINO_CLI) monitor -p $(PORT) -c baudrate=$(BAUD); \
	elif [ -n "$(AUTO_PORT)" ]; then \
		echo "Auto-detected port: $(AUTO_PORT)"; \
		$(ARDUINO_CLI) monitor -p $(AUTO_PORT) -c baudrate=$(BAUD); \
	else \
		echo "Error: No board found. Run 'make boards' to list connected boards."; \
		exit 1; \
	fi

# Build and upload in one step
.PHONY: deploy
deploy: build upload

# Build, upload, and monitor in one step
.PHONY: run
run: build upload
	@echo ""
	@echo "Waiting 2 seconds for board to reset..."
	@sleep 2
	@echo "Starting serial monitor..."
	@if [ -n "$(PORT)" ]; then \
		$(ARDUINO_CLI) monitor -p $(PORT) -c baudrate=$(BAUD); \
	elif [ -n "$(AUTO_PORT)" ]; then \
		$(ARDUINO_CLI) monitor -p $(AUTO_PORT) -c baudrate=$(BAUD); \
	else \
		echo "Error: No board found. Run 'make boards' to list connected boards."; \
		exit 1; \
	fi

# Clean build artifacts
.PHONY: clean
clean:
	@echo "Cleaning build artifacts..."
	rm -rf build/

# List connected boards
.PHONY: boards
boards:
	@echo "Connected boards:"
	$(ARDUINO_CLI) board list

# Show help
.PHONY: help
help:
	@echo "Available targets:"
	@echo "  make run      - Build, upload, and monitor (all-in-one)"
	@echo "  make build    - Build the sketch"
	@echo "  make upload   - Upload to board (auto-detects port)"
	@echo "  make monitor  - Monitor serial output"
	@echo "  make deploy   - Build and upload"
	@echo "  make all      - Build and upload (same as deploy)"
	@echo "  make clean    - Clean build artifacts"
	@echo "  make boards   - List connected boards"
	@echo ""
	@echo "Usage examples:"
	@echo "  make run             - Build, upload, and monitor (recommended)"
	@echo "  make deploy          - Build and upload only"
	@echo "  make upload monitor  - Upload then monitor"
	@echo "  PORT=/dev/ttyUSB0 make run  - Use specific port"
	@echo ""
	@echo "Note: Serial port can only be used by one process at a time."
	@echo "      If upload fails with 'Resource busy', close the serial monitor first."

