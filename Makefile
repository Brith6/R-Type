CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC -I.
LDFLAGS = -ldl
SFML_FLAGS = -lsfml-graphics -lsfml-window -lsfml-system

# Pas de fichiers cpp pour Transform/Drawable/Controllable (ce sont des structs POD)
# Seulement si vous avez créé des .cpp pour eux

REGISTRY_SRC = GameEngine/Registry/Registry.cpp \
               GameEngine/Registry/SystemLoader.cpp

INSTANTIATIONS = GameEngine/Registry/ComponentInstantiations.cpp

INPUT_MANAGER_SRC = GameEngine/Graphic/Systems/InputMapper.cpp \
                    GameEngine/Graphic/Systems/InputManager.cpp

REGISTRY_OBJ = $(REGISTRY_SRC:.cpp=.o)
INSTANTIATIONS_OBJ = $(INSTANTIATIONS:.cpp=.o)
INPUT_MANAGER_OBJ = $(INPUT_MANAGER_SRC:.cpp=.o)

RENDER_SO = LibEngine/Systems/render_system.so
INPUT_SO = LibEngine/Systems/input_system.so
BACKEND_SO = LibEngine/Backends/sfml_backend.so

# Physics Systems SO
PHYSICS_SO = LibEngine/Systems/physics_system.so
DESTROY_SO = LibEngine/Systems/destroy_system.so
SHOOTER_SO = LibEngine/Systems/shooter_system.so

.PHONY: all clean plugins test_plugins run fclean physics_plugins

all: plugins physics_plugins test_render

plugins: $(RENDER_SO) $(INPUT_SO) $(BACKEND_SO)
	@echo "✅ Graphics plugins built successfully"

physics_plugins: $(PHYSICS_SO) $(DESTROY_SO) $(SHOOTER_SO)
	@echo "✅ Physics plugins built successfully"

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

# Physics Systems SO Rules
$(PHYSICS_SO): GameEngine/Physics/Systems/PhysicsSystemPlugin.cpp GameEngine/Physics/Systems/PhysicsSystem.cpp $(INSTANTIATIONS_OBJ)
	@mkdir -p LibEngine/Systems
	@echo "Building PhysicsSystem plugin..."
	$(CXX) -shared $(CXXFLAGS) GameEngine/Physics/Systems/PhysicsSystemPlugin.cpp GameEngine/Physics/Systems/PhysicsSystem.cpp $(INSTANTIATIONS_OBJ) -o $@

$(DESTROY_SO): GameEngine/Physics/Systems/DestroySystemPlugin.cpp $(INSTANTIATIONS_OBJ)
	@mkdir -p LibEngine/Systems
	@echo "Building DestroySystem plugin..."
	$(CXX) -shared $(CXXFLAGS) GameEngine/Physics/Systems/DestroySystemPlugin.cpp $(INSTANTIATIONS_OBJ) -o $@

$(SHOOTER_SO): GameEngine/Physics/Systems/ShooterSystemPlugin.cpp $(INSTANTIATIONS_OBJ)
	@mkdir -p LibEngine/Systems
	@echo "Building ShooterSystem plugin..."
	$(CXX) -shared $(CXXFLAGS) GameEngine/Physics/Systems/ShooterSystemPlugin.cpp $(INSTANTIATIONS_OBJ) -o $@

%.o: %.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

test_render: plugins tests/test_render.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(INPUT_MANAGER_OBJ)
	@echo "Building test executable..."
	$(CXX) $(CXXFLAGS) tests/test_render.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(INPUT_MANAGER_OBJ) -o $@ $(LDFLAGS)
	@echo "✅ test_render built successfully"

test_systems_load: plugins tests/test_systems_load.cpp
	@echo "Building plugin loader test..."
	$(CXX) $(CXXFLAGS) tests/test_systems_load.cpp -o $@ $(LDFLAGS)

test_plugins: test_systems_load
	@echo "\n=== Testing plugin loading ==="
	./test_systems_load

# Test physics plugins
test_physics_plugins: physics_plugins tests/test_physics_plugins.cpp
	@echo "Building physics plugins test..."
	$(CXX) $(CXXFLAGS) tests/test_physics_plugins.cpp -o $@ $(LDFLAGS)

run_physics_plugins: test_physics_plugins
	@echo "\n=== Testing Physics Plugins Loading ==="
	./test_physics_plugins

# Plugin usage example
test_plugin_usage: physics_plugins tests/test_plugin_usage.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ)
	@echo "Building plugin usage example..."
	$(CXX) $(CXXFLAGS) tests/test_plugin_usage.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) -o $@ $(LDFLAGS)

