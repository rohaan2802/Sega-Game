#include <iostream>
#include <fstream>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1200;
int screen_y = 900;

// prototypes 
void player_gravity(char** lvl, float& offset_y, float& velocityY, bool& onGround, float& gravity, float& terminal_Velocity, int& hit_box_factor_x, int& hit_box_factor_y, float& player_x, float& player_y, const int cell_size, int& Pheight, int& Pwidth);

void draw_player(RenderWindow& window, Sprite& LstillSprite, float player_x, float player_y);

void display_level(RenderWindow& window, const int height, const int width, char** lvl, Sprite& wallSprite1, const int cell_size, Sprite& spikeSprite, Sprite& platformSprite, Sprite& pitSprite, Sprite& breakableSprite, Sprite& crystalSprite, Sprite& invertedCrystalSprite, float cameraOffsetX);

// Forward declarations
class Levels;
class Game;
class Knuckles;
class CurrentLevel;  // Add this forward declaration
extern sf::RenderWindow* g_window_ptr;
char getTileAt(Levels* level, float x, float y);

// Add these forward declarations at the top of the file, after the includes
class HealthSystem;

class PlayerState {
public:
    float x, y;
    float velocityX, velocityY;
    bool onGround;
    PlayerState() : x(0), y(0), velocityX(0), velocityY(0), onGround(false) {}
    PlayerState(float x_, float y_, float vx_, float vy_, bool onG) : x(x_), y(y_), velocityX(vx_), velocityY(vy_), onGround(onG) {

    }
};

class HealthSystem {
private:
    int maxHealth;
    int currentHealth;
    float invincibilityTimer;
    bool isInvincible;
    Font font;
    Text healthText;

public:
    HealthSystem() : maxHealth(3), currentHealth(3), invincibilityTimer(0.0f), isInvincible(false) {
        if (!font.loadFromFile("Data/NiseSegaSonic.ttf")) {
            cout << "Error loading font" << endl;
        }

        healthText.setFont(font);
        healthText.setCharacterSize(24);
        healthText.setFillColor(Color::White);
        healthText.setPosition(20, 20);
    }

    void takeDamage() {
        if (!isInvincible) {
            currentHealth--;
            if (currentHealth < 0) currentHealth = 0;
            isInvincible = true;
            invincibilityTimer = 1.0f;
        }
    }

    void update(float deltaTime) {
        if (isInvincible) {
            invincibilityTimer -= deltaTime;
            if (invincibilityTimer <= 0) {
                isInvincible = false;
            }
        }
    }

    void display(RenderWindow& window) {
        healthText.setString("HP: " + to_string(currentHealth) + "/" + to_string(maxHealth));
        window.draw(healthText);
    }

    bool isDead() const {
        return currentHealth <= 0;
    }

    void reset() {
        currentHealth = maxHealth;
        isInvincible = false;
        invincibilityTimer = 0.0f;
    }

    void addLife() {
        if (currentHealth < maxHealth) {
            currentHealth++;
        }
    }

    int getCurrentHealth() {
        return currentHealth;
    }
    int getMaxHealth() {
        return maxHealth;
    }
};

class Player {
public:
    Levels* currentLevel = nullptr;          //Aggregation
    HealthSystem* sharedHealth = nullptr;   // Aggregation
    bool getBallForm() {
        return isBallForm;
    }  // Renamed getter to avoid conflict
protected:
    float x, y;
    Texture texture;
    Texture ballTexture;
    Sprite sprite;
    Sprite ballSprite;
    float velocityX = 0;
    float velocityY = 0;
    bool onGround = false;
    bool isBallForm = false;  // Keep original name
    float gravity = 1.0f;
    float jumpStrength = -24.0f;
    float maxSpeed = 7.0f;
    float terminalVelocity = 20.0f;
    float width = 80.0f;
    float height = 80.0f;
    float acceleration = 0.2f;
    float deceleration = 0.4f;
public:
    float baseSpeed = 4.0f;
    bool abilityActive = false;
    float abilityTimer = 0.0f;
    Player(float startX, float startY);
    virtual ~Player();
    virtual void draw(RenderWindow& window, bool isControlled);
    virtual void update();
    virtual void useSpecialAbility();
    virtual void onAbilityEnd();
    virtual void applyBoost();
    virtual void updateBoost(float dt);
    virtual void endBoost();
    virtual void takeDamage();
    virtual void checkBallForm() {}  // Base implementation does nothing
    float getX() const;
    float getY() const;
    void setPosition(float newX, float newY);
    void setVelocityX(float v);
    void setVelocityY(float v);
    void setOnGround(bool g);
    float getVelocityX() const;
    float getVelocityY() const;
    bool isOnGround() const;
    float getWidth() const { return width; }
    float getHeight() const { return height; }
    void updateHealth(float deltaTime) {
        if (sharedHealth) sharedHealth->update(deltaTime);
    }
    bool isDead() const {
        return sharedHealth ? sharedHealth->isDead() : false;
    }
    void resetHealth() {
        if (sharedHealth) {
            sharedHealth->reset();
        }
    }
    void displayHealth(RenderWindow& window) {
        if (sharedHealth) {
            sharedHealth->display(window);
        }
    }
    void setAcceleration(float a) {
        acceleration = a;
    }
    void setDeceleration(float d) {
        deceleration = d;
    }
    void setGravity(float g) {
        gravity = g;
    }
    void setMaxSpeed(float s) {
        maxSpeed = s;
    }
    void setJumpStrength(float strength) {
        jumpStrength = strength;
    }
    // member:
    Game* gameInstance = nullptr;
    //  setter:
    void setGameInstance(Game* game) {
        gameInstance = game;
    }
};

// Abstract PlayerFactory
class PlayerFactory {
public:
    virtual ~PlayerFactory() {

    }
    virtual Player* createPlayer(float x, float y) = 0;
};

//Animation Helper Class
class Animation {
    sf::Texture texture;
    sf::Sprite sprite;
    int totalFrames;
    int frameWidth, frameHeight;
    float frameDuration;
    float frameTimer;
    int currentFrame;
public:
    Animation() : totalFrames(1), frameWidth(0), frameHeight(0), frameDuration(0.1f), frameTimer(0), currentFrame(0) {

    }
    Animation(const std::string& filename, int frames, int width, int height, float duration) : totalFrames(frames), frameWidth(width), frameHeight(height), frameDuration(duration), frameTimer(0), currentFrame(0) {
        texture.loadFromFile(filename);
        sprite.setTexture(texture);
        sprite.setTextureRect(sf::IntRect(0, 0, frameWidth, frameHeight));
    }
    void update(float dt) {
        frameTimer += dt;
        if (frameTimer >= frameDuration) {
            frameTimer = 0.0f;
            currentFrame = (currentFrame + 1) % totalFrames;
            sprite.setTextureRect(sf::IntRect(currentFrame * frameWidth, 0, frameWidth, frameHeight));
        }
    }
    void setPosition(float x, float y) {
        sprite.setPosition(x, y);
    }
    void setScale(float sx, float sy) {
        sprite.setScale(sx, sy);
    }
    void draw(sf::RenderWindow& window) {
        window.draw(sprite);
    }
    sf::Sprite& getSprite() {
        return sprite;
    }
    void setFrame(int frame) {
        currentFrame = frame % totalFrames;
        sprite.setTextureRect(sf::IntRect(currentFrame * frameWidth, 0, frameWidth, frameHeight));
    }
    void setTexture(const std::string& filename) {
        texture.loadFromFile(filename);
        sprite.setTexture(texture);
    }
};

// Sonic subclass
class Sonic : public Player {
    float originalSpeed;
    float boostTimer = 0.0f;
    bool boosted = false;
    // Animation for running
    Animation runAnim;
    int lastDirection = 1;
public:
    Sonic(float startX, float startY) : Player(startX, startY), runAnim("Data/sonic_run.png", 6, 40, 40, 0.1f) {
        texture.loadFromFile("Data/sonic.png");
        ballTexture.loadFromFile("Data/sonic_ball.png");
        sprite.setTexture(texture);
        ballSprite.setTexture(ballTexture);
        sprite.setScale(2.0f, 2.0f);
        ballSprite.setScale(2.0f, 2.0f);
        baseSpeed = 4.0f;
        maxSpeed = 18.0f;
        originalSpeed = maxSpeed;
        runAnim.setScale(2.0f, 2.0f);
    }

    void checkBallForm() override {
        // Sonic turns into ball when jumping or when speed more than 16f
        if (!onGround || abs(velocityX) > 16.0f) {
            isBallForm = true;
        }
        else {
            isBallForm = false;
        }
    }

    void draw(RenderWindow& window, bool isControlled = false) override {
        if (isControlled && isBallForm) {
            ballSprite.setPosition(x, y);
            window.draw(ballSprite);
        }
        else {
            if (abs(velocityX) > 0.1f && onGround) {
                if (lastDirection == -1) {
                    runAnim.setScale(-2.0f, 2.0f);
                    runAnim.setPosition(x + 64 * 2.0f, y);
                }
                else {
                    runAnim.setScale(2.0f, 2.0f);
                    runAnim.setPosition(x, y);
                }
                runAnim.draw(window);
            }
            else {
                sprite.setPosition(x, y);
                window.draw(sprite);
            }
        }
    }
    void useSpecialAbility() override {
        if (!abilityActive) {
            abilityActive = true;
            abilityTimer = 2.0f; // 2 seconds
            maxSpeed = originalSpeed * 2.0f;
        }
    }
    void onAbilityEnd() override {
        maxSpeed = originalSpeed;
    }
    void applyBoost() override {
        if (!boosted) {
            maxSpeed += 4.0f;
            boostTimer = 15.0f;
            boosted = true;
            cout << "Sonic boost: +4 speed!" << endl;
        }
    }
    void updateBoost(float dt) override {
        if (boosted) {
            boostTimer -= dt;
            if (boostTimer <= 0) {
                maxSpeed -= 4.0f;
                boosted = false;
                cout << "Sonic boost ended." << endl;
            }
        }
    }
    void endBoost() override {
        if (boosted) {
            maxSpeed -= 4.0f;
            boosted = false;
        }
    }
    void update() override {
        float dt = 1.0f / 60.0f;
        if (velocityX > 0.1f) {
            lastDirection = 1;
        }
        else if (velocityX < -0.1f) {
            lastDirection = -1;
        }
        if (abs(velocityX) > 0.1f && onGround) {
            runAnim.update(dt);
        }
        else {
            runAnim.setFrame(0);
        }
        Player::update();
    }
};

// Tails subclass
class Tails : public Player {
    float flightTime;
    float maxFlightTime;
    float boostTimer = 0.0f;
    bool boosted = false;
    // Animation for running
    Animation runAnim;
    int lastDirection = 1;
public:
    Tails(float startX, float startY) : Player(startX, startY), runAnim("Data/tails_runs.png", 10, 40, 40, 0.1f) {
        texture.loadFromFile("Data/tails.png");
        ballTexture.loadFromFile("Data/tails_ball.png");  // Load ball texture
        sprite.setTexture(texture);
        ballSprite.setTexture(ballTexture);
        sprite.setScale(2.0f, 2.0f);
        ballSprite.setScale(2.0f, 2.0f);
        baseSpeed = 4.0f;
        maxSpeed = 10.0f;
        maxFlightTime = 7.0f;
        flightTime = maxFlightTime;
        runAnim.setScale(2.0f, 2.0f);
    }

    void checkBallForm() override {
        // Tails turns into ball when jumping
        if (!onGround) {
            isBallForm = true;
        }
        else {
            isBallForm = false;
        }
    }

    void draw(RenderWindow& window, bool isControlled = false) override {
        if (isControlled && isBallForm) {
            ballSprite.setPosition(x, y);
            window.draw(ballSprite);
        }
        else {
            if (abs(velocityX) > 0.1f && onGround) {
                if (lastDirection == -1) {
                    runAnim.setScale(-2.0f, 2.0f);
                    runAnim.setPosition(x + 64 * 2.0f, y);
                }
                else {
                    runAnim.setScale(2.0f, 2.0f);
                    runAnim.setPosition(x, y);
                }
                runAnim.draw(window);
            }
            else {
                sprite.setPosition(x, y);
                window.draw(sprite);
            }
        }
    }
    void useSpecialAbility() override {
        // Nothing to do here; flight is handled in update()
    }
    void update() override {
        float dt = 1.0f / 60.0f;
        // If A is held and flight time remains, set upward velocity and decrement timer
        if (Keyboard::isKeyPressed(Keyboard::A) && flightTime > 0) {
            velocityY = -8.0f; // Strong upward velocity
            flightTime -= 1.0f / 60.0f;


        }
        // Prevent moving above the top of the window
        if (y < 0) y = 0;
        if (velocityX > 0.1f) lastDirection = 1;
        else if (velocityX < -0.1f) lastDirection = -1;
        if (abs(velocityX) > 0.1f && onGround) {
            runAnim.update(dt);
        }
        else {
            runAnim.setFrame(0);
        }
        Player::update();

    }
    void onAbilityEnd() override {
        // No special logic needed
    }
    void resetFlight() {
        flightTime = maxFlightTime;
    }
    void applyBoost() override {
        maxFlightTime += 4.0f;
        flightTime += 4.0f;
        boostTimer = 15.0f;
        boosted = true;
        cout << "Tails boost: +4s flight!" << endl;
    }
    void updateBoost(float dt) override {
        if (boosted) {
            boostTimer -= dt;
            if (boostTimer <= 0) {
                maxFlightTime -= 4.0f;
                if (flightTime > maxFlightTime) flightTime = maxFlightTime;
                boosted = false;
                cout << "Tails boost ended." << endl;
            }
        }
    }
    void endBoost() override {
        if (boosted) {
            maxFlightTime -= 4.0f;
            if (flightTime > maxFlightTime) flightTime = maxFlightTime;
            boosted = false;
        }
    }
};

// Knuckles subclass
class Knuckles : public Player {
    float boostTimer = 0.0f;
    bool invincible = false;
    Animation runAnim;
    int lastDirection = 1;
public:
    Knuckles(float startX, float startY) : Player(startX, startY), runAnim("Data/knuckles_run.png", 12, 40, 40, 0.2f) {
        texture.loadFromFile("Data/knuckles.png");
        ballTexture.loadFromFile("Data/knuckles_ball.png");  // Load ball texture
        sprite.setTexture(texture);
        ballSprite.setTexture(ballTexture);
        sprite.setScale(2.0f, 2.0f);
        ballSprite.setScale(2.0f, 2.0f);
        baseSpeed = 4.0f;
        maxSpeed = 12.0f;
        runAnim.setScale(2.0f, 2.0f);
    }

    void checkBallForm() override {
        // Knuckles turns into ball when jumping
        if (!onGround) {
            isBallForm = true;
        }
        else {
            isBallForm = false;
        }
    }

    void draw(RenderWindow& window, bool isControlled = false) override {
        if (isControlled && isBallForm) {
            ballSprite.setPosition(x, y);
            window.draw(ballSprite);
        }
        else {
            if (abs(velocityX) > 0.1f && onGround) {
                if (lastDirection == -1) {
                    runAnim.setScale(-2.0f, 2.0f);
                    runAnim.setPosition(x + 64 * 2.0f, y);
                }
                else {
                    runAnim.setScale(2.0f, 2.0f);
                    runAnim.setPosition(x, y);
                }
                runAnim.draw(window);
            }
            else {
                sprite.setPosition(x, y);
                window.draw(sprite);
            }
        }
    }
    void useSpecialAbility() override {
        if (!abilityActive) {
            abilityActive = true;
            abilityTimer = 0.2f; // 0.2 seconds punch window
            cout << "Knuckles punches!" << endl;
        }
    }
    void applyBoost() override {
        invincible = true;
        boostTimer = 15.0f;
        cout << "Knuckles boost: Invincible!" << endl;
    }
    void updateBoost(float dt) override {
        if (invincible) {
            boostTimer -= dt;
            if (boostTimer <= 0) {
                invincible = false;
                cout << "Knuckles invincibility ended." << endl;
            }
        }
    }
    void update() override {
        float dt = 1.0f / 60.0f;
        if (velocityX > 0.1f) lastDirection = 1;
        else if (velocityX < -0.1f) lastDirection = -1;
        if (abs(velocityX) > 0.1f && onGround) {
            runAnim.update(dt);
        }
        else {
            runAnim.setFrame(0);
        }
        Player::update();
    }
    void endBoost() override {
        invincible = false;
    }
    void takeDamage() override {
        if (!invincible) {
            Player::takeDamage();
        }
        else {
            cout << "Knuckles is invincible! No damage taken." << endl;
        }
    }
};

