# Compiler
CXX = g++
CXXFLAGS = -Wall -std=c++17  # C++17 for filesystem support
LIBS = -lssl -lcrypto -lstdc++fs -lz  # Libraries needed

# Target executable
TARGET = mygit      # Changed from myprogram to mygit

# Source and object files
SRCS = main.cpp catFile.cpp utils.cpp initRepo.cpp addCommand.cpp commitChanges.cpp writeTree.cpp log.cpp checkout.cpp
OBJS = $(SRCS:.cpp=.o)

# Default target
all: $(TARGET)

# Build target executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

# Compile source files into object files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean up build files
clean:
	rm -f $(OBJS) $(TARGET)

# Phony targets
.PHONY: all clean