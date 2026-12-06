#pragma once
// The engine handles the window, OpenGL, and getting your pixels onto the screen.
// You normally don't need to touch engine.hpp / engine.cpp — write your code in main.cpp.

#include <SFML/Window.hpp>   // gives you sf::Keyboard, sf::Mouse, etc.
#include <SFML/Graphics.hpp>    // gives you sf::Color

// Draw one pixel. (0, 0) is the TOP-LEFT corner, like SFML.
// Off-screen coordinates are ignored, so you don't need to bounds-check.
// Example: pixel(10, 20, sf::Color::Red) or pixel(10, 20, sf::Color(255, 128, 0))
void pixel(int x, int y, sf::Color c);

// Fill the whole screen with one color.
void clear(sf::Color c);

// Size of the pixel grid (not the window).
int screenWidth();
int screenHeight();

// True while the key is held down. Example: keyDown(sf::Keyboard::Key::W)
bool keyDown(sf::Keyboard::Key key);

// Mouse position in pixel-grid coordinates (-1, -1 if outside the image).
sf::Vector2i mousePixel();

// Seconds since the program started.
float timeSeconds();

struct Game
{
    void (*setup)()           = nullptr;  // runs once at the start
    void (*update)(float dt)  = nullptr;  // runs every frame, dt = seconds since last frame
    void (*draw)()            = nullptr;  // runs every frame after update
};

// Opens the window and runs the game loop until the window closes.
// The window is (width * scale) x (height * scale) real pixels.
int run(const char* title, sf::Vector2i size, int scale, Game game);
