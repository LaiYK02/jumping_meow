/*
    Jumping Meow -- Final Version
    Visual Studio 2022 + freeglut

    Features:
    - Infinite Vertical Scrolling
    - 4 Biomes: Well, City, Clouds, Space
    - 3-Part Massive Skyscrapers (Base, Shaft, Roof)
    - Seamless Biome Transitions (No Void Gaps)
    - distinct visual styles and outlines
*/
#include <iostream>
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#include <gl/glut.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <string>
#include <iostream>

using namespace std;

// --- FIX FOR COMPILATION ERROR E0020 ---
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

// ================= CONFIGURATION =================
const int WINDOW_W = 1280;
const int WINDOW_H = 800;
const float GRAVITY = -1700.0f;
const float JUMP_VELOCITY = 850.0f;
const float MOVE_SPEED = 450.0f;

const float CAT_W = 50;
const float CAT_H = 60; // Cat height

const float PLAYABLE_WIDTH = 860.0f;
const float LEFT_BOUND = (WINDOW_W - PLAYABLE_WIDTH) / 2.0f;
const float RIGHT_BOUND = LEFT_BOUND + PLAYABLE_WIDTH;

const float VISIBLE_MARGIN_X = 280.0f;
const float MIN_GEN_X = VISIBLE_MARGIN_X;
const float MAX_GEN_X = WINDOW_W - VISIBLE_MARGIN_X;

const float FIXED_LAYER_GAP = 100.0f;
const int GEN_LAYERS_AHEAD = 30;
const int KEEP_LAYERS_BEHIND = 10;
const float DEATH_DELAY_TIME = 1.5f;

const float FRAGILE_BREAK_TIME = 0.5f;
const int INITIAL_FRAGILE_CHANCE = 20;
const int CHANCE_INCREMENT = 5;
const int LAYERS_PER_INCREMENT = 5;
const int MAX_FRAGILE_CHANCE = 75;

const int ITEM_CHANCE_PERCENT = 1;
const float BUFF_DURATION = 2.0f;
const float BUFF_MULTIPLIER = 3.0f;

enum PlatformSize { SMALL, MEDIUM, LARGE };
const float WIDTH_SMALL = 80.0f;
const float WIDTH_MEDIUM = 150.0f;
const float WIDTH_LARGE = 250.0f;
const float PLATFORM_H = 24.0f;
const float MIN_HORIZONTAL_GAP = 20.0f;

enum CloudSize { CS_SMALL, CS_MEDIUM, CS_LARGE };
const float CLOUD_W_SMALL = 180.0f;
const float CLOUD_W_MEDIUM = 300.0f;
const float CLOUD_W_LARGE = 450.0f;
const float CLOUD_GEN_GAP = 150.0f;

enum GameState { START_SCREEN, PLAYING, FALLING, GAME_OVER };

// --- BIOME THRESHOLDS ---
const int BIOME_WELL_LIMIT = 100;
const int BIOME_CITY_LIMIT = 300;
const int BIOME_CLOUD_LIMIT = 1000;
const float MAX_CLOUD_HEIGHT = BIOME_CLOUD_LIMIT * FIXED_LAYER_GAP + 5000;

// ================= DATA STRUCTURES =================

struct Particle {
    float x, y, vx, vy;
    float size, life;
    float r, g, b;
};

enum ItemType { ITEM_BUFF, ITEM_TREAT };
struct Item {
    float x, y, w, h;
    bool active;
    float floatOffset;
    ItemType type;
};

struct Platform {
    float x, y, w, h;
    bool isFragile;
    float crumbleTime;
    bool active;
    float shakeX, shakeY;
    bool triggered;
};

struct UFO {
    float x, y, w, h;
    float vx;        
    bool active;
    float hoverTime;
};

struct Bird {
    float x, y, w, h;
    float vx;       
    bool active;
    float wingAnim;
};

struct BackgroundCloud {
    float x, y;
    CloudSize size;
    int shapeVariant;
};

struct Cat {
    float x, y, vx, vy;
    float runAnimTime;
    float jumpAnimTime;
    int facing;
    float headAngle;
    bool isJumping;
    bool wasOnGround;
    float bodyYOffset;
    float earTwitch;
    float tailWag;
    float buffTime;
};

struct Range { float start, end; };

struct CityBuilding {
    float x, y, w, totalH;
    float baseH; // Bottom section height
    float roofH; // Top section height
    float shade;
    float zOffset;
};

// ================= GLOBAL VARIABLES =================
GameState gameState = PLAYING;
float stateTimer = 0.0f;

vector<Bird> birds;
vector<Platform> platforms;
vector<Particle> particles;
vector<Item> items;
vector<BackgroundCloud> clouds;
vector<CityBuilding> cityBuildings;
vector<UFO> ufos;

Cat cat;
float cameraY = 0;
float playTime = 0;
bool keyLeft = false;
bool keyRight = false;

float lastSpawnY = 0;
float highestReachedY = 0;
long long gameScore = 0;   
long long actionScore = 0;  
int maxLayerIndex = 0;

GLfloat lightPos[] = { 200.0f, 500.0f, 500.0f, 1.0f };
GLuint oiiaiTextureId;

const int NUM_BGS = 4;
GLuint bgTextures[NUM_BGS];

const int NUM_WINDOW_TEX = 4;
GLuint windowTextures[NUM_WINDOW_TEX];

// ================= UTILITIES =================
float randf(float a, float b) {
    return a + (float)rand() / RAND_MAX * (b - a);
}

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

float blockNoise(int x, int y, int scale) {
    int X = x / scale;
    int Y = y / scale;
    int n = X + Y * 57;
    n = (n << 13) ^ n;
    float res = (1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f);
    return (res + 1.0f) / 2.0f;
}

float coordRand(float x, float y) {
    int n = (int)x + (int)y * 57;
    n = (n << 13) ^ n;
    return (1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0f);
}

void drawSolidCircle(float cx, float cy, float r, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; i++) {
        float theta = 2.0f * 3.1415926f * float(i) / float(segments);
        glVertex2f(cx + r * cosf(theta), cy + r * sinf(theta));
    }
    glEnd();
}

