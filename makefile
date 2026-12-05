# Source and target
SRCS = main.cpp
TARGET = raylib_app

# Detect Windows directly because uname may not be installed in MinGW shells
ifeq ($(OS),Windows_NT)
    UNAME_S := MINGW
else
    UNAME_S := $(shell uname -s)
endif

# Add the CS3113 library if it exists
ifeq ($(wildcard CS3113/cs3113.cpp),CS3113/cs3113.cpp)
    SRCS += CS3113/cs3113.cpp
endif

# Add the Entity library if it exists
ifeq ($(wildcard CS3113/Entity.cpp),CS3113/Entity.cpp)
    SRCS += CS3113/Entity.cpp
endif

# Add the Map library if it exists
ifeq ($(wildcard CS3113/Map.cpp),CS3113/Map.cpp)
    SRCS += CS3113/Map.cpp
endif

# Add the ShaderProgram library if it exists
ifeq ($(wildcard CS3113/ShaderProgram.cpp),CS3113/ShaderProgram.cpp)
    SRCS += CS3113/ShaderProgram.cpp
endif

# Add the scene classes used by the game
ifeq ($(wildcard CS3113/Level1.cpp),CS3113/Level1.cpp)
    SRCS += CS3113/Level1.cpp
endif

ifeq ($(wildcard CS3113/Level2.cpp),CS3113/Level2.cpp)
    SRCS += CS3113/Level2.cpp
endif

ifeq ($(wildcard CS3113/Level3.cpp),CS3113/Level3.cpp)
    SRCS += CS3113/Level3.cpp
endif

ifeq ($(wildcard CS3113/Scene.cpp),CS3113/Scene.cpp)
    SRCS += CS3113/Scene.cpp
endif

ifeq ($(wildcard CS3113/MenuScene.cpp),CS3113/MenuScene.cpp)
    SRCS += CS3113/MenuScene.cpp
endif

ifeq ($(wildcard CS3113/LoseScene.cpp),CS3113/LoseScene.cpp)
    SRCS += CS3113/LoseScene.cpp
endif

ifeq ($(wildcard CS3113/WinScene.cpp),CS3113/WinScene.cpp)
    SRCS += CS3113/WinScene.cpp
endif

# Default values
CXX = g++
CXXFLAGS = -std=c++11

# Raylib configuration using pkg-config
RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib)
RAYLIB_LIBS = $(shell pkg-config --libs raylib)

ifeq ($(UNAME_S), Darwin)
    # macOS configuration
    CXXFLAGS += -arch arm64 $(RAYLIB_CFLAGS)
    LIBS = $(RAYLIB_LIBS) -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
    EXEC = ./$(TARGET)
else ifneq (,$(findstring MINGW,$(UNAME_S)))
    # Windows configuration (assumes raylib in C:/raylib)
    CXXFLAGS += -IC:/raylib/include
    LIBS = -LC:/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm
    TARGET := $(TARGET).exe
    EXEC = ./$(TARGET)
else
    # Linux/WSL fallback
    CXXFLAGS +=
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    EXEC = ./$(TARGET)
endif

# Build rule
$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS) $(LIBS)

# Clean rule
clean:
	@if [ -f "$(TARGET)" ]; then rm -f $(TARGET); fi
	@if [ -f "$(TARGET).exe" ]; then rm -f $(TARGET).exe; fi

# Run rule
run: $(TARGET)
	$(EXEC)
