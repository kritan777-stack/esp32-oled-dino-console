#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h> // Built-in ESP32 library to save High Score forever

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Preferences storage;

// Pin setup
const int BUTTON_PIN = 4;
const int GROUND_Y = 56;

// Dino variables
float dinoY = GROUND_Y - 14;
float speedY = 0;
float gravity = 0.85;
float jumpPower = -9.5;
bool onGround = true;

// Obstacle variables (Cactus + Flying Bird)
float cactusX = 128;
int cactusHeight = 14;

float birdX = 200;
int birdY = 34;
bool birdActive = false;

// Background scenery variables (Clouds & Mountains)
float cloudX = 90;
float mountainX = 40;

// Game state variables
float gameSpeed = 3.5;
int score = 0;
int bestScore = 0;
bool gameOver = false;
bool nightMode = false;

void setup() {
  Wire.begin(21, 22);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Load saved high score from ESP32 flash memory
  storage.begin("dino-game", false);
  bestScore = storage.getInt("best", 0);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;); // Stop if OLED is not found
  }
}

// Draw the Dino character
void drawDino(int x, int y) {
  display.fillRect(x + 4, y, 8, 6, SSD1306_WHITE);     // Head
  display.fillRect(x, y + 5, 10, 6, SSD1306_WHITE);    // Body
  display.drawPixel(x + 9, y + 2, SSD1306_BLACK);      // Eye

  // Simple leg animation
  if ((score % 2 == 0) || !onGround) {
    display.drawLine(x + 2, y + 11, x + 2, y + 14, SSD1306_WHITE);
    display.drawLine(x + 7, y + 11, x + 7, y + 13, SSD1306_WHITE);
  } else {
    display.drawLine(x + 2, y + 11, x + 2, y + 13, SSD1306_WHITE);
    display.drawLine(x + 7, y + 11, x + 7, y + 14, SSD1306_WHITE);
  }
}

// Draw a Cactus obstacle
void drawCactus(int x, int h) {
  int top = GROUND_Y - h;
  display.fillRect(x + 2, top, 4, h, SSD1306_WHITE);
  display.fillRect(x, top + 4, 2, 4, SSD1306_WHITE);
  display.fillRect(x + 6, top + 3, 2, 4, SSD1306_WHITE);
}

// Draw a Flying Bird obstacle with flapping wings
void drawBird(int x, int y) {
  display.fillRect(x + 2, y + 2, 8, 3, SSD1306_WHITE); // Bird body
  display.drawPixel(x, y + 3, SSD1306_WHITE);          // Beak

  // Flapping wing animation
  if ((millis() / 150) % 2 == 0) {
    display.drawLine(x + 4, y + 2, x + 7, y - 2, SSD1306_WHITE); // Wing up
  } else {
    display.drawLine(x + 4, y + 4, x + 7, y + 7, SSD1306_WHITE); // Wing down
  }
}

// Draw slow-moving background mountains and clouds
void drawBackground(int mX, int cX) {
  // Two mountain peaks in the distance
  display.drawTriangle(mX, GROUND_Y, mX + 18, 34, mX + 36, GROUND_Y, SSD1306_WHITE);
  display.drawTriangle(mX + 26, GROUND_Y, mX + 42, 39, mX + 58, GROUND_Y, SSD1306_WHITE);

  // Small drifting cloud
  display.drawLine(cX, 16, cX + 12, 16, SSD1306_WHITE);
  display.drawLine(cX + 3, 14, cX + 9, 14, SSD1306_WHITE);
}

// Reset everything for a new round
void restartGame() {
  dinoY = GROUND_Y - 14;
  speedY = 0;
  onGround = true;
  cactusX = 128;
  birdX = 210;
  birdActive = false;
  gameSpeed = 3.5;
  score = 0;
  nightMode = false;
  display.invertDisplay(false);
  gameOver = false;
}

void loop() {
  bool buttonPressed = (digitalRead(BUTTON_PIN) == LOW);

  // Show Game Over screen
  if (gameOver) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 12);
    display.println("GAME OVER");

    display.setTextSize(1);
    display.setCursor(18, 35);
    display.print("Score: ");
    display.print(score);
    display.print("  Best: ");
    display.println(bestScore);

    display.setCursor(12, 50);
    display.println("Press Button to Retry");
    display.display();

    if (buttonPressed) {
      delay(300);
      restartGame();
    }
    return;
  }

  // 1. Handle Jumping & Gravity
  if (buttonPressed && onGround) {
    speedY = jumpPower;
    onGround = false;
  }

  dinoY = dinoY + speedY;
  speedY = speedY + gravity;

  if (dinoY >= GROUND_Y - 14) {
    dinoY = GROUND_Y - 14;
    speedY = 0;
    onGround = true;
  }

  // 2. Move Background Scenery slowly (Parallax effect)
  mountainX = mountainX - (gameSpeed * 0.25);
  if (mountainX < -60) mountainX = 130;

  cloudX = cloudX - (gameSpeed * 0.4);
  if (cloudX < -15) cloudX = 130;

  // 3. Move Cactus & Update Score
  cactusX = cactusX - gameSpeed;
  if (cactusX < -10) {
    cactusX = 128 + random(10, 45);
    cactusHeight = random(10, 16);
    score++;

    // Save new high score permanently
    if (score > bestScore) {
      bestScore = score;
      storage.putInt("best", bestScore);
    }

    // Flip Day/Night mode every 10 points
    if (score % 10 == 0) {
      nightMode = !nightMode;
      display.invertDisplay(nightMode);
    }

    // Unlock flying birds after score 5
    if (score >= 5 && !birdActive && random(0, 2) == 1) {
      birdActive = true;
      birdX = cactusX + 65; // Keep safe spacing from cactus
      birdY = random(26, 38);
    }

    // Gradually increase speed
    if (gameSpeed < 7.0) {
      gameSpeed = gameSpeed + 0.15;
    }
  }

  // 4. Move Flying Bird if active
  if (birdActive) {
    birdX = birdX - (gameSpeed * 1.15);
    if (birdX < -12) {
      birdActive = false;
    }
  }

  // 5. Check Collisions (Cactus or Bird)
  bool hitCactus = (cactusX < 23 && cactusX + 7 > 15 && (dinoY + 13) > (GROUND_Y - cactusHeight));
  bool hitBird = birdActive && (birdX < 23 && birdX + 9 > 15 && dinoY < (birdY + 5) && (dinoY + 13) > birdY);

  if (hitCactus || hitBird) {
    gameOver = true;
  }

  // 6. Draw Everything on Screen
  display.clearDisplay();

  // Top Score Bar
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("BEST ");
  display.print(bestScore);
  display.setCursor(74, 0);
  display.print("SCORE ");
  display.print(score);

  // Scenery, Ground, Dino, and Obstacles
  drawBackground((int)mountainX, (int)cloudX);
  display.drawLine(0, GROUND_Y, 127, GROUND_Y, SSD1306_WHITE);
  drawDino(14, (int)dinoY);
  drawCactus((int)cactusX, cactusHeight);

  if (birdActive) {
    drawBird((int)birdX, birdY);
  }

  display.display();
  delay(20);
}