void drawString(float x, float y, void* font, const char* string) {
    const char* c;
    glRasterPos2f(x, y);
    for (c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

// ================= TEXTURE GENERATION =================
const int TEX_SIZE = 16;
GLubyte texturePixels[TEX_SIZE][TEX_SIZE][3];

void generatePlaceholderTextureData() {
    srand(42);
    for (int i = 0; i < TEX_SIZE; i++) {
        for (int j = 0; j < TEX_SIZE; j++) {
            int base = 30;
            int r = base + rand() % 40;
            int g = base + rand() % 30;
            int b = base + rand() % 20;
            if (i > 10 && j > 4 && j < 12) { r += 60; g += 50; b += 40; }
            texturePixels[i][j][0] = (GLubyte)r;
            texturePixels[i][j][1] = (GLubyte)g;
            texturePixels[i][j][2] = (GLubyte)b;
        }
    }
}

void loadOiiaiTexture() {
    generatePlaceholderTextureData();
    glGenTextures(1, &oiiaiTextureId);
    glBindTexture(GL_TEXTURE_2D, oiiaiTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_SIZE, TEX_SIZE, 0, GL_RGB, GL_UNSIGNED_BYTE, texturePixels);
}

// --- BACKGROUND GENERATORS ---
const int BG_TEX_SIZE = 512;
GLubyte bgPixels[BG_TEX_SIZE][BG_TEX_SIZE][3];

void setBgPixel(int x, int y, float r, float g, float b) {
    if (x < 0 || x >= BG_TEX_SIZE || y < 0 || y >= BG_TEX_SIZE) return;
    bgPixels[y][x][0] = (GLubyte)(min(255.0f, max(0.0f, r * 255)));
    bgPixels[y][x][1] = (GLubyte)(min(255.0f, max(0.0f, g * 255)));
    bgPixels[y][x][2] = (GLubyte)(min(255.0f, max(0.0f, b * 255)));
}

void createTexture(GLuint& texID, bool repeat = true) {
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, BG_TEX_SIZE, BG_TEX_SIZE, 0, GL_RGB, GL_UNSIGNED_BYTE, bgPixels);
}

void drawRectOnTex(int x, int y, int w, int h, float r, float g, float b) {
    for (int iy = y; iy < y + h; iy++) {
        for (int ix = x; ix < x + w; ix++) {
            setBgPixel(ix, iy, r, g, b);
        }
    }
}

void generateWindowTextures() {
    const int WIN_TEX_SIZE = 64;
    GLubyte winPixels[WIN_TEX_SIZE][WIN_TEX_SIZE][3];
    srand(555);
    for (int t = 0; t < NUM_WINDOW_TEX; t++) {
        int gridX = 4 + rand() % 4;
        int gridY = 8 + rand() % 8;
        for (int y = 0; y < WIN_TEX_SIZE; y++) {
            for (int x = 0; x < WIN_TEX_SIZE; x++) {
                bool isWindow = (x % gridX < gridX - 2) && (y % gridY < gridY - 3);
                bool lit = rand() % 100 < 40;
                float r, g, b;
                if (isWindow && lit) { r = 0.8f; g = 0.85f; b = 0.9f; }
                else if (isWindow) { r = 0.2f; g = 0.25f; b = 0.35f; }
                else { r = 0.3f; g = 0.3f; b = 0.32f; }
                winPixels[y][x][0] = (GLubyte)(r * 255);
                winPixels[y][x][1] = (GLubyte)(g * 255);
                winPixels[y][x][2] = (GLubyte)(b * 255);
            }
        }
        glGenTextures(1, &windowTextures[t]);
        glBindTexture(GL_TEXTURE_2D, windowTextures[t]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, WIN_TEX_SIZE, WIN_TEX_SIZE, 0, GL_RGB, GL_UNSIGNED_BYTE, winPixels);
    }
}

void generateWellBg() {
    for (int y = 0; y < BG_TEX_SIZE; y++) {
        float t = (float)y / BG_TEX_SIZE;
        for (int x = 0; x < BG_TEX_SIZE; x++) {
            float r = 0.05f * t; float g = 0.05f * t; float b = 0.1f * t + 0.05f;
            setBgPixel(x, y, r, g, b);
        }
    }
    int brickH = 32; int brickW = 64;
    auto drawBrickWall = [&](int startX, int endX) {
        for (int y = 0; y < BG_TEX_SIZE; y++) {
            int row = y / brickH; int offset = (row % 2) * (brickW / 2);
            for (int x = startX; x < endX; x++) {
                int bx = (x + offset) % brickW; int by = y % brickH;
                if (bx < 4 || by < 4) setBgPixel(x, y, 0.3f, 0.3f, 0.3f);
                else {
                    float noise = randf(-0.05f, 0.05f); float shade = (float)by / brickH;
                    setBgPixel(x, y, 0.4f + noise - shade * 0.2f, 0.2f + noise - shade * 0.1f, 0.1f + noise);
                }
            }
        }
        if (startX == 0) drawRectOnTex(endX - 10, 0, 10, BG_TEX_SIZE, 0.2f, 0.2f, 0.2f);
        else drawRectOnTex(startX, 0, 10, BG_TEX_SIZE, 0.2f, 0.2f, 0.2f);
        };
    drawBrickWall(0, 128); drawBrickWall(384, 512);
}

void generateCityBg() {
    srand(999);
    for (int y = 0; y < BG_TEX_SIZE; y++) {
        float t = (float)y / BG_TEX_SIZE;
        for (int x = 0; x < BG_TEX_SIZE; x++) {
            float r = lerp(0.6f, 0.3f, t); float g = lerp(0.8f, 0.5f, t); float b = lerp(1.0f, 0.9f, t);
            setBgPixel(x, y, r, g, b);
        }
    }
}

void generateCloudBg() {
    for (int y = 0; y < BG_TEX_SIZE; y++) {
        float t = (float)y / BG_TEX_SIZE;
        for (int x = 0; x < BG_TEX_SIZE; x++) {
            float r = lerp(0.4f, 0.0f, t); float g = lerp(0.6f, 0.0f, t); float b = lerp(0.9f, 0.1f, t);
            setBgPixel(x, y, r, g, b);
        }
    }
}

void generateSpaceBg() {
    for (int y = 0; y < BG_TEX_SIZE; y++) {
        for (int x = 0; x < BG_TEX_SIZE; x++) {
            bgPixels[y][x][0] = 10; bgPixels[y][x][1] = 0; bgPixels[y][x][2] = 20;
            if (rand() % 1500 == 0) { bgPixels[y][x][0] = 255; bgPixels[y][x][1] = 255; bgPixels[y][x][2] = 255; }
        }
    }
}

void generateAllBackgrounds() {
    generateWellBg(); createTexture(bgTextures[0]);
    generateCityBg(); createTexture(bgTextures[1], false);
    generateCloudBg(); createTexture(bgTextures[2]);
    generateSpaceBg(); createTexture(bgTextures[3], false);
    generateWindowTextures();
}

// ================= GAME LOGIC =================

float getPlatformWidth(PlatformSize size) {
    switch (size) {
    case SMALL: return WIDTH_SMALL;
    case MEDIUM: return WIDTH_MEDIUM;
    case LARGE: return WIDTH_LARGE;
    default: return WIDTH_MEDIUM;
    }
}

// ================= PARTICLE SYSTEM =================
void createExplosion(float x, float y, float w, float h, float r, float g, float b) {
    int particleCount = 20;
    for (int i = 0; i < particleCount; i++) {
        Particle p;
        p.x = x + randf(0, w); p.y = y + randf(0, h);
        p.vx = randf(-200, 200); p.vy = randf(-100, 300);
        p.size = randf(5, 12); p.life = 1.0f;
        p.r = r * randf(0.8f, 1.2f); p.g = g * randf(0.8f, 1.2f); p.b = b * randf(0.8f, 1.2f);
        particles.push_back(p);
    }
}

void updateParticles(float dt) {
    for (auto& p : particles) {
        p.x += p.vx * dt; p.y += p.vy * dt; p.vy += GRAVITY * dt; p.life -= dt * 1.5f;
    }
    particles.erase(remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0; }), particles.end());
}