// --- Phase 2: Step 2 - Concrete Player Factories ---

class SonicFactory : public PlayerFactory {
public:
    Player* createPlayer(float x, float y) override {
        return new Sonic(x, y);
    }
};

class TailsFactory : public PlayerFactory {
public:
    Player* createPlayer(float x, float y) override {
        return new Tails(x, y);
    }
};

class KnucklesFactory : public PlayerFactory {
public:
    Player* createPlayer(float x, float y) override {
        return new Knuckles(x, y);
    }
};

// --- Phase 1: Class Skeletons and Main Loop Refactor ---

class Menu {
private:
    Font font;
    const int MAX_MENU_ITEMS = 4;  // Increased to 4 for leaderboard
    Text* menuItems;
    int selectedItemIndex;
    int menuItemCount;

    // Background image
    Texture backgroundTexture;
    Sprite backgroundSprite;

    // Menu colors
    Color textColor = Color(236, 240, 241);
    Color selectedColor = Color(231, 76, 60);

    // Animation properties
    float animationTime;
    float pulseSpeed = 2.5f;
    bool keyPressed;

    // Options menu
    bool inOptionsMenu;
    bool musicEnabled;
    bool soundEnabled;
    int musicVolume;
    int soundVolume;
    Text* optionsItems;
    const int MAX_OPTIONS_ITEMS = 4;

public:
    Menu() : selectedItemIndex(0), animationTime(0), keyPressed(false), menuItemCount(0), inOptionsMenu(false), musicEnabled(true), soundEnabled(true), musicVolume(50), soundVolume(50) {
        // Allocate dynamic arrays
        menuItems = new Text[MAX_MENU_ITEMS];
        optionsItems = new Text[MAX_OPTIONS_ITEMS];

        // Load font
        if (!font.loadFromFile("Data/NiseSegaSonic.ttf")) {
            cout << "Error loading font! Using system default." << endl;
            if (!font.loadFromFile("arial.ttf")) {
                cout << "Could not load fallback font either." << endl;
            }
        }

        // Load background image
        if (!backgroundTexture.loadFromFile("Data/menu_background1.png")) {
            cout << "Error loading background image!" << endl;
        }
        backgroundSprite.setTexture(backgroundTexture);
        backgroundSprite.setScale(1.0f, 1.0f);
        backgroundSprite.setPosition(0, 0);

        // Create main menu items
        const char* items[] = { "START GAME", "OPTIONS", "LEADERBOARD", "EXIT GAME" };
        float startY = screen_y * 0.5f;
        float spacing = 80.0f;

        for (int i = 0; i < MAX_MENU_ITEMS; i++) {
            menuItems[i].setString(items[i]);
            menuItems[i].setFont(font);
            menuItems[i].setCharacterSize(30);
            menuItems[i].setFillColor(textColor);
            menuItems[i].setPosition(screen_x / 2 - 120, startY + i * spacing);
            menuItemCount++;
        }

        // Create options menu items
        const char* options[] = { "Music: ON", "Music Volume: 50%", "Sound: ON", "Sound Volume: 50%" };
        for (int i = 0; i < MAX_OPTIONS_ITEMS; i++) {
            optionsItems[i].setString(options[i]);
            optionsItems[i].setFont(font);
            optionsItems[i].setCharacterSize(30);
            optionsItems[i].setFillColor(textColor);
            optionsItems[i].setPosition(screen_x / 2 - 120, startY + i * spacing);
        }
    }

    ~Menu() {
        delete[] menuItems;
        delete[] optionsItems;
    }

    void display(RenderWindow& window) {
        float deltaTime = 1.0f / 60.0f;
        animationTime += deltaTime;

        // Draw background
        window.draw(backgroundSprite);

        if (inOptionsMenu) {
            // Draw options menu
            for (int i = 0; i < MAX_OPTIONS_ITEMS; i++) {
                if (i == selectedItemIndex) {
                    optionsItems[i].setFillColor(selectedColor);
                }
                else {
                    optionsItems[i].setFillColor(textColor);
                }
                window.draw(optionsItems[i]);
            }
        }
        else {
            // Draw main menu
            for (int i = 0; i < menuItemCount; i++) {
                if (i == selectedItemIndex) {
                    menuItems[i].setFillColor(selectedColor);
                }
                else {
                    menuItems[i].setFillColor(textColor);
                }
                window.draw(menuItems[i]);
            }
        }
    }

    void handleInput(RenderWindow& window) {
        if (!keyPressed) {
            if (Keyboard::isKeyPressed(Keyboard::Up)) {
                selectedItemIndex = (selectedItemIndex - 1 + (inOptionsMenu ? MAX_OPTIONS_ITEMS : menuItemCount)) % (inOptionsMenu ? MAX_OPTIONS_ITEMS : menuItemCount);
                keyPressed = true;
            }
            else if (Keyboard::isKeyPressed(Keyboard::Down)) {
                selectedItemIndex = (selectedItemIndex + 1) % (inOptionsMenu ? MAX_OPTIONS_ITEMS : menuItemCount);
                keyPressed = true;
            }
            else if (Keyboard::isKeyPressed(Keyboard::Return)) {
                if (inOptionsMenu) {
                    // Handle options menu selection
                    switch (selectedItemIndex) {
                    case 0: // Music toggle
                        musicEnabled = !musicEnabled;
                        optionsItems[0].setString(musicEnabled ? "Music: ON" : "Music: OFF");
                        break;
                    case 2: // Sound toggle
                        soundEnabled = !soundEnabled;
                        optionsItems[2].setString(soundEnabled ? "Sound: ON" : "Sound: OFF");
                        break;
                    }
                }
                else if (selectedItemIndex == 1) { // Options menu
                    inOptionsMenu = true;
                    selectedItemIndex = 0;
                }
                else if (selectedItemIndex == 2) { // Leaderboard
                    // TODO: Implement leaderboard display
                }
                keyPressed = true;
            }
            else if (Keyboard::isKeyPressed(Keyboard::Escape)) {
                if (inOptionsMenu) {
                    inOptionsMenu = false;
                    selectedItemIndex = 1; // Return to Options in main menu
                }
                keyPressed = true;
            }
            else if (inOptionsMenu) {
                // Volume controls
                if (Keyboard::isKeyPressed(Keyboard::Add) || Keyboard::isKeyPressed(Keyboard::Equal)) {
                    if (selectedItemIndex == 1 && musicVolume < 100) { // Music volume
                        musicVolume += 10;
                        optionsItems[1].setString("Music Volume: " + to_string(musicVolume) + "%");
                    }
                    else if (selectedItemIndex == 3 && soundVolume < 100) { // Sound volume
                        soundVolume += 10;
                        optionsItems[3].setString("Sound Volume: " + to_string(soundVolume) + "%");
                    }
                    keyPressed = true;
                }
                else if (Keyboard::isKeyPressed(Keyboard::Subtract) || Keyboard::isKeyPressed(Keyboard::Dash)) {
                    if (selectedItemIndex == 1 && musicVolume > 0) { // Music volume
                        musicVolume -= 10;
                        optionsItems[1].setString("Music Volume: " + to_string(musicVolume) + "%");
                    }
                    else if (selectedItemIndex == 3 && soundVolume > 0) { // Sound volume
                        soundVolume -= 10;
                        optionsItems[3].setString("Sound Volume: " + to_string(soundVolume) + "%");
                    }
                    keyPressed = true;
                }
            }
        }
        else if (!Keyboard::isKeyPressed(Keyboard::Up) && !Keyboard::isKeyPressed(Keyboard::Down) && !Keyboard::isKeyPressed(Keyboard::Return) && !Keyboard::isKeyPressed(Keyboard::Escape) && !Keyboard::isKeyPressed(Keyboard::Add) && !Keyboard::isKeyPressed(Keyboard::Equal) && !Keyboard::isKeyPressed(Keyboard::Subtract) && !Keyboard::isKeyPressed(Keyboard::Dash)) {
            keyPressed = false;
        }

        // Mouse interactions
        float mouseX = static_cast<float>(Mouse::getPosition(window).x);
        float mouseY = static_cast<float>(Mouse::getPosition(window).y);

        // Check if mouse is hovering over any menu item
        Text* currentItems = inOptionsMenu ? optionsItems : menuItems;
        int maxItems = inOptionsMenu ? MAX_OPTIONS_ITEMS : menuItemCount;

        for (int i = 0; i < maxItems; i++) {
            float textLeft = currentItems[i].getPosition().x;
            float textTop = currentItems[i].getPosition().y;
            float textRight = textLeft + 200;
            float textBottom = textTop + 30;

            if (mouseX >= textLeft && mouseX <= textRight &&
                mouseY >= textTop && mouseY <= textBottom) {
                if (selectedItemIndex != i) {
                    selectedItemIndex = i;
                }

                if (Mouse::isButtonPressed(Mouse::Left) && !keyPressed) {
                    keyPressed = true;
                    if (inOptionsMenu) {
                        if (i == 0) { // Music toggle
                            musicEnabled = !musicEnabled;
                            optionsItems[0].setString(musicEnabled ? "Music: ON" : "Music: OFF");
                        }
                        else if (i == 2) { // Sound toggle
                            soundEnabled = !soundEnabled;
                            optionsItems[2].setString(soundEnabled ? "Sound: ON" : "Sound: OFF");
                        }
                    }
                    else if (i == 1) { // Options menu
                        inOptionsMenu = true;
                        selectedItemIndex = 0;
                    }
                }
            }
        }
    }

    int getSelectedIndex() const {
        return selectedItemIndex;
    }

    bool isInOptionsMenu() const {
        return inOptionsMenu;
    }

    bool isMusicEnabled() const {
        return musicEnabled;
    }

    bool isSoundEnabled() const {
        return soundEnabled;
    }

    int getMusicVolume() const {
        return musicVolume;
    }

    int getSoundVolume() const {
        return soundVolume;
    }
};

class Scoreboard {
private:
    const int MAX_SCORES = 10;
    char playerNames[10][32];
    int scores[10];
    int levels[10];
    int scoreCount;
    Font font;
    const char* SCORES_FILE = "Highscores.txt";
    Text inputText;
    Text promptText;
    string currentInput;
    bool isWaitingForInput;
    int currentScore;
    int currentLevel;

public:
    Scoreboard() : scoreCount(0), isWaitingForInput(false), currentScore(0), currentLevel(1) {
        if (!font.loadFromFile("Data/NiseSegaSonic.ttf")) {
            cout << "Error loading font for scoreboard" << endl;
        }
        loadScores();

        // Set up input text
        inputText.setFont(font);
        inputText.setCharacterSize(30);
        inputText.setFillColor(Color::White);
        inputText.setPosition(screen_x / 2 - 150, screen_y * 0.5f);

        // Set up prompt text
        promptText.setFont(font);
        promptText.setCharacterSize(30);
        promptText.setFillColor(Color::Yellow);
        promptText.setPosition(screen_x / 2 - 350, screen_y * 0.4f);
        promptText.setString("Enter your name (max 31 chars):");
    }

    void startScoreInput(int score, int level) {
        isWaitingForInput = true;
        currentInput = "";
        currentScore = score;
        currentLevel = level;
        inputText.setString("");
    }

    bool handleInput(Event& event) {
        if (!isWaitingForInput) {
            return false;
        }
        if (event.type == Event::TextEntered) {
            if (event.text.unicode == '\b' && !currentInput.empty()) {
                // Backspace
                currentInput.pop_back();
            }
            else if (event.text.unicode < 128 && currentInput.length() < 31) {
                // Regular character
                currentInput += static_cast<char>(event.text.unicode);
            }
            inputText.setString(currentInput);
        }
        else if (event.type == Event::KeyPressed) {
            if (event.key.code == Keyboard::Return && !currentInput.empty()) {
                // Save score and return to menu
                addScore(currentInput.c_str(), currentScore, currentLevel);
                isWaitingForInput = false;
                return true; // Signal to return to menu
            }
        }
        return false;
    }

    void display(RenderWindow& window) {
        if (isWaitingForInput) {
            window.draw(promptText);
            window.draw(inputText);
            return;
        }

        // Draw title
        Text title("HIGH SCORES", font, 40);
        title.setFillColor(Color::Yellow);
        title.setPosition(screen_x / 2 - 150, screen_y * 0.2f);
        window.draw(title);

        // Draw column headers
        Text nameHeader("Player", font, 25);
        Text scoreHeader("Score", font, 25);
        Text levelHeader("Level", font, 25);

        nameHeader.setPosition(screen_x / 2 - 300, screen_y * 0.3f);
        scoreHeader.setPosition(screen_x / 2 - 40, screen_y * 0.3f);
        levelHeader.setPosition(screen_x / 2 + 260, screen_y * 0.3f);

        nameHeader.setFillColor(Color::White);
        scoreHeader.setFillColor(Color::White);
        levelHeader.setFillColor(Color::White);

        window.draw(nameHeader);
        window.draw(scoreHeader);
        window.draw(levelHeader);

        // Draw scores
        for (int i = 0; i < scoreCount; ++i) {
            float yPos = screen_y * 0.3f + (i + 1) * 40;

            Text nameText(playerNames[i], font, 25);
            Text scoreText(to_string(scores[i]), font, 25);
            Text levelText(to_string(levels[i]), font, 25);

            nameText.setPosition(screen_x / 2 - 300, yPos);
            scoreText.setPosition(screen_x / 2, yPos);
            levelText.setPosition(screen_x / 2 + 300, yPos);

            // Highlight top 3 scores
            if (i < 3) {
                nameText.setFillColor(Color::Yellow);
                scoreText.setFillColor(Color::Yellow);
                levelText.setFillColor(Color::Yellow);
            }
            else {
                nameText.setFillColor(Color::White);
                scoreText.setFillColor(Color::White);
                levelText.setFillColor(Color::White);
            }

            window.draw(nameText);
            window.draw(scoreText);
            window.draw(levelText);
        }

        // Draw back instruction
        Text backText("Press ESC to return", font, 20);
        backText.setFillColor(Color::White);
        backText.setPosition(screen_x / 2 - 100, screen_y * 0.9f);
        window.draw(backText);
    }

    bool isWaitingForName() const {
        return isWaitingForInput;
    }

    void addScore(const char* playerName, int score, int level) {
        if (scoreCount < MAX_SCORES) {
            strcpy_s(playerNames[scoreCount], sizeof(playerNames[scoreCount]), playerName);
            scores[scoreCount] = score;
            levels[scoreCount] = level;
            scoreCount++;
        }
        else if (score > scores[MAX_SCORES - 1]) {
            // Replace lowest score
            strcpy_s(playerNames[MAX_SCORES - 1], sizeof(playerNames[MAX_SCORES - 1]), playerName);
            scores[MAX_SCORES - 1] = score;
            levels[MAX_SCORES - 1] = level;
        }
        sortScores();
        saveScores();
    }

    void sortScores() {
        // Simple bubble sort
        for (int i = 0; i < scoreCount - 1; i++) {
            for (int j = 0; j < scoreCount - i - 1; j++) {
                if (scores[j] < scores[j + 1]) {
                    // Swap scores
                    int tempScore = scores[j];
                    scores[j] = scores[j + 1];
                    scores[j + 1] = tempScore;

                    // Swap levels
                    int tempLevel = levels[j];
                    levels[j] = levels[j + 1];
                    levels[j + 1] = tempLevel;

                    // Swap names using strcpy_s
                    char tempName[32];
                    strcpy_s(tempName, sizeof(tempName), playerNames[j]);
                    strcpy_s(playerNames[j], sizeof(playerNames[j]), playerNames[j + 1]);
                    strcpy_s(playerNames[j + 1], sizeof(playerNames[j + 1]), tempName);
                }
            }
        }
    }

    void saveScores() {
        ofstream file(SCORES_FILE);
        if (!file.is_open()) return;

        for (int i = 0; i < scoreCount; i++) {
            file << playerNames[i] << " " << scores[i] << " "
                << levels[i] << "\n";
        }
        file.close();
    }

