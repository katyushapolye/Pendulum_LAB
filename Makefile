# Compiler and flags
CXX := g++
CXXFLAGS := -Wall -O3 -DSFML_STATIC
LDFLAGS := -static-libgcc -static-libstdc++ -Wl,-Bstatic -lstdc++ -lpthread -Wl,-Bdynamic

# Directories
SRC_DIR := src
BUILD_DIR := build
BIN_DIR := bin
INCLUDES_DIR := includes

# Include paths
INCLUDES := -I$(SRC_DIR)/headers \
            -I$(INCLUDES_DIR)/SFML-3.0.2/include \
            -I$(INCLUDES_DIR)/imgui-1.91.9b \
            -I$(INCLUDES_DIR)/imgui-1.91.9b/backends \
            -I$(INCLUDES_DIR)/imgui-sfml-3.0 \
            -I$(INCLUDES_DIR)/implot-0.17

# Library paths
LIB_PATHS := -L$(INCLUDES_DIR)/SFML-3.0.2/lib

# Libraries
LIBS := -lsfml-graphics-s -lsfml-window-s -lsfml-system-s \
        -lopengl32 -lwinmm -lgdi32 -lfreetype -luser32 -ladvapi32 -lshell32

# Source files
MAIN_SRC := $(SRC_DIR)/main.cpp

IMGUI_CORE_SRCS := \
    $(INCLUDES_DIR)/imgui-1.91.9b/imgui.cpp \
    $(INCLUDES_DIR)/imgui-1.91.9b/imgui_draw.cpp \
	$(INCLUDES_DIR)/imgui-1.91.9b/imgui_demo.cpp \
    $(INCLUDES_DIR)/imgui-1.91.9b/imgui_tables.cpp \
    $(INCLUDES_DIR)/imgui-1.91.9b/imgui_widgets.cpp

IMGUI_BACKEND_SRC := \
    $(INCLUDES_DIR)/imgui-1.91.9b/backends/imgui_impl_opengl3.cpp

IMGUI_SFML_SRCS := \
    $(INCLUDES_DIR)/imgui-sfml-3.0/imgui-SFML.cpp

IMPLOT_SRCS := \
    $(INCLUDES_DIR)/implot-0.17/implot.cpp \
    $(INCLUDES_DIR)/implot-0.17/implot_items.cpp

# Object files
MAIN_OBJ := $(BUILD_DIR)/main.o
IMGUI_CORE_OBJS := $(patsubst $(INCLUDES_DIR)/imgui-1.91.9b/%.cpp,$(BUILD_DIR)/imgui_%.o,$(IMGUI_CORE_SRCS))
IMGUI_BACKEND_OBJ := $(BUILD_DIR)/imgui_impl_opengl3.o
IMGUI_SFML_OBJ := $(BUILD_DIR)/imgui-SFML.o
IMPLOT_OBJS := $(patsubst $(INCLUDES_DIR)/implot-0.17/%.cpp,$(BUILD_DIR)/implot_%.o,$(IMPLOT_SRCS))

ALL_OBJS := \
    $(MAIN_OBJ) \
    $(IMGUI_CORE_OBJS) \
    $(IMGUI_BACKEND_OBJ) \
    $(IMGUI_SFML_OBJ) \
    $(IMPLOT_OBJS)

# Output executable
TARGET := $(BIN_DIR)/program.exe

# Default target
all: $(TARGET)

# Link
$(TARGET): $(ALL_OBJS) | $(BIN_DIR)
	$(CXX) $(ALL_OBJS) -o $@ $(LIB_PATHS) $(LIBS) $(LDFLAGS)
	@echo Build complete: $(TARGET)

# Compile main.cpp
$(BUILD_DIR)/main.o: $(SRC_DIR)/main.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile ImGui core
$(BUILD_DIR)/imgui_%.o: $(INCLUDES_DIR)/imgui-1.91.9b/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile ImGui OpenGL backend (FIX)
$(BUILD_DIR)/imgui_impl_opengl3.o: $(INCLUDES_DIR)/imgui-1.91.9b/backends/imgui_impl_opengl3.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile ImGui-SFML
$(BUILD_DIR)/imgui-SFML.o: $(INCLUDES_DIR)/imgui-sfml-3.0/imgui-SFML.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile ImPlot
$(BUILD_DIR)/implot_%.o: $(INCLUDES_DIR)/implot-0.17/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Create directories
$(BUILD_DIR):
	mkdir $(BUILD_DIR)

$(BIN_DIR):
	mkdir $(BIN_DIR)

# Run
run: $(TARGET)
	cd $(BIN_DIR) && program.exe

# Clean
clean:
	if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)
	if exist $(BIN_DIR)\program.exe del $(BIN_DIR)\program.exe

rebuild: clean all

.PHONY: all run clean rebuild