void drawParticles() {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glBegin(GL_QUADS);
    for (const auto& p : particles) {
        glColor4f(p.r, p.g, p.b, p.life);
        glVertex2f(p.x - p.size / 2, p.y - p.size / 2); glVertex2f(p.x + p.size / 2, p.y - p.size / 2);
        glVertex2f(p.x + p.size / 2, p.y + p.size / 2); glVertex2f(p.x - p.size / 2, p.y + p.size / 2);
    }
    glEnd(); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

// ================= PLATFORM GENERATION & MANAGEMENT =================
bool isOverlapping(float start, float end, const vector<Range>& occupiedRanges) {
    for (const auto& range : occupiedRanges) {
        if (start < range.end + MIN_HORIZONTAL_GAP && end > range.start - MIN_HORIZONTAL_GAP) return true;
    }
    return false;
}

// ================= PLATFORM GENERATION (Enemies Replace Platforms) =================
void spawnNextPlatform() {
    float baseLayerY = lastSpawnY + FIXED_LAYER_GAP;

    // 1. Calculate Thresholds & Difficulty
    float wellHeight = BIOME_WELL_LIMIT * FIXED_LAYER_GAP;
    float cityHeight = BIOME_CITY_LIMIT * FIXED_LAYER_GAP;
    float cloudHeight = BIOME_CLOUD_LIMIT * FIXED_LAYER_GAP;

    int difficultyLevel = 0;
    if (baseLayerY > cloudHeight) difficultyLevel = 3;      // Space
    else if (baseLayerY > cityHeight) difficultyLevel = 2;  // Sky
    else if (baseLayerY > wellHeight) difficultyLevel = 1;  // City
    else difficultyLevel = 0;                               // Well

    // 2. Define Platform Parameters
    int fragileChance = 0;
    int smallChance = 0;
    int largeChance = 0;
    int singlePlatformChance = 0;
    bool allowThreePlatforms = false;

    switch (difficultyLevel) {
    case 0: // WELL (Easy)
        fragileChance = 5;
        smallChance = 5;
        largeChance = 60;
        singlePlatformChance = 15;
        allowThreePlatforms = true;
        break;

    case 1: // CITY (Normal)
        fragileChance = 30;
        smallChance = 30;
        largeChance = 30;
        singlePlatformChance = 30;
        allowThreePlatforms = false;
        break;

    case 2: // SKY (Hard)
        fragileChance = 55;
        smallChance = 50;
        largeChance = 15;
        singlePlatformChance = 50;
        allowThreePlatforms = false;
        break;

    case 3: // SPACE (Extreme)
        fragileChance = 90;
        smallChance = 70;
        largeChance = 10;
        singlePlatformChance = 70;
        allowThreePlatforms = false;
        break;
    }

    // 3. Determine Initial Platform Count (1, 2, or 3)
    int rCount = rand() % 100;
    int count = 1;

    if (allowThreePlatforms) {
        count = (rCount < 30) ? 1 : (rCount < 70) ? 2 : 3;
    }
    else {
        count = (rCount < singlePlatformChance) ? 1 : 2;
    }

    // ============================================================
    // 4. ENEMY SPAWN LOGIC (Replaces a Platform)
    // Condition: Only spawn enemy if we have at least 2 platforms.
    // This ensures there is always at least 1 safe platform remaining.
    // ============================================================
    if (count >= 2) {
        bool enemySpawned = false;
        int enemyRoll = rand() % 100;

        // A. BIRD GENERATION (City 1%, Sky 5%)
        if (!enemySpawned && (difficultyLevel == 1 || difficultyLevel == 2)) {
            int chance = (difficultyLevel == 1) ? 1 : 5; // City=1%, Sky=5%

            if (enemyRoll < chance) {
                Bird b;
                b.w = 40; b.h = 30;
                b.y = baseLayerY + randf(50, 150);
                b.active = true;
                b.wingAnim = 0;

                if (rand() % 2 == 0) {
                    b.x = MIN_GEN_X; b.vx = randf(100, 200);
                }
                else {
                    b.x = MAX_GEN_X; b.vx = randf(-200, -100);
                }
                birds.push_back(b);
                enemySpawned = true;
            }
        }

        // B. UFO GENERATION (Space 10%)
        if (!enemySpawned && difficultyLevel == 3) {
            if (enemyRoll < 10) { // Space=10%
                UFO u;
                u.w = 50; u.h = 30;
                u.y = baseLayerY + randf(80, 200);
                u.active = true;
                u.hoverTime = 0;

                if (rand() % 2 == 0) {
                    u.x = MIN_GEN_X; u.vx = randf(150, 250);
                }
                else {
                    u.x = MAX_GEN_X; u.vx = randf(-250, -150);
                }
                ufos.push_back(u);
                enemySpawned = true;
            }
        }

        // C. REPLACEMENT
        // If an enemy was spawned, reduce platform count by 1.
        if (enemySpawned) {
            count--;
        }
    }
    // ============================================================

    // 5. Spawn Remaining Platforms
    vector<Range> occupiedRanges;
    int generatedCount = 0;

    for (int i = 0; i < count; ++i) {
        PlatformSize size;
        int rSize = rand() % 100;
        if (rSize < smallChance) size = SMALL;
        else if (rSize < smallChance + largeChance) size = LARGE;
        else size = MEDIUM;

        float w = getPlatformWidth(size);
        float h = PLATFORM_H;
        bool fragile = (rand() % 100 < fragileChance);

        float x = 0; bool found = false; int attempts = 0;

        while (attempts < 20) {
            x = randf(MIN_GEN_X, MAX_GEN_X - w);
            if (!isOverlapping(x, x + w, occupiedRanges)) { found = true; break; }
            attempts++;
        }

        if (found) {
            platforms.push_back({ x, baseLayerY, w, h, fragile, 0.0f, true, 0.0f, 0.0f, false });
            occupiedRanges.push_back({ x, x + w });
            generatedCount++;
            //-- - ITEM GENERATION(Modified) -- -
            int itemRoll = rand() % 100;

            if (itemRoll < ITEM_CHANCE_PERCENT) {
                float itemW = 20; float itemH = 15;
                items.push_back({ x + w / 2 - itemW / 2, baseLayerY + h + 15, itemW, itemH, true, 0.0f, ITEM_BUFF });
            }
            else if (itemRoll < ITEM_CHANCE_PERCENT + 10) {
                float itemW = 20; float itemH = 30; 
                items.push_back({ x + w / 2 - itemW / 2, baseLayerY + h + 20, itemW, itemH, true, 0.0f, ITEM_TREAT });
            }
        }
    }

    // 6. Guaranteed Spawn (Fallback)
    // If logic dictated platforms but placement failed, force one.
    // Note: If 'count' became 0 because of some bug, this saves it.
    if (generatedCount == 0) {
        PlatformSize size = (difficultyLevel >= 2) ? SMALL : MEDIUM;
        float w = getPlatformWidth(size);
        float h = PLATFORM_H;
        float x = WINDOW_W / 2.0f - w / 2.0f + randf(-50, 50);

        platforms.push_back({ x, baseLayerY, w, h, false, 0.0f, true, 0.0f, 0.0f, false });
    }

    lastSpawnY = baseLayerY;
}

// --- CITY GENERATION (Realistic Massive Buildings) ---
void generateStaticCity() {
    float hWell = BIOME_WELL_LIMIT * FIXED_LAYER_GAP;
    cityBuildings.clear();

    float currentX = LEFT_BOUND - 2000;
    float endX = RIGHT_BOUND + 2000;

    while (currentX < endX) {
        CityBuilding b;
        b.w = 800.0f + randf(0, 700.0f);
        b.totalH = 3000.0f + randf(0, 4000.0f);
        b.x = currentX;
        b.y = hWell; // Grounded at city start

        b.baseH = 250.0f + randf(0, 150.0f); // Base section
        b.roofH = 100.0f + randf(0, 150.0f); // Roof section

        b.shade = randf(0.5f, 0.8f);
        b.zOffset = -500.0f - randf(0, 400.0f);

        cityBuildings.push_back(b);
        currentX += b.w * 0.7f + randf(0, 100.0f);
    }
}

void managePlatforms() {
    float targetGenHeight = cat.y + (GEN_LAYERS_AHEAD * FIXED_LAYER_GAP);
    while (lastSpawnY < targetGenHeight) spawnNextPlatform();
    float deleteThreshold = highestReachedY - (KEEP_LAYERS_BEHIND * FIXED_LAYER_GAP);
    if (highestReachedY < 500) deleteThreshold = -500;
    platforms.erase(remove_if(platforms.begin(), platforms.end(), [deleteThreshold](const Platform& p) { return p.y < deleteThreshold || !p.active; }), platforms.end());
    items.erase(remove_if(items.begin(), items.end(), [deleteThreshold](const Item& i) { return i.y < deleteThreshold || !i.active; }), items.end());
}

// ================= CLOUD DRAWING =================
void draw2DCloud(const BackgroundCloud& c) {
    glPushMatrix(); glTranslatef(c.x, c.y, -50.0f);
    glColor4f(1.0f, 1.0f, 1.0f, 0.7f);
    float baseRadius = 40.0f; int numCircles = 3; float widthSpread = 0;
    switch (c.size) {
    case CS_SMALL: numCircles = 3; widthSpread = CLOUD_W_SMALL * 0.6f; baseRadius = 35; break;
    case CS_MEDIUM: numCircles = 5; widthSpread = CLOUD_W_MEDIUM * 0.7f; baseRadius = 45; break;
    case CS_LARGE: numCircles = 7; widthSpread = CLOUD_W_LARGE * 0.7f; baseRadius = 55; break;
    }
    int localSeed = c.shapeVariant;
    auto localRandf = [&](float min, float max) {
        localSeed = (localSeed * 1103515245 + 12345) & 0x7FFFFFFF;
        return min + (float)localSeed / 2147483648.0f * (max - min);
        };
    for (int i = 0; i < numCircles; i++) {
        float offsetX = lerp(-widthSpread / 2, widthSpread / 2, (float)i / (numCircles - 1)) + localRandf(-15, 15);
        float offsetY = localRandf(-10, 15);
        float r = baseRadius * localRandf(0.8f, 1.2f);
        if (i > 0 && i < numCircles - 1) r *= 1.2f;
        drawSolidCircle(offsetX, offsetY, r, 16);
    }
    glColor4f(0.95f, 0.95f, 1.0f, 0.5f);
    drawSolidCircle(0, -baseRadius * 0.5f, widthSpread * 0.6f, 20);
    glPopMatrix();
}

// ================= AUDIO SYSTEM =================
void initAudio() {
    mciSendStringA("close all", NULL, 0, NULL);

    mciSendStringA("open \"bgm.mp3\" type mpegvideo alias bgm", NULL, 0, NULL);
    mciSendStringA("setaudio bgm volume to 100", NULL, 0, NULL);

    mciSendStringA("open \"oiiai.mp3\" type mpegvideo alias oiiai", NULL, 0, NULL);
    mciSendStringA("setaudio oiiai volume to 400", NULL, 0, NULL);

    mciSendStringA("open \"jump.mp3\" type mpegvideo alias jump", NULL, 0, NULL);
    mciSendStringA("open \"meow.mp3\" type mpegvideo alias get", NULL, 0, NULL);
    mciSendStringA("open \"die.mp3\" type mpegvideo alias die", NULL, 0, NULL);
}

void playBGM() {
    mciSendStringA("stop oiiai", NULL, 0, NULL);
    mciSendStringA("play bgm repeat", NULL, 0, NULL);
}

void playOiiaiBGM() {
    mciSendStringA("stop bgm", NULL, 0, NULL);
    mciSendStringA("play oiiai from 0 repeat", NULL, 0, NULL);
}

void stopBGM() {
    mciSendStringA("stop bgm", NULL, 0, NULL);
    mciSendStringA("stop oiiai", NULL, 0, NULL);
}

void playSoundEffect(string name) {
    string cmd = "play " + name + " from 0";
    MCIERROR err = mciSendStringA(cmd.c_str(), NULL, 0, NULL);

    if (err != 0) {
        char errorBuf[256];
        mciGetErrorStringA(err, errorBuf, 256);
        cout << "[MCI Error] playing " << name << " fail: " << errorBuf << endl;
    }
    else {
        cout << "[MCI Success] playing: " << name << endl;
    }
}

// ================= INITIALIZATION (Fixed: No Clouds in Space) =================
void initGame() {
    srand(12345);
    gameState = PLAYING; 
    stateTimer = 0.0f;
    actionScore = 0;
    gameScore = 0;
    maxLayerIndex = 0;

    // Reset Cat
    cat.x = WINDOW_W / 2.0f - CAT_W / 2.0f; cat.y = 150;
    cat.vx = 0; cat.vy = 0;
    cat.runAnimTime = 0; cat.jumpAnimTime = 0; cat.facing = 1;
    cat.headAngle = 0; cat.isJumping = true; cat.wasOnGround = false;
    cat.bodyYOffset = 0; cat.earTwitch = 0; cat.tailWag = 0; cat.buffTime = 0;

    cameraY = 0; playTime = 0;

    // Clear vectors
    platforms.clear();
    particles.clear(); 
    items.clear();
    clouds.clear();
    birds.clear();
    ufos.clear();

    generateStaticCity();

    // --- CLOUD GENERATION FIX ---
    // Calculate exactly where Space begins
    float spaceStartHeight = BIOME_CLOUD_LIMIT * FIXED_LAYER_GAP;

    // Start generating clouds from the top of the City
    float currentCloudY = BIOME_CITY_LIMIT * FIXED_LAYER_GAP;

    // Loop until we hit the Space boundary (STOP generating here)
    while (currentCloudY < spaceStartHeight) {
        currentCloudY += CLOUD_GEN_GAP;

        // Strict check: if the next row is already in space, break immediately
        if (currentCloudY >= spaceStartHeight) break;

        if (rand() % 100 < 33) {
            int count = (rand() % 100 < 50) ? 1 : (rand() % 2 + 2);
            for (int i = 0; i < count; i++) {
                CloudSize size = (rand() % 100 < 40) ? CS_SMALL : (rand() % 100 < 80) ? CS_MEDIUM : CS_LARGE;

                float randomOffsetY = randf(-CLOUD_GEN_GAP / 3, CLOUD_GEN_GAP / 3);
                float spawnY = currentCloudY + randomOffsetY;

                // Double check: Ensure individual cloud doesn't cross into space due to random offset
                if (spawnY < spaceStartHeight - 50) { // -50 buffer to keep them strictly below
                    clouds.push_back({ randf(MIN_GEN_X - 300, MAX_GEN_X + 300), spawnY, size, rand() });
                }
            }
        }
    }

    // Initial Platform Setup
    srand((unsigned)time(nullptr));
    highestReachedY = 200;
    platforms.push_back({ MIN_GEN_X - 50, 0, (MAX_GEN_X - MIN_GEN_X) + 100, PLATFORM_H, false, 0.0f, true, 0.0f, 0.0f, false });
    lastSpawnY = 0;
    managePlatforms();
}

void initGL() {
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    loadOiiaiTexture();
    generateAllBackgrounds();
    GLfloat ambient[] = { 0.3f, 0.3f, 0.3f, 1.0f }; GLfloat diffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    glDisable(GL_LIGHT0); glLightfv(GL_LIGHT0, GL_AMBIENT, ambient); glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
}

// ================= PHYSICS & UPDATE (With Invincible Super Jump) =================
void updatePhysics(float dt) {
    if (gameState == START_SCREEN) { playTime += dt; return; }
    if (gameState == GAME_OVER) return;

    playTime += dt;
    managePlatforms();

    // --- SCORE CALCULATION (Layer Score) ---
    // Update highest reached Y for physics
    if (gameState == PLAYING && cat.y > highestReachedY) highestReachedY = cat.y;

    // Calculate current layer index
    int currentLayer = (int)(cat.y / FIXED_LAYER_GAP);
    // Update max layer reached (only increases)
    if (currentLayer > maxLayerIndex) maxLayerIndex = currentLayer;

    // Update Total Score: (Layers * 100) + Action Points
    gameScore = (long long)maxLayerIndex * 100 + actionScore;
    // ---------------------------------------

    updateParticles(dt);
    for (auto& i : items) if (i.active) i.floatOffset = sinf(playTime * 5.0f) * 5.0f;

    if (cat.buffTime > 0) {
        if ((cat.buffTime -= dt) <= 0) {
            cat.buffTime = 0;
            if (gameState == PLAYING) { 
                playBGM();
            }
        }
    }

    // --- Platforms Logic ---
    for (auto& p : platforms) {
        if (abs(p.y - cat.y) > 2000 || !p.active) continue;
        if (p.isFragile && p.triggered) {
            p.crumbleTime += dt; p.shakeX = randf(-4.0f, 4.0f); p.shakeY = randf(-4.0f, 4.0f);
            if (p.crumbleTime > FRAGILE_BREAK_TIME) { p.active = false; createExplosion(p.x, p.y, p.w, p.h, 0.8f, 0.4f, 0.3f); }
        }
        else { p.shakeX = 0; p.shakeY = 0; }
    }

    // --- Cat Movement ---
    cat.vx = 0;
    if (keyLeft) { cat.vx -= MOVE_SPEED; cat.facing = -1; }
    else if (keyRight) { cat.vx += MOVE_SPEED; cat.facing = 1; }
    float targetHeadAngle = (cat.vx != 0) ? cat.facing * 10.0f : 0;
    cat.headAngle = lerp(cat.headAngle, targetHeadAngle, dt * 10); cat.earTwitch += dt * 5;
    cat.tailWag = cat.isJumping ? sinf(playTime * 8) * 10 : (cat.vx != 0 ? sinf(cat.runAnimTime * 4) * 15 : sinf(playTime * 2) * 5);
    cat.vy += GRAVITY * dt; cat.x += cat.vx * dt; cat.y += cat.vy * dt;
    if (cat.x > RIGHT_BOUND) cat.x = LEFT_BOUND - CAT_W + 10; else if (cat.x + CAT_W < LEFT_BOUND) cat.x = RIGHT_BOUND - 10;

    // --- Birds Logic ---
    if (gameState == PLAYING) {
        for (auto& b : birds) {
            if (!b.active) continue;
            b.x += b.vx * dt;
            if (b.x < LEFT_BOUND || b.x + b.w > RIGHT_BOUND) b.vx = -b.vx;
            if (abs(b.y - cat.y) > 100) continue;

            if (cat.buffTime > 0) continue; // Invincible

            bool collisionX = cat.x + CAT_W > b.x + 5 && cat.x < b.x + b.w - 5;
            bool collisionY = cat.y < b.y + b.h && cat.y + CAT_H > b.y;
            if (collisionX && collisionY) {
                bool isStomp = (cat.vy < 0) && (cat.y > b.y + b.h * 0.5f);
                if (isStomp) {
                    b.active = false;
                    cat.vy = JUMP_VELOCITY * 0.8f;
                    cat.isJumping = true;
                    createExplosion(b.x, b.y, b.w, b.h, 0.9f, 0.9f, 0.9f);
                    actionScore += 500;

                    playSoundEffect("get");
                }
                else {
                    gameState = FALLING;
                    stateTimer = 0.0f;
                    cat.vx = (b.vx > 0) ? 300 : -300; cat.vy = -500;

                    stopBGM();
                    playSoundEffect("die");
                }
            }
        }

        // --- UFO Logic ---
        for (auto& u : ufos) {
            if (!u.active) continue;
            u.x += u.vx * dt;
            if (u.x < LEFT_BOUND || u.x + u.w > RIGHT_BOUND) u.vx = -u.vx;
            if (abs(u.y - cat.y) > 100) continue;

            if (cat.buffTime > 0) continue; // Invincible

            float currentY = u.y + sinf(playTime * 5.0f) * 5.0f;
            bool collisionX = cat.x + CAT_W > u.x + 5 && cat.x < u.x + u.w - 5;
            bool collisionY = cat.y < currentY + u.h && cat.y + CAT_H > currentY;
            if (collisionX && collisionY) {
                bool isStomp = (cat.vy < 0) && (cat.y > currentY + u.h * 0.4f);
                if (isStomp) {
                    u.active = false; cat.vy = JUMP_VELOCITY * 1.2f; cat.isJumping = true;
                    createExplosion(u.x, currentY, u.w, u.h, 0.2f, 1.0f, 0.2f);
                    actionScore += 500; 
                }
                else {
                    gameState = FALLING; stateTimer = 0.0f;
                    cat.vx = (u.vx > 0) ? 400 : -400; cat.vy = -500;
                }
            }
        }
    }

    // --- Collision: Platforms & Items ---
    bool onGround = false;
    if (gameState == PLAYING) {
        for (auto& p : platforms) {
            if (abs(p.y - cat.y) > 200 || !p.active) continue;
            if (cat.vy <= 0 && cat.x + CAT_W > p.x && cat.x < p.x + p.w && cat.y <= p.y + p.h && cat.y > p.y) {
                cat.y = p.y + p.h;
                cat.vy = JUMP_VELOCITY * (cat.buffTime > 0 ? BUFF_MULTIPLIER : 1.0f);
                onGround = true;
                cat.jumpAnimTime = 0.5f;
                if (p.isFragile) p.triggered = true;

                playSoundEffect("jump");
            }
        }
        for (auto& i : items) {
            if (abs(i.y - cat.y) > 200 || !i.active) continue;
            if (cat.x < i.x + i.w && cat.x + CAT_W > i.x && cat.y < i.y + i.h + i.floatOffset && cat.y + CAT_H > i.y + i.floatOffset) {
                i.active = false;
                createExplosion(i.x, i.y, i.w, i.h, 1.0f, 1.0f, 0.0f);

                playSoundEffect("get");

                if (i.type == ITEM_BUFF) {
                    cat.buffTime = BUFF_DURATION;
                    actionScore += 300; 
                    playOiiaiBGM();
                }
                else if (i.type == ITEM_TREAT) {
                    actionScore += 150;
                }
            }
        }
    }

    if (onGround) { cat.isJumping = false; cat.runAnimTime += dt * 15 * abs(cat.vx) / MOVE_SPEED; }
    else { cat.isJumping = true; if ((cat.jumpAnimTime -= dt) < 0) cat.jumpAnimTime = 0; }
    if (onGround && !cat.wasOnGround && cat.vy < 0) cat.bodyYOffset = -5.0f;
    cat.bodyYOffset = lerp(cat.bodyYOffset, 0, dt * 20); cat.wasOnGround = onGround;
    cameraY = lerp(cameraY, cat.y - WINDOW_H * 0.35f, dt * 5.0f);

    float voidHeight = highestReachedY - (KEEP_LAYERS_BEHIND * FIXED_LAYER_GAP);
    if (highestReachedY < 500) voidHeight = -500;
    if (gameState == PLAYING && cat.y < voidHeight) { 
        gameState = FALLING;
        stateTimer = 0.0f;

        stopBGM();             
        playSoundEffect("die");
    }
    if (gameState == FALLING && (stateTimer += dt) >= DEATH_DELAY_TIME) gameState = GAME_OVER;

    float cleanupThreshold = highestReachedY - 1000;
    birds.erase(remove_if(birds.begin(), birds.end(), [cleanupThreshold](const Bird& b) { return b.y < cleanupThreshold || !b.active; }), birds.end());
    ufos.erase(remove_if(ufos.begin(), ufos.end(), [cleanupThreshold](const UFO& u) { return u.y < cleanupThreshold || !u.active; }), ufos.end());
}

// ================= DRAWING =================
void drawBlock(float w1, float w2, float h, float d, float r, float g, float b) {
    glDisable(GL_TEXTURE_2D); glColor3f(r, g, b); glBegin(GL_QUADS);
    glNormal3f(0, 0, 1); glVertex3f(-w1 / 2, h / 2, d / 2); glVertex3f(w1 / 2, h / 2, d / 2); glVertex3f(w2 / 2, -h / 2, d / 2); glVertex3f(-w2 / 2, -h / 2, d / 2);
    glNormal3f(0, 0, -1); glVertex3f(w1 / 2, h / 2, -d / 2); glVertex3f(-w1 / 2, h / 2, -d / 2); glVertex3f(-w2 / 2, -h / 2, -d / 2); glVertex3f(w2 / 2, -h / 2, -d / 2);
    glNormal3f(0, 1, 0); glVertex3f(-w1 / 2, h / 2, -d / 2); glVertex3f(w1 / 2, h / 2, -d / 2); glVertex3f(w1 / 2, h / 2, d / 2); glVertex3f(-w1 / 2, h / 2, d / 2);
    glNormal3f(0, -1, 0); glVertex3f(-w2 / 2, -h / 2, d / 2); glVertex3f(w2 / 2, -h / 2, d / 2); glVertex3f(w2 / 2, -h / 2, -d / 2); glVertex3f(-w2 / 2, -h / 2, -d / 2);
    glNormal3f(-1, 0, 0); glVertex3f(-w1 / 2, h / 2, -d / 2); glVertex3f(-w1 / 2, h / 2, d / 2); glVertex3f(-w2 / 2, -h / 2, d / 2); glVertex3f(-w2 / 2, -h / 2, -d / 2);
    glNormal3f(1, 0, 0); glVertex3f(w1 / 2, h / 2, d / 2); glVertex3f(w1 / 2, h / 2, -d / 2); glVertex3f(w2 / 2, -h / 2, -d / 2); glVertex3f(w2 / 2, -h / 2, d / 2);
    glEnd(); glEnable(GL_TEXTURE_2D);
}

// --- PLATFORM DRAWING (With Fixed Outlines) ---
void drawPlatform(const Platform& p) {
    if (!p.active || abs(p.y - cat.y) > 1000) return;

    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glPushMatrix(); glTranslatef(p.shakeX, p.shakeY, 0);

    float hWell = BIOME_WELL_LIMIT * FIXED_LAYER_GAP;
    float hCity = BIOME_CITY_LIMIT * FIXED_LAYER_GAP;
    float hCloud = BIOME_CLOUD_LIMIT * FIXED_LAYER_GAP;

    glLineWidth(2.5f);

    if (p.y < hWell) {
        // --- 1. WELL (Wood) ---
        if (p.isFragile) glColor3f(0.3f, 0.25f, 0.2f); else glColor3f(0.6f, 0.4f, 0.2f);
        glBegin(GL_QUADS); glVertex3f(p.x, p.y, 0); glVertex3f(p.x + p.w, p.y, 0); glVertex3f(p.x + p.w, p.y + p.h, 0); glVertex3f(p.x, p.y + p.h, 0); glEnd();
        glColor3f(0.2f, 0.15f, 0.1f); glBegin(GL_LINES); for (float ly = 4; ly < p.h; ly += 6) { glVertex3f(p.x, p.y + ly, 0.1f); glVertex3f(p.x + p.w, p.y + ly, 0.1f); } glEnd();
        glColor3f(0.0f, 0.0f, 0.0f); glBegin(GL_LINE_LOOP); glVertex3f(p.x, p.y, 0.5f); glVertex3f(p.x + p.w, p.y, 0.5f); glVertex3f(p.x + p.w, p.y + p.h, 0.5f); glVertex3f(p.x, p.y + p.h, 0.5f); glEnd();
        if (p.isFragile) { glColor3f(0.1f, 0.05f, 0.05f); glBegin(GL_QUADS); glVertex3f(p.x + 10, p.y + 5, 0.2f); glVertex3f(p.x + 20, p.y + 5, 0.2f); glVertex3f(p.x + 20, p.y + 15, 0.2f); glVertex3f(p.x + 10, p.y + 15, 0.2f); glEnd(); }
    }
    else if (p.y < hCity) {
        // --- 2. CITY (Concrete) ---
        if (p.isFragile) glColor3f(0.6f, 0.6f, 0.6f); else glColor3f(0.7f, 0.7f, 0.7f);
        glBegin(GL_QUADS); glVertex3f(p.x, p.y, 0); glVertex3f(p.x + p.w, p.y, 0); glVertex3f(p.x + p.w, p.y + p.h, 0); glVertex3f(p.x, p.y + p.h, 0); glEnd();
        glBegin(GL_POINTS); for (int i = 0; i < p.w; i += 4) { float n = coordRand(p.x + i, p.y); glColor3f(0.5f + n * 0.1f, 0.5f + n * 0.1f, 0.5f + n * 0.1f); glVertex3f(p.x + i, p.y + 12 + n * 10, 0.1f); } glEnd();
        glColor3f(0.0f, 0.0f, 0.0f); glBegin(GL_LINE_LOOP); glVertex3f(p.x, p.y, 0.5f); glVertex3f(p.x + p.w, p.y, 0.5f); glVertex3f(p.x + p.w, p.y + p.h, 0.5f); glVertex3f(p.x, p.y + p.h, 0.5f); glEnd();
        if (p.isFragile) { glColor3f(0.2f, 0.2f, 0.2f); glBegin(GL_LINE_STRIP); glVertex3f(p.x + p.w * 0.3f, p.y, 0.2f); glVertex3f(p.x + p.w * 0.4f, p.y + 10, 0.2f); glVertex3f(p.x + p.w * 0.35f, p.y + 20, 0.2f); glEnd(); }
    }
    else if (p.y < hCloud) {
        // --- 3. CLOUD (FIXED OUTLINES) ---
        int numPuffs = (int)(p.w / 20.0f) + 1;

        // Outline Layer
        if (p.isFragile) glColor3f(0.2f, 0.2f, 0.25f); // Dark for fragile
        else glColor3f(0.9f, 0.9f, 0.95f); // White/Light for normal

        for (int i = 0; i < numPuffs; i++) {
            float px = p.x + (i * 20.0f) + 10.0f;
            drawSolidCircle(px, p.y + p.h / 2, 17.0f, 12);
        }

        // Fill Layer
        if (p.isFragile) glColor3f(0.3f, 0.3f, 0.35f);
        else glColor3f(1.0f, 1.0f, 1.0f);

        for (int i = 0; i < numPuffs; i++) {
            float px = p.x + (i * 20.0f) + 10.0f;
            drawSolidCircle(px, p.y + p.h / 2, 15.0f, 12);
        }
    }
    else {
        // --- 4. SPACE (Iron) ---
        if (p.isFragile) glColor3f(0.6f, 0.3f, 0.2f); else glColor3f(0.4f, 0.4f, 0.5f);
        glBegin(GL_QUADS); glVertex3f(p.x, p.y, 0); glVertex3f(p.x + p.w, p.y, 0); glVertex3f(p.x + p.w, p.y + p.h, 0); glVertex3f(p.x, p.y + p.h, 0); glEnd();
        glColor3f(0.8f, 0.8f, 0.85f); glBegin(GL_POINTS); glVertex3f(p.x + 2, p.y + 2, 0.1f); glVertex3f(p.x + p.w - 2, p.y + 2, 0.1f); glVertex3f(p.x + 2, p.y + p.h - 2, 0.1f); glVertex3f(p.x + p.w - 2, p.y + p.h - 2, 0.1f); glEnd();
        glColor3f(0.9f, 0.9f, 1.0f); glBegin(GL_LINE_LOOP); glVertex3f(p.x, p.y, 0.5f); glVertex3f(p.x + p.w, p.y, 0.5f); glVertex3f(p.x + p.w, p.y + p.h, 0.5f); glVertex3f(p.x, p.y + p.h, 0.5f); glEnd();
        if (p.isFragile) { glColor3f(0.7f, 0.4f, 0.1f); glBegin(GL_POINTS); for (int i = 0; i < 20; i++) glVertex3f(p.x + randf(0, p.w), p.y + randf(0, p.h), 0.1f); glEnd(); }
    }

    glLineWidth(1.0f);
    glPopMatrix(); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
}

void drawUFO(const UFO& u) {
    if (!u.active) return;

    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    float hoverY = sinf(playTime * 5.0f) * 5.0f;
    glTranslatef(u.x + u.w / 2, u.y + u.h / 2 + hoverY, 20.0f);

    glColor3f(0.7f, 0.7f, 0.75f);
    glPushMatrix();
    glScalef(1.0f, 0.4f, 1.0f); 
    glutSolidSphere(25, 20, 20);
    glPopMatrix();

    glColor4f(0.2f, 1.0f, 0.2f, 0.8f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPushMatrix();
    glTranslatef(0, 5, 0);
    glScalef(0.6f, 0.6f, 0.6f);
    glutSolidSphere(20, 15, 15);
    glPopMatrix();
    glDisable(GL_BLEND);

    float blink = sinf(playTime * 20.0f);
    if (blink > 0) glColor3f(1.0f, 0.2f, 0.2f); 
    else glColor3f(1.0f, 1.0f, 0.0f);           

    glBegin(GL_POINTS);
    for (int i = 0; i < 8; i++) {
        float angle = i * 3.14159f * 0.25f + playTime;
        glVertex2f(cosf(angle) * 20, sinf(angle) * 5 - 5);
    }
    glEnd();

    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
}

void drawBird(const Bird& b) {
    if (!b.active) return;

    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(b.x + b.w / 2, b.y + b.h / 2, 20.0f);

    if (b.vx > 0) glRotatef(180, 0, 1, 0);

    glColor3f(0.9f, 0.9f, 0.95f);
    glBegin(GL_QUADS);
    glVertex2f(-15, -10); glVertex2f(15, -10);
    glVertex2f(15, 10); glVertex2f(-15, 10);
    glEnd();

    glColor3f(1.0f, 0.6f, 0.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-15, 5); glVertex2f(-25, 0); glVertex2f(-15, -5);
    glEnd();

    glColor3f(0.0f, 0.0f, 0.0f);
    drawSolidCircle(-8, 5, 2, 8);

    float wingY = sinf(playTime * 15.0f) * 10.0f;
    glColor3f(0.8f, 0.8f, 0.85f);
    glBegin(GL_TRIANGLES);
    glVertex2f(0, 0);
    glVertex2f(20, wingY);
    glVertex2f(-10, wingY);
    glEnd();

    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
}

void drawItem(const Item& i) {
    if (!i.active) return;

    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(i.x + i.w / 2, i.y + i.h / 2 + i.floatOffset, 0);
    glRotatef(playTime * 100, 0, 1, 0);

    if (i.type == ITEM_BUFF) {
        glColor3f(0.8f, 0.1f, 0.1f);
        GLUquadric* q = gluNewQuadric();
        glPushMatrix(); 
        glRotatef(-90, 1, 0, 0);
        gluCylinder(q, 10, 10, 15, 12, 1);
        glPopMatrix();

        glColor3f(0.7f, 0.7f, 0.7f);
        glPushMatrix(); 
        glTranslatef(0, 15, 0);
        glRotatef(-90, 1, 0, 0);
        gluDisk(q, 0, 10, 12, 1);
        glPopMatrix();

        glPushMatrix();
        glRotatef(-90, 1, 0, 0); 
        gluDisk(q, 0, 10, 12, 1);
        glPopMatrix();

        gluDeleteQuadric(q);
    }
    else if (i.type == ITEM_TREAT) {
        glRotatef(45, 0, 0, 1);

        glColor3f(1.0f, 0.6f, 0.8f);
        glScalef(1.0f, 3.0f, 0.5f); 
        glutSolidCube(10);

        glColor3f(0.8f, 0.4f, 0.6f);
        glPushMatrix(); glTranslatef(0, 5, 0); glScalef(1.1f, 0.1f, 1.1f); glutSolidCube(10); glPopMatrix();
        glPushMatrix(); glTranslatef(0, -5, 0); glScalef(1.1f, 0.1f, 1.1f); glutSolidCube(10); glPopMatrix();
    }

    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
}

void drawOiiaCat() {
    glPushMatrix(); glTranslatef(cat.x + CAT_W / 2, cat.y + cat.bodyYOffset + 20, 0); glRotatef(playTime * 1000.0f, 0, 1, 0); glScalef(15.0f, 15.0f, 15.0f);
    glEnable(GL_LIGHTING); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, oiiaiTextureId); glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_TEXTURE_GEN_S); glEnable(GL_TEXTURE_GEN_T);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR); glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    GLfloat sP[] = { 1,0,0,0 }, tP[] = { 0,1,0,0 }; glTexGenfv(GL_S, GL_OBJECT_PLANE, sP); glTexGenfv(GL_T, GL_OBJECT_PLANE, tP);
    glPushMatrix(); glScalef(1.5f, 0.9f, 1.2f); glRotatef(20, 1, 0, 0); glutSolidDodecahedron(); glPopMatrix();
    glPushMatrix(); glTranslatef(0.9f, 0.6f, 0.2f); glRotatef(-30, 0, 0, 1); glScalef(0.7f, 0.7f, 0.7f); glutSolidDodecahedron(); glPopMatrix();
    glDisable(GL_TEXTURE_GEN_S); glDisable(GL_TEXTURE_GEN_T); glBindTexture(GL_TEXTURE_2D, 0); glPopMatrix();
}