    void loadScores() {
        ifstream file(SCORES_FILE);
        if (!file.is_open()) return;

        scoreCount = 0;
        while (scoreCount < MAX_SCORES && file >> playerNames[scoreCount] >> scores[scoreCount]
            >> levels[scoreCount]) {
            scoreCount++;
        }
        file.close();
    }

    bool isHighScore(int score) const {
        return scoreCount < MAX_SCORES || score > scores[MAX_SCORES - 1];
    }
};

class GameTime {
private:
    Font font;
    Text timerText;
    float levelTimer;
    float levelTimeLimit;

public:
    GameTime() : levelTimer(0.0f), levelTimeLimit(130.0f) {
        if (!font.loadFromFile("Data/NiseSegaSonic.ttf")) {
            cout << "Error loading font" << endl;
        }

        timerText.setFont(font);
        timerText.setCharacterSize(24);
        timerText.setFillColor(Color::White);
        timerText.setPosition(20, 50);
    }

    void update(float deltaTime) {
        levelTimer += deltaTime;
    }

    void display(RenderWindow& window) {
        // Calculate remaining time
        float remainingTime = levelTimeLimit - levelTimer;
        if (remainingTime < 0) {
            remainingTime = 0;
        }
        int minutes = static_cast<int>(remainingTime) / 60;
        int seconds = static_cast<int>(remainingTime) % 60;
        string timeStr = "Time: " + to_string(minutes) + ":" + (seconds < 10 ? "0" : "") + to_string(seconds);
        timerText.setString(timeStr);
        window.draw(timerText);
    }

    void setLevelTimeLimit(float limit) {
        levelTimeLimit = limit;
        levelTimer = 0.0f;
    }

    bool isTimeUp() const {
        return levelTimer >= levelTimeLimit;
    }

    float getLevelTimer() const {
        return levelTimer;
    }
};

class Levels {
public:
    virtual ~Levels() {}
    virtual void display(RenderWindow& window) = 0;
    GameTime* gameTime;  // Add this new member
    void updateTime(float deltaTime) {
        if (gameTime) {
            gameTime->update(deltaTime);
        }
    }
    bool isTimeUp() const {
        return gameTime ? gameTime->isTimeUp() : false;
    }
    float getLevelTimer() const {
        return gameTime ? gameTime->getLevelTimer() : 0.0f;
    }
    virtual void breakBlockAt(int cellY, int cellX) {} // Add this virtual method
};

//Collectibles System
class Collectibles {
protected:
    float x, y;
    bool collected;
    char type;
    int points;  // Add points value
public:
    Collectibles(float x_, float y_, char type_, int points_)
        : x(x_), y(y_), collected(false), type(type_), points(points_) {
    }
    virtual ~Collectibles() {

    }
    virtual void update() = 0;
    virtual void draw(sf::RenderWindow& window, sf::Sprite& sprite, float cameraOffsetX) {
        if (!collected) {
            sprite.setPosition(x - cameraOffsetX, y);
            window.draw(sprite);
        }
    }
    virtual bool checkCollection(float playerX, float playerY, float playerW, float playerH, float cellSize) {
        if (collected) {
            return false;
        }
        // Simple AABB collision
        if (playerX < x + cellSize && playerX + playerW > x && playerY < y + cellSize && playerY + playerH > y) {
            collected = true;
            return true;
        }
        return false;
    }
    virtual char getType() {
        return type;
    }
    virtual bool isCollected() const {
        return collected;
    }
    void reset() {
        collected = false;
    }
    float getX() const {
        return x;
    }
    float getY() const {
        return y;
    }
};

// Concrete Collectibles
class Ring : public Collectibles {
    Animation anim;
public:
    Ring(float x_, float y_) : Collectibles(x_, y_, 'r', 10),
        anim("Data/ring_anim.png", 12, 64, 64, 0.1f) {
    }
    void update() override { anim.update(1.0f / 60.0f); }
    void draw(sf::RenderWindow& window, sf::Sprite&, float cameraOffsetX) override {
        if (!collected) {
            anim.setPosition(x - cameraOffsetX, y);
            anim.draw(window);
        }
    }
};


class Life : public Collectibles {
public:
    Life(float x_, float y_) : Collectibles(x_, y_, 'l', 0) {
    }
    void update() override {
    }
};
class Boost : public Collectibles {
public:
    Boost(float x_, float y_) : Collectibles(x_, y_, 'u', 0) {
    }
    void update() override {
    }
};

class EndLevel : public Collectibles {
public:
    EndLevel(float x_, float y_) : Collectibles(x_, y_, 'z', 0) {
    }
    void update() override {
    }
    bool isCollected() const override {
        return false;
    }
    bool checkCollection(float playerX, float playerY, float playerW, float playerH, float cellSize) override {
        // Only check for collision, don't mark as collected
        if (playerX < x + cellSize && playerX + playerW > x && playerY < y + cellSize && playerY + playerH > y) {
            return true;
        }
        return false;
    }
};

// Abstract CollectiblesFactory
class CollectiblesFactory {
public:
    virtual ~CollectiblesFactory() {
    }
    virtual Collectibles* createCollectible(char type, float x, float y) = 0;
};

// Concrete GameCollectiblesFactory
class GameCollectiblesFactory : public CollectiblesFactory {
public:
    Collectibles* createCollectible(char type, float x, float y) override {
        switch (type) {
        case 'r': return new Ring(x, y);
        case 'l': return new Life(x, y);
        case 'u': return new Boost(x, y);
        case 'z': return new EndLevel(x, y);
        default: return nullptr;
        }
    }
};



// --- Enemy System ---

class Enemy {
protected:
    float x, y;
    int maxHp;
    int currentHp;
    sf::Texture* texture;
    float time;
    Player* controlledPlayer; //Aggregate
    Levels* currentLevel;  // Add level pointer
    float width = 64.0f;
    float height = 64.0f;
    bool isActive = true;

public:
    Enemy(float startX, float startY, int hp, sf::Texture* tex) : x(startX), y(startY), maxHp(hp), currentHp(hp), texture(tex), time(0.0f), controlledPlayer(nullptr), currentLevel(nullptr) {
    }

    virtual ~Enemy() {
    }
    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderWindow& window, float cameraOffsetX) {
        if (texture && isActive) {
            sf::Sprite sprite;
            sprite.setTexture(*texture);
            sprite.setPosition(x - cameraOffsetX, y);
            window.draw(sprite);
        }
    }
    virtual void takeDamage(int amount) {
        currentHp -= amount;
        if (currentHp < 0) currentHp = 0;
        if (currentHp == 0) {
            isActive = false;
        }
    }
    virtual bool isDead() const {
        return currentHp <= 0;
    }
    bool isActiveEnemy() const {
        return isActive;
    }
    float getX() const {
        return x;
    }
    float getY() const {
        return y;
    }
    void setControlledPlayer(Player* player) {
        controlledPlayer = player;
    }
    void setCurrentLevel(Levels* level) {
        currentLevel = level;
    }
    // Add setter for level
    int getCurrentHp() const {
        return currentHp;
    }
    int getMaxHp() const {
        return maxHp;
    }

    virtual bool checkObstacleCollision(Levels* level, float newX, float newY) {
        if (!level) {
            return false;
        }
        float cellSize = 64.0f;
        int leftCell = static_cast<int>(newX / cellSize);
        int rightCell = static_cast<int>((newX + width - 1) / cellSize);

        // Check from a little above the ground to a little below the top
        // For a 64x64 sprite, skip the bottom 1/4 and top 1/4
        int yStart = static_cast<int>(newY + height * 0.2f);
        int yEnd = static_cast<int>(newY + height * 0.8f);

        for (int yCheck = yStart; yCheck <= yEnd; yCheck += 16) { // check every 16px
            int row = yCheck / cellSize;
            // Check left side
            char tileLeft = getTileAt(level, leftCell * cellSize, row * cellSize);
            if (tileLeft == 'w' || tileLeft == 'b' || tileLeft == 'p' || tileLeft == 's') {
                return true;
            }
            // Check right side
            char tileRight = getTileAt(level, rightCell * cellSize, row * cellSize);
            if (tileRight == 'w' || tileRight == 'b' || tileRight == 'p' || tileRight == 's') {
                return true;
            }
        }
        return false;
    }

    virtual bool checkCollisionWithPlayer() {
        if (!controlledPlayer || !isActive) {
            return false;   // Don't check collision if enemy is not active
        }

        float playerLeft = controlledPlayer->getX();
        float playerRight = playerLeft + controlledPlayer->getWidth();
        float playerTop = controlledPlayer->getY();
        float playerBottom = playerTop + controlledPlayer->getHeight();

        float enemyLeft = x;
        float enemyRight = x + width;
        float enemyTop = y;
        float enemyBottom = y + height;

        if (playerRight > enemyLeft && playerLeft < enemyRight && playerBottom > enemyTop && playerTop < enemyBottom) {

            if (controlledPlayer->getBallForm()) {
                takeDamage(1);
                return false;
            }

            controlledPlayer->takeDamage();
            // Check for player death after taking damage
            if (controlledPlayer->isDead()) {
                cout << "Game Over! Player died from enemy collision." << endl;
                // The Player class will handle the score prompt.
            }
            return true;
        }
        return false;
    }
};

class Crawler : public Enemy {
protected:
    float groundY;  // Store ground level
    bool movingRight;
    float speed;

public:
    Crawler(float startX, float startY, int hp, sf::Texture* tex) : Enemy(startX, startY, hp, tex), groundY(startY), movingRight(true), speed(2.0f) {
    }

    virtual void update(float dt) override = 0;  // Still abstract
};

class Flyer : public Enemy {
public:
    Flyer(float startX, float startY, int hp, sf::Texture* tex) : Enemy(startX, startY, hp, tex) {
    }
};

class BatBrain : public Flyer {
private:
    float followSpeed = 180.0f;  // Increased speed
    float detectionRange = 400.0f; // How far it can see the player
    float minDistance = 100.0f;   // Minimum distance to maintain from player
    float maxDistance = 300.0f;   // Maximum distance to maintain from player
    float lastDirection = 1.0f;
    float invincibilityTimer = 0.0f;
    float bounceTimer = 0.0f;
    int bounceDirection = 0; // -1 for left, 1 for right, 0 for none
    bool flash = false;  // Add flash state

public:
    BatBrain(float x, float y, sf::Texture* tex) : Flyer(x, y, 3, tex) {
        cout << "BatBrain initialized at position (" << x << "," << y << ")" << endl;
    }

    void update(float dt) override {
        if (!controlledPlayer || !isActive) return;

        if (invincibilityTimer > 0.0f) {
            invincibilityTimer -= dt;
            flash = !flash;  // Toggle flash state
        }

        // Handle bounce state
        if (bounceTimer > 0.0f) {
            float bounceSpeed = followSpeed * 1.5f;
            x += bounceDirection * bounceSpeed * dt;
            bounceTimer -= dt;
            checkCollisionWithPlayer();
            return;
        }

        // Get player position
        float playerX = controlledPlayer->getX();

        // Calculate horizontal distance to player
        float dx = playerX - x;
        float distanceToPlayer = abs(dx);
        float dirX = (dx > 0) ? 1.0f : -1.0f;

        // Only follow if player is within detection range
        if (distanceToPlayer <= detectionRange) {
            float currentSpeed = followSpeed;
            if (distanceToPlayer < minDistance) {
                // If too close, keep moving in last direction
                dirX = lastDirection;
            }
            else {
                lastDirection = (dx > 0) ? 1 : -1;
            }
            if (distanceToPlayer > maxDistance) {
                currentSpeed = followSpeed * 1.5f;
            }
            float newX = x + dirX * currentSpeed * dt;
            if (!checkObstacleCollision(currentLevel, newX, y)) {
                x = newX;
            }
        }

        // Check for collision with player
        checkCollisionWithPlayer();
    }

    bool checkCollisionWithPlayer() override {
        if (!controlledPlayer || !isActive) {
            return false;
        }

        float playerLeft = controlledPlayer->getX();
        float playerRight = playerLeft + controlledPlayer->getWidth();
        float playerTop = controlledPlayer->getY();
        float playerBottom = playerTop + controlledPlayer->getHeight();

        float enemyLeft = x;
        float enemyRight = x + width;
        float enemyTop = y;
        float enemyBottom = y + height;

        if (playerRight > enemyLeft && playerLeft < enemyRight &&
            playerBottom > enemyTop && playerTop < enemyBottom) {
            if (controlledPlayer->getBallForm()) {
                if (invincibilityTimer <= 0.0f) {
                    takeDamage(1);
                    invincibilityTimer = 1.0f;
                    bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
                    bounceTimer = 0.8f;
                }
                return false;
            }
            controlledPlayer->takeDamage();
            bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
            bounceTimer = 0.8f;
            return true;
        }
        return false;
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) override {
        if (texture && isActive) {
            // Skip drawing if invincible and not flashing
            if (invincibilityTimer > 0.0f && !flash) {
                return;
            }

            sf::Sprite sprite;
            sprite.setTexture(*texture);
            if (controlledPlayer && controlledPlayer->getX() > x) {
                sprite.setScale(-1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX + width, y);
            }
            else {
                sprite.setScale(1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX, y);
            }
            window.draw(sprite);
        }
    }
};

// Move BeeBotProjectile class here, before BeeBot
class BeeBotProjectile {
public:
    float x, y;
    float speed;
    float dirX, dirY;
    bool active;
    sf::Texture* leftTexture;
    sf::Texture* rightTexture;
    float maxDistance;  // Maximum distance the projectile can travel
    float distanceTraveled;  // Distance traveled so far
    float startX, startY;  // Starting position

    BeeBotProjectile() : x(0), y(0), speed(300.0f), dirX(1), dirY(0), active(false), leftTexture(nullptr), rightTexture(nullptr), maxDistance(400.0f), distanceTraveled(0.0f), startX(0), startY(0) {
    }

    void setTextures(sf::Texture* left, sf::Texture* right) {
        leftTexture = left;
        rightTexture = right;
    }

    void launch(float startX_, float startY_, float targetX, float targetY) {
        x = startX = startX_;
        y = startY = startY_;
        distanceTraveled = 0.0f;

        // Calculate direction vector to target
        float dx = targetX - startX;
        float dy = targetY - startY;

        // Normalize the direction vector
        float length = sqrt(dx * dx + dy * dy);
        if (length > 0) {
            dirX = dx / length;
            dirY = dy / length;
        }

        active = true;
    }

    void update(float dt, Levels* level, Player* player) {
        if (!active) return;

        float newX = x + dirX * speed * dt;
        float newY = y + dirY * speed * dt;

        // Calculate distance traveled
        float dx = newX - startX;
        float dy = newY - startY;
        distanceTraveled = sqrt(dx * dx + dy * dy);

        // Deactivate if max distance reached
        if (distanceTraveled >= maxDistance) {
            active = false;
            return;
        }

        // Check for obstacle collision
        if (level && player) {
            if (getTileAt(level, newX, y) == 'w' || getTileAt(level, newX, y) == 'b' || getTileAt(level, newX, y) == 'p') {
                active = false;
                return;
            }
            // Check for collision with player
            float playerLeft = player->getX();
            float playerRight = playerLeft + player->getWidth();
            float playerTop = player->getY();
            float playerBottom = playerTop + player->getHeight();
            float projLeft = newX;
            float projRight = newX + 16;
            float projTop = newY;
            float projBottom = newY + 16;

            if (playerRight > projLeft && playerLeft < projRight &&
                playerBottom > projTop && playerTop < projBottom) {
                player->takeDamage();
                active = false;
                return;
            }
        }
        x = newX;
        y = newY;
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) {
        if (!active) return;
        sf::Sprite sprite;
        if (dirX < 0 && leftTexture) {
            sprite.setTexture(*leftTexture);
        }
        else if (dirX >= 0 && rightTexture) {
            sprite.setTexture(*rightTexture);
        }
        sprite.setPosition(x - cameraOffsetX, y);
        window.draw(sprite);
    }
};

