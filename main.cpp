#include <SFML/Graphics.hpp>
#include <time.h>
#include <fstream>
#include <SFML/Audio.hpp>
#include <iostream>

using namespace sf;

// --- Constants ---
const int N = 40;                   // Grid blocks horizontally
const int M = 30;                   // Grid blocks vertically
const int size = 20;                // Block size in pixels
const int UI_OFFSET = 50;           // Space for HUD
const int w = size * N;             // Window width (480)
const int h = size * M + UI_OFFSET; // Updated Window height (540 + 60 = 600)

// --- Custom Colors ---245, 235, 200
const Color PAPER_COLOR(185, 209, 235);
const Color LINE_COLOR(63, 6, 196);
const Color SNAKE_HEAD_COLOR(75, 0, 130);
const Color SNAKE_BODY_COLOR(186, 85, 211);
const Color FRUIT_TEXT_COLOR(0, 0, 0);      // Black for text contrast
const Color BORDER_CELL_COLOR(72, 245, 66); // NEW: Solid Black for Border Cells

// --- Global Variables ---
int dir = 0;
int num = 4;
int score = 0;
int highScore = 0;
int lives = 3;

struct SnakeSegment
{
    int x, y;
} s[100];
struct Fruit
{
    int x, y;
} f;

// --- Game States ---
enum GameState
{
    MENU,
    GAME,
    GAME_OVER,
    SHOW_SCORES
};
GameState state = MENU;

// --- Helper Functions (isHover, High Score Management, resetGame) ---

bool isHover(Text &text, RenderWindow &window)
{
    Vector2i pixelPos = Mouse::getPosition(window);
    Vector2f worldPos = window.mapPixelToCoords(pixelPos);
    FloatRect bounds = text.getGlobalBounds();
    return bounds.contains(worldPos);
}

void loadHighScore()
{
    std::ifstream file("highscore.txt");
    if (file.is_open())
    {
        file >> highScore;
        file.close();
    }
}

void saveHighScore()
{
    if (score > highScore)
    {
        highScore = score;
        std::ofstream file("highscore.txt");
        if (file.is_open())
        {
            file << highScore;
            file.close();
        }
    }
}

void resetGame()
{
    dir = 0;
    num = 4;
    score = 0;
    // Start position must be inside the safe area (1 to N-2)
    s[0].x = N / 2;
    s[0].y = M / 2;
    // Fruit also must spawn inside the safe area (1 to N-2)
    f.x = rand() % (N - 2) + 1;
    f.y = rand() % (M - 2) + 1;
}

// --- Logic Function (UPDATED: Boundary Collision check uses N-1 and M-1) ---
void Tick()
{
    // Move body
    for (int i = num; i > 0; --i)
    {
        s[i].x = s[i - 1].x;
        s[i].y = s[i - 1].y;
    }

    // Move head
    if (dir == 0)
        s[0].y += 1;
    if (dir == 1)
        s[0].x -= 1;
    if (dir == 2)
        s[0].x += 1;
    if (dir == 3)
        s[0].y -= 1;

    // === Boundary Collision (Collision if coordinates hit 0 or N-1/M-1) ===
    if (s[0].x == 0 || s[0].x == N - 1 || s[0].y == 0 || s[0].y == M - 1)
    {
        lives--;
        if (lives <= 0)
        {
            saveHighScore();
            state = GAME_OVER;
        }
        else
        {
            // Respawn snake but keep game running
            s[0].x = N / 2;
            s[0].y = M / 2;
            // num = 4; // Reset snake length
        }
        return;
    }

    // Eat Fruit
    if ((s[0].x == f.x) && (s[0].y == f.y))
    {
        num++;

        // eatSound.play();
        score += 10;
        if (score % 100 == 0 && score != 0)
        {
            if (lives + 1 <= 3)
                lives++;
        }
        // Fruit spawns in the safe area
        f.x = rand() % (N - 2) + 1;
        f.y = rand() % (M - 2) + 1;


    }

    // Self Collision (Death)
    for (int i = 1; i < num; i++)
    {
        if (s[0].x == s[i].x && s[0].y == s[i].y)
        {
            lives--;
            if (lives <= 0)
            {
                saveHighScore();
                state = GAME_OVER;
            }
            else
            {
                s[0].x = N / 2;
                s[0].y = M / 2;
                num = 4;
            }
        }
    }
}