void drawNormalCat() {
    float ls = cat.isJumping ? (cat.vy > 0 ? 0.8f : 1.1f) : 1.0f;
    glPushMatrix(); glTranslatef(cat.x + CAT_W / 2, cat.y + cat.bodyYOffset + 30 * ls, 0); if (cat.facing == -1) glRotatef(180, 0, 1, 0);
    float rG = 0.85f, gG = 0.55f, bG = 0.25f, rD = 0.25f, gD = 0.25f, bD = 0.3f;
    glPushMatrix(); glTranslatef(0, 5, 0); drawBlock(35, 40, 20, 25, rD, gD, bD); glTranslatef(0, -20, 0); drawBlock(40, 35, 20, 25, rG, gG, bG); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 25, 2); glRotatef(cat.headAngle, 0, 1, 0); drawBlock(50, 25, 30, 25, rG, gG, bG);
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glColor3f(0.95f, 0.75f, 0.55f); glBegin(GL_QUADS); glVertex3f(-10, -5, 13); glVertex3f(10, -5, 13); glVertex3f(8, -15, 13); glVertex3f(-8, -15, 13); glEnd(); glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);
    glColor3f(rG, gG, bG); glBegin(GL_TRIANGLES); glNormal3f(0, 0, 1); glVertex3f(-25, 15, 12.5); glVertex3f(-15, 15, 12.5); glVertex3f(-28, 28, 10); glVertex3f(15, 15, 12.5); glVertex3f(25, 15, 12.5); glVertex3f(28, 28, 10); glEnd(); glPopMatrix();
    glPushMatrix(); glTranslatef(0, -10, -12.5); glRotatef(cat.tailWag + 30, 1, 0, 0); glTranslatef(0, 10, 0); drawBlock(8, 6, 25, 8, rG, gG, bG); glPopMatrix(); glPopMatrix();
}

