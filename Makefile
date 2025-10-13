CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC -I.
LDFLAGS = -ldl
SFML_FLAGS = -lsfml-graphics -lsfml-window -lsfml-system

# Sources Registry
REGISTRY_SRC = GameEngine/Registry/Registry.cpp \
               GameEngine/Registry/SystemLoader.cpp \
               GameEngine/Registry/ComponentInstantiations.cpp

# Sources States
STATE_SRC = RType-Game/States/GameStateManager.cpp \
            RType-Game/States/MenuState.cpp \
            RType-Game/States/PlayingState.cpp

# Sources Input Manager
INPUT_MANAGER_SRC = GameEngine/Graphic/Systems/InputMapper.cpp \
                    GameEngine/Graphic/Systems/InputManager.cpp

# Objets
REGISTRY_OBJ = $(REGISTRY_SRC:.cpp=.o)
STATE_OBJ = $(STATE_SRC:.cpp=.o)
INPUT_MANAGER_OBJ = $(INPUT_MANAGER_SRC:.cpp=.o)

# Plugins
RENDER_SO = LibEngine/Systems/render_system.so
INPUT_SO = LibEngine/Systems/input_system.so
BACKEND_SO = LibEngine/Backends/sfml_backend.so
PHYSICS_SO = LibEngine/Systems/physics_system.so
COLLISION_SO = LibEngine/Systems/collision_system.so

.PHONY: all clean plugins game run fclean re

all: plugins game

plugins: $(RENDER_SO) $(INPUT_SO) $(BACKEND_SO) $(PHYSICS_SO) $(COLLISION_SO)
	@echo "✅ All plugins built"

# Render System Plugin
$(RENDER_SO): GameEngine/Graphic/Systems/Render_system.cpp GameEngine/Registry/ComponentInstantiations.o
	@mkdir -p LibEngine/Systems
	@echo "Building render system plugin..."
	$(CXX) -shared $(CXXFLAGS) $^ -o $@

# Input System Plugin
$(INPUT_SO): GameEngine/Graphic/Systems/Input_system.cpp $(INPUT_MANAGER_OBJ)
	@mkdir -p LibEngine/Systems
	@echo "Building input system plugin..."
	$(CXX) -shared $(CXXFLAGS) $^ -o $@

# SFML Backend Plugin
$(BACKEND_SO): GameEngine/Graphic/back_lib/SFMLBackend.cpp
	@mkdir -p LibEngine/Backends
	@echo "Building SFML backend plugin..."
	$(CXX) -shared $(CXXFLAGS) $< -o $@ $(SFML_FLAGS)

# Physics System Plugin - Linker toute la Registry
$(PHYSICS_SO): GameEngine/Physics/Systems/PhysicsSystem.cpp $(REGISTRY_SRC)
	@mkdir -p LibEngine/Systems
	@echo "Building physics system plugin..."
	$(CXX) -shared $(CXXFLAGS) $^ -o $@

# Collision System Plugin - Linker toute la Registry
$(COLLISION_SO): GameEngine/Physics/Systems/ColliderPhysic.cpp $(REGISTRY_SRC)
	@mkdir -p LibEngine/Systems
	@echo "Building collision system plugin..."
	$(CXX) -shared $(CXXFLAGS) $^ -o $@

# Compilation des fichiers objets
%.o: %.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Exécutable principal
game: plugins Client/main_game.cpp $(REGISTRY_OBJ) $(STATE_OBJ) $(INPUT_MANAGER_OBJ)
	@echo "Building game executable..."
	$(CXX) $(CXXFLAGS) Client/main_game.cpp $(REGISTRY_OBJ) $(STATE_OBJ) $(INPUT_MANAGER_OBJ) -o rtype_game $(LDFLAGS)
	@echo "✅ Game built successfully!"

run: all
	@echo "\n=== Running R-Type Game ==="
	./rtype_game

clean:
	@echo "Cleaning object files..."
	rm -f $(REGISTRY_OBJ) $(STATE_OBJ) $(INPUT_MANAGER_OBJ)
	rm -f rtype_game

fclean: clean
	@echo "Removing all generated files..."
	rm -rf LibEngine

re: fclean all