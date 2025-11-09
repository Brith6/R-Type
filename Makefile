CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC -I.
LDFLAGS = -ldl
SFML_FLAGS = -lsfml-graphics -lsfml-window -lsfml-system
BOOST_FLAGS = -lboost_system -lboost_thread -pthread
LZ4_FLAGS = -llz4
ZLIB_FLAGS = -lz

# ============================================
# NETWORKING - SERVER & CLIENT
# ============================================

# Packet implementations
PACKET_SRC = RType-Game/Packets/InputPacket.cpp \
             RType-Game/Packets/GameStatePacket.cpp \
             RType-Game/Packets/RTypeGame.cpp \
             RType-Game/Packets/LobbyPacket.cpp \
             RType-Game/Packets/AckPacket.cpp \
             RType-Game/Packets/SpawnPacket.cpp \
             RType-Game/Packets/DestroyPacket.cpp \
             RType-Game/GameServer.cpp

# Game states (needed by RTypeGame)
GAME_STATE_SRC = RType-Game/States/GameStateManager.cpp \
                 RType-Game/States/MenuState.cpp \
                 RType-Game/States/PlayingState.cpp

# Server sources
SERVER_SRC = Networking/server/main.cpp \
             Networking/server/ServerHub.cpp \
             Networking/server/ServerRoom.cpp \
             Networking/server/Room.cpp \
             Networking/server/RoomManager.cpp \
             Networking/PacketsManager.cpp \
             Networking/Signal.cpp \
             Networking/compress.cpp \
             Networking/encrypt.cpp \
             $(PACKET_SRC) \
             $(GAME_STATE_SRC) \
             $(REGISTRY_SRC) \
             $(INPUT_MANAGER_SRC)

# Client sources
CLIENT_SRC = Networking/client/main.cpp \
             Networking/client/ClientRoom.cpp \
             Networking/PacketsManager.cpp \
             Networking/Signal.cpp \
             Networking/compress.cpp \
             Networking/encrypt.cpp \
             $(PACKET_SRC) \
             $(GAME_STATE_SRC) \
             $(REGISTRY_SRC) \
             $(INPUT_MANAGER_SRC)

# Server & Client objects
SERVER_OBJ = $(SERVER_SRC:.cpp=.o)
CLIENT_OBJ = $(CLIENT_SRC:.cpp=.o)

# Binaries
SERVER_BIN = r-type_server
CLIENT_BIN = r-type_client

# ============================================
# GAME ENGINE - GAME CLIENT
# ============================================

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

# Game executable
GAME_BIN = rtype_game

.PHONY: all clean plugins game server client network run_server run_client run fclean re

# Build everything: network binaries + game + plugins
all: network plugins game

# Build only network components (server + client)
network: server client

# ============================================
# NETWORK BINARIES
# ============================================

# Server binary
server: $(SERVER_BIN)
	@echo "✅ Server built successfully!"

$(SERVER_BIN): $(SERVER_OBJ)
	@echo "🔗 Linking server..."
	$(CXX) $(CXXFLAGS) $^ -o $@ $(BOOST_FLAGS) $(LZ4_FLAGS) $(ZLIB_FLAGS) $(SFML_FLAGS)

# Client binary
client: $(CLIENT_BIN)
	@echo "✅ Client built successfully!"

$(CLIENT_BIN): $(CLIENT_OBJ)
	@echo "🔗 Linking client..."
	$(CXX) $(CXXFLAGS) $^ -o $@ $(BOOST_FLAGS) $(LZ4_FLAGS) $(ZLIB_FLAGS)

# ============================================
# GAME ENGINE PLUGINS
# ============================================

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

# ============================================
# GAME EXECUTABLE
# ============================================

game: $(GAME_BIN)
	@echo "✅ Game built successfully!"

$(GAME_BIN): plugins Client/main_game.cpp $(REGISTRY_OBJ) $(STATE_OBJ) $(INPUT_MANAGER_OBJ)
	@echo "🔗 Building game executable..."
	$(CXX) $(CXXFLAGS) Client/main_game.cpp $(REGISTRY_OBJ) $(STATE_OBJ) $(INPUT_MANAGER_OBJ) -o $@ $(LDFLAGS)

# ============================================
# RUN COMMANDS
# ============================================

run: all
	@echo "\n=== Running R-Type Game ==="
	./$(GAME_BIN)

run_server: server
	@echo "\n=== Starting R-Type Server ==="
	./$(SERVER_BIN)

run_client: client
	@echo "\n=== Starting R-Type Network Client ==="
	./$(CLIENT_BIN)

# ============================================
# CLEAN
# ============================================

clean:
	@echo "🧹 Cleaning object files..."
	rm -f $(REGISTRY_OBJ) $(STATE_OBJ) $(INPUT_MANAGER_OBJ)
	rm -f $(SERVER_OBJ) $(CLIENT_OBJ)

fclean: clean
	@echo "🗑️  Removing all binaries and plugins..."
	rm -f $(GAME_BIN) $(SERVER_BIN) $(CLIENT_BIN)
re: fclean all