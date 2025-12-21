RESET  = \033[0m
GRAY   = \033[90m
RED    = \033[31m
GREEN  = \033[32m
YELLOW = \033[33m
BLUE   = \033[34m
PURPLE = \033[35m
CYAN   = \033[36m
WHITE  = \033[37m


BUILD_DIR = build
BIN_DIR = bin
EXEC_NAME = final-project
TARGET_EXEC = $(BIN_DIR)/$(EXEC_NAME)

.PHONY: all build run clean 2D 3D



all: run

2D:
	@echo "$(GRAY)[INFO] Running 2D morphing...$(RESET)"
	@python3 src/morph2d.py

build:
	@mkdir -p $(BUILD_DIR)
	@echo "$(GRAY)[INFO] Configuring debug...$(RESET)"
	@cmake -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	@echo "$(GRAY)[INFO] Building debug...$(RESET)"
	@cmake --build $(BUILD_DIR) --config Debug
	@echo "$(GREEN)[INFO] Debug build complete!$(RESET)"

3D run: build
	@echo "$(GRAY)[INFO] Running...$(RESET)"
	@./$(TARGET_EXEC)

clean:
	@echo "$(GRAY)[INFO] Cleaning up...$(RESET)"
	@rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo "$(GREEN)[INFO] Clean complete!$(RESET)"
