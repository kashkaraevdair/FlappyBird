#include <iostream> 
#include <vector>
#include <cstdlib>
#include <thread>  
#include <chrono>
#include <windows.h>
#include <locale> 
#include <conio.h>
#include <ctime>

const int WIDTH = 63;
const int HEIGHT = 40;

const int startPos[2] = { WIDTH / 3, HEIGHT / 2 };

const char playerChar = ' ';
const char emptyChar = 219;
const char groundChar = ' ';
const char pipeChar = ' ';

const int gapSize = 6;
const int pipeSpacing = 20;  // distance between pipes

const int GRAVITY = 1;
const int JUMP_POWER = 5;

bool gameRunning = false;
bool isAlive = false;

int jumping = 0;

int fps = 8;
int waitTime = 1000 / fps;

// ------------------- Entity Base -------------------
class Entity {
public:
    virtual int getX() = 0;
    virtual int getY() = 0;
    virtual void update() = 0;
    virtual char getChar() = 0;
    virtual ~Entity() = default;
};

// ------------------- Player -------------------
class Player : public Entity {
public:
    int x = startPos[0];
    int y = startPos[1];

    int getX() override { return x; }
    int getY() override { return y; }
    char getChar() override { return playerChar; }

    void update() override {
        if (jumping > 0) {
            y -= jumping;
            jumping -= 2;
        }
        else if (jumping < 0) {
            jumping = 0;
        }

        if (y < HEIGHT - 1) {
            y += GRAVITY;
        }
        else {
            isAlive = false;
        }
    }
};

// ------------------- Ground -------------------
class Ground : public Entity {
public:
    int x = WIDTH;
    int y = HEIGHT - 1;

    int getX() override { return x; }
    int getY() override { return y; }
    char getChar() override { return groundChar; }

    void update() override {
        if (x < 0) x = WIDTH;
        x--;
    }
};

// ------------------- Pipe -------------------
class Pipe : public Entity {
public:
    int x;
    int gapY;

    Pipe(int startX, int gapStart) : x(startX), gapY(gapStart) {}

    int getX() override { return x; }
    int getY() override { return 0; }
    char getChar() override { return pipeChar; }

    void update() override {
        x -= 2;

        // Reset when pipe leaves screen
        if (x < 0) {
            x = WIDTH - 1;

            // Pick a new random gap safely inside bounds
            int minGapY = 2;
            int maxGapY = HEIGHT - gapSize - 2;
            gapY = minGapY + (rand() % (maxGapY - minGapY + 1));
        }
    }
};

// ------------------- Globals -------------------
std::vector<Entity*> entities;

// ------------------- Functions -------------------
std::string drawFrame();
void addEntity(Entity* entity);
void clearScreen();
void jump();
void createGround();
void spawnPipes();
bool checkCollision(Player* player, std::vector<Entity*>& entities);

// ------------------- Main -------------------
int main() {
    srand(static_cast<unsigned>(time(0)));

    gameRunning = true;
    isAlive = true;

    // Spawn Player
    Player* player = new Player();
    addEntity(player);

    // Spawn Ground
    createGround();

    // Spawn Pipes
    spawnPipes();

    // Game loop
    while (gameRunning && isAlive) {
        char key = 0;
        if (_kbhit()) {
            key = _getch();
            if (key == ' ' || key == 'w') {
                jump();
            }
        }

        // Update
        for (Entity* entity : entities) {
            entity->update();
        }

        Player* player = nullptr;
        for (Entity* e : entities) {
            player = dynamic_cast<Player*>(e);
            if (player) break;
        }

        if (player && checkCollision(player, entities)) {
            isAlive = false;
        }


        // Draw
        clearScreen();
        std::string frame = drawFrame();
        std::cout << frame;

        // Delay
        std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
    }

    // Cleanup
    for (Entity* entity : entities) {
        delete entity;
    }
}

// ------------------- Helper Functions -------------------
void addEntity(Entity* entity) { entities.push_back(entity); }

std::string drawFrame() {
    std::string frame = "";

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            char c = emptyChar;

            // Draw Player + Ground
            for (Entity* e : entities) {
                if (dynamic_cast<Player*>(e) || dynamic_cast<Ground*>(e)) {
                    if (e->getX() == x && e->getY() == y) {
                        c = e->getChar();
                        break;
                    }
                }
            }

            // Draw Pipes
            for (Entity* e : entities) {
                Pipe* pipe = dynamic_cast<Pipe*>(e);
                if (pipe && x >= pipe->getX() - 2 && x <= pipe->getX()) {
                    if (y < pipe->gapY || y > pipe->gapY + gapSize) {
                        c = pipeChar;
                    }
                }
            }

            frame.push_back(c);
        }
        frame.push_back('\n');
    }
    return frame;
}

void clearScreen() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos = { 0, 0 };
    SetConsoleCursorPosition(hOut, pos);
}

void jump() { jumping = JUMP_POWER; }

void createGround() {
    for (int i = 0; i < WIDTH; i++) {
        if (i % 2 == 0) {
            Ground* g = new Ground();
            g->x = i;
            g->y = HEIGHT - 1;
            addEntity(g);
        }
    }
}

void spawnPipes() {
    int minGapY = 2;
    int maxGapY = HEIGHT - gapSize - 2;
    int gapY = minGapY + (rand() % (maxGapY - minGapY + 1));

    Pipe* p = new Pipe(WIDTH - 1, gapY);
    addEntity(p);
}

bool checkCollision(Player* player, std::vector<Entity*>& entities) {
    int px = player->getX();
    int py = player->getY();

    for (Entity* e : entities) {
        Pipe* pipe = dynamic_cast<Pipe*>(e);
        if (pipe) {

            if (px >= pipe->getX() - 2 && px <= pipe->getX()) {
                if (py < pipe->gapY || py > pipe->gapY + gapSize) {
                    return true;
                }
            }
        }
    }

    // Ground or ceiling
    if (py >= HEIGHT - 1 || py <= 0) {
        return true;
    }

    return false;
}