void drawStartScreen() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);

    glColor4f(0, 0, 0, 0.6f); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS); glVertex2f(0, 0); glVertex2f(WINDOW_W, 0); glVertex2f(WINDOW_W, WINDOW_H); glVertex2f(0, WINDOW_H); glEnd(); glDisable(GL_BLEND);

    glColor3f(1.0f, 0.8f, 0.2f);
    drawString(WINDOW_W / 2 - 100, WINDOW_H / 2 + 60, GLUT_BITMAP_TIMES_ROMAN_24, "JUMPING MEOW");

    glColor3f(1.0f, 1.0f, 1.0f);
    static float blinkTimer = 0;
    blinkTimer += 0.05f;
    if ((int)blinkTimer % 2 == 0) {
        drawString(WINDOW_W / 2 - 90, WINDOW_H / 2 - 40, GLUT_BITMAP_HELVETICA_18, "Press SPACE to Start");
    }

    glColor3f(0.8f, 0.8f, 0.8f);
    drawString(WINDOW_W / 2 - 140, WINDOW_H / 2 - 150, GLUT_BITMAP_HELVETICA_12, "Use LEFT / RIGHT Arrows or A / D to Move");

    glEnable(GL_TEXTURE_2D); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

void drawRainbowFilter() {

    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST); 
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float speed = 4.0f; 
    float r = (sinf(playTime * speed) + 1.0f) * 0.5f;
    float g = (sinf(playTime * speed + 2.09f) + 1.0f) * 0.5f;
    float b = (sinf(playTime * speed + 4.18f) + 1.0f) * 0.5f;

    float alpha = 0.35f; 

    glColor4f(r, g, b, alpha);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(WINDOW_W, 0);
    glVertex2f(WINDOW_W, WINDOW_H);
    glVertex2f(0, WINDOW_H);
    glEnd();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