run_plugin_usage: test_plugin_usage
	@echo "\n=== Plugin Usage Example ==="
	./test_plugin_usage

# Simple plugin test
test_simple_plugins: physics_plugins tests/test_simple_plugins.cpp
	@echo "Building simple plugins test..."
	$(CXX) $(CXXFLAGS) tests/test_simple_plugins.cpp -o $@ $(LDFLAGS)

run_simple_plugins: test_simple_plugins
	@echo "\n=== Simple Plugins Demo ==="
	./test_simple_plugins

# Test plugin usage example
test_plugin_usage: physics_plugins tests/test_plugin_usage.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ)
	@echo "Building plugin usage example..."
	$(CXX) $(CXXFLAGS) tests/test_plugin_usage.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) -o $@ $(LDFLAGS)

run_plugin_usage: test_plugin_usage
	@echo "\n=== Testing Physics Plugins Usage ==="
	./test_plugin_usage

clean:
	@echo "Cleaning object files..."
	rm -f $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(INPUT_MANAGER_OBJ)
	rm -f test_render test_systems_load

fclean: clean
	@echo "Removing all generated files..."
	rm -rf LibEngine

run: all
	@echo "\n=== Running test_render ==="
	./test_render

# Test physics systems
test_physics: GameEngine/Physics/Systems/PhysicsSystem.cpp GameEngine/Physics/Systems/DestroySystem.cpp GameEngine/Physics/Systems/Shooter.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ)
	@echo "🔧 Building physics systems test..."
	$(CXX) $(CXXFLAGS) -o test_physics_systems tests/test_physics_systems.cpp \
		GameEngine/Physics/Systems/PhysicsSystem.cpp \
		GameEngine/Physics/Systems/DestroySystem.cpp \
		GameEngine/Physics/Systems/Shooter.cpp \
		$(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(LDFLAGS)
	@echo "✅ Physics test built successfully"

run_physics: test_physics
	@echo "\n=== Running Physics Systems Tests ==="
	./test_physics_systems

# Manual physics test (simpler, more visual)
manual_physics: GameEngine/Physics/Systems/PhysicsSystem.cpp GameEngine/Physics/Systems/DestroySystem.cpp GameEngine/Physics/Systems/Shooter.cpp $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ)
	@echo "🔧 Building manual physics test..."
	$(CXX) $(CXXFLAGS) -o manual_physics_test tests/manual_physics_test.cpp \
		GameEngine/Physics/Systems/PhysicsSystem.cpp \
		GameEngine/Physics/Systems/DestroySystem.cpp \
		GameEngine/Physics/Systems/Shooter.cpp \
		$(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(LDFLAGS)
	@echo "✅ Manual physics test built successfully"

run_manual: manual_physics
	@echo "\n=== Running Manual Physics Tests ==="
	./manual_physics_test

# Simplified ECS test (works with existing components)
test_ecs: $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(COMPONENT_OBJ)
	@echo "🔧 Building simplified ECS test..."
	$(CXX) $(CXXFLAGS) -o test_simplified_ecs tests/test_simplified_ecs.cpp \
		$(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(COMPONENT_OBJ) $(LDFLAGS)
	@echo "✅ Simplified ECS test built successfully"

run_ecs: test_ecs
	@echo "\n=== Running Simplified ECS Tests ==="
	./test_simplified_ecs

# Minimal registry test (no complex components)
test_minimal: $(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ)
	@echo "🔧 Building minimal registry test..."
	$(CXX) $(CXXFLAGS) -o test_minimal_registry tests/test_minimal_registry.cpp \
		$(REGISTRY_OBJ) $(INSTANTIATIONS_OBJ) $(LDFLAGS)
	@echo "✅ Minimal registry test built successfully"

run_minimal: test_minimal
	@echo "\n=== Running Minimal Registry Test ==="
	./test_minimal_registry

# Physics systems demonstration (no ECS dependencies)
demo_physics:
	@echo "🔧 Building physics systems demonstration..."
	$(CXX) $(CXXFLAGS) -o physics_demo tests/physics_demo.cpp
	@echo "✅ Physics demo built successfully"

run_demo: demo_physics
	@echo "\n=== Running Physics Systems Demonstration ==="
	./physics_demo

help:
	@echo "Available targets:"
	@echo "  all           - Build everything (default)"
	@echo "  plugins       - Build only the .so plugins"
	@echo "  test_render   - Build the main test executable"
	@echo "  test_plugins  - Test that plugins load correctly"
	@echo "  clean         - Remove object files"
	@echo "  fclean        - Remove all generated files"
	@echo "  run           - Build and run test_render"