int main()
{
    srand(time(0));
    loadHighScore();

    RenderWindow window(VideoMode(w, h), "Snake Game");
    window.setFramerateLimit(60);

    // --- Font & Image Loading ---
    Font font;
    if (!font.loadFromFile("arial.ttf"))
    {
        std::cout << "Error: arial.ttf not found!" << std::endl;
        return -1;
    }

    // Apple Texture (Food)
    Texture fruitTexture;
    if (!fruitTexture.loadFromFile("apple.png"))
    {
        std::cout << "Error: apple.png not found!" << std::endl;
    }
    Sprite fruitSprite(fruitTexture);
    const float FOOD_SCALE_FACTOR = 1.0f; // <--- CHANGE THIS VALUE
    if (fruitTexture.getSize().x > 0)
    {
        fruitSprite.setScale((FOOD_SCALE_FACTOR * size) / fruitTexture.getSize().x,
                             (FOOD_SCALE_FACTOR * size) / fruitTexture.getSize().y);
    }
    // Heart Texture (Lives)
    Texture heartTexture;
    if (!heartTexture.loadFromFile("heart.png"))
    {
        std::cout << "Error: heart.png not found! Using text for lives." << std::endl;
    }
    Sprite heartSprite(heartTexture);
    const float HEART_SIZE = 30.f;
    if (heartTexture.getSize().x > 0)
    {
        heartSprite.setScale(HEART_SIZE / heartTexture.getSize().x, HEART_SIZE / heartTexture.getSize().y);
    }

    // --- Asset Setup (Shapes) ---
    RectangleShape snakeBlock(Vector2f(size, size));

    // Grid Lines (Horizontal and Vertical templates)
    RectangleShape line(Vector2f(w, 1));
    line.setFillColor(LINE_COLOR);
    RectangleShape vLine(Vector2f(1, size * M));
    vLine.setFillColor(LINE_COLOR);

    // Scoreboard Background
    RectangleShape scoreBoardBg(Vector2f(w, UI_OFFSET));
    scoreBoardBg.setFillColor(Color(220, 220, 220));

    // --- UI Text Objects ---
    Text titleText("SNAKE GAME", font, 40);
    titleText.setPosition(w / 2 - titleText.getGlobalBounds().width / 2, 50);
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
    float timer = 0, delay = 0.1;

    // --- Main Loop ---
    while (window.isOpen())
    {
        float time = clock.getElapsedTime().asSeconds();
        clock.restart();
        timer += time;

        Event e;
        while (window.pollEvent(e))
        {
            if (e.type == Event::Closed)
                window.close();

            if (e.type == Event::Resized)
            {
                View view(FloatRect(0.f, 0.f, (float)w, (float)h));
                window.setView(view);
            }

            if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
            {
                if (state == MENU)
                {
                    if (isHover(btnNewGame, window))
                    {
                        lives = 3;
                        resetGame();
                        state = GAME;
                    }
                    if (isHover(btnHighScore, window))
                        state = SHOW_SCORES;
                    if (isHover(btnExit, window))
                        window.close();
                }
                else if (state == GAME_OVER)
                {
                    if (isHover(btnNewGame, window))
                    {
                        lives = 3;
                        resetGame();
                        state = GAME;
                    }
                    if (isHover(btnExit, window))
                        window.close();
                }
                else if (state == SHOW_SCORES)
                {
                    state = MENU;
                }
            }
        }

        // Keyboard Input and Tick Logic
        if (state == GAME)
        {
            if (Keyboard::isKeyPressed(Keyboard::Left) && dir != 2)
                dir = 1;
            if (Keyboard::isKeyPressed(Keyboard::Right) && dir != 1)
                dir = 2;
            if (Keyboard::isKeyPressed(Keyboard::Up) && dir != 0)
                dir = 3;
            if (Keyboard::isKeyPressed(Keyboard::Down) && dir != 3)
                dir = 0;

            if (timer > delay)
            {
                timer = 0;
                Tick();
            }
        }

        // --- DRAWING ---
        window.clear(PAPER_COLOR);

        if (state == MENU)
        {
            window.draw(titleText);

            btnNewGame.setFillColor(isHover(btnNewGame, window) ? Color::Black : Color::Red);
            btnHighScore.setFillColor(isHover(btnHighScore, window) ? Color::Black : Color::Red);
            btnExit.setFillColor(isHover(btnExit, window) ? Color::Black : Color::Red);

            window.draw(btnNewGame);
            window.draw(btnHighScore);
            window.draw(btnExit);
        }
        else if (state == GAME)
        {

            // 1. Draw Scoreboard Background
            window.draw(scoreBoardBg);

            // 2. Draw Scoreboard Text (Score, High Score, Lives)
            scoreDisplay.setString("SCORE: " + std::to_string(score));
            scoreDisplay.setPosition(10, 15);
            scoreDisplay.setFillColor(FRUIT_TEXT_COLOR);
            window.draw(scoreDisplay);

            highScoreDisplay.setString("HIGH SCORE: " + std::to_string(highScore));
            highScoreDisplay.setPosition(w / 2 - highScoreDisplay.getGlobalBounds().width / 2, 15);
            highScoreDisplay.setFillColor(FRUIT_TEXT_COLOR);
            window.draw(highScoreDisplay);

            // 3. Draw Lives Icons (Heart Shape)
            const float startX = w - 100.f;
            const float spacing = 35.f;

            if (heartTexture.getSize().x > 0)
            {
                for (int i = 0; i < lives; i++)
                {
                    heartSprite.setPosition(startX + i * spacing, 15.f);
                    window.draw(heartSprite);
                }
            }
            else
            {
                // Fallback text
                Text fallbackLives("LIVES: " + std::to_string(lives), font, 20);
                fallbackLives.setPosition(w - fallbackLives.getGlobalBounds().width - 10, 15);
                fallbackLives.setFillColor(Color::Red);
                window.draw(fallbackLives);
            }

            // --- GRID AND GAME DRAWING ---

            // 4. Draw the Grid Lines (shifted down by UI_OFFSET)
            // Lines are only drawn for the inner safe area to avoid overlapping the border cells.
            for (int i = 1; i < M - 1; i++)
            {                                                 // Skip top and bottom rows
                line.setPosition(size, i * size + UI_OFFSET); // Start drawing after the left border cell
                line.setSize(Vector2f(w - 2 * size, 1));      // End drawing before the right border cell
                window.draw(line);
            }
            for (int i = 1; i < N - 1; i++)
            {                                                    // Skip left and right columns
                vLine.setPosition(i * size, size + UI_OFFSET);   // Start drawing after the top border cell
                vLine.setSize(Vector2f(1, M * size - 2 * size)); // End drawing before the bottom border cell
                window.draw(vLine);
            }

            // 5. Draw the Border Cells (Black Boxes)
            for (int x = 0; x < N; x++)
            {
                for (int y = 0; y < M; y++)
                {
                    // Check if the cell is on the outer boundary
                    if (x == 0 || x == N - 1 || y == 0 || y == M - 1)
                    {
                        snakeBlock.setFillColor(BORDER_CELL_COLOR);
                        snakeBlock.setPosition(x * size, y * size + UI_OFFSET);
                        window.draw(snakeBlock);
                    }
                }
            }

            // 6. Draw Snake (shifted down by UI_OFFSET)
            for (int i = 0; i < num; i++)
            {
                if (i == 0)
                {
                    snakeBlock.setFillColor(SNAKE_HEAD_COLOR);
                }
                else
                {
                    snakeBlock.setFillColor(SNAKE_BODY_COLOR);
                }

                snakeBlock.setPosition(s[i].x * size, s[i].y * size + UI_OFFSET);
                window.draw(snakeBlock);
            }

            // 7. Draw Fruit Image (shifted down by UI_OFFSET)
            if (fruitTexture.getSize().x > 0)
            {
                fruitSprite.setPosition(f.x * size, f.y * size + UI_OFFSET);
                window.draw(fruitSprite);
            }
        }
        else if (state == GAME_OVER)
        {
            window.draw(gameOverText);
            scoreDisplay.setString("Final Score: " + std::to_string(score) + " | High Score: " + std::to_string(highScore));
            scoreDisplay.setPosition(w / 2 - scoreDisplay.getGlobalBounds().width / 2, 120);
            window.draw(scoreDisplay);

            btnNewGame.setPosition(w / 2 - btnNewGame.getGlobalBounds().width / 2, 200);
            btnExit.setPosition(w / 2 - btnExit.getGlobalBounds().width / 2, 250);

            btnNewGame.setFillColor(isHover(btnNewGame, window) ? Color::Black : Color::Red);
            btnExit.setFillColor(isHover(btnExit, window) ? Color::Black : Color::Red);

            window.draw(btnNewGame);
            window.draw(btnExit);
        }
        else if (state == SHOW_SCORES)
        {
            Text highText("High Score: " + std::to_string(highScore), font, 30);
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