class BeeBot : public Flyer {
private:
    BeeBotProjectile projectiles[8];
    float shootTimer = 0.0f;
    float moveSpeed = 120.0f;
    int moveDirection = 1;
    float patrolLeft, patrolRight;
    float invincibilityTimer = 0.0f;
    float bounceTimer = 0.0f;
    int bounceDirection = 0;
    int lastDirection = 1;
    float shootRange = 800.0f;  // Range within which BeeBot will shoot
    float screenWidth = 1200.0f;  // Match your screen width
    bool flash = false;  // Add flash state
    Animation anim;

public:
    BeeBot(float x, float y, sf::Texture* tex, sf::Texture* projLeft, sf::Texture* projRight)
        : Flyer(x, y, 5, tex), anim("Data/bat_anim.png", 4, 77, 70, 0.3f) {
        patrolLeft = x - 192;  // Increased from 128 to 192
        patrolRight = x + 192; // Increased from 128 to 192
        for (int i = 0; i < 8; ++i)
            projectiles[i].setTextures(projLeft, projRight);
        anim.setScale(1.0f, 1.0f);
    }

    void update(float dt) override {
        anim.update(dt);
        if (!controlledPlayer || !isActive) return;

        if (invincibilityTimer > 0.0f) {
            invincibilityTimer -= dt;
            flash = !flash;  // Toggle flash state
        }

        // Invincibility
        if (invincibilityTimer > 0.0f) invincibilityTimer -= dt;

        // Bounce
        if (bounceTimer > 0.0f) {
            float bounceSpeed = moveSpeed * 1.5f;
            x += bounceDirection * bounceSpeed * dt;
            bounceTimer -= dt;
            for (int i = 0; i < 8; ++i)
                projectiles[i].update(dt, currentLevel, controlledPlayer);
            checkCollisionWithPlayer();
            return;
        }

        // Simple back-and-forth movement
        float newX = x + moveDirection * moveSpeed * dt;

        // Check boundaries and reverse direction if needed
        if (newX <= patrolLeft) {
            newX = patrolLeft;
            moveDirection = 1;
        }
        else if (newX >= patrolRight) {
            newX = patrolRight;
            moveDirection = -1;
        }

        // Check for obstacle collision
        if (checkObstacleCollision(currentLevel, newX, y)) {
            moveDirection *= -1;
            newX = x + moveDirection * moveSpeed * dt;
        }

        x = newX;

        // Shooting logic with range check
        shootTimer += dt;
        if (shootTimer >= 5.0f) {
            float playerX = controlledPlayer->getX();
            float playerY = controlledPlayer->getY();

            // Calculate distance to player
            float dx = playerX - x;
            float dy = playerY - y;
            float distanceToPlayer = sqrt(dx * dx + dy * dy);

            // Check if player is within shooting range and on screen
            if (distanceToPlayer <= shootRange) {
                // Check if player is on screen (within camera view)
                float cameraOffsetX = playerX - screenWidth / 2;  // Approximate camera position
                if (x >= cameraOffsetX && x <= cameraOffsetX + screenWidth) {
                    shootTimer = 0.0f;
                    for (int i = 0; i < 8; ++i) {
                        if (!projectiles[i].active) {
                            projectiles[i].launch(x + width / 2, y + height / 2, playerX, playerY);
                            break;
                        }
                    }
                }
            }
        }

        // Update projectiles
        for (int i = 0; i < 8; ++i)
            projectiles[i].update(dt, currentLevel, controlledPlayer);

        // Player collision
        checkCollisionWithPlayer();
    }

    bool checkCollisionWithPlayer() override {
        if (!controlledPlayer || !isActive) return false;

        float playerLeft = controlledPlayer->getX();
        float playerRight = playerLeft + controlledPlayer->getWidth();
        float playerTop = controlledPlayer->getY();
        float playerBottom = playerTop + controlledPlayer->getHeight();

        float enemyLeft = x;
        float enemyRight = x + width;
        float enemyTop = y;
        float enemyBottom = y + height;

        if (playerRight > enemyLeft && playerLeft < enemyRight &&
            playerBottom > enemyTop && playerTop < enemyBottom) {
            if (controlledPlayer->getBallForm()) {
                if (invincibilityTimer <= 0.0f) {
                    takeDamage(1);
                    invincibilityTimer = 1.0f;
                    bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
                    bounceTimer = 0.8f;
                }
                return false;
            }
            controlledPlayer->takeDamage();
            bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
            bounceTimer = 0.8f;
            return true;
        }
        return false;
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) override {
        if (texture && isActive) {
            // Skip drawing if invincible and not flashing
            if (invincibilityTimer > 0.0f && !flash) {
                return;
            }

            sf::Sprite sprite;
            sprite.setTexture(*texture);
            if (moveDirection > 0) {
                sprite.setScale(-1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX + width, y);
            }
            else {
                sprite.setScale(1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX, y);
            }
            window.draw(sprite);
        }
        // Draw projectiles
        for (int i = 0; i < 8; ++i)
            projectiles[i].draw(window, cameraOffsetX);
    }
};

class CrabMeatProjectile {
public:
    float x, y;
    float speed;
    float dirX, dirY;
    bool active;
    sf::Texture* leftTexture;
    sf::Texture* rightTexture;
    float maxDistance;
    float distanceTraveled;
    float startX, startY;

    CrabMeatProjectile() : x(0), y(0), speed(250.0f), dirX(1), dirY(0), active(false),
        leftTexture(nullptr), rightTexture(nullptr), maxDistance(400.0f), distanceTraveled(0.0f),  // Increased from 300 to 400
        startX(0), startY(0) {
    }

    void setTextures(sf::Texture* left, sf::Texture* right) {
        leftTexture = left;
        rightTexture = right;
    }

    void launch(float startX_, float startY_, float targetX, float targetY) {
        x = startX = startX_;
        y = startY = startY_;
        distanceTraveled = 0.0f;

        // Calculate direction vector to target
        float dx = targetX - startX;
        float dy = targetY - startY;

        // Normalize the direction vector
        float length = sqrt(dx * dx + dy * dy);
        if (length > 0) {
            dirX = dx / length;
            dirY = dy / length;
        }

        active = true;
    }

    void update(float dt, Levels* level, Player* player) {
        if (!active) return;

        float newX = x + dirX * speed * dt;
        float newY = y + dirY * speed * dt;

        // Calculate distance traveled
        float dx = newX - startX;
        float dy = newY - startY;
        distanceTraveled = sqrt(dx * dx + dy * dy);

        // Deactivate if max distance reached
        if (distanceTraveled >= maxDistance) {
            active = false;
            return;
        }

        // Check for obstacle collision
        if (level && player) {
            if (getTileAt(level, newX, y) == 'w' || getTileAt(level, newX, y) == 'b' || getTileAt(level, newX, y) == 'p') {
                active = false;
                return;
            }
            // Check for collision with player
            float playerLeft = player->getX();
            float playerRight = playerLeft + player->getWidth();
            float playerTop = player->getY();
            float playerBottom = playerTop + player->getHeight();
            float projLeft = newX;
            float projRight = newX + 16;
            float projTop = newY;
            float projBottom = newY + 16;

            if (playerRight > projLeft && playerLeft < projRight &&
                playerBottom > projTop && playerTop < projBottom) {
                player->takeDamage();
                active = false;
                return;
            }
        }
        x = newX;
        y = newY;
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) {
        if (!active) return;
        sf::Sprite sprite;
        if (dirX < 0 && leftTexture) {
            sprite.setTexture(*leftTexture);
        }
        else if (dirX >= 0 && rightTexture) {
            sprite.setTexture(*rightTexture);
        }
        sprite.setPosition(x - cameraOffsetX, y);
        window.draw(sprite);
    }
};

class CrabMeat : public Crawler {
private:
    CrabMeatProjectile projectiles[4];
    float shootTimer = 0.0f;
    float moveSpeed = 80.0f;
    int moveDirection = 1;
    float patrolLeft, patrolRight;
    float invincibilityTimer = 0.0f;
    float bounceTimer = 0.0f;
    int bounceDirection = 0;
    int lastDirection = 1;
    float shootRange = 800.0f;
    float screenWidth = 1200.0f;
    sf::Texture* projLeftTexture;
    sf::Texture* projRightTexture;
    bool flash = false;  // Add flash state
    Animation anim;

public:
    CrabMeat(float x, float y, sf::Texture* tex, sf::Texture* projLeft, sf::Texture* projRight)
        : Crawler(x, y, 4, tex), projLeftTexture(projLeft), projRightTexture(projRight), anim("Data/crab_anim.png", 4, 77, 70, 0.17f) {
        patrolLeft = x - 160;
        patrolRight = x + 160;
        for (int i = 0; i < 4; ++i)
            projectiles[i].setTextures(projLeft, projRight);
        anim.setScale(1.0f, 1.0f);
    }

    void update(float dt) override {
        anim.update(dt);
        if (!controlledPlayer || !isActive) return;

        if (invincibilityTimer > 0.0f) {
            invincibilityTimer -= dt;
            flash = !flash;  // Toggle flash state
        }

        // Invincibility
        if (invincibilityTimer > 0.0f) invincibilityTimer -= dt;

        // Bounce
        if (bounceTimer > 0.0f) {
            float bounceSpeed = moveSpeed * 1.5f;
            x += bounceDirection * bounceSpeed * dt;
            bounceTimer -= dt;
            for (int i = 0; i < 4; ++i)
                projectiles[i].update(dt, currentLevel, controlledPlayer);
            checkCollisionWithPlayer();
            return;
        }

        // Simple back-and-forth movement
        float newX = x + moveDirection * moveSpeed * dt;

        // Check boundaries and reverse direction if needed
        if (newX <= patrolLeft) {
            newX = patrolLeft;
            moveDirection = 1;
        }
        else if (newX >= patrolRight) {
            newX = patrolRight;
            moveDirection = -1;
        }

        // Check for obstacle collision
        if (checkObstacleCollision(currentLevel, newX, y)) {
            moveDirection *= -1;
            newX = x + moveDirection * moveSpeed * dt;
        }

        x = newX;

        // Shooting logic with range check
        shootTimer += dt;
        if (shootTimer >= 3.0f) {  // Shoots more frequently than BeeBot
            float playerX = controlledPlayer->getX();
            float playerY = controlledPlayer->getY();

            // Calculate distance to player
            float dx = playerX - x;
            float dy = playerY - y;
            float distanceToPlayer = sqrt(dx * dx + dy * dy);

            // Check if player is within shooting range and on screen
            if (distanceToPlayer <= shootRange) {
                // Check if player is on screen (within camera view)
                float cameraOffsetX = playerX - screenWidth / 2;
                if (x >= cameraOffsetX && x <= cameraOffsetX + screenWidth) {
                    shootTimer = 0.0f;
                    for (int i = 0; i < 4; ++i) {
                        if (!projectiles[i].active) {
                            projectiles[i].launch(x + width / 2, y + height / 2, playerX, playerY);
                            break;
                        }
                    }
                }
            }
        }

        // Update projectiles
        for (int i = 0; i < 4; ++i)
            projectiles[i].update(dt, currentLevel, controlledPlayer);

        // Player collision
        checkCollisionWithPlayer();
    }

    bool checkCollisionWithPlayer() override {
        if (!controlledPlayer || !isActive) return false;

        float playerLeft = controlledPlayer->getX();
        float playerRight = playerLeft + controlledPlayer->getWidth();
        float playerTop = controlledPlayer->getY();
        float playerBottom = playerTop + controlledPlayer->getHeight();

        float enemyLeft = x;
        float enemyRight = x + width;
        float enemyTop = y;
        float enemyBottom = y + height;

        if (playerRight > enemyLeft && playerLeft < enemyRight &&
            playerBottom > enemyTop && playerTop < enemyBottom) {
            if (controlledPlayer->getBallForm()) {
                if (invincibilityTimer <= 0.0f) {
                    takeDamage(1);
                    invincibilityTimer = 1.0f;
                    bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
                    bounceTimer = 0.8f;
                }
                return false;
            }
            controlledPlayer->takeDamage();
            bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
            bounceTimer = 0.8f;
            return true;
        }
        return false;
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) override {
        if (texture && isActive) {
            // Skip drawing if invincible and not flashing
            if (invincibilityTimer > 0.0f && !flash) {
                return;
            }

            sf::Sprite sprite;
            sprite.setTexture(*texture);
            if (moveDirection > 0) {
                sprite.setScale(-1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX + width, y);
            }
            else {
                sprite.setScale(1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX, y);
            }
            window.draw(sprite);
        }
        // Draw projectiles
        for (int i = 0; i < 4; ++i)
            projectiles[i].draw(window, cameraOffsetX);
    }
};

class Motobug : public Crawler {
private:
    float startX;          // Initial position
    float patrolDistance;  // How far it patrols
    float detectionRange;  // Range to detect player
    bool isFollowing;      // Whether currently following player
    float maxFollowDistance; // Maximum distance to follow player
    float bounceTimer = 0.0f;
    int bounceDirection = 0; // -1 for left, 1 for right, 0 for none
    float invincibilityTimer = 0.0f; // Add invincibility timer for bug
    int lastDirection = 1; // 1 for right, -1 for left
    bool flash = false;  // Add flash state
    Animation anim;
public:
    Motobug(float x, float y, sf::Texture* tex)
        : Crawler(x, y, 2, tex), anim("Data/motobug_anim.png", 4, 77, 70, 0.17f) {
        speed = 150.0f;  // Increased speed for more noticeable movement
        startX = x;
        patrolDistance = 250.0f;
        detectionRange = 800.0f;
        isFollowing = false;
        maxFollowDistance = 400.0f;
        anim.setScale(1.0f, 1.0f);
    }

    void update(float dt) override {
        anim.update(dt);
        if (!controlledPlayer || !isActive) return;

        if (invincibilityTimer > 0.0f) {
            invincibilityTimer -= dt;
            flash = !flash;  // Toggle flash state
        }

        // Handle bounce state
        if (bounceTimer > 0.0f) {
            float bounceSpeed = speed * 1.5f;
            x += bounceDirection * bounceSpeed * dt;
            bounceTimer -= dt;
            y = groundY;
            checkCollisionWithPlayer();
            return;
        }

        float playerX = controlledPlayer->getX();
        float playerY = controlledPlayer->getY();
        float distanceToPlayer = abs(playerX - x);

        // Check if player is in range and within max follow distance
        isFollowing = (distanceToPlayer <= detectionRange && distanceToPlayer <= maxFollowDistance);

        float newX = x;
        float newY = y;

        if (isFollowing) {
            float dx = playerX - x;
            float distanceToPlayer = abs(dx);
            float dirX = (dx > 0) ? 1.0f : -1.0f;
            float minDistance = 64.0f;

            if (distanceToPlayer < minDistance) {
                // Too close, keep moving in last direction
                dirX = lastDirection;
            }
            else {
                lastDirection = (dx > 0) ? 1 : -1;
            }
            newX = x + dirX * speed * dt;
        }
        else {
            // Return to patrol area if too far from start
            if (abs(x - startX) > patrolDistance) {
                if (x > startX) {
                    newX -= speed * dt;
                    movingRight = false;
                }
                else {
                    newX += speed * dt;
                    movingRight = true;
                }
            }
            else {
                // Normal patrol behavior
                if (movingRight) {
                    newX += speed * dt;
                    if (newX > startX + patrolDistance) {
                        movingRight = false;
                    }
                }
                else {
                    newX -= speed * dt;
                    if (newX < startX) {
                        movingRight = true;
                    }
                }
            }
        }

        // Check for obstacle collision before applying movement
        if (!checkObstacleCollision(currentLevel, newX, newY)) {
            x = newX;
        }
        else {
            // If collision detected, change direction and stay in place
            movingRight = !movingRight;
        }

        // Keep on ground
        y = groundY;

        // Check for collision with player
        checkCollisionWithPlayer();
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) override {
        anim.setPosition(x - cameraOffsetX, y);
        anim.draw(window);
    }

    bool checkCollisionWithPlayer() override {
        if (!controlledPlayer || !isActive) return false;

        float playerLeft = controlledPlayer->getX();
        float playerRight = playerLeft + controlledPlayer->getWidth();
        float playerTop = controlledPlayer->getY();
        float playerBottom = playerTop + controlledPlayer->getHeight();

        float enemyLeft = x;
        float enemyRight = x + width;
        float enemyTop = y;
        float enemyBottom = y + height;

        if (playerRight > enemyLeft && playerLeft < enemyRight &&
            playerBottom > enemyTop && playerTop < enemyBottom) {
            if (controlledPlayer->getBallForm()) {
                if (invincibilityTimer <= 0.0f) {
                    takeDamage(1);
                    invincibilityTimer = 1.0f;
                    bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
                    bounceTimer = 0.8f;
                }
                return false;
            }
            controlledPlayer->takeDamage();
            bounceDirection = (controlledPlayer->getX() < x) ? 1 : -1;
            bounceTimer = 0.8f;
            return true;
        }
        return false;
    }
};

class EggStinger : public Flyer {
private:
    int state = 0;
    float moveSpeed = 200.0f;
    float attackTimer = 0.0f;
    float attackInterval = 10.0f;
    float patrolY;
    float targetX; // where to attack
    int moveDirection = 1;
    float patrolLeft, patrolRight;
    float screenWidth = 1200.0f;
    bool isActive = true;
    int maxHp = 15;
    int currentHp = 15;
    float invincibilityTimer = 0.0f;
    float invincibilityDuration = 1.0f;
    bool flash = false;
    float maxY = 800.0f;

public:
    EggStinger(float x, float y, sf::Texture* tex)
        : Flyer(x, y, 15, tex) {
        patrolY = y;
        patrolLeft = 0;
        patrolRight = screenWidth - width;
    }

    void update(float dt) override {
        if (!controlledPlayer || !isActive) return;

        if (invincibilityTimer > 0.0f) {
            invincibilityTimer -= dt;
            flash = !flash;
        }

        attackTimer += dt;
        float newX = x;
        float dx = 0.0f;

        // Check if we've reached the bottom of the screen
        if (y >= maxY) {
            state = 2; // Force return state
        }

        switch (state) {
        case 0:
            newX = x + moveDirection * moveSpeed * dt;
            if (newX <= patrolLeft) {
                newX = patrolLeft;
                moveDirection = 1;
            }
            else if (newX >= patrolRight) {
                newX = patrolRight;
                moveDirection = -1;
            }
            x = newX;
            y = patrolY;

            if (attackTimer >= attackInterval) {
                attackTimer = 0.0f;
                targetX = controlledPlayer->getX();
                state = 1;
            }
            break;

        case 1:
            dx = targetX - x;
            if (abs(dx) > 4.0f) {
                float dir = (dx > 0) ? 1.0f : -1.0f;
                x += dir * moveSpeed * dt;
            }
            else {
                float newY = y + moveSpeed * dt;
                char tile = getTileAt(currentLevel, x + width / 2, newY + height);

                if (tile == 'w' || tile == 'b' || tile == 'p') {
                    if (currentLevel) {
                        int cellX = static_cast<int>(x + width / 2) / 64;
                        int cellY = static_cast<int>(newY + height) / 64;
                        currentLevel->breakBlockAt(cellY, cellX);
                    }
                    state = 2;
                }
                else {
                    y = newY;
                }
            }
            break;

        case 2:
            if (y > patrolY) {
                y -= moveSpeed * dt;
                if (y < patrolY) {
                    y = patrolY;
                    state = 0; // Back 
                }
            }
            else {
                state = 0; // Back to PATROL
            }
            break;
        }

        // Ensure we stay within bounds
        if (x < 0) x = 0;
        if (x > screenWidth - width) x = screenWidth - width;

        // Check for collision with player
        if (controlledPlayer && isActive) {
            float playerLeft = controlledPlayer->getX();
            float playerRight = playerLeft + controlledPlayer->getWidth();
            float playerTop = controlledPlayer->getY();
            float playerBottom = playerTop + controlledPlayer->getHeight();
            float bossLeft = x;
            float bossRight = x + width;
            float bossTop = y;
            float bossBottom = y + height;

            if (playerRight > bossLeft && playerLeft < bossRight &&
                playerBottom > bossTop && playerTop < bossBottom) {
                if (controlledPlayer->getBallForm()) {
                    if (invincibilityTimer <= 0.0f) {
                        currentHp--;
                        invincibilityTimer = invincibilityDuration;
                        cout << "EggStinger took damage! HP: " << currentHp << "/" << maxHp << endl;

                        if (currentHp <= 0) {
                            isActive = false;
                            cout << "EggStinger defeated!" << endl;
                        }
                    }
                }
                else {
                    controlledPlayer->takeDamage();
                }
            }
        }
    }

    void draw(sf::RenderWindow& window, float cameraOffsetX) override {
        if (texture && isActive) {
            // Skip drawing if invincible and not flashing
            if (invincibilityTimer > 0.0f && !flash) {
                return;
            }

            sf::Sprite sprite;
            sprite.setTexture(*texture);

            if (moveDirection > 0) {
                sprite.setScale(-1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX + width, y);
            }
            else {
                sprite.setScale(1.0f, 1.0f);
                sprite.setPosition(x - cameraOffsetX, y);
            }
            window.draw(sprite);
        }
    }

    bool isDead() const override {
        return currentHp <= 0;
    }
};

class EnemyFactory {
public:
    virtual ~EnemyFactory() {}
    virtual Enemy* createEnemy(const string& type, float x, float y) = 0;
};

class GameEnemyFactory : public EnemyFactory {
private:
    sf::Texture* batBrainTex;
    sf::Texture* beeBotTex;
    sf::Texture* motobugTex;
    sf::Texture* crabMeatTex;
    sf::Texture* eggStingerTex;
    sf::Texture* beeProjLeftTex;
    sf::Texture* beeProjRightTex;

public:
    GameEnemyFactory(sf::Texture* bat, sf::Texture* bee, sf::Texture* moto,
        sf::Texture* crab, sf::Texture* egg,
        sf::Texture* beeProjLeft, sf::Texture* beeProjRight)
        : batBrainTex(bat), beeBotTex(bee), motobugTex(moto),
        crabMeatTex(crab), eggStingerTex(egg),
        beeProjLeftTex(beeProjLeft), beeProjRightTex(beeProjRight) {
    }

    Enemy* createEnemy(const string& type, float x, float y) override {
        if (type == "Motobug") {
            return new Motobug(x, y, motobugTex);
        }
        if (type == "BatBrain") {
            return new BatBrain(x, y, batBrainTex);
        }
        if (type == "BeeBot") {
            return new BeeBot(x, y, beeBotTex, beeProjLeftTex, beeProjRightTex);
        }
        if (type == "CrabMeat") {
            return new CrabMeat(x, y, crabMeatTex, beeProjLeftTex, beeProjRightTex);
        }
        if (type == "EggStinger") {
            return new EggStinger(x, y, eggStingerTex);
        }
        return nullptr;
    }
};

class CurrentLevel : public Levels {
public:
    int height, width, cell_size;
    char** lvl;
    Sprite wallSprite1;
    Sprite spikeSprite;
    Sprite platformSprite;
    Sprite pitSprite;
    Sprite breakableSprite;
    Sprite crystalSprite;
    Sprite invertedCrystalSprite;
    int currentLevelNumber = 1;
    bool isBossLevel;
    bool levelCompleted;
    float levelTimer;
    int livesRemaining;
    Collectibles* collectibles[128];
    int collectibleCount = 0;
    CollectiblesFactory* collectiblesFactory = nullptr;

    // Enemy system
    const int max_enemies = 32;
    Enemy** enemies;
    int enemyCount;
    GameEnemyFactory* enemyFactory;

    CurrentLevel(int h, int w, int cs, Sprite wallSprite, Sprite spikeSpriteIn,
        Sprite platformSpriteIn, Sprite pitSpriteIn, Sprite breakableSpriteIn,
        Sprite crystalSpriteIn, Sprite invertedCrystalSpriteIn,
        CollectiblesFactory* factory, GameEnemyFactory* eFactory)
        : height(h), width(w), cell_size(cs),
        wallSprite1(wallSprite),
        spikeSprite(spikeSpriteIn),
        platformSprite(platformSpriteIn),
        pitSprite(pitSpriteIn),
        breakableSprite(breakableSpriteIn),
        crystalSprite(crystalSpriteIn),
        invertedCrystalSprite(invertedCrystalSpriteIn),
        collectiblesFactory(factory),
        enemyFactory(eFactory),
        isBossLevel(false),
        levelCompleted(false),
        levelTimer(0.0f),
        livesRemaining(3),
        collectibleCount(0),
        enemyCount(0) {
        lvl = new char* [height];
        for (int i = 0; i < height; ++i) {
            lvl[i] = new char[width] {'\0'};
        }
        // Initialize enemy array
        enemies = new Enemy * [max_enemies];
        for (int i = 0; i < max_enemies; ++i) {
            enemies[i] = nullptr;
        }
        enemyCount = 0;
        enemyFactory = eFactory;
    }

    ~CurrentLevel() {
        for (int i = 0; i < height; ++i) delete[] lvl[i];
        delete[] lvl;
        for (int i = 0; i < collectibleCount; ++i) delete collectibles[i];
        for (int i = 0; i < enemyCount; ++i) delete enemies[i];
        delete[] enemies;
    }

    void loadFromFile(const string& filename) {
        ifstream infile(filename);
        if (!infile) {
            cout << "Error loading level file: " << filename << endl;
            return;
        }
        // Clear previous collectibles and enemies
        for (int i = 0; i < collectibleCount; ++i) delete collectibles[i];
        collectibleCount = 0;
        for (int i = 0; i < enemyCount; ++i) delete enemies[i];
        enemyCount = 0;

        string line;
        int row = 0;
        while (getline(infile, line) && row < height) {
            for (int col = 0; col < min((int)line.size(), width); ++col) {
                char ch = line[col];
                if (ch == 'e')
                    lvl[row][col] = '\0'; // 'e' is empty space
                else if (ch == 'r' || ch == 'l' || ch == 'u' || ch == 'z') {
                    if (collectiblesFactory && collectibleCount < 128) {
                        Collectibles* c = collectiblesFactory->createCollectible(ch, col * cell_size, row * cell_size);
                        if (c) collectibles[collectibleCount++] = c;
                    }
                    lvl[row][col] = '\0'; // Remove from grid, only sprite will be drawn
                }
                else if (ch == 'c' || ch == 'i') {  // Add 'i' for inverted crystal
                    lvl[row][col] = ch;  // Keep the character in the grid
                }
                // Add enemy loading logic
                else if (ch == 'M' || ch == 'B' || ch == 'T' || ch == 'C' || ch == 'S') {
                    if (enemyFactory && enemyCount < max_enemies) {
                        string enemyType;
                        switch (ch) {
                        case 'M': enemyType = "Motobug"; break;
                        case 'B': enemyType = "BatBrain"; break;
                        case 'T': enemyType = "BeeBot"; break;
                        case 'C': enemyType = "CrabMeat"; break;
                        case 'S': enemyType = "EggStinger"; break;
                        }
                        cout << "Creating enemy of type: " << enemyType << " at position (" << col << "," << row << ")" << endl;
                        addEnemy(enemyType, col * cell_size, row * cell_size);
                    }
                    lvl[row][col] = '\0'; // Remove from grid, only sprite will be drawn
                }
                else {
                    lvl[row][col] = ch;
                }
            }
            ++row;
        }
        infile.close();
    }

    void display(RenderWindow& window) override {
        for (int i = 0; i < height; i += 1) {
            for (int j = 0; j < width; j += 1) {
                if (lvl[i][j] == 'w') {
                    wallSprite1.setPosition(j * cell_size, i * cell_size);
                    window.draw(wallSprite1);
                }
                else if (lvl[i][j] == 's') {
                    spikeSprite.setPosition(j * cell_size, i * cell_size);
                    window.draw(spikeSprite);
                }
                else if (lvl[i][j] == 'p') {
                    platformSprite.setPosition(j * cell_size, i * cell_size);
                    window.draw(platformSprite);
                }
                else if (lvl[i][j] == 'b') {
                    breakableSprite.setPosition(j * cell_size, i * cell_size);
                    window.draw(breakableSprite);
                }
                else if (lvl[i][j] == 'c') {
                    crystalSprite.setPosition(j * cell_size, i * cell_size);
                    window.draw(crystalSprite);
                }
                else if (lvl[i][j] == 'i') {  // Add this case
                    invertedCrystalSprite.setPosition(j * cell_size, i * cell_size);
                    window.draw(invertedCrystalSprite);
                }
                // Do not draw anything for 'x' (pit)
            }
        }
    }
    bool allRingsCollected() const {
        for (int i = 0; i < collectibleCount; ++i) {
            if (collectibles[i]->getType() == 'r' && !collectibles[i]->isCollected())
                return false;
        }
        return true;
    }
    void addEnemy(const string& type, float x, float y) {
        if (enemyCount < max_enemies && enemyFactory) {
            // For Motobug, ensure it's placed on ground
            if (type == "Motobug") {
                // Find the ground level (first solid tile below the given y)
                int cellY = static_cast<int>(y / cell_size);
                while (cellY < height && lvl[cellY][static_cast<int>(x / cell_size)] != 'w') {
                    cellY++;
                }
                if (cellY < height) {
                    y = (cellY - 1) * cell_size;  // Place one cell above the ground
                }
            }
            // For BatBrain, place it higher up but don't adjust y here since it's handled in constructor
            else if (type == "BatBrain") {
                // Don't adjust y here - it's handled in the BatBrain constructor
            }

            Enemy* e = enemyFactory->createEnemy(type, x, y);
            if (e) {
                e->setCurrentLevel(this);  // Set the level pointer
                enemies[enemyCount++] = e;
                cout << "Successfully created " << type << " at position (" << x << "," << y << ")" << endl;
            }
            else {
                cout << "Failed to create enemy of type: " << type << endl;
            }
        }
        else {
            cout << "Cannot create enemy: " << (enemyCount >= max_enemies ? "Max enemies reached" : "No enemy factory") << endl;
        }
    }
    void updateEnemies(float dt) {
        for (int i = 0; i < enemyCount; ++i) {
            if (enemies[i]) {
                enemies[i]->update(dt);
                // Remove dead enemies
                if (enemies[i]->isDead()) {
                    delete enemies[i];
                    // Shift remaining enemies
                    for (int j = i; j < enemyCount - 1; ++j) {
                        enemies[j] = enemies[j + 1];
                    }
                    enemies[enemyCount - 1] = nullptr;
                    enemyCount--;
                    i--;  // Adjust index since we removed an enemy
                }
            }
        }
    }
    void drawEnemies(sf::RenderWindow& window, float cameraOffsetX) {
        for (int i = 0; i < enemyCount; ++i) {
            if (enemies[i] && enemies[i]->isActiveEnemy()) {  // Only draw active enemies
                enemies[i]->draw(window, cameraOffsetX);
            }
        }
    }
    void breakBlockAt(int cellY, int cellX) override {
        if (cellY >= 0 && cellY < height && cellX >= 0 && cellX < width) {
            lvl[cellY][cellX] = '\0';  // Remove the block
        }
    }
};

char getTileAt(Levels* level, float x, float y) {
    CurrentLevel* currentLevel = static_cast<CurrentLevel*>(level);
    if (!currentLevel) return 's'; // default to empty
    int cellSize = currentLevel->cell_size;
    int col = static_cast<int>(x) / cellSize;
    int row = static_cast<int>(y) / cellSize;
    if (row < 0 || row >= currentLevel->height || col < 0 || col >= currentLevel->width) return 's';
    return currentLevel->lvl[row][col];
}

class Game {
private:
    RenderWindow window;
    Menu menu;
    Scoreboard scoreboard;
    GameTime gameTime;
    Levels* level;
    Texture wallTex1;
    Texture spikeTex;
    Texture platformTex;
    Texture pitTex;
    Texture breakableTex;
    Texture ringTex;
    Texture lifeTex;
    Texture boostTex;
    Texture crystalTex;
    Texture invertedCrystalTex;
    Texture endTex;
    // Add enemy textures
    Texture batBrainTex;
    Texture beeBotTex;
    Texture motobugTex;
    Texture crabMeatTex;
    Texture eggStingerTex;
    Sprite wallSprite1;
    Sprite spikeSprite;
    Sprite platformSprite;
    Sprite pitSprite;
    Sprite breakableSprite;
    Sprite ringSprite;
    Sprite lifeSprite;
    Sprite boostSprite;
    Sprite endSprite;
    bool showMenu;
    // Add background textures and sprites
    Texture backgroundTex1;
    Texture backgroundTex2;
    Texture backgroundTex3;
    Texture backgroundTex4;
    Sprite backgroundSprite;
    // Add level-specific textures
    Texture level1WallTex;
    Texture level1PlatformTex;
    Texture level1BreakableTex;
    Texture level2WallTex;
    Texture level2PlatformTex;
    Texture level2BreakableTex;
    Texture level3WallTex;
    Texture level3PlatformTex;
    Texture level3BreakableTex;
    Texture level4WallTex;
    Texture level4PlatformTex;
    Texture level4BreakableTex;