void drawGameOver() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.7f); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS); glVertex2f(0, 0); glVertex2f(WINDOW_W, 0); glVertex2f(WINDOW_W, WINDOW_H); glVertex2f(0, WINDOW_H); glEnd(); glDisable(GL_BLEND);
    glColor3f(1, 0.2f, 0.2f); drawString(WINDOW_W / 2 - 60, WINDOW_H / 2 + 20, GLUT_BITMAP_TIMES_ROMAN_24, "GAME OVER");
    glColor3f(1, 1, 1); drawString(WINDOW_W / 2 - 80, WINDOW_H / 2 - 20, GLUT_BITMAP_HELVETICA_18, ("Highest Reached: " + to_string((int)highestReachedY)).c_str());
    glColor3f(1, 1, 0); drawString(WINDOW_W / 2 - 70, WINDOW_H / 2 - 60, GLUT_BITMAP_HELVETICA_18, "Press 'R' to Restart");
    glEnable(GL_TEXTURE_2D); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

// --- WORLD SPACE DRAWING (FIXED: Isolated Randomness) ---
void drawWorldSpaceBackgrounds() {
    // 1. Setup Camera
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(45.0f, (float)WINDOW_W / WINDOW_H, 10.0f, 5000.0f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(WINDOW_W / 2.0, cameraY + WINDOW_H / 2.0, 0.0,
        WINDOW_W / 2.0, cameraY + WINDOW_H / 2.0, -100.0,
        0.0, 1.0, 0.0);

    // Disable Depth Test for pure 2D layering
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);

    float bgZ = -1000.0f;
    float worldLeft = WINDOW_W / 2.0f - WINDOW_W * 0.5f - 200;
    float worldRight = WINDOW_W / 2.0f + WINDOW_W * 0.5f + 200;

    // Pillar geometry
    float leftPillarW = VISIBLE_MARGIN_X * 1.5f;
    float rightPillarW = VISIBLE_MARGIN_X * 1.5f;
    float pillarLeftEnd = worldLeft + leftPillarW;
    float pillarRightStart = worldRight - rightPillarW;

    // Biome Heights
    float hWell = BIOME_WELL_LIMIT * FIXED_LAYER_GAP;
    float hCity = BIOME_CITY_LIMIT * FIXED_LAYER_GAP;
    float hCloud = BIOME_CLOUD_LIMIT * FIXED_LAYER_GAP;
    float hSpace = hCloud + 10000.0f;

    // --- [CRITICAL FIX] Local Random Generator ---
    // Do NOT use srand() or rand() here, it breaks game logic!
    unsigned int localSeed = 12345;
    auto localRand = [&]() {
        localSeed = localSeed * 1103515245 + 12345;
        return (unsigned int)(localSeed / 65536) % 32768;
        };
    auto localRandRange = [&](int min, int max) {
        return min + (localRand() % (max - min + 1));
        };
    auto localRandFloat = [&](float min, float max) {
        return min + (float)(localRand() % 10000) / 10000.0f * (max - min);
        };

    auto drawLayer = [&](GLuint texID, float startY, float endY, bool stretchCenter) {
        glBindTexture(GL_TEXTURE_2D, texID);
        float height = endY - startY;
        float vRepeatSides = height / 1000.0f;
        float vRepeatCenter = stretchCenter ? 1.0f : (height / 1000.0f);

        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(worldLeft, startY, bgZ);
        glTexCoord2f(0.25f, 0.0f); glVertex3f(pillarLeftEnd, startY, bgZ);
        glTexCoord2f(0.25f, vRepeatSides); glVertex3f(pillarLeftEnd, endY, bgZ);
        glTexCoord2f(0.0f, vRepeatSides); glVertex3f(worldLeft, endY, bgZ);

        glTexCoord2f(0.25f, 0.0f); glVertex3f(pillarLeftEnd, startY, bgZ - 10);
        glTexCoord2f(0.75f, 0.0f); glVertex3f(pillarRightStart, startY, bgZ - 10);
        glTexCoord2f(0.75f, vRepeatCenter); glVertex3f(pillarRightStart, endY, bgZ - 10);
        glTexCoord2f(0.25f, vRepeatCenter); glVertex3f(pillarLeftEnd, endY, bgZ - 10);

        glTexCoord2f(0.75f, 0.0f); glVertex3f(pillarRightStart, startY, bgZ);
        glTexCoord2f(1.0f, 0.0f); glVertex3f(worldRight, startY, bgZ);
        glTexCoord2f(1.0f, vRepeatSides); glVertex3f(worldRight, endY, bgZ);
        glTexCoord2f(0.75f, vRepeatSides); glVertex3f(pillarRightStart, endY, bgZ);
        glEnd();
        };

    // --- 1. WELL (Bottom) ---
    if (cameraY < hWell + WINDOW_H) {
        drawLayer(bgTextures[0], -2000, hWell, true);
    }

    // --- 2. CITY (Fixed: Continuous Buildings & Isolated Randomness) ---
    if (cameraY > hWell - WINDOW_H && cameraY < hCity + WINDOW_H) {

        // A. Sky Background
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glColor3f(0.1f, 0.1f, 0.3f);
        glVertex3f(worldLeft, hWell, bgZ); glVertex3f(worldRight, hWell, bgZ);
        glColor3f(0.4f, 0.6f, 0.9f);
        glVertex3f(worldRight, hCity, bgZ); glVertex3f(worldLeft, hCity, bgZ);
        glEnd();

        // B. Procedural Buildings
        // Reset local seed only, keeping global rand() safe for platforms
        localSeed = 9999;
        float currentX = worldLeft;

        while (currentX < worldRight) {
            float bWidth = 180.0f + localRandRange(0, 150);

            // Calculate Total Height
            float maxAvailHeight = hCity - hWell;
            float bTotalHeight = maxAvailHeight * (0.4f + localRandRange(0, 60) / 100.0f);

            float yBaseStart = hWell;
            float yBaseEnd = hWell + 150.0f;
            float yRoofStart = hWell + bTotalHeight;
            float yRoofEnd = yRoofStart + 30.0f;

            float gap = -10.0f;
            float shade = 0.3f + localRandRange(0, 40) / 100.0f;

            // 1. BASE
            glColor3f(shade * 0.6f, shade * 0.6f, shade * 0.65f);
            glBegin(GL_QUADS);
            glVertex3f(currentX, yBaseStart, bgZ + 5);
            glVertex3f(currentX + bWidth, yBaseStart, bgZ + 5);
            glVertex3f(currentX + bWidth, yBaseEnd, bgZ + 5);
            glVertex3f(currentX, yBaseEnd, bgZ + 5);
            glEnd();

            // 2. MIDDLE SHAFT (Continuous)
            glColor3f(shade, shade, shade);
            glBegin(GL_QUADS);
            glVertex3f(currentX + 10, yBaseEnd, bgZ + 5);
            glVertex3f(currentX + bWidth - 10, yBaseEnd, bgZ + 5);
            glVertex3f(currentX + bWidth - 10, yRoofStart, bgZ + 5);
            glVertex3f(currentX + 10, yRoofStart, bgZ + 5);
            glEnd();

            // 3. WINDOWS
            glColor3f(0.6f, 0.8f, 1.0f);
            glBegin(GL_LINES);
            for (float wy = yBaseEnd + 20; wy < yRoofStart - 10; wy += 40) {
                if (localRandRange(0, 10) > 2) {
                    glVertex3f(currentX + 20, wy, bgZ + 6);
                    glVertex3f(currentX + bWidth - 20, wy, bgZ + 6);
                }
            }
            glEnd();

            // 4. ROOF
            glColor3f(shade * 0.5f, shade * 0.5f, shade * 0.55f);
            glBegin(GL_QUADS);
            glVertex3f(currentX + 5, yRoofStart, bgZ + 5);
            glVertex3f(currentX + bWidth - 5, yRoofStart, bgZ + 5);
            glVertex3f(currentX + bWidth - 5, yRoofEnd, bgZ + 5);
            glVertex3f(currentX + 5, yRoofEnd, bgZ + 5);
            glEnd();

            // Antenna
            glColor3f(0.8f, 0.2f, 0.2f);
            glBegin(GL_LINES);
            glVertex3f(currentX + bWidth / 2, yRoofEnd, bgZ + 5);
            glVertex3f(currentX + bWidth / 2, yRoofEnd + 80, bgZ + 5);
            glEnd();

            currentX += bWidth + gap;
        }

        // --- TRANSITION RIM ---
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.25f, 0.25f, 0.25f);
        glBegin(GL_QUADS);
        glVertex3f(worldLeft, hWell - 20, bgZ + 10);
        glVertex3f(worldRight, hWell - 20, bgZ + 10);
        glVertex3f(worldRight, hWell + 10, bgZ + 10);
        glVertex3f(worldLeft, hWell + 10, bgZ + 10);
        glEnd();

        glEnable(GL_TEXTURE_2D);
    }

    // --- 3. CLOUDS ---
    if (cameraY > hCity - WINDOW_H && cameraY < hCloud + WINDOW_H) {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.4f, 0.7f, 1.0f);
        glBegin(GL_QUADS);
        glVertex3f(worldLeft, hCity, bgZ); glVertex3f(worldRight, hCity, bgZ);
        glVertex3f(worldRight, hCloud, bgZ); glVertex3f(worldLeft, hCloud, bgZ);
        glEnd();
        glEnable(GL_TEXTURE_2D); glColor3f(1.0f, 1.0f, 1.0f);
    }

    // --- 4. SPACE ---
    if (cameraY > hCloud - WINDOW_H) {
        glBindTexture(GL_TEXTURE_2D, bgTextures[3]);
        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); 
        glVertex3f(worldLeft, hCloud, bgZ);
        glTexCoord2f(1.0f, 0.0f);
        glVertex3f(worldRight, hCloud, bgZ);
        glTexCoord2f(1.0f, 1.0f);
        glVertex3f(worldRight, hSpace, bgZ);
        glTexCoord2f(0.0f, 1.0f);
        glVertex3f(worldLeft, hSpace, bgZ);
        glEnd();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);
}

