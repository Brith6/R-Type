CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC -I.
LDFLAGS = -ldl
SFML_FLAGS = -lsfml-graphics -lsfml-window -lsfml-system

COMPONENT_SRC = GameEngine/Graphic/Components/cpp/Transform.cpp \
                GameEngine/Graphic/Components/cpp/Drawable.cpp \
                GameEngine/Graphic/Components/cpp/Controllable.cpp

REGISTRY_SRC = GameEngine/Registry/Registry.cpp \
               GameEngine/Registry/SystemLoader.cpp

INSTANTIATIONS = GameEngine/Registry/ComponentInstantiations.cpp

INPUT_MANAGER_SRC = GameEngine/Graphic/Systems/InputMapper.cpp \
                    GameEngine/Graphic/Systems/InputManager.cpp

COMPONENT_OBJ = $(COMPONENT_SRC:.cpp=.o)
REGISTRY_OBJ = $(REGISTRY_SRC:.cpp=.o)
INSTANTIATIONS_OBJ = $(INSTANTIATIONS:.cpp=.o)
INPUT_MANAGER_OBJ = $(INPUT_MANAGER_SRC:.cpp=.o)

RENDER_SO = LibEngine/Systems/render_system.so
INPUT_SO = LibEngine/Systems/input_system.so
BACKEND_SO = LibEngine/Backends/sfml_backend.so

.PHONY: all clean plugins test_plugins run fclean

all: plugins test_render

plugins: $(RENDER_SO) $(INPUT_SO) $(BACKEND_SO)
	@echo "✅ All plugins built successfully"

$(RENDER_SO): GameEngine/Graphic/Systems/Render_system.cpp $(INSTANTIATIONS)
	@mkdir -p LibEngine/Systems
	@echo "Building render system..."
	$(CXX) -shared $(CXXFLAGS) $^ -o $@

$(INPUT_SO): GameEngine/Graphic/Systems/Input_system.cpp $(INSTANTIATIONS) $(INPUT_MANAGER_OBJ)
	@mkdir -p LibEngine/Systems
	@echo "Building input system..."
	$(CXX) -shared $(CXXFLAGS) $^ -o $@

$(BACKEND_SO): GameEngine/Graphic/back_lib/SFMLBackend.cpp
	@mkdir -p LibEngine/Backends
	@echo "Building SFML backend..."
	$(CXX) -shared $(CXXFLAGS) $< -o $@ $(SFML_FLAGS)

%.o: %.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

test_render: plugins tests/test_render.cpp $(COMPONENT_OBJ) $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(INPUT_MANAGER_OBJ)
	@echo "Building test executable..."
	$(CXX) $(CXXFLAGS) tests/test_render.cpp $(COMPONENT_OBJ) $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(INPUT_MANAGER_OBJ) -o $@ $(LDFLAGS)
	@echo "✅ test_render built successfully"

test_systems_load: plugins tests/test_systems_load.cpp
	@echo "Building plugin loader test..."
	$(CXX) $(CXXFLAGS) tests/test_systems_load.cpp -o $@ $(LDFLAGS)

test_plugins: test_systems_load
	@echo "\n=== Testing plugin loading ==="
	./test_systems_load

clean:
	@echo "Cleaning object files..."
	rm -f $(COMPONENT_OBJ) $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(INPUT_MANAGER_OBJ)
	rm -f test_render test_systems_load

fclean: clean
	@echo "Removing all generated files..."
	rm -rf LibEngine

run: all
	@echo "\n=== Running test_render ==="
	./test_render

help:
	@echo "Available targets:"
	@echo "  all           - Build everything (default)"
	@echo "  plugins       - Build only the .so plugins"
	@echo "  test_render   - Build the main test executable"
	@echo "  test_plugins  - Test that plugins load correctly"
	@echo "  clean         - Remove object files"
	@echo "  fclean        - Remove all generated files"
	@echo "  run           - Build and run test_render"
