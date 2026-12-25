CXX = g++
CC = gcc
CXXFLAGS = -std=c++17 -Iexternal/glad/include -Iexternal/imgui -O2 -MMD -MP
LDFLAGS = -lglfw -lGL -ldl

SRCS = $(wildcard *.cpp) $(wildcard external/imgui/*.cpp)
OBJS = $(SRCS:.cpp=.o) external/glad/src/glad.o
DEPS = $(SRCS:.cpp=.d)
TARGET = game.out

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
