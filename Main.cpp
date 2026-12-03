
#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFPhysics.h>
#include <vector>

using namespace std;
using namespace sf;

// ==================== SETTINGS ====================

const int WIDTH = 800;
const int HEIGHT = 600;

const int ROWS = 5;
const int COLS = 10;
const int PICKUP_INTERVAL = 5;

const float PADDLE_WIDTH = 120;
const float PADDLE_HEIGHT = 18;
const float PADDLE_Y = 560;
const float PADDLE_SPEED = 550;

const float BALL_RADIUS = 8;
const float START_SPEED = 300;
const float MAX_SPEED = 650;
const float ACCELERATION = 8;

const float SHIELD_DURATION = 2.0f;
const float SHIELD_HEIGHT = 10;
const float MESSAGE_DURATION = 1.5f;

const float STEP = 1.0f / 240;

const Color SHIELD_COLOR = Color(0, 170, 255);
const Color MULTIBALL_COLOR = Color::Magenta;


// ==================== HELPER FUNCTIONS ====================

float clampValue(float value, float low, float high) {
    if (value < low) {
        return low;
    }

    if (value > high) {
        return high;
    }

    return value;
}


float squareRoot(float value) {
    if (value <= 0) {
        return 0;
    }

    float result = 1;

    for (int i = 0; i < 12; i++) {
        result = (result + value / result) / 2;
    }

    return result;
}


String numberText(unsigned int number) {
    String result;

    do {
        result = String((char)('0' + number % 10)) + result;
        number /= 10;
    } while (number > 0);

    return result;
}


// converts a decimal number to text with one decimal place
String decimalText(float number) {
    int tenths = (int)(number * 10 + 0.5f);

    return numberText(tenths / 10)
        + "."
        + numberText(tenths % 10);
}


// ==================== OBJECT CREATION ====================

void setupPaddle(RectangleShape& paddle) {
    paddle.setSize(Vector2f(PADDLE_WIDTH, PADDLE_HEIGHT));
    paddle.setOrigin(PADDLE_WIDTH / 2, PADDLE_HEIGHT / 2);
    paddle.setPosition(WIDTH / 2.0f, PADDLE_Y);
    paddle.setFillColor(Color::White);
}


void addBall(
    vector<CircleShape>& balls,
    vector<Vector2f>& directions,
    vector<float>& speeds,
    float x, float y,
    float dx, float dy,
    float speed
) {
    CircleShape ball(BALL_RADIUS);

    ball.setOrigin(BALL_RADIUS, BALL_RADIUS);
    ball.setPosition(x, y);
    ball.setFillColor(Color::White);

    balls.push_back(ball);
    directions.push_back(Vector2f(dx, dy));
    speeds.push_back(speed);
}


void createBlocks(
    vector<RectangleShape>& blocks,
    vector<int>& points
) {
    blocks.clear();
    points.clear();

    Color colors[5] = {
        Color::Red,
        Color(255, 165, 0),
        Color::Yellow,
        Color::Green,
        Color::Cyan
    };

    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            RectangleShape block(Vector2f(70, 25));

            block.setPosition(
                27.0f + col * 75,
                100.0f + row * 32
            );

            block.setFillColor(colors[row % 5]);

            blocks.push_back(block);
            points.push_back((ROWS - row) * 10);
        }
    }
}


void addPickup(
    vector<CircleShape>& pickups,
    float x, float y,
    bool isShield
) {
    CircleShape pickup(12);

    pickup.setOrigin(12, 12);
    pickup.setPosition(x, y);

    if (isShield) {
        pickup.setFillColor(SHIELD_COLOR);
    }
    else {
        pickup.setFillColor(MULTIBALL_COLOR);
    }

    pickup.setOutlineColor(Color::White);
    pickup.setOutlineThickness(2);

    pickups.push_back(pickup);
}


// ==================== GAME SETUP ====================

