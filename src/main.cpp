#include "engine.hpp"

// Window Setup
const char *TITLE = "OpenGL Template";
const sf::Vector2i SIZE = {160, 120}; // pixel grid size (like the Doom tutorial's SW x SH)
const int SCALE = 4;                  // each grid pixel is SCALE x SCALE real pixels -> 640x480 window

sf::Vector2i movingPixel = {100, 100}; // Draw a pixel, that will move

void setup()
{
}

void update(float dt)
{
    movingPixel.x += 1; // Move the pixel to the right at 10 pixels per second
    if (movingPixel.x >= screenWidth())
        movingPixel.x = 0; // Wrap around when it goes off the right edge
}

void draw()
{
    clear(sf::Color(20, 20, 20));

    // Example: a color gradient across the screen
    for (int y = 0; y < 20; y++)
        for (int x = 0; x < screenWidth(); x++)
        {
            std::uint8_t t = std::uint8_t(x * 255 / screenWidth());
            pixel(x, y, sf::Color(t, 100, 255 - t));
        }

    pixel(movingPixel.x, movingPixel.y, sf::Color::Green);

    // Example: highlight the pixel under the mouse
    sf::Vector2i m = mousePixel();
    pixel(m.x, m.y, sf::Color::White);
}

// ===========================================================================
int main()
{
    return run(TITLE, SIZE, SCALE, {setup, update, draw});
}
