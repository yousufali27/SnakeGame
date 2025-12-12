#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <time.h>
#include <fstream>
#include <iostream>

using namespace sf;
using namespace std;

// --- Constants ---
const int N = 40;                 // Grid blocks horizontally
const int M = 30;                 // Grid blocks vertically
const int size = 20;              // Block size in pixels
const int UI_OFFSET = 50;         // Space for HUD
const int w = size * N;           // Window width
const int h = size * M + UI_OFFSET; // Window height

// --- Custom Colors ---
const Color PAPER_COLOR(185, 209, 235);
const Color LINE_COLOR(63, 6, 196);
const Color SNAKE_HEAD_COLOR(75, 0, 130);
const Color SNAKE_BODY_COLOR(186, 85, 211);
const Color FRUIT_TEXT_COLOR(0, 0, 0);
const Color BORDER_CELL_COLOR(0, 0, 0); // black border cells

// --- Global Variables ---
int dir = 0;
int num = 4;
int score = 0;
int highScore = 0;
int lives = 3;

struct SnakeSegment { int x, y; } s[100];
struct Fruit { int x, y; } f;

// --- Game States ---
enum GameState { MENU, GAME, GAME_OVER, SHOW_SCORES };
GameState state = MENU;

// --- Helper Functions ---
bool isHover(Text& text, RenderWindow& window) {
    Vector2i pixelPos = Mouse::getPosition(window);
    Vector2f worldPos = window.mapPixelToCoords(pixelPos);
    FloatRect bounds = text.getGlobalBounds();
    return bounds.contains(worldPos);
}

void loadHighScore() {
    ifstream file("highscore.txt");
    if (file.is_open()) { file >> highScore; file.close(); }
}

void saveHighScore() {
    if (score > highScore) {
        highScore = score;
        ofstream file("highscore.txt");
        if (file.is_open()) { file << highScore; file.close(); }
    }
}

void resetGame() {
    dir = 0;
    num = 4;
    score = 0;

    // Start head roughly center (safe area)
    s[0].x = N / 2;
    s[0].y = M / 2;

    // Initialize all segments to head position to avoid garbage on first Tick
    for (int i = 1; i < 100; ++i) {
        s[i].x = s[0].x;
        s[i].y = s[0].y;
    }

    // Fruit spawn inside safe area (not on border cells)
    f.x = rand() % (N - 2) + 1;
    f.y = rand() % (M - 2) + 1;
}

// --- Logic Function ---
void Tick(sf::Sound &eatSound) {
    // Move body
    for (int i = num; i > 0; --i) {
        s[i].x = s[i - 1].x;
        s[i].y = s[i - 1].y;
    }

    // Move head by direction
    if (dir == 0) s[0].y += 1;
    if (dir == 1) s[0].x -= 1;
    if (dir == 2) s[0].x += 1;
    if (dir == 3) s[0].y -= 1;

    // Boundary collision (if hit outer border)
    if (s[0].x == 0 || s[0].x == N - 1 || s[0].y == 0 || s[0].y == M - 1) {
        lives--;
        if (lives <= 0) {
            saveHighScore();
            state = GAME_OVER;
        } else {
            // Respawn snake in center and reset length
            s[0].x = N / 2;
            s[0].y = M / 2;
            num = 4;
            // reinitialize body positions
            for (int i = 1; i < 100; ++i) {
                s[i].x = s[0].x;
                s[i].y = s[0].y;
            }
        }
        return;
    }

    // Eat Fruit
    if ((s[0].x == f.x) && (s[0].y == f.y)) {
        num++;
        if (eatSound.getBuffer() != nullptr) // safe check
            eatSound.play();

        score += 10;
        if (score % 100 == 0 && score != 0) {
            if (lives + 1 <= 3) lives++;
        }

        // New fruit in safe area
        f.x = rand() % (N - 2) + 1;
        f.y = rand() % (M - 2) + 1;
    }

    // Self Collision
    for (int i = 1; i < num; i++) {
        if (s[0].x == s[i].x && s[0].y == s[i].y) {
            lives--;
            if (lives <= 0) {
                saveHighScore();
                state = GAME_OVER;
            } else {
                s[0].x = N / 2;
                s[0].y = M / 2;
                num = 4;
                for (int j = 1; j < 100; ++j) {
                    s[j].x = s[0].x;
                    s[j].y = s[0].y;
                }
            }
            break;
        }
    }
}