void resetGame(
    RectangleShape& paddle,
    vector<CircleShape>& balls,
    vector<Vector2f>& directions,
    vector<float>& speeds,
    vector<RectangleShape>& blocks,
    vector<int>& points,
    vector<CircleShape>& pickups,
    int& score,
    int& destroyed,
    bool& gameOver,
    bool& gameWon,
    float& shieldTimer,
    float& messageTimer,
    String& message
) {
    setupPaddle(paddle);

    balls.clear();
    directions.clear();
    speeds.clear();
    pickups.clear();

    createBlocks(blocks, points);

    addBall(
        balls, directions, speeds,
        WIDTH / 2.0f,
        PADDLE_Y - PADDLE_HEIGHT / 2 - BALL_RADIUS - 2,
        0.6f, -0.8f, START_SPEED
    );

    score = 0;
    destroyed = 0;

    gameOver = false;
    gameWon = false;

    shieldTimer = 0;
    messageTimer = 0;
    message = "";
}


// ==================== PLAYER INPUT ====================

void handleEvents(
    RenderWindow& window,
    bool& restart
) {
    Event event;

    while (window.pollEvent(event)) {
        if (event.type == Event::Closed) {
            window.close();
        }
        else if (event.type == Event::KeyPressed) {
            if (event.key.code == Keyboard::Escape) {
                window.close();
            }
            else if (event.key.code == Keyboard::R) {
                restart = true;
            }
        }
    }
}


void movePaddle(RectangleShape& paddle, float dt) {
    float x = paddle.getPosition().x;

    if (Keyboard::isKeyPressed(Keyboard::Left)) {
        x -= PADDLE_SPEED * dt;
    }

    if (Keyboard::isKeyPressed(Keyboard::Right)) {
        x += PADDLE_SPEED * dt;
    }

    x = clampValue(
        x,
        PADDLE_WIDTH / 2,
        WIDTH - PADDLE_WIDTH / 2
    );

    paddle.setPosition(x, PADDLE_Y);
}


// ==================== BALL MOVEMENT ====================

void moveBall(
    CircleShape& ball,
    Vector2f direction,
    float& speed,
    float dt
) {
    speed = clampValue(
        speed + ACCELERATION * dt,
        START_SPEED,
        MAX_SPEED
    );

    ball.move(direction * (speed * dt));
}


// ==================== COLLISIONS ====================

void collideWithWalls(
    CircleShape& ball,
    Vector2f& direction
) {
    Vector2f p = ball.getPosition();

    // left wall
    if (p.x < BALL_RADIUS) {
        p.x = BALL_RADIUS;

        if (direction.x < 0) {
            direction.x *= -1;
        }
    }

    // right wall
    else if (p.x > WIDTH - BALL_RADIUS) {
        p.x = WIDTH - BALL_RADIUS;

        if (direction.x > 0) {
            direction.x *= -1;
        }
    }

    // top wall
    if (p.y < BALL_RADIUS) {
        p.y = BALL_RADIUS;

        if (direction.y < 0) {
            direction.y *= -1;
        }
    }

    ball.setPosition(p);
}


void collideWithShield(
    CircleShape& ball,
    Vector2f& direction,
    float shieldTimer
) {
    if (shieldTimer <= 0) {
        return;
    }

    Vector2f p = ball.getPosition();

    if (p.y + BALL_RADIUS >= HEIGHT - SHIELD_HEIGHT) {
        p.y = HEIGHT - SHIELD_HEIGHT - BALL_RADIUS;

        if (direction.y > 0) {
            direction.y *= -1;
        }

        ball.setPosition(p);
    }
}


bool circleHitsRectangle(
    const CircleShape& ball,
    FloatRect rect
) {
    Vector2f p = ball.getPosition();

    float dx = p.x - clampValue(
        p.x,
        rect.left,
        rect.left + rect.width
    );

    float dy = p.y - clampValue(
        p.y,
        rect.top,
        rect.top + rect.height
    );

    return dx * dx + dy * dy
        <= ball.getRadius() * ball.getRadius();
}


bool circlesTouch(
    const CircleShape& first,
    const CircleShape& second
) {
    Vector2f p = first.getPosition();
    Vector2f q = second.getPosition();

    float dx = p.x - q.x;
    float dy = p.y - q.y;

    float radius = first.getRadius() + second.getRadius();

    return dx * dx + dy * dy <= radius * radius;
}


