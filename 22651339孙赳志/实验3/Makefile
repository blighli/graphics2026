CXX := clang++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wno-deprecated-declarations
FRAMEWORKS := -framework OpenGL -framework GLUT

all: model_viewer

model_viewer: main.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(FRAMEWORKS)

model: generate_model.py
	python3 generate_model.py

clean:
	rm -f model_viewer

.PHONY: all model clean
