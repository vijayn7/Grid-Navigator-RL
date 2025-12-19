CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic

# Detect SFML via pkg-config (preferred). Falls back to bare libs if pkg-config is unavailable.
SFML_CFLAGS := $(shell pkg-config --cflags sfml-graphics 2>/dev/null)
SFML_LIBS := $(shell pkg-config --libs sfml-graphics 2>/dev/null)
ifeq ($(SFML_LIBS),)
	# Fallback: typical Homebrew install names
	SFML_LIBS := -lsfml-graphics -lsfml-window -lsfml-system
endif
LDFLAGS := $(SFML_LIBS)
CXXFLAGS += $(SFML_CFLAGS)

TARGET := rl_grid
SRCS := main.cpp AgentInterface.cpp World.cpp Utilities.cpp SFMLUI.cpp QLearningAgent.cpp
OBJS := $(SRCS:.cpp=.o)
DEPS := AgentInterface.h World.h Player.h Utilities.h Constants.h

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp $(DEPS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
