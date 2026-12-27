CXX := clang++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-deprecated-declarations

all: starport_rescue

starport_rescue: main.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ -framework OpenGL -framework GLUT

clean:
	rm -f starport_rescue

.PHONY: all clean