void collideWithPaddle(
    CircleShape& ball,
    Vector2f& direction,
    const RectangleShape& paddle,
    Vector2f previous
) {
    FloatRect rect = paddle.getGlobalBounds();

    if (
        direction.y <= 0 ||
        previous.y + BALL_RADIUS > rect.top + 0.1f
        ) {
        return;
    }

    if (!circleHitsRectangle(ball, rect)) {
        return;
    }

    Vector2f p = ball.getPosition();

    float hit = clampValue(
        (p.x - paddle.getPosition().x) / (PADDLE_WIDTH / 2),
        -1,
        1
    );

    float horizontal = hit * 0.85f;

    // prevents completely vertical movement
    if (horizontal > -0.12f && horizontal < 0.12f) {
        if (direction.x < 0) {
            horizontal = -0.12f;
        }
        else {
            horizontal = 0.12f;
        }
    }

    direction = Vector2f(
        horizontal,
        -squareRoot(1 - horizontal * horizontal)
    );

    ball.setPosition(
        p.x,
        rect.top - BALL_RADIUS - 0.1f
    );
}


// ==================== BLOCK DESTRUCTION ====================

void destroyBlock(
    int index,
    vector<RectangleShape>& blocks,
    vector<int>& points,
    vector<CircleShape>& pickups,
    int& score,
    int& destroyed
) {
    FloatRect rect = blocks[index].getGlobalBounds();

    score += points[index];
    destroyed++;

    // creates a pickup every five destroyed blocks
    if (destroyed % PICKUP_INTERVAL == 0) {
        bool isShield =
            (destroyed / PICKUP_INTERVAL) % 2 == 0;

        addPickup(
            pickups,
            rect.left + rect.width / 2,
            rect.top + rect.height / 2,
            isShield
        );
    }

    blocks.erase(blocks.begin() + index);
    points.erase(points.begin() + index);
}


void collideWithBlocks(
    CircleShape& ball,
    Vector2f& direction,
    Vector2f previous,
    vector<RectangleShape>& blocks,
    vector<int>& points,
    vector<CircleShape>& pickups,
    int& score,
    int& destroyed
) {
    for (int i = 0; i < (int)blocks.size(); i++) {
        FloatRect rect = blocks[i].getGlobalBounds();

        if (!circleHitsRectangle(ball, rect)) {
            continue;
        }

        // top or bottom collision
        if (
            previous.y + BALL_RADIUS <= rect.top ||
            previous.y - BALL_RADIUS >= rect.top + rect.height
            ) {
            direction.y *= -1;
        }

        // left or right collision
        else if (
            previous.x + BALL_RADIUS <= rect.left ||
            previous.x - BALL_RADIUS >= rect.left + rect.width
            ) {
            direction.x *= -1;
        }

        // corner collision
        else {
            Vector2f p = ball.getPosition();

            float dx = p.x - clampValue(
                p.x,
                rect.left,
                rect.left + rect.width
            );

            float dy = p.y - clampValue(
                p.y,
                rect.top,
                rect.top + rect.height
            );

            if (dx * dx > dy * dy) {
                direction.x *= -1;
            }
            else {
                direction.y *= -1;
            }
        }

        ball.setPosition(previous);

        destroyBlock(
            i, blocks, points, pickups,
            score, destroyed
        );

        break;
    }
}


// ==================== MESSAGES ====================

void showMessage(
    String& message,
    float& messageTimer,
    String newMessage,
    Color& messageColor,
    Color newColor
) {
    message = newMessage;
    messageTimer = MESSAGE_DURATION;
    messageColor = newColor;
}


void updateMessage(
    float& messageTimer,
    float dt
) {
    if (messageTimer > 0) {
        messageTimer -= dt;

        if (messageTimer < 0) {
            messageTimer = 0;
        }
    }
}


// ==================== POWERUPS ====================

