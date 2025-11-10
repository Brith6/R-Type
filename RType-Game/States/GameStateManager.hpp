#ifndef GAMESTATEMANAGER_HPP_
#define GAMESTATEMANAGER_HPP_

#include <memory>
#include <stack>

enum class GameState {
    MENU,
    LOBBY,
    PLAYING,
    PAUSED,
    GAME_OVER,
    SETTINGS,
    QUIT
};

class IState {
public:
    virtual ~IState() = default;
    virtual void enter() = 0;
    virtual void exit() = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render() = 0;
    virtual GameState getNextState() const = 0;
};

class GameStateManager {
private:
    std::stack<std::unique_ptr<IState>> _states;
    GameState _currentState;
    bool _running;

public:
    GameStateManager();
    void pushState(std::unique_ptr<IState> state);
    void popState();
    void changeState(std::unique_ptr<IState> state);
    void update(float deltaTime);
    void render();
    bool isRunning() const;
    bool isEmpty() const { return _states.empty(); }
    GameState getCurrentState() const;
    void setCurrentState(GameState state);
};

#endif
