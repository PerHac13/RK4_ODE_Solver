#pragma once
#include <SDL.h>

class AppWindow
{
public:
    AppWindow();
    ~AppWindow();

    bool init(const char *title, int width, int height);
    void mainLoop();
    void shutdown();

private:
    SDL_Window *window;
    SDL_GLContext glContext;
    bool running;
};