void activateMultiball(
    vector<CircleShape>& balls,
    vector<Vector2f>& directions,
    vector<float>& speeds,
    Vector2f position,
    float speed
) {
    addBall(
        balls, directions, speeds,
        position.x, position.y,
        0.6f, 0.8f, speed
    );

    addBall(
        balls, directions, speeds,
        position.x, position.y,
        -0.6f, 0.8f, speed
    );
}


void activateShield(float& shieldTimer) {
    shieldTimer = SHIELD_DURATION;
}


void updateShield(
    float& shieldTimer,
    float dt,
    String& message,
    float& messageTimer,
    Color& messageColor
) {
    if (shieldTimer > 0) {
        shieldTimer -= dt;

        if (shieldTimer <= 0) {
            shieldTimer = 0;

            showMessage(
                message,
                messageTimer,
                "Shield expired!",
                messageColor,
                Color::Red
            );
        }
    }
}


void collectPickups(
    int index,
    vector<CircleShape>& balls,
    vector<Vector2f>& directions,
    vector<float>& speeds,
    vector<CircleShape>& pickups,
    float& shieldTimer,
    String& message,
    float& messageTimer,
    Color& messageColor
) {
    Vector2f p = balls[index].getPosition();
    float speed = speeds[index];

    for (int i = (int)pickups.size() - 1; i >= 0; i--) {
        if (!circlesTouch(balls[index], pickups[i])) {
            continue;
        }

        // purple powerup
        if (pickups[i].getFillColor() == MULTIBALL_COLOR) {
            activateMultiball(
                balls, directions, speeds,
                p, speed
            );

            showMessage(
                message,
                messageTimer,
                "Multiball! +2 Balls",
                messageColor,
                MULTIBALL_COLOR
            );
        }

        // blue powerup
        else if (pickups[i].getFillColor() == SHIELD_COLOR) {
            activateShield(shieldTimer);

            showMessage(
                message,
                messageTimer,
                "Shield activated!",
                messageColor,
                SHIELD_COLOR
            );
        }

        pickups.erase(pickups.begin() + i);
    }
}


// ==================== GAME LOGIC ====================

void removeLostBalls(
    vector<CircleShape>& balls,
    vector<Vector2f>& directions,
    vector<float>& speeds
) {
    for (int i = (int)balls.size() - 1; i >= 0; i--) {
        if (balls[i].getPosition().y - BALL_RADIUS > HEIGHT) {
            balls.erase(balls.begin() + i);
            directions.erase(directions.begin() + i);
            speeds.erase(speeds.begin() + i);
        }
    }
}


void updateBalls(
    vector<CircleShape>& balls,
    vector<Vector2f>& directions,
    vector<float>& speeds,
    const RectangleShape& paddle,
    vector<RectangleShape>& blocks,
    vector<int>& points,
    vector<CircleShape>& pickups,
    int& score,
    int& destroyed,
    float dt,
    float& shieldTimer,
    String& message,
    float& messageTimer,
    Color& messageColor
) {
    int originalCount = (int)balls.size();

    for (int i = 0; i < originalCount; i++) {
        Vector2f previous = balls[i].getPosition();

        moveBall(
            balls[i], directions[i],
            speeds[i], dt
        );

        collideWithWalls(
            balls[i], directions[i]
        );

        collideWithPaddle(
            balls[i], directions[i],
            paddle, previous
        );

        collideWithBlocks(
            balls[i], directions[i], previous,
            blocks, points, pickups,
            score, destroyed
        );

        collectPickups(
            i, balls, directions,
            speeds, pickups, shieldTimer,
            message, messageTimer, messageColor
        );
    }

    // protects every active ball
    if (shieldTimer > 0) {
        for (int i = 0; i < (int)balls.size(); i++) {
            collideWithShield(
                balls[i], directions[i], shieldTimer
            );
        }
    }

    removeLostBalls(balls, directions, speeds);
}


void checkGameState(
    const vector<RectangleShape>& blocks,
    const vector<CircleShape>& balls,
    bool& gameOver,
    bool& gameWon
) {
    if (blocks.empty()) {
        gameWon = true;
    }
    else if (balls.empty()) {
        gameOver = true;
    }
}


// ==================== TEXT FUNCTIONS ====================

