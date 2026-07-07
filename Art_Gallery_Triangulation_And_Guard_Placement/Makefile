# Compiler settings
CXX = g++
CXXFLAGS = -Wall -O3 -std=c++20

# Directories
SRC_DIR = source
BUILD_DIR = build
OUTPUT_DIR = out
PLOTS_DIR = plots


# Target executable name (Matching test.sh)
TARGET = gallery_guard.exe

# Source files
# Note: Ensure your file is named triangulation.cpp and not trangulation.cpp
SRCS = $(SRC_DIR)/main.cpp \
       $(SRC_DIR)/geometry.cpp \
       $(SRC_DIR)/dcel.cpp \
       $(SRC_DIR)/sweepline.cpp \
       $(SRC_DIR)/triangulation.cpp \
       $(SRC_DIR)/guards.cpp

# Object files to be placed in the build directory
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))

# Default target to build the executable
all: $(TARGET)

# Link the object files to create the executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

# Compile cpp files into object files inside the build directory
# Creates the build directory if it doesn't exist
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean up build artifacts (executable, object files, and temp text files)
clean:
	rm -rf $(BUILD_DIR) $(TARGET) gallery_guard.exe output.txt $(OUTPUT_DIR) $(PLOTS_DIR)