    // Player system
    Player* players[3];
    int controlledIdx;
    SonicFactory sonicFactory;
    TailsFactory tailsFactory;
    KnucklesFactory knucklesFactory;
    float cameraOffsetX = 0.0f;
    bool introPlayed = false;
    PlayerState stateBuffer[20];
    int bufferHead = 0;
    int followerTailIdx[2] = { 0, 0 };
    GameCollectiblesFactory collectiblesFactory;
    GameEnemyFactory* enemyFactory;
    int ringCount = 0;
    int lives = 3;
    bool hasBoost = false;
    int currentLevelNumber = 1;
    float levelTimer = 0.0f;
    float levelTimeLimit = 130.0f;
    HealthSystem healthSystem;
    Sprite crystalSprite;
    Sprite invertedCrystalSprite;
    const int FOLLOW_DELAY = 20;
    sf::Texture beeProjLeftTex;
    sf::Texture beeProjRightTex;
    bool inOptionsMenu = false;  // Add this new member
    const int MAX_MENU_ITEMS = 3;  // Changed to 3 options
    const int max_enemies = 32;
    bool isWaitingForScoreInput;
    bool showLeaderboard;  // Add this new member
    int totalScore;  // Add this new member

    // Add music members
    Music menuMusic;
    Music level1Music;
    Music level2Music;
    Music level3Music;
    Music level4Music;
    bool musicLoaded = false;

    // Add sound effect members
    SoundBuffer jumpSoundBuffer;
    SoundBuffer deathSoundBuffer;
    Sound jumpSound;
    Sound deathSound;
    bool soundsLoaded = false;
    // Add sound effect members
    sf::SoundBuffer ringSoundBuffer;
    sf::SoundBuffer lifeSoundBuffer;
    sf::SoundBuffer boostSoundBuffer;
    sf::SoundBuffer levelCompleteSoundBuffer;
    sf::SoundBuffer motobugHitSoundBuffer;
    sf::SoundBuffer batBrainHitSoundBuffer;
    sf::SoundBuffer beeBotHitSoundBuffer;
    sf::SoundBuffer crabMeatHitSoundBuffer;
    sf::SoundBuffer eggStingerHitSoundBuffer;

    sf::Sound ringSound;
    sf::Sound lifeSound;
    sf::Sound boostSound;
    sf::Sound levelCompleteSound;
    sf::Sound motobugHitSound;
    sf::Sound batBrainHitSound;
    sf::Sound beeBotHitSound;
    sf::Sound crabMeatHitSound;
    sf::Sound eggStingerHitSound;

    bool isPaused = false; // Add pause state

public:
    Game() : window(VideoMode(screen_x, screen_y), "Sonic the Hedgehog-OOP", Style::Close),
        showMenu(true), controlledIdx(0), isWaitingForScoreInput(false), showLeaderboard(false),
        totalScore(0) {  // Initialize totalScore
        g_window_ptr = &window;
        window.setVerticalSyncEnabled(true);
        window.setFramerateLimit(60);

        // Load background textures
        backgroundTex1.loadFromFile("Data/background1.png");
        backgroundTex2.loadFromFile("Data/background2.png");
        backgroundTex3.loadFromFile("Data/background3.png");
        backgroundTex4.loadFromFile("Data/background4.png");
        // Load level-specific textures
        level1WallTex.loadFromFile("Data/level1_wall.png");
        level1PlatformTex.loadFromFile("Data/level1_platform.png");
        level1BreakableTex.loadFromFile("Data/level1_breakable.png");
        level2WallTex.loadFromFile("Data/level2_wall.png");
        level2PlatformTex.loadFromFile("Data/level2_platform.png");
        level2BreakableTex.loadFromFile("Data/level2_breakable.png");
        level3WallTex.loadFromFile("Data/level3_wall.png");
        level3PlatformTex.loadFromFile("Data/level3_platform.png");
        level3BreakableTex.loadFromFile("Data/level3_breakable.png");
        level4WallTex.loadFromFile("Data/level4_wall.png");
        level4PlatformTex.loadFromFile("Data/level4_platform.png");
        level4BreakableTex.loadFromFile("Data/level4_breakable.png");

        // Set up background sprite
        backgroundSprite.setScale(1.0f, 1.0f);
        backgroundSprite.setPosition(0, 0);

        // Load all textures first
        wallTex1.loadFromFile("Data/brick1.png");
        spikeTex.loadFromFile("Data/spike.png");
        platformTex.loadFromFile("Data/brick2.png");
        pitTex.loadFromFile("Data/pit.png");
        breakableTex.loadFromFile("Data/brick3.png");
        ringTex.loadFromFile("Data/ring.png");
        lifeTex.loadFromFile("Data/life.png");
        boostTex.loadFromFile("Data/boost.png");
        crystalTex.loadFromFile("Data/crystal.png");
        invertedCrystalTex.loadFromFile("Data/inverted_crystal.png");
        endTex.loadFromFile("Data/end.png");

        // Load enemy textures
        batBrainTex.loadFromFile("Data/bat_brain.png");
        beeBotTex.loadFromFile("Data/bee_bot.png");
        motobugTex.loadFromFile("Data/motobug.png");
        crabMeatTex.loadFromFile("Data/crab_meat.png");
        eggStingerTex.loadFromFile("Data/egg_stinger.png");

        // Set up all sprites
        wallSprite1.setTexture(wallTex1);
        spikeSprite.setTexture(spikeTex);
        platformSprite.setTexture(platformTex);
        pitSprite.setTexture(pitTex);
        breakableSprite.setTexture(breakableTex);
        crystalSprite.setTexture(crystalTex);
        invertedCrystalSprite.setTexture(invertedCrystalTex);

        // Set up sprite properties
        wallSprite1.setScale(1.0f, 1.0f);
        spikeSprite.setScale(1.0f, 1.0f);
        platformSprite.setScale(1.0f, 1.0f);
        pitSprite.setScale(1.0f, 1.0f);
        breakableSprite.setScale(1.0f, 1.0f);
        crystalSprite.setTextureRect(IntRect(0, 0, 94, 64));
        invertedCrystalSprite.setTextureRect(IntRect(0, 0, 94, 64));
        crystalSprite.setScale(1.0f, 1.0f);
        invertedCrystalSprite.setScale(1.0f, 1.0f);
        crystalSprite.setOrigin(0, 0);
        invertedCrystalSprite.setOrigin(0, 0);

        wallSprite1.setOrigin(0, 0);
        spikeSprite.setOrigin(0, 0);
        platformSprite.setOrigin(0, 0);
        pitSprite.setOrigin(0, 0);
        breakableSprite.setOrigin(0, 0);
        crystalSprite.setOrigin(0, 0);  // Set crystal origin

        wallSprite1.setTextureRect(IntRect(0, 0, 64, 64));
        spikeSprite.setTextureRect(IntRect(0, 0, 64, 64));
        platformSprite.setTextureRect(IntRect(0, 0, 64, 64));
        pitSprite.setTextureRect(IntRect(0, 0, 64, 64));
        breakableSprite.setTextureRect(IntRect(0, 0, 64, 64));

        // Set up other sprites
        ringSprite.setTexture(ringTex);
        ringSprite.setTextureRect(IntRect(0, 0, 64, 64));
        lifeSprite.setTexture(lifeTex);
        lifeSprite.setTextureRect(IntRect(0, 0, 64, 64));
        boostSprite.setTexture(boostTex);
        boostSprite.setTextureRect(IntRect(0, 0, 64, 64));
        endSprite.setTexture(endTex);
        endSprite.setTextureRect(IntRect(0, 0, 64, 64));
        endSprite.setScale(1.0f, 1.0f);

        // Create players
        players[0] = sonicFactory.createPlayer(100, 100);
        players[1] = tailsFactory.createPlayer(140, 100);
        players[2] = knucklesFactory.createPlayer(180, 100);

        // Set shared health
        for (int i = 0; i < 3; ++i) players[i]->sharedHealth = &healthSystem;

        // Initialize enemy factory with textures
        enemyFactory = new GameEnemyFactory(&batBrainTex, &beeBotTex, &motobugTex,
            &crabMeatTex, &eggStingerTex,
            &beeProjLeftTex, &beeProjRightTex);

        // Load level last, after all sprites are set up
        loadLevel(currentLevelNumber);

        if (!beeProjLeftTex.loadFromFile("Data/projectileL.png")) {
            cout << "Failed to load projectileL.png!" << endl;
        }
        if (!beeProjRightTex.loadFromFile("Data/projectileR.png")) {
            cout << "Failed to load projectileR.png!" << endl;
        }

        // Set game instance for each player
        players[0]->setGameInstance(this);
        players[1]->setGameInstance(this);
        players[2]->setGameInstance(this);

        // Load music files
        if (!menuMusic.openFromFile("Data/menu_music.ogg")) {
            cout << "Error loading menu music!" << endl;
        }
        if (!level1Music.openFromFile("Data/level1_music.ogg")) {
            cout << "Error loading level 1 music!" << endl;
        }
        if (!level2Music.openFromFile("Data/level2_music.ogg")) {
            cout << "Error loading level 2 music!" << endl;
        }
        if (!level3Music.openFromFile("Data/level3_music.ogg")) {
            cout << "Error loading level 3 music!" << endl;
        }
        if (!level4Music.openFromFile("Data/level4_music.ogg")) {
            cout << "Error loading level 4 music!" << endl;
        }

        // Set music properties
        menuMusic.setLoop(true);
        level1Music.setLoop(true);
        level2Music.setLoop(true);
        level3Music.setLoop(true);
        level4Music.setLoop(true);



        // Load sound effects
        if (!jumpSoundBuffer.loadFromFile("Data/jump.wav")) {
            cout << "Error loading jump sound!" << endl;
        }
        if (!deathSoundBuffer.loadFromFile("Data/death.ogg")) {
            cout << "Error loading death sound!" << endl;
        }

        // Set up sound effects
        jumpSound.setBuffer(jumpSoundBuffer);
        deathSound.setBuffer(deathSoundBuffer);

        // Set volume for sound effects (0-100)
        jumpSound.setVolume(70);
        deathSound.setVolume(70);

        soundsLoaded = true;
        // Load sound effects
        if (!ringSoundBuffer.loadFromFile("Data/ring.wav")) {
            cout << "Error loading ring sound!" << endl;
        }
        if (!lifeSoundBuffer.loadFromFile("Data/life.wav")) {
            cout << "Error loading life sound!" << endl;
        }
        if (!boostSoundBuffer.loadFromFile("Data/boost.wav")) {
            cout << "Error loading boost sound!" << endl;
        }
        if (!levelCompleteSoundBuffer.loadFromFile("Data/level_complete.wav")) {
            cout << "Error loading level complete sound!" << endl;
        }
        if (!motobugHitSoundBuffer.loadFromFile("Data/motobug_hit.wav")) {
            cout << "Error loading motobug hit sound!" << endl;
        }
        if (!batBrainHitSoundBuffer.loadFromFile("Data/batbrain_hit.wav")) {
            cout << "Error loading batbrain hit sound!" << endl;
        }
        if (!beeBotHitSoundBuffer.loadFromFile("Data/beebot_hit.wav")) {
            cout << "Error loading beebot hit sound!" << endl;
        }
        if (!eggStingerHitSoundBuffer.loadFromFile("Data/eggstinger_hit.wav")) {
            cout << "Error loading eggstinger hit sound!" << endl;
        }

        ringSound.setBuffer(ringSoundBuffer);
        lifeSound.setBuffer(lifeSoundBuffer);
        boostSound.setBuffer(boostSoundBuffer);
        levelCompleteSound.setBuffer(levelCompleteSoundBuffer);
        motobugHitSound.setBuffer(motobugHitSoundBuffer);
        batBrainHitSound.setBuffer(batBrainHitSoundBuffer);
        beeBotHitSound.setBuffer(beeBotHitSoundBuffer);
        crabMeatHitSound.setBuffer(crabMeatHitSoundBuffer);
        eggStingerHitSound.setBuffer(eggStingerHitSoundBuffer);

        ringSound.setVolume(70);
        lifeSound.setVolume(70);
        boostSound.setVolume(70);
        levelCompleteSound.setVolume(70);
        motobugHitSound.setVolume(70);
        batBrainHitSound.setVolume(70);
        beeBotHitSound.setVolume(70);
        crabMeatHitSound.setVolume(70);
        eggStingerHitSound.setVolume(70);
    }
    ~Game() {
        delete level;
        delete enemyFactory;
        for (int i = 0; i < 3; ++i) delete players[i];
        // Stop all music before closing
        menuMusic.stop();
        level1Music.stop();
        level2Music.stop();
        level3Music.stop();
        level4Music.stop();
    }
    void loadLevel(int levelNum) {
        if (level) delete level;
        int width = 200, height = 14;
        if (levelNum == 1) {
            width = 200;
            height = 14;
            levelTimeLimit = 120.0f;
            backgroundSprite.setTexture(backgroundTex1);
            // Set level 1 sprites
            wallSprite1.setTexture(level1WallTex);
            platformSprite.setTexture(level1PlatformTex);
            breakableSprite.setTexture(level1BreakableTex);
            playLevelMusic(1);
        }
        else if (levelNum == 2) {
            width = 250;
            height = 14;
            levelTimeLimit = 170.0f;
            backgroundSprite.setTexture(backgroundTex2);
            // Set level 2 sprites
            wallSprite1.setTexture(level2WallTex);
            platformSprite.setTexture(level2PlatformTex);
            breakableSprite.setTexture(level2BreakableTex);
            playLevelMusic(2);
        }
        else if (levelNum == 3) {
            width = 300;
            height = 14;
            levelTimeLimit = 210.0f;
            backgroundSprite.setTexture(backgroundTex3);
            // Set level 3 sprites
            wallSprite1.setTexture(level3WallTex);
            platformSprite.setTexture(level3PlatformTex);
            breakableSprite.setTexture(level3BreakableTex);
            playLevelMusic(3);
        }
        else if (levelNum == 4) {
            width = 20;
            height = 14;
            levelTimeLimit = 300.0f;
            backgroundSprite.setTexture(backgroundTex4);
            // Set level 4 sprites
            wallSprite1.setTexture(level4WallTex);
            platformSprite.setTexture(level4PlatformTex);
            breakableSprite.setTexture(level4BreakableTex);
            playLevelMusic(4);
        }
        string filename = "level" + to_string(levelNum) + ".txt";
        level = new CurrentLevel(height, width, 64, wallSprite1, spikeSprite,
            platformSprite, pitSprite, breakableSprite,
            crystalSprite, invertedCrystalSprite, &collectiblesFactory, enemyFactory);

        static_cast<CurrentLevel*>(level)->loadFromFile(filename);

        currentLevelNumber = levelNum;
        gameTime.setLevelTimeLimit(levelTimeLimit);
        setPlayerPhysicsForLevel(levelNum);
    }
    void playIntro() {
        Music introMusic;
        if (!introMusic.openFromFile("introMusic.ogg")) {
            cout << "Error loading intro music!\n";
            return;
        }

        Texture frames[122];
        Sprite animationSprite;
        for (int i = 0; i < 122; ++i) {
            string fileName = "introScreen/frame (" + to_string(i + 1) + ").png";
            if (!frames[i].loadFromFile(fileName)) {
                cout << "Error loading frame: " << fileName << endl;
            }
        }
        animationSprite.setTexture(frames[0]);

        // **Scale frames to match window size**
        float scaleX = static_cast<float>(screen_x) / frames[0].getSize().x;
        float scaleY = static_cast<float>(screen_y) / frames[0].getSize().y;
        animationSprite.setScale(scaleX, scaleY);

        introMusic.play();
        Clock animationClock;
        int currentFrame = 0;

        while (window.isOpen()) {
            Event e;
            while (window.pollEvent(e)) {
                if (e.type == sf::Event::Closed) {
                    window.close();
                }
            }

            if (animationClock.getElapsedTime().asMilliseconds() > 50) {
                animationClock.restart();
                currentFrame++;
                if (currentFrame >= 122) {
                    break; // Stop intro animation
                }
            }

            animationSprite.setTexture(frames[currentFrame]);

            // **Apply scaling to each frame dynamically**
            scaleX = static_cast<float>(screen_x) / frames[currentFrame].getSize().x;
            scaleY = static_cast<float>(screen_y) / frames[currentFrame].getSize().y;
            animationSprite.setScale(scaleX, scaleY);

            window.clear();
            window.draw(animationSprite);
            window.display();
        }

        introMusic.stop();
    }