// loads the font used for all game text
bool loadGameFont(Font& font) {
    if (font.loadFromFile("arial.ttf")) {
        return true;
    }

    if (font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
        return true;
    }

    return false;
}


// draws normal text
void drawText(
    RenderWindow& window,
    const Font& font,
    String content,
    int size,
    float x, float y,
    Color color
) {
    Text text;

    text.setFont(font);
    text.setString(content);
    text.setCharacterSize(size);
    text.setFillColor(color);
    text.setPosition(x, y);

    window.draw(text);
}


// draws horizontally centered text
void drawCenteredText(
    RenderWindow& window,
    const Font& font,
    String content,
    int size,
    float y,
    Color color
) {
    Text text;

    text.setFont(font);
    text.setString(content);
    text.setCharacterSize(size);
    text.setFillColor(color);

    FloatRect bounds = text.getLocalBounds();

    text.setOrigin(
        bounds.left + bounds.width / 2,
        bounds.top + bounds.height / 2
    );

    text.setPosition(WIDTH / 2.0f, y);

    window.draw(text);
}


// ==================== USER INTERFACE ====================

// draws the score and other game information
void drawHUD(
    RenderWindow& window,
    const Font& font,
    int score,
    int ballCount,
    int remainingBlocks,
    float shieldTimer
) {
    drawText(
        window, font,
        "Score: " + numberText(score),
        22, 20, 10,
        Color::White
    );

    drawText(
        window, font,
        "Balls: " + numberText(ballCount),
        22, 650, 10,
        Color::White
    );

    drawText(
        window, font,
        "Blocks left: " + numberText(remainingBlocks),
        16, 20, 40,
        Color(180, 180, 180)
    );

    drawText(
        window, font,
        "R - Restart",
        16, 650, 40,
        Color(180, 180, 180)
    );

    if (shieldTimer > 0) {
        drawText(
            window, font,
            "Shield: " + decimalText(shieldTimer) + "s",
            16, 330, 10,
            SHIELD_COLOR
        );
    }
}


// draws the protective bottom wall
void drawShield(
    RenderWindow& window,
    float shieldTimer
) {
    if (shieldTimer <= 0) {
        return;
    }

    RectangleShape shield(
        Vector2f(WIDTH, SHIELD_HEIGHT)
    );

    shield.setPosition(0, HEIGHT - SHIELD_HEIGHT);
    shield.setFillColor(SHIELD_COLOR);

    window.draw(shield);
}


// draws the shield countdown bar
void drawShieldTimer(
    RenderWindow& window,
    float shieldTimer
) {
    if (shieldTimer <= 0) {
        return;
    }

    float percentage = clampValue(
        shieldTimer / SHIELD_DURATION,
        0,
        1
    );

    RectangleShape background(Vector2f(140, 8));

    background.setPosition(330, 38);
    background.setFillColor(Color(70, 70, 70));

    RectangleShape timerBar(
        Vector2f(140 * percentage, 8)
    );

    timerBar.setPosition(330, 38);
    timerBar.setFillColor(SHIELD_COLOR);

    window.draw(background);
    window.draw(timerBar);
}


// displays temporary powerup messages
void drawMessage(
    RenderWindow& window,
    const Font& font,
    String message,
    float messageTimer,
    Color messageColor
) {
    if (messageTimer <= 0) {
        return;
    }

    drawCenteredText(
        window, font,
        message,
        26, 350,
        messageColor
    );
}


// displays the game over or victory screen
void drawEndScreen(
    RenderWindow& window,
    const Font& font,
    bool gameOver,
    bool gameWon,
    int score
) {
    if (!gameOver && !gameWon) {
        return;
    }

    RectangleShape overlay(
        Vector2f(WIDTH, HEIGHT)
    );

    overlay.setFillColor(Color(0, 0, 0, 210));

    window.draw(overlay);

    if (gameWon) {
        drawCenteredText(
            window, font,
            "YOU WIN!",
            60, 210,
            Color::Green
        );
    }
    else {
        drawCenteredText(
            window, font,
            "GAME OVER",
            60, 210,
            Color::Red
        );
    }

    drawCenteredText(
        window, font,
        "Final Score: " + numberText(score),
        30, 290,
        Color::White
    );

    drawCenteredText(
        window, font,
        "Press R to restart",
        22, 360,
        Color::White
    );

    drawCenteredText(
        window, font,
        "Press ESC to exit",
        18, 400,
        Color(180, 180, 180)
    );
}