// ================= RENDER SCENE =================
void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    drawWorldSpaceBackgrounds();

    int currentLayer = (int)(cat.y / FIXED_LAYER_GAP);

    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity();
    gluPerspective(45.0f, (float)WINDOW_W / WINDOW_H, 10.0f, 5000.0f);
    glMatrixMode(GL_MODELVIEW); 
    glLoadIdentity();
    gluLookAt(WINDOW_W / 2.0, cameraY + WINDOW_H / 2.0, 600.0, WINDOW_W / 2.0, cameraY + WINDOW_H / 2.0, 0.0, 0.0, 1.0, 0.0);

    glEnable(GL_LIGHT0); 
    lightPos[1] = cameraY + 600;
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    glDisable(GL_LIGHTING); 
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    for (const auto& cloud : clouds) if (cloud.y > cameraY - 400 && cloud.y < cameraY + WINDOW_H + 400) draw2DCloud(cloud);
    glEnable(GL_TEXTURE_2D); 
    glEnable(GL_LIGHTING);

    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();

    glColor3f(1.0f, 1.0f, 0.0f); 
    string scoreText = "Score: " + to_string(gameScore);
    drawString(20, WINDOW_H - 40, GLUT_BITMAP_TIMES_ROMAN_24, scoreText.c_str());

    glColor3f(1.0f, 1.0f, 1.0f);
    string layerText = "Max Layer: " + to_string(maxLayerIndex);
    drawString(20, WINDOW_H - 70, GLUT_BITMAP_HELVETICA_18, layerText.c_str());

    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING);

    for (auto& p : platforms) drawPlatform(p);
    for (auto& i : items) drawItem(i);
    for (auto& b : birds) drawBird(b);
    for (auto& u : ufos) drawUFO(u);
    drawParticles();
    if (cat.buffTime > 0) {
        drawOiiaCat();
    }
    else {
        drawNormalCat();
    }
    if (cat.buffTime > 0) {
        drawRainbowFilter();
    }
    if (gameState == GAME_OVER) { 
        drawGameOver(); 
    }
    if (gameState == START_SCREEN) {
        drawStartScreen();
    }
    glutSwapBuffers();
}