int main() {
    srand(static_cast<unsigned>(time(0)));
    loadHighScore();

    RenderWindow window(VideoMode(w, h), "Snake Game");
    window.setFramerateLimit(60);

    // --- Font & Image Loading ---
    Font font;
    if (!font.loadFromFile("arial.ttf")) {
        cout << "Error: arial.ttf not found!" << endl;
        // continue anyway (text might not draw)
    }

    // Apple Texture (Food)
    Texture fruitTexture;
    Sprite fruitSprite;
    if (!fruitTexture.loadFromFile("apple.png")) {
        cout << "Warning: apple.png not found! Fruit will not show." << endl;
    } else {
        fruitSprite.setTexture(fruitTexture);
        const float FOOD_SCALE_FACTOR = 1.0f;
        if (fruitTexture.getSize().x > 0) {
            fruitSprite.setScale((FOOD_SCALE_FACTOR * size) / fruitTexture.getSize().x,
                                 (FOOD_SCALE_FACTOR * size) / fruitTexture.getSize().y);
        }
    }

    // Heart Texture (Lives)
    Texture heartTexture;
    Sprite heartSprite;
    if (!heartTexture.loadFromFile("heart.png")) {
        cout << "Warning: heart.png not found! Using text for lives." << endl;
    } else {
        heartSprite.setTexture(heartTexture);
        const float HEART_SIZE = 30.f;
        if (heartTexture.getSize().x > 0) {
            heartSprite.setScale(HEART_SIZE / heartTexture.getSize().x, HEART_SIZE / heartTexture.getSize().y);
        }
    }

    // --- Asset Setup (Shapes) ---
    RectangleShape snakeBlock(Vector2f(size, size));

    // Grid line templates
    RectangleShape line(Vector2f(w, 1)); line.setFillColor(LINE_COLOR);
    RectangleShape vLine(Vector2f(1, size * M)); vLine.setFillColor(LINE_COLOR);

    // Scoreboard Background
    RectangleShape scoreBoardBg(Vector2f(w, UI_OFFSET));
    scoreBoardBg.setFillColor(Color(220, 220, 220));

    // --- UI Text Objects ---
    Text titleText("SNAKE GAME", font, 40);
    titleText.setPosition(w / 2 - titleText.getGlobalBounds().width / 2, 20);
    titleText.setFillColor(Color::Black);

    Text btnNewGame("New Game", font, 25);
    btnNewGame.setPosition(w / 2 - btnNewGame.getGlobalBounds().width / 2, 150);

    Text btnHighScore("High Score", font, 25);
    btnHighScore.setPosition(w / 2 - btnHighScore.getGlobalBounds().width / 2, 200);

    Text btnExit("Exit", font, 25);
    btnExit.setPosition(w / 2 - btnExit.getGlobalBounds().width / 2, 250);

    Text gameOverText("GAME OVER", font, 40);
    gameOverText.setPosition(w / 2 - gameOverText.getGlobalBounds().width / 2, 50);
    gameOverText.setFillColor(Color::Red);

    Text scoreDisplay("", font, 20);
    Text highScoreDisplay("", font, 20);

    Clock clock;
    float timer = 0, delay = 0.1f;

    // Load eat sound (optional)
    SoundBuffer eatBuffer;
    Sound eatSound;
    if (!eatBuffer.loadFromFile("eat.wav")) {
        cout << "Warning: eat.wav not found! No eat sound will play." << endl;
    } else {
        eatSound.setBuffer(eatBuffer);
    }

    // Initialize game positions before loop
    resetGame();

    // --- Main Loop ---
    while (window.isOpen()) {
        float time = clock.getElapsedTime().asSeconds();
        clock.restart();
        timer += time;

        Event e;
        while (window.pollEvent(e)) {
            if (e.type == Event::Closed) window.close();

            if (e.type == Event::Resized) {
                View view(FloatRect(0.f, 0.f, static_cast<float>(w), static_cast<float>(h)));
                window.setView(view);
            }

            if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left) {
                if (state == MENU) {
                    if (isHover(btnNewGame, window)) { lives = 3; resetGame(); state = GAME; }
                    if (isHover(btnHighScore, window)) state = SHOW_SCORES;
                    if (isHover(btnExit, window)) window.close();
                } else if (state == GAME_OVER) {
                    if (isHover(btnNewGame, window)) { lives = 3; resetGame(); state = GAME; }
                    if (isHover(btnExit, window)) window.close();
                } else if (state == SHOW_SCORES) { state = MENU; }
            }
        }

        // Keyboard Input and Tick Logic
        if (state == GAME) {
            if (Keyboard::isKeyPressed(Keyboard::Left) && dir != 2) dir = 1;
            if (Keyboard::isKeyPressed(Keyboard::Right) && dir != 1) dir = 2;
            if (Keyboard::isKeyPressed(Keyboard::Up) && dir != 0) dir = 3;
            if (Keyboard::isKeyPressed(Keyboard::Down) && dir != 3) dir = 0;

            if (timer > delay) {
                timer = 0;
                Tick(eatSound);
            }
        }

        // --- DRAWING ---
        window.clear(PAPER_COLOR);

        if (state == MENU) {
            window.draw(titleText);

            btnNewGame.setFillColor(isHover(btnNewGame, window) ? Color::Black : Color::Red);
            btnHighScore.setFillColor(isHover(btnHighScore, window) ? Color::Black : Color::Red);
            btnExit.setFillColor(isHover(btnExit, window) ? Color::Black : Color::Red);

            window.draw(btnNewGame);
            window.draw(btnHighScore);
            window.draw(btnExit);
        }
        else if (state == GAME) {
            // Scoreboard
            window.draw(scoreBoardBg);

            scoreDisplay.setString("SCORE: " + to_string(score));
            scoreDisplay.setPosition(10, 15);
            scoreDisplay.setFillColor(FRUIT_TEXT_COLOR);
            window.draw(scoreDisplay);

            highScoreDisplay.setString("HIGH SCORE: " + to_string(highScore));
            highScoreDisplay.setPosition(w / 2 - highScoreDisplay.getGlobalBounds().width / 2, 15);
            highScoreDisplay.setFillColor(FRUIT_TEXT_COLOR);
            window.draw(highScoreDisplay);

            // Draw Lives Icons
            const float startX = w - 100.f;
            const float spacing = 35.f;

            if (heartTexture.getSize().x > 0) {
                for (int i = 0; i < lives; i++) {
                    heartSprite.setPosition(startX + i * spacing, 15.f);
                    window.draw(heartSprite);
                }
            } else {
                Text fallbackLives("LIVES: " + to_string(lives), font, 20);
                fallbackLives.setPosition(w - fallbackLives.getGlobalBounds().width - 10, 15);
                fallbackLives.setFillColor(Color::Red);
                window.draw(fallbackLives);
            }

            // Grid lines (inner safe area)
            for (int i = 1; i < M - 1; i++) {
                line.setPosition(size, i * size + UI_OFFSET);
                line.setSize(Vector2f(w - 2 * size, 1));
                window.draw(line);
            }
            for (int i = 1; i < N - 1; i++) {
                vLine.setPosition(i * size, size + UI_OFFSET);
                vLine.setSize(Vector2f(1, M * size - 2 * size));
                window.draw(vLine);
            }

            // Border cells
            for (int x = 0; x < N; x++) {
                for (int y = 0; y < M; y++) {
                    if (x == 0 || x == N - 1 || y == 0 || y == M - 1) {
                        snakeBlock.setFillColor(BORDER_CELL_COLOR);
                        snakeBlock.setPosition(x * size, y * size + UI_OFFSET);
                        window.draw(snakeBlock);
                    }
                }
            }

            // Draw Snake
            for (int i = 0; i < num; i++) {
                if (i == 0) snakeBlock.setFillColor(SNAKE_HEAD_COLOR);
                else snakeBlock.setFillColor(SNAKE_BODY_COLOR);

                snakeBlock.setPosition(s[i].x * size, s[i].y * size + UI_OFFSET);
                window.draw(snakeBlock);
            }

            // Draw Fruit
            if (fruitTexture.getSize().x > 0) {
                fruitSprite.setPosition(f.x * size, f.y * size + UI_OFFSET);
                window.draw(fruitSprite);
            } else {
                // draw fallback fruit square
                RectangleShape fruitRect(Vector2f(size, size));
                fruitRect.setFillColor(Color::Red);
                fruitRect.setPosition(f.x * size, f.y * size + UI_OFFSET);
                window.draw(fruitRect);
            }
        }
        else if (state == GAME_OVER) {
            window.draw(gameOverText);
            scoreDisplay.setString("Final Score: " + to_string(score) + " | High Score: " + to_string(highScore));
            scoreDisplay.setPosition(w / 2 - scoreDisplay.getGlobalBounds().width / 2, 120);
            window.draw(scoreDisplay);

            btnNewGame.setPosition(w / 2 - btnNewGame.getGlobalBounds().width / 2, 200);
            btnExit.setPosition(w / 2 - btnExit.getGlobalBounds().width / 2, 250);

            btnNewGame.setFillColor(isHover(btnNewGame, window) ? Color::Black : Color::Red);
            btnExit.setFillColor(isHover(btnExit, window) ? Color::Black : Color::Red);

            window.draw(btnNewGame);
            window.draw(btnExit);
        }
        else if (state == SHOW_SCORES) {
            Text highText("High Score: " + to_string(highScore), font, 30);
            highText.setPosition(w / 2 - highText.getGlobalBounds().width / 2, h / 2);

            Text backText("(Click to go back)", font, 15);
            backText.setPosition(w / 2 - backText.getGlobalBounds().width / 2, h / 2 + 50);

            window.draw(highText);
            window.draw(backText);
        }

        window.display();
    }

    return 0;
}