// ==================== RENDERING ====================

void drawGame(
    RenderWindow& window,
    const RectangleShape& paddle,
    const vector<RectangleShape>& blocks,
    const vector<CircleShape>& balls,
    const vector<CircleShape>& pickups,
    float shieldTimer
) {
    window.clear(Color(20, 20, 30));

    window.draw(paddle);

    // draws the blocks
    for (int i = 0; i < (int)blocks.size(); i++) {
        window.draw(blocks[i]);
    }

    // draws the powerups
    for (int i = 0; i < (int)pickups.size(); i++) {
        window.draw(pickups[i]);
    }

    // draws the balls
    for (int i = 0; i < (int)balls.size(); i++) {
        window.draw(balls[i]);
    }

    drawShield(window, shieldTimer);
    drawShieldTimer(window, shieldTimer);
}


// ==================== MAIN ====================

int main() {
    RenderWindow window(
        VideoMode(WIDTH, HEIGHT),
        "Breakout",
        Style::Titlebar | Style::Close
    );

    window.setFramerateLimit(120);
    window.setKeyRepeatEnabled(false);

    // load font
    Font font;

    if (!loadGameFont(font)) {
        cout << "Could not load font!" << endl;
        return 1;
    }

    // game objects
    RectangleShape paddle;

    vector<CircleShape> balls;
    vector<Vector2f> directions;
    vector<float> speeds;

    vector<RectangleShape> blocks;
    vector<int> points;

    vector<CircleShape> pickups;

    // game variables
    int score = 0;
    int destroyed = 0;

    bool gameOver = false;
    bool gameWon = false;
    bool restart = false;

    // powerup variables
    float shieldTimer = 0;

    // message variables
    String message = "";
    float messageTimer = 0;
    Color messageColor = Color::White;

    // initializes the game
    resetGame(
        paddle, balls, directions, speeds,
        blocks, points, pickups,
        score, destroyed,
        gameOver, gameWon, shieldTimer,
        messageTimer, message
    );

    Clock clock;
    float accumulator = 0;

    // main game loop
    while (window.isOpen()) {
        handleEvents(window, restart);

        if (!window.isOpen()) {
            break;
        }

        // restarts the game
        if (restart) {
            resetGame(
                paddle, balls, directions, speeds,
                blocks, points, pickups,
                score, destroyed,
                gameOver, gameWon, shieldTimer,
                messageTimer, message
            );

            restart = false;
            accumulator = 0;

            clock.restart();
        }

        accumulator += clampValue(
            clock.restart().asSeconds(),
            0,
            0.1f
        );

        // updates game physics
        while (accumulator >= STEP) {
            if (!gameOver && !gameWon) {
                movePaddle(paddle, STEP);

                updateMessage(messageTimer, STEP);

                updateShield(
                    shieldTimer, STEP,
                    message, messageTimer, messageColor
                );

                updateBalls(
                    balls, directions, speeds,
                    paddle, blocks, points, pickups,
                    score, destroyed, STEP, shieldTimer,
                    message, messageTimer, messageColor
                );

                checkGameState(
                    blocks, balls,
                    gameOver, gameWon
                );
            }

            accumulator -= STEP;
        }

        // draws the game objects
        drawGame(
            window, paddle, blocks,
            balls, pickups, shieldTimer
        );

        // draws the game information
        drawHUD(
            window, font,
            score, (int)balls.size(),
            (int)blocks.size(), shieldTimer
        );

        // draws powerup messages
        drawMessage(
            window, font,
            message, messageTimer, messageColor
        );

        // draws the end screen when necessary
        drawEndScreen(
            window, font,
            gameOver, gameWon, score
        );

        window.display();
    }

    return 0;
}