    void updateCamera() {
        // Center the controlled character, clamp to level bounds
        float playerX = players[controlledIdx]->getX();
        float halfScreen = screen_x / 2.0f;
        float levelWidthPx = 0;
        CurrentLevel* currentLevel = static_cast<CurrentLevel*>(level);
        if (currentLevel) {
            levelWidthPx = currentLevel->width * currentLevel->cell_size;
        }
        float minOffset = 0;
        float maxOffset = max(0.0f, levelWidthPx - screen_x);
        cameraOffsetX = playerX - halfScreen;
        if (cameraOffsetX < minOffset) cameraOffsetX = minOffset;
        if (cameraOffsetX > maxOffset) cameraOffsetX = maxOffset;
    }
    void run() {
        if (!introPlayed) {
            playIntro();
            introPlayed = true;
        }
        if (introPlayed) {
            // Start with menu music
            menuMusic.play();
            musicLoaded = true;
        }
        Clock clock;
        while (window.isOpen()) {
            Event ev;
            while (window.pollEvent(ev)) {
                if (ev.type == Event::Closed) window.close();
                if (ev.type == Event::KeyPressed && ev.key.code == Keyboard::Escape) {
                    if (menu.isInOptionsMenu()) {
                        continue;
                    }
                    else if (showLeaderboard) {
                        showLeaderboard = false;
                        showMenu = true;
                        playMenuMusic(); // Play menu music when returning to menu
                    }
                    else {
                        window.close();
                    }
                }
                if (ev.type == Event::KeyPressed && ev.key.code == Keyboard::Z) {
                    controlledIdx = (controlledIdx + 1) % 3;
                }
                if (ev.type == Event::KeyPressed && ev.key.code == Keyboard::A) {
                    players[controlledIdx]->useSpecialAbility();
                }
                // --- PAUSE/RESUME HANDLING ---
                if (ev.type == Event::KeyPressed && ev.key.code == Keyboard::P) {
                    isPaused = !isPaused;
                }
                // Handle score input
                if (isWaitingForScoreInput) {
                    if (scoreboard.handleInput(ev)) {
                        isWaitingForScoreInput = false;
                        showMenu = true;
                        currentLevelNumber = 1;
                        // Reset health for next game
                        for (int j = 0; j < 3; ++j) players[j]->resetHealth();
                        window.close(); // Close the game window after name entry
                    }
                }
            }

            float dt = clock.restart().asSeconds();

            if (!isPaused) { // Only update game logic if not paused
                if (showMenu) {
                    menu.handleInput(window);
                    if (Keyboard::isKeyPressed(Keyboard::Return) ||
                        (Mouse::isButtonPressed(Mouse::Left) && menu.getSelectedIndex() != -1)) {
                        if (!menu.isInOptionsMenu()) {  // Only process main menu selections when not in options
                            switch (menu.getSelectedIndex()) {
                            case 0: // Start Game
                                showMenu = false;
                                showLeaderboard = false;
                                 // currentLevelNumber = 4; 
                                 // loadLevel(currentLevelNumber); 
                                playLevelMusic(currentLevelNumber); // Play appropriate level music
                                break;
                            case 1: // Options
                                // Options menu is handled by the Menu class
                                break;
                            case 2: // Leaderboard
                                showLeaderboard = true;
                                showMenu = false;
                                break;
                            case 3: // Exit Game
                                window.close();
                                break;
                            }
                        }
                    }
                }
                else {
                    // Update health for all players
                    for (int i = 0; i < 3; ++i) {
                        players[i]->updateHealth(dt);
                        // Check for player death after health update
                        if (players[i]->isDead() && !isWaitingForScoreInput) {
                            cout << "Game Over! Player died." << endl;
                            // Start score input
                            isWaitingForScoreInput = true;
                            scoreboard.startScoreInput(totalScore, currentLevelNumber);
                            continue;
                        }
                    }

                    // Update time through the level
                    if (level) {
                        level->updateTime(dt);
                    }

                    // UPDATE THE GAMETIME TIMER HERE!
                    gameTime.update(dt);

                    // Check if time is up
                    if (gameTime.isTimeUp()) {
                        cout << "Time's up! Returning to main menu." << endl;
                        showMenu = true;
                        currentLevelNumber = 1;
                        // Optionally reset timer and player health here
                        gameTime.setLevelTimeLimit(levelTimeLimit); // Reset timer for menu or next game
                        for (int i = 0; i < 3; ++i) players[i]->resetHealth();
                        continue;
                    }
                }

                updateCamera();
                for (int i = 0; i < 3; ++i) players[i]->currentLevel = level;
            }

            window.clear();
            if (showMenu) {
                menu.display(window);
            }
            else if (showLeaderboard) {
                scoreboard.display(window);
            }
            else if (isWaitingForScoreInput) {
                scoreboard.display(window);
            }
            else {
                // Draw background with repetition to cover entire level
                CurrentLevel* currentLevel = static_cast<CurrentLevel*>(level);
                if (currentLevel) {
                    float levelWidth = currentLevel->width * currentLevel->cell_size;
                    float bgWidth = backgroundSprite.getGlobalBounds().width;
                    int numRepeats = static_cast<int>(levelWidth / bgWidth) + 2; // +2 for safety

                    for (int i = 0; i < numRepeats; ++i) {
                        backgroundSprite.setPosition(i * bgWidth - cameraOffsetX * 0.5f, 0);
                        window.draw(backgroundSprite);
                    }

                    display_level(window, currentLevel->height, currentLevel->width, currentLevel->lvl,
                        wallSprite1, currentLevel->cell_size, spikeSprite,
                        platformSprite, pitSprite, breakableSprite,
                        crystalSprite, invertedCrystalSprite, cameraOffsetX);

                    for (int i = 0; i < currentLevel->collectibleCount; ++i) {
                        Collectibles* c = currentLevel->collectibles[i];
                        if (c->getType() == 'r') c->draw(window, ringSprite, cameraOffsetX);
                        else if (c->getType() == 'l') {
                            c->draw(window, lifeSprite, cameraOffsetX);
                        }
                        else if (c->getType() == 'u') {
                            c->draw(window, boostSprite, cameraOffsetX);
                            hasBoost = true;
                        }
                        else if (c->getType() == 'z') c->draw(window, endSprite, cameraOffsetX);
                    }

                    // Handle collectible collection
                    if (!isPaused) { // Only collect when not paused
                        for (int i = 0; i < currentLevel->collectibleCount; ++i) {
                            Collectibles* c = currentLevel->collectibles[i];
                            if (c->checkCollection(
                                players[controlledIdx]->getX(),
                                players[controlledIdx]->getY(),
                                players[controlledIdx]->getWidth(),
                                players[controlledIdx]->getHeight(),
                                currentLevel->cell_size
                            )) {
                                if (c->getType() == 'r') {
                                    ringCount++;
                                    addScore(10);  // Add 10 points for collecting a ring
                                    playRingSound();  // Play ring sound
                                    cout << "Ring collected! Total: " << ringCount << endl;
                                }
                                else if (c->getType() == 'l') {
                                    players[controlledIdx]->sharedHealth->addLife();
                                    playLifeSound();  // Play life sound
                                    cout << "Life collected! HP: "
                                        << players[controlledIdx]->sharedHealth->getCurrentHealth()
                                        << "/"
                                        << players[controlledIdx]->sharedHealth->getMaxHealth()
                                        << endl;
                                }
                                else if (c->getType() == 'u') {
                                    hasBoost = true;
                                    players[controlledIdx]->applyBoost();
                                    playBoostSound();  // Play boost sound
                                    cout << "Boost collected!" << endl;
                                }
                                else if (c->getType() == 'z') {
                                    // Only complete level if all rings are collected and time is not up
                                    if (currentLevel->allRingsCollected() && levelTimer <= levelTimeLimit) {
                                        playLevelCompleteSound();  // Play level complete sound

                                        cout << "Level " << currentLevelNumber << " complete! Reached end with all rings. Loading next level..." << endl;
                                        addScore(600);  // Add 600 points for completing the level
                                        if (currentLevelNumber >= 4) {
                                            cout << "All levels complete! Returning to main menu." << endl;
                                            showMenu = true;
                                            currentLevelNumber = 1;
                                        }
                                        else {
                                            loadLevel(currentLevelNumber + 1);
                                            players[0]->setPosition(100, 100);
                                            players[1]->setPosition(140, 100);
                                            players[2]->setPosition(180, 100);
                                        }
                                        continue;
                                    }
                                    else if (!currentLevel->allRingsCollected()) {
                                        cout << "You must collect all rings before finishing the level!" << endl;
                                    }
                                    else if (levelTimer > levelTimeLimit) {
                                        cout << "Time's up! Returning to main menu." << endl;
                                        showMenu = true;
                                        currentLevelNumber = 1;
                                        continue;
                                    }
                                }
                            }
                        }
                    }

                    // Level fail logic: time runs out
                    if (levelTimer > levelTimeLimit) {
                        cout << "Time's up! Returning to main menu." << endl;
                        showMenu = true;
                        currentLevelNumber = 1;
                        continue;
                    }
                }

                // --- Follower delay logic ---
                // Record controlled character's state
                Player* leader = players[controlledIdx];
                stateBuffer[bufferHead] = PlayerState(leader->getX(), leader->getY(), leader->getVelocityX(), leader->getVelocityY(), leader->isOnGround());
                bufferHead = (bufferHead + 1) % FOLLOW_DELAY;

                // For each follower, apply delayed state with spacing
                for (int i = 0, f = 0; i < 3; ++i) {
                    if (i == controlledIdx) continue;
                    // Each follower uses a different delay (e.g., 10 and 20 frames behind)
                    int delay = (f + 1) * 8;
                    int idx = (bufferHead + FOLLOW_DELAY - delay) % FOLLOW_DELAY;
                    PlayerState& s = stateBuffer[idx];
                    float spaceOffset = (f + 1) * 20.0f; // 20px for first follower, 40px for second
                    players[i]->setPosition(s.x - spaceOffset, s.y);
                    players[i]->setVelocityX(s.velocityX);
                    players[i]->setVelocityY(s.velocityY);
                    players[i]->setOnGround(s.onGround);
                    ++f;
                }

                // Draw all three players with offset
                for (int i = 0; i < 3; ++i) {
                    float origX = players[i]->getX();
                    float origY = players[i]->getY();
                    players[i]->setPosition(origX - cameraOffsetX, origY);
                    players[i]->draw(window, i == controlledIdx);
                    players[i]->setPosition(origX, origY); // restore
                }

                // Only update the controlled player
                if (!isPaused) {
                    players[controlledIdx]->update();
                }
                players[controlledIdx]->displayHealth(window);
                gameTime.display(window);
                // Draw score just below timer
                {
                    static Font scoreFont;
                    static bool fontLoaded = false;
                    if (!fontLoaded) {
                        scoreFont.loadFromFile("Data/NiseSegaSonic.ttf");
                        fontLoaded = true;
                    }
                    Text scoreText;
                    scoreText.setFont(scoreFont);
                    scoreText.setCharacterSize(24);
                    scoreText.setFillColor(Color::White);
                    scoreText.setPosition(20, 80);
                    scoreText.setString("SCORE: " + to_string(totalScore));
                    window.draw(scoreText);
                }

                // Update boost for all players
                if (!isPaused) {
                    for (int i = 0; i < 3; ++i) {
                        players[i]->updateBoost(dt);
                    }
                }

                // Update enemies and set controlled player
                if (level) {
                    CurrentLevel* currentLevel = static_cast<CurrentLevel*>(level);

                    // Set controlled player for all enemies
                    for (int i = 0; i < currentLevel->enemyCount; ++i) {
                        if (currentLevel->enemies[i]) {
                            currentLevel->enemies[i]->setControlledPlayer(players[controlledIdx]);
                        }
                    }

                    if (!isPaused) {
                        // Update enemies
                        currentLevel->updateEnemies(dt);
                    }

                    // Draw enemies
                    currentLevel->drawEnemies(window, cameraOffsetX);
                }
            }
            if (isPaused) {
                // Manually create 2 triangles to form a rectangle
                sf::Vertex rect[6];

                // Top-left triangle
                rect[0].position.x = 0;
                rect[0].position.y = 0;
                rect[1].position.x = static_cast<float>(screen_x);
                rect[1].position.y = 0;
                rect[2].position.x = static_cast<float>(screen_x);
                rect[2].position.y = static_cast<float>(screen_y);

                // Bottom-right triangle
                rect[3].position.x = static_cast<float>(screen_x);
                rect[3].position.y = static_cast<float>(screen_y);
                rect[4].position.x = 0;
                rect[4].position.y = static_cast<float>(screen_y);
                rect[5].position.x = 0;
                rect[5].position.y = 0;

                // Set color (semi-transparent black) for all vertices
                sf::Color overlayColor(0, 0, 0, 150);
                for (int i = 0; i < 6; ++i) {
                    rect[i].color = overlayColor;
                }

                window.draw(rect, 6, sf::Triangles);

                // Load and draw the "PAUSED" text
                static sf::Font font;
                static bool fontLoaded = false;
                if (!fontLoaded) {
                    font.loadFromFile("Data/NiseSegaSonic.ttf");
                    fontLoaded = true;
                }
                sf::Text pauseText("PAUSED", font, 60);
                pauseText.setFillColor(sf::Color::White);
                pauseText.setPosition(static_cast<float>(screen_x / 2 - 120), static_cast<float>(screen_y / 2 - 40));
                window.draw(pauseText);
            }

            window.display();
        }
    }
    void setPlayerPhysicsForLevel(int levelNum) {
        for (int i = 0; i < 3; ++i) {
            if (levelNum == 1) {
                players[i]->setAcceleration(0.2f);
                players[i]->setDeceleration(0.4f);
                players[i]->setGravity(1.0f);
                players[i]->setMaxSpeed((i == 0) ? 18.0f : (i == 1) ? 10.0f : 12.0f);
                players[i]->setJumpStrength(-24.0f);  // Add jump strength for Level 1
            }
            else if (levelNum == 2) {
                players[i]->setAcceleration(0.35f);
                players[i]->setDeceleration(0.18f);
                players[i]->setGravity(1.0f);
                players[i]->setMaxSpeed((i == 0) ? 18.0f : (i == 1) ? 10.0f : 12.0f);
                players[i]->setJumpStrength(-24.0f);  // Add jump strength for Level 2
            }
            else if (levelNum == 3) {
                players[i]->setAcceleration(0.12f);
                players[i]->setDeceleration(0.25f);
                players[i]->setGravity(0.45f);
                players[i]->setMaxSpeed((i == 0) ? 10.0f : (i == 1) ? 6.0f : 7.0f);
                players[i]->setJumpStrength(-16.0f);
            }
            else {
                players[i]->setAcceleration(0.2f);
                players[i]->setDeceleration(0.4f);
                players[i]->setGravity(1.0f);
                players[i]->setMaxSpeed((i == 0) ? 18.0f : (i == 1) ? 10.0f : 12.0f);
                players[i]->setJumpStrength(-24.0f);  // Add jump strength for Level 4 to match Level 1
            }
        }
    }

    void startScoreInput() {
        isWaitingForScoreInput = true;
        scoreboard.startScoreInput(totalScore, currentLevelNumber);  // Use totalScore instead of ringCount
    }
    void addScore(int points) {
        totalScore += points;
        cout << "Score increased by " << points << "! Total score: " << totalScore << endl;
    }

    void playLevelMusic(int levelNumber) {
        // Stop all music first
        menuMusic.stop();
        level1Music.stop();
        level2Music.stop();
        level3Music.stop();
        level4Music.stop();

        // Play appropriate music for the level
        switch (levelNumber) {
        case 1:
            level1Music.play();
            break;
        case 2:
            level2Music.play();
            break;
        case 3:
            level3Music.play();
            break;
        case 4:
            level4Music.play();
            break;
        default:
            level1Music.play();
            break;
        }
    }

    void playMenuMusic() {
        // Stop all level music
        level1Music.stop();
        level2Music.stop();
        level3Music.stop();
        level4Music.stop();

        // Play menu music
        menuMusic.play();
    }

