#include <glad/gl.h> // include glad before anything else that touches GL
#include "engine.hpp"

#include <algorithm>
#include <iostream>
#include <optional>
#include <vector>

// ---------------------------------------------------------------------------
// How it works:
//   pixel() writes into a CPU-side buffer. Once per frame the buffer is
//   uploaded to a texture, and a single triangle covering the window draws it
//   with nearest-neighbour filtering, so every "pixel" becomes a crisp square.
// ---------------------------------------------------------------------------

namespace
{
    int gWidth = 0;
    int gHeight = 0;
    std::vector<std::uint8_t> gPixels; // RGB, row 0 = top of the screen
    sf::Window *gWindow = nullptr;
    sf::Clock gClock;
    struct
    {
        int x, y, w, h;
    } gViewport; // where the image sits in the window (GL coords, y from bottom)

    const char *kVertexShader = R"(
        #version 330 core
        out vec2 vUV;
        void main()
        {
            // One oversized triangle that covers the screen, no vertex buffer needed
            vec2 pos = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
            vUV = vec2(pos.x, 1.0 - pos.y);   // flip so row 0 of the buffer is at the top
            gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
        }
    )";

    const char *kFragmentShader = R"(
        #version 330 core
        in vec2 vUV;
        out vec4 fragColor;
        uniform sampler2D uScreen;
        void main()
        {
            fragColor = texture(uScreen, vUV);
        }
    )";

    GLuint compileShader(GLenum type, const char *src)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);

        GLint ok = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            std::cerr << "Shader compile error:\n"
                      << log << "\n";
        }
        return shader;
    }

    GLuint createProgram()
    {
        GLuint vs = compileShader(GL_VERTEX_SHADER, kVertexShader);
        GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
        GLuint program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);

        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            char log[1024];
            glGetProgramInfoLog(program, sizeof(log), nullptr, log);
            std::cerr << "Program link error:\n"
                      << log << "\n";
        }
        return program;
    }

    // Keep pixels square when the window is resized: scale by a whole number
    // if possible and center the image, leaving black bars around it.
    void updateViewport(sf::Vector2u windowSize)
    {
        int scale = std::max(1, std::min(int(windowSize.x) / gWidth, int(windowSize.y) / gHeight));
        int w = gWidth * scale;
        int h = gHeight * scale;
        int x = (int(windowSize.x) - w) / 2;
        int y = (int(windowSize.y) - h) / 2;
        gViewport = {x, y, w, h};
        glViewport(x, y, w, h);
    }
}

void pixel(int x, int y, sf::Color c)
{
    if (x < 0 || y < 0 || x >= gWidth || y >= gHeight)
        return;
    std::size_t i = (std::size_t(y) * gWidth + x) * 3;
    gPixels[i + 0] = c.r;
    gPixels[i + 1] = c.g;
    gPixels[i + 2] = c.b;
}

void clear(sf::Color c)
{
    for (std::size_t i = 0; i < gPixels.size(); i += 3)
    {
        gPixels[i + 0] = c.r;
        gPixels[i + 1] = c.g;
        gPixels[i + 2] = c.b;
    }
}

int screenWidth() { return gWidth; }
int screenHeight() { return gHeight; }

bool keyDown(sf::Keyboard::Key key)
{
    return gWindow && gWindow->hasFocus() && sf::Keyboard::isKeyPressed(key);
}

sf::Vector2i mousePixel()
{
    if (!gWindow)
        return {-1, -1};
    sf::Vector2i m = sf::Mouse::getPosition(*gWindow);
    // glViewport's y is measured from the bottom, SFML's mouse y from the top
    int top = int(gWindow->getSize().y) - (gViewport.y + gViewport.h);
    int x = (m.x - gViewport.x) * gWidth / gViewport.w;
    int y = (m.y - top) * gHeight / gViewport.h;
    if (m.x < gViewport.x || m.y < top || x >= gWidth || y >= gHeight)
        return {-1, -1};
    return {x, y};
}

float timeSeconds() { return gClock.getElapsedTime().asSeconds(); }

int run(const char *title, sf::Vector2i size, int scale, Game game)
{
    const int width = size.x;
    const int height = size.y;
    gWidth = width;
    gHeight = height;
    gPixels.assign(std::size_t(width) * height * 3, 0);

    // Ask SFML for a modern OpenGL context
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;

    sf::Window window(sf::VideoMode({unsigned(width * scale), unsigned(height * scale)}), title,
                      sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    gWindow = &window;
    if (!window.setActive(true))
    {
        std::cerr << "Failed to activate GL context\n";
        return 1;
    }

    // Load OpenGL functions through SFML's context
    if (!gladLoadGL(sf::Context::getFunction))
    {
        std::cerr << "Failed to load OpenGL\n";
        return 1;
    }

    GLuint program = createProgram();

    // Core profile requires a bound VAO even when the vertex shader makes its own vertices
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);

    // The texture the pixel buffer gets copied into each frame
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); // crisp, blocky pixels
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // RGB rows aren't 4-byte aligned
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, gPixels.data());

    updateViewport(window.getSize());

    if (game.setup)
        game.setup();

    sf::Clock frameClock;
    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
            else if (const auto *resized = event->getIf<sf::Event::Resized>())
                updateViewport(resized->size);
            else if (const auto *key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
            }
        }
        if (!window.isOpen())
            break;

        float dt = frameClock.restart().asSeconds();
        if (game.update)
            game.update(dt);
        if (game.draw)
            game.draw();

        // Black bars around the image
        glViewport(0, 0, window.getSize().x, window.getSize().y);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glViewport(gViewport.x, gViewport.y, gViewport.w, gViewport.h);

        // Upload this frame's pixels and draw them
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, gPixels.data());
        glUseProgram(program);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        window.display();
    }

    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    gWindow = nullptr;
    return 0;
}
