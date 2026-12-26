CXX = g++
CC = gcc
CXXFLAGS = -std=c++17 -Iexternal/glad/include -Iexternal/imgui -O2 -MMD -MP

ifeq ($(OS),Windows_NT)
    LDFLAGS = -static -lglfw3 -lopengl32 -lgdi32
    TARGET = game.exe
else
    LDFLAGS = -lglfw -lGL -ldl
    TARGET = game.out
endif

SRCS = $(wildcard *.cpp) $(wildcard external/imgui/*.cpp)
OBJS = $(SRCS:.cpp=.o) external/glad/src/glad.o
DEPS = $(SRCS:.cpp=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

external/glad/src/glad.o: external/glad/src/glad.c
	$(CC) -Iexternal/glad/include -c $< -o $@

-include $(DEPS)

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)