    void playJumpSound() {
        if (soundsLoaded) {
            jumpSound.play();
        }
    }

    void playDeathSound() {
        if (soundsLoaded) {
            deathSound.play();
        }
    }
    void playRingSound() {
        ringSound.play();
    }
    void playLifeSound() {
        lifeSound.play();
    }
    void playBoostSound() {
        boostSound.play();
    }
    void playLevelCompleteSound() {
        levelCompleteSound.play();
    }
    void playEnemyHitSound(const std::string& enemyType) {
        if (enemyType == "Motobug") {
            motobugHitSound.play();
        }
        else if (enemyType == "BatBrain") {
            batBrainHitSound.play();
        }
        else if (enemyType == "BeeBot") {
            beeBotHitSound.play();
        }
        else if (enemyType == "CrabMeat") {
            crabMeatHitSound.play();
        }
        else if (enemyType == "EggStinger") {
            eggStingerHitSound.play();
        }
    }
};

// --- End Phase 1 Skeleton ---

RenderWindow* g_window_ptr = nullptr;

int main() {
    Game game;
    game.run();
    return 0;
}

// functions

void player_gravity(char** lvl, float& offset_y, float& velocityY, bool& onGround, float& gravity, float& terminal_Velocity, int& hit_box_factor_x, int& hit_box_factor_y, float& player_x, float& player_y, const int cell_size, int& Pheight, int& Pwidth)
{
    offset_y = player_y;

    offset_y += velocityY;

    char bottom_left_down = lvl[(int)(offset_y + hit_box_factor_y + Pheight) / cell_size][(int)(player_x + hit_box_factor_x) / cell_size];
    char bottom_right_down = lvl[(int)(offset_y + hit_box_factor_y + Pheight) / cell_size][(int)(player_x + hit_box_factor_x + Pwidth) / cell_size];
    char bottom_mid_down = lvl[(int)(offset_y + hit_box_factor_y + Pheight) / cell_size][(int)(player_x + hit_box_factor_x + Pwidth / 2) / cell_size];


    if (bottom_left_down == 'w' || bottom_mid_down == 'w' || bottom_right_down == 'w')
    {
        onGround = true;
    }
    else
    {
        player_y = offset_y;
        onGround = false;
    }

    if (!onGround)
    {
        velocityY += gravity;
        if (velocityY >= terminal_Velocity) velocityY = terminal_Velocity;
    }

    else
    {
        velocityY = 0;
    }

}
void draw_player(RenderWindow& window, Sprite& LstillSprite, float player_x, float player_y) {

    LstillSprite.setPosition(player_x, player_y);
    window.draw(LstillSprite);

}
void display_level(RenderWindow& window, const int height, const int width, char** lvl, Sprite& wallSprite1, const int cell_size, Sprite& spikeSprite, Sprite& platformSprite, Sprite& pitSprite, Sprite& breakableSprite, Sprite& crystalSprite, Sprite& invertedCrystalSprite, float cameraOffsetX) {
    for (int i = 0; i < height; i += 1)
    {
        for (int j = 0; j < width; j += 1)
        {
            if (lvl[i][j] == 'w')
            {
                wallSprite1.setPosition(j * cell_size - cameraOffsetX, i * cell_size);
                window.draw(wallSprite1);
            }
            else if (lvl[i][j] == 's')
            {
                spikeSprite.setPosition(j * cell_size - cameraOffsetX, i * cell_size);
                window.draw(spikeSprite);
            }
            else if (lvl[i][j] == 'p')
            {
                platformSprite.setPosition(j * cell_size - cameraOffsetX, i * cell_size);
                window.draw(platformSprite);
            }
            // Do not draw anything for 'x' (pit)
            else if (lvl[i][j] == 'b')
            {
                breakableSprite.setPosition(j * cell_size - cameraOffsetX, i * cell_size);
                window.draw(breakableSprite);
            }
            else if (lvl[i][j] == 'c') {
                crystalSprite.setPosition(j * cell_size - cameraOffsetX, i * cell_size);
                window.draw(crystalSprite);
            }
            else if (lvl[i][j] == 'i') {  // Add this case
                invertedCrystalSprite.setPosition(j * cell_size - cameraOffsetX, i * cell_size);
                window.draw(invertedCrystalSprite);
            }
        }
    }
}

Player::~Player() {
}
Player::Player(float startX, float startY) : x(startX), y(startY) {}
void Player::draw(RenderWindow& window, bool isControlled) {
    if (isControlled && isBallForm) {
        ballSprite.setPosition(x, y);
        window.draw(ballSprite);
    }
    else {
        sprite.setPosition(x, y);
        window.draw(sprite);
    }
}

void Player::update() {
    // Only for controlled character: handle input
    bool left = Keyboard::isKeyPressed(Keyboard::Left);
    bool right = Keyboard::isKeyPressed(Keyboard::Right);
    if (left && !right) {
        // Accelerate left
        velocityX -= acceleration;
        if (velocityX < -maxSpeed) velocityX = -maxSpeed;
    }
    else if (right && !left) {
        // Accelerate right
        velocityX += acceleration;
        if (velocityX > maxSpeed) velocityX = maxSpeed;
    }
    else {
        // Decelerate to 0 (faster)
        if (velocityX > 0) {
            velocityX -= deceleration;
            if (velocityX < 0) velocityX = 0;
        }
        else if (velocityX < 0) {
            velocityX += deceleration;
            if (velocityX > 0) velocityX = 0;
        }
    }
    if (Keyboard::isKeyPressed(Keyboard::Space) && onGround) {
        velocityY = jumpStrength;
        onGround = false;
        // Play jump sound
        if (gameInstance) {
            static_cast<Game*>(gameInstance)->playJumpSound();
        }
    }

    // Check for ball form transformation
    checkBallForm();

    // Gravity
    velocityY += gravity;
    if (velocityY > terminalVelocity) velocityY = terminalVelocity;
    float cellSize = 64.0f;
    float newX = x;
    float newY = y;
    float pxLeft, pxRight, pxTop, pxBottom;
    int cellLeft, cellRight, cellTop, cellBottom;
    // --- 1. Move X, check wall collision ---
    newX += velocityX;
    pxLeft = newX;
    pxRight = newX + width - 1;
    pxTop = y;
    pxBottom = y + height - 1;
    cellLeft = static_cast<int>(pxLeft / cellSize);
    cellRight = static_cast<int>(pxRight / cellSize);
    cellTop = static_cast<int>(pxTop / cellSize);
    cellBottom = static_cast<int>(pxBottom / cellSize);
    bool collidedX = false;
    if (velocityX > 0) { // Moving right
        for (int row = cellTop; row <= cellBottom; ++row) {
            char tile = getTileAt(currentLevel, cellRight * cellSize, row * cellSize);
            if (tile == 'w' || tile == 'b') {
                newX = cellRight * cellSize - width;
                velocityX = 0;
                collidedX = true;
                break;
            }
        }
    }
    else if (velocityX < 0) { // Moving left
        for (int row = cellTop; row <= cellBottom; ++row) {
            char tile = getTileAt(currentLevel, cellLeft * cellSize, row * cellSize);
            if (tile == 'w' || tile == 'b') {
                newX = (cellLeft + 1) * cellSize;
                velocityX = 0;
                collidedX = true;
                break;
            }
        }
    }
    // --- 2. Move Y, check wall/platform/spike collision ---
    newY += velocityY;
    pxLeft = newX;
    pxRight = newX + width - 1;
    pxTop = newY;
    pxBottom = newY + height - 1;
    cellLeft = static_cast<int>(pxLeft / cellSize);
    cellRight = static_cast<int>(pxRight / cellSize);
    cellTop = static_cast<int>(pxTop / cellSize);
    cellBottom = static_cast<int>(pxBottom / cellSize);
    bool collidedY = false;
    bool landedOnPlatform = false;
    bool landedOnSpike = false;
    if (velocityY > 0) { // Moving down
        for (int col = cellLeft; col <= cellRight; ++col) {
            char tile = getTileAt(currentLevel, col * cellSize, cellBottom * cellSize);
            if (tile == 'w' || tile == 'b') {
                // Align player's bottom to the top of the block
                float blockTop = cellBottom * cellSize;
                newY = blockTop - height;
                velocityY = 0;
                collidedY = true;
                onGround = true;
                break;
            }
        }
        if (!collidedY) {
            for (int col = cellLeft; col <= cellRight; ++col) {
                char tile = getTileAt(currentLevel, col * cellSize, cellBottom * cellSize);
                if (tile == 'p') {
                    float prevBottom = y + height - 1;
                    int prevCellBottom = static_cast<int>(prevBottom / cellSize);
                    if (prevCellBottom < cellBottom) {
                        newY = cellBottom * cellSize - height;
                        velocityY = 0;
                        landedOnPlatform = true;
                        onGround = true;
                        break;
                    }
                }
            }
        }
        if (!collidedY && !landedOnPlatform) {
            for (int col = cellLeft; col <= cellRight; ++col) {
                char tile = getTileAt(currentLevel, col * cellSize, cellBottom * cellSize);
                if (tile == 's') {
                    float prevBottom = y + height - 1;
                    int prevCellBottom = static_cast<int>(prevBottom / cellSize);
                    if (prevCellBottom < cellBottom) {
                        newY = cellBottom * cellSize - height;
                        velocityY = 0;
                        landedOnSpike = true;
                        onGround = true;
                        // --- HP LOGIC START ---
                        takeDamage();
                        if (isDead()) {
                            cout << "Game Over! No health remaining." << endl;
                            // Prompt for score input and return to menu
                            if (gameInstance) { gameInstance->startScoreInput(); }
                        }
                        // --- HP LOGIC END ---
                        break;
                    }
                }
            }
        }
        if (!collidedY && !landedOnPlatform && !landedOnSpike) {
            onGround = false;
        }
    }
    else if (velocityY < 0) { // Moving up
        for (int col = cellLeft; col <= cellRight; ++col) {
            char tile = getTileAt(currentLevel, col * cellSize, cellTop * cellSize);
            if (tile == 'w' || tile == 'b') {
                newY = (cellTop + 1) * cellSize;
                velocityY = 0;
                collidedY = true;
                break;
            }
        }
    }
    else {
        // Not moving vertically
        onGround = false;
    }
    // --- 3. Apply new position ---
    x = newX;
    y = newY;
    // Prevent moving out of the left side of the window
    if (x < 0) x = 0;
    // Prevent moving out of the right side of the level
    if (currentLevel) {
        CurrentLevel* curLevel = static_cast<CurrentLevel*>(currentLevel);
        if (curLevel) {
            float maxX = curLevel->width * curLevel->cell_size - width;
            if (x > maxX) x = maxX;
        }
    }
    // Set ground to bottom row of grid
    float groundY = 13 * 64 - height;
    if (y >= groundY) {
        y = groundY;
        velocityY = 0;
        onGround = true;
    }
    // Pit check (bottomless):
    int playerCellX = static_cast<int>((x + width / 2) / 64);
    int playerCellY = static_cast<int>((y + height) / 64);
    if (getTileAt(currentLevel, playerCellX * 64, playerCellY * 64) == 'x') {
        cout << "Player fell into a pit! Game Over.\n";
        // Prompt for score input and return to menu
        if (gameInstance) { gameInstance->startScoreInput(); }
    }
    // Breakable wall check (if colliding with 'b' and is Knuckles and abilityActive):
    for (int col = cellLeft; col <= cellRight; ++col) {
        char tile = getTileAt(currentLevel, col * cellSize, cellBottom * cellSize);
        if (tile == 'b') {
            Knuckles* k = static_cast<Knuckles*>(this);
            if (k && abilityActive) {
                cout << "Knuckles broke a wall at cell (" << cellBottom << "," << col << ")!\n";
                CurrentLevel* curLevel = static_cast<CurrentLevel*>(this->currentLevel);
                if (curLevel) curLevel->lvl[cellBottom][col] = '\0';
            }
        }
    }
    // --- ADD THIS BLOCK: breakable wall check for left and right sides ---
    for (int row = cellTop; row <= cellBottom; ++row) {
        // Check left side
        char tileLeft = getTileAt(currentLevel, cellLeft * cellSize, row * cellSize);
        if (tileLeft == 'b') {
            Knuckles* k = static_cast<Knuckles*>(this);
            if (k && abilityActive) {
                cout << "Knuckles broke a wall at cell (" << row << "," << cellLeft << ")!\n";
                CurrentLevel* curLevel = static_cast<CurrentLevel*>(this->currentLevel);
                if (curLevel) curLevel->lvl[row][cellLeft] = '\0';
            }
        }
        // Check right side
        char tileRight = getTileAt(currentLevel, cellRight * cellSize, row * cellSize);
        if (tileRight == 'b') {
            Knuckles* k = static_cast<Knuckles*>(this);
            if (k && abilityActive) {
                cout << "Knuckles broke a wall at cell (" << row << "," << cellRight << ")!\n";
                CurrentLevel* curLevel = static_cast<CurrentLevel*>(this->currentLevel);
                if (curLevel) curLevel->lvl[row][cellRight] = '\0';
            }
        }
    }
    // Ability timer update
    if (abilityActive) {
        abilityTimer -= 1.0f / 60.0f; // assuming 60 FPS
        if (abilityTimer <= 0) {
            abilityActive = false;
            onAbilityEnd();
        }
    }

    Knuckles* k = static_cast<Knuckles*>(this);
    if (k && abilityActive) {
        CurrentLevel* curLevel = static_cast<CurrentLevel*>(this->currentLevel);
        if (curLevel) {
            // Check left
            int leftCol = static_cast<int>((newX - 1) / cellSize);
            for (int row = cellTop; row <= cellBottom; ++row) {
                if (leftCol >= 0 && curLevel->lvl[row][leftCol] == 'b') {
                    curLevel->lvl[row][leftCol] = '\0';
                    cout << "Knuckles broke a wall at cell (" << row << "," << leftCol << ")!\n";
                }
            }
            // Check right
            int rightCol = static_cast<int>((newX + width) / cellSize);

            for (int row = cellTop; row <= cellBottom; ++row) {
                if (rightCol < curLevel->width && curLevel->lvl[row][rightCol] == 'b') {
                    curLevel->lvl[row][rightCol] = '\0';
                    cout << "Knuckles broke a wall at cell (" << row << "," << rightCol << ")!\n";
                }
            }
            // Check -
            int topRow = static_cast<int>((newY - 1) / cellSize);

            for (int col = cellLeft; col <= cellRight; ++col) {
                if (topRow >= 0 && curLevel->lvl[topRow][col] == 'b') {
                    curLevel->lvl[topRow][col] = '\0';
                    cout << "Knuckles broke a wall at cell (" << topRow << "," << col << ")!\n";
                }
            }
            // Check below
            int bottomRow = static_cast<int>((newY + height) / cellSize);
            for (int col = cellLeft; col <= cellRight; ++col) {
                if (bottomRow < curLevel->height && curLevel->lvl[bottomRow][col] == 'b') {
                    curLevel->lvl[bottomRow][col] = '\0';
                    cout << "Knuckles broke a wall at cell (" << bottomRow << "," << col << ")!\n";
                }
            }
        }
    }
}
void Player::useSpecialAbility() {
}
void Player::onAbilityEnd() {
}
float Player::getX() const {
    return x;
}
float Player::getY() const {
    return y;
}
void Player::setPosition(float newX, float newY) {
    x = newX;
    y = newY;
    sprite.setPosition(x, y);
}
void Player::setVelocityX(float v) {
    velocityX = v;
}
void Player::setVelocityY(float v) {
    velocityY = v;
}
void Player::setOnGround(bool g) {
    onGround = g;
}
float Player::getVelocityX() const {
    return velocityX;
}
float Player::getVelocityY() const {
    return velocityY;
}
bool Player::isOnGround() const {
    return onGround;
}
void Player::applyBoost() {

}

void Player::updateBoost(float) {
}
void Player::endBoost() {
}

void Player::takeDamage() {
    if (sharedHealth) {
        sharedHealth->takeDamage();
        if (sharedHealth->isDead()) {
            cout << "Player died! Starting score input..." << endl;
            // Play death sound
            if (gameInstance) {
                static_cast<Game*>(gameInstance)->playDeathSound();
                gameInstance->startScoreInput();
            }
        }
    }
}