// ================= GLUT CALLBACKS =================
void display() { 
    renderScene(); 
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
}

void update(int) { 
    static int last = 0;
    int t = glutGet(GLUT_ELAPSED_TIME);
    if (!last) last = t; float dt = (t - last) / 1000.0f;
    last = t; if (dt > 0.03f) dt = 0.03f; updatePhysics(dt);
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void keyDown(unsigned char key, int, int) { 
    if (gameState == START_SCREEN && key == ' ') {
        initGame();
        playBGM();
        return;
    }
    if (key == 'r' || key == 'R') { 
        if (gameState == GAME_OVER) { 
            initGame();
            playBGM();
        }
    } 
    if (key == 'a' || key == 'A') keyLeft = true; 
    if (key == 'd' || key == 'D') keyRight = true; 
    if (key == 27) exit(0); 
}

void keyUp(unsigned char key, int, int) { 
    if (key == 'a' || key == 'A') keyLeft = false;
    if (key == 'd' || key == 'D') keyRight = false;
}

void specialDown(int key, int, int) { 
    if (key == GLUT_KEY_LEFT) keyLeft = true; 
    if (key == GLUT_KEY_RIGHT) keyRight = true; 
}

void specialUp(int key, int, int) { 
    if (key == GLUT_KEY_LEFT) keyLeft = false;
    if (key == GLUT_KEY_RIGHT) keyRight = false;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv); glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H); glutCreateWindow("Jumping Meow -- Styled Platforms");
    initGL(); 
    initAudio();
    initGame();
    gameState = START_SCREEN;
    glutDisplayFunc(display); 
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown); 
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutTimerFunc(0, update, 0);
    glutMainLoop();
    return 0;
}