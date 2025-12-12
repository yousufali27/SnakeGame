#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/System.hpp>
#include <iostream>

using namespace sf;

int main() {
    // Create the main window
    RenderWindow window(VideoMode(800, 600), "SFML Test - Move the Rectangle");

    // Set frame rate limit
    window.setFramerateLimit(60);

    // Create a shape (rectangle)
    RectangleShape player(Vector2f(100.f, 60.f));
    player.setFillColor(Color::Blue);
    player.setPosition(350.f, 270.f);

    // Create a font and text (make sure arial.ttf exists or change path)
    Font font;
    if (!font.loadFromFile("arial.ttf")) {
        std::cout << "Could not load font file!\n";
    }

    Text text;
    text.setFont(font);
    text.setString("Use arrow keys to move the rectangle");
    text.setCharacterSize(20);
    text.setFillColor(Color::White);
    text.setPosition(150.f, 20.f);

    // Game loop
    while (window.isOpen()) {
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed)
                window.close();
        }

        // Move the rectangle using arrow keys
        if (Keyboard::isKeyPressed(Keyboard::Left))
            player.move(-5.f, 0.f);
        if (Keyboard::isKeyPressed(Keyboard::Right))
            player.move(5.f, 0.f);
        if (Keyboard::isKeyPressed(Keyboard::Up))
            player.move(0.f, -5.f);
        if (Keyboard::isKeyPressed(Keyboard::Down))
            player.move(0.f, 5.f);

        // Change color with space bar
        if (Keyboard::isKeyPressed(Keyboard::Space))
            player.setFillColor(Color::Green);

        // Clear screen
        window.clear(Color(30, 30, 30)); // dark gray background

        // Draw everything
        window.draw(text);
        window.draw(player);

        // Display the window
        window.display();
    }

    return 0;
}
