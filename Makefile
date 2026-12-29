CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude
TARGET   = simulation_executable
TEST_BIN = test_simulation
SRCS     = src/main.cpp src/Grille.cpp src/Fourmis.cpp src/Simulation.cpp src/Affichage.cpp
TEST_SRCS = tests/test_simulation.cpp src/Grille.cpp src/Fourmis.cpp src/Simulation.cpp
HDRS     = include/Config.hpp include/Grille.hpp include/Fourmis.hpp include/Simulation.hpp include/Affichage.hpp

# Auto-detection de SFML (forcer sans SFML : make SFML=0)
SFML ?= $(shell (test -f /usr/include/SFML/Graphics.hpp || test -f /usr/local/include/SFML/Graphics.hpp || pkg-config --exists sfml-graphics 2>/dev/null) && echo 1 || echo 0)
ifeq ($(SFML),1)
    CXXFLAGS += -DUSE_SFML
    LDFLAGS  += -lsfml-graphics -lsfml-window -lsfml-system
endif

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

test: $(TEST_SRCS) $(HDRS)
	$(CXX) -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude $(TEST_SRCS) -o $(TEST_BIN)
	./$(TEST_BIN)

plot: evolution.txt pheromones.dat
	gnuplot plot.gp

clean:
	rm -f $(TARGET) $(TEST_BIN) evolution.txt pheromones.dat evolution.png heatmap.png

.PHONY: all test plot clean
