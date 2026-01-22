// OLED display
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <LoRa.h>
#include <EEPROM.h>

// Input pins
#define JOY_X_PIN PA1
#define JOY_Y_PIN PA2
#define SELECT_PIN PB12
#define EXIT_PIN PB13

// LoRa pins
#define LORA_SS PA4
#define LORA_RST PB0
#define LORA_DIO0 PA0

#define EEPROM_ROLE_ADDR 0

// Enums
enum SystemMode {
  MODE_PONG,
  MODE_DRAW,
  MODE_TEST,
  MODE_SETTINGS,
  MODE_COUNT
};

enum DeviceRole { MASTER = 0, SLAVE = 1 };

SystemMode currentSelection = MODE_PONG;
const char* modeLabels[MODE_COUNT] = {"Pong", "Draw with friend", "Test Mode", "Settings"};
DeviceRole deviceRole = MASTER;

// Timing
unsigned long lastPress = 0;
const unsigned long debounce = 200;
unsigned long lastMove = 0;
const unsigned long moveInterval = 200;

// Function declarations
void drawMenu();
void selectMenu(SystemMode mode);
void runMaster();
void runSlave();
void runSettings();
void loadRole();
void saveRole(DeviceRole r);
void runPong();
void runDrawing();

// Canvas buffer: 128 x 64 pixels (0 = empty, 1 = drawn)
static uint8_t canvas[SCREEN_WIDTH][SCREEN_HEIGHT];


// Setup
void setup() {
  Wire.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  pinMode(SELECT_PIN, INPUT_PULLUP);
  pinMode(EXIT_PIN, INPUT_PULLUP);

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("LoRa init failed!");
    display.display();
    while (1);
  }

  loadRole();
}

// Main loop
void loop() {
  drawMenu();

  int joyY = analogRead(JOY_Y_PIN);
  unsigned long now = millis();

  if (joyY < 400 && now - lastMove > moveInterval) {
    if (currentSelection == 0) currentSelection = (SystemMode)(MODE_COUNT - 1);
    else currentSelection = (SystemMode)(currentSelection - 1);
    lastMove = now;
  } else if (joyY > 600 && now - lastMove > moveInterval) {
    currentSelection = (SystemMode)((currentSelection + 1) % MODE_COUNT);
    lastMove = now;
  }

  if (digitalRead(SELECT_PIN) == LOW) {
    if (millis() - lastPress > debounce) {
      lastPress = millis();
      while (digitalRead(SELECT_PIN) == LOW) delay(10);
      selectMenu(currentSelection);
    }
  }
}

// Menu
void drawMenu() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("== LORA MENU ==");

  for (int i = 0; i < MODE_COUNT; i++) {
    if (i == currentSelection) display.print("> ");
    else display.print("  ");
    display.println(modeLabels[i]);
  }

  display.display();
}

void selectMenu(SystemMode mode) {
  switch (mode) {
    case MODE_PONG:
      runPong();
      break;
    case MODE_DRAW:
      runDrawing();
      break;
    case MODE_TEST:
      if (deviceRole == MASTER) runMaster();
      else runSlave();
      break;
    case MODE_SETTINGS:
      runSettings();
      break;
  }
}

// EEPROM
void loadRole() {
  uint8_t saved = EEPROM.read(EEPROM_ROLE_ADDR);
  if (saved <= 1) deviceRole = (DeviceRole)saved;
  else deviceRole = MASTER;
}

void saveRole(DeviceRole r) {
  EEPROM.write(EEPROM_ROLE_ADDR, r);
}

// Settings
void runSettings() {
  DeviceRole tempRole = deviceRole;
  while (true) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("== SETTINGS ==");
    display.println();
    display.print(tempRole == MASTER ? "> " : "  "); display.println("Master");
    display.print(tempRole == SLAVE ? "> " : "  "); display.println("Slave");
    display.println();
    display.println("SELECT = Save");
    display.display();

    int joyY = analogRead(JOY_Y_PIN);
    unsigned long now = millis();
    if ((joyY < 400 || joyY > 600) && now - lastMove > moveInterval) {
      tempRole = (tempRole == MASTER) ? SLAVE : MASTER;
      lastMove = now;
    }

    if (digitalRead(SELECT_PIN) == LOW) {
      if (millis() - lastPress > debounce) {
        lastPress = millis();
        while (digitalRead(SELECT_PIN) == LOW) delay(10);
        deviceRole = tempRole;
        saveRole(deviceRole);

        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("Saved Role:");
        display.println(deviceRole == MASTER ? "Master" : "Slave");
        display.display();
        delay(1000);
        return;
      }
    }

    if (digitalRead(EXIT_PIN) == LOW) {
      while (digitalRead(EXIT_PIN) == LOW) delay(10);
      return;
    }
  }
}

// Test mode
void runMaster() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("MASTER TEST");
  display.display();
  delay(500);

  while (digitalRead(EXIT_PIN) == HIGH) {
    int x = analogRead(JOY_X_PIN);
    int y = analogRead(JOY_Y_PIN);

    LoRa.beginPacket();
    LoRa.print("MX:"); LoRa.print(x);
    LoRa.print(",MY:"); LoRa.print(y);
    LoRa.endPacket();

    String data = "";
    unsigned long start = millis();
    bool received = false;
    while (millis() - start < 500) {
      int packetSize = LoRa.parsePacket();
      if (packetSize) {
        while (LoRa.available()) data += (char)LoRa.read();
        received = true;
        break;
      }
    }

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("MASTER TEST");
    display.print("Local X: "); display.println(x);
    display.print("Local Y: "); display.println(y);
    if (received) display.println(data);
    else display.println("No reply");
    display.display();
    delay(100);
  }
}

void runSlave() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("SLAVE TEST");
  display.display();
  delay(500);

  while (digitalRead(EXIT_PIN) == HIGH) {
    int packetSize = LoRa.parsePacket();
    if (packetSize) {
      String data = "";
      while (LoRa.available()) data += (char)LoRa.read();

      int mx, my;
      if (sscanf(data.c_str(), "MX:%d,MY:%d", &mx, &my) == 2) {
        int x = analogRead(JOY_X_PIN);
        int y = analogRead(JOY_Y_PIN);

        LoRa.beginPacket();
        LoRa.print("SX:"); LoRa.print(x);
        LoRa.print(",SY:"); LoRa.print(y);
        LoRa.endPacket();

        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("SLAVE TEST");
        display.print("Remote X: "); display.println(mx);
        display.print("Remote Y: "); display.println(my);
        display.print("Local X: "); display.println(x);
        display.print("Local Y: "); display.println(y);
        display.display();
      }
    }
  }
}

// Pong game
int ballX, ballY;
float ballSpeedX = 1.0;
float ballSpeedY = 1.0;
int paddle1Y = 20;
int paddle2Y = 20;
const int paddleHeight = 16;
const int paddleWidth = 2;
const int ballSize = 2;
unsigned long lastFrame = 0;
const unsigned long frameDelay = 30;
const float MAX_BALL_SPEED = 4.0; // maximum pixels per frame

void drawGameFrame() {
  display.clearDisplay();
  display.fillRect(0, paddle1Y, paddleWidth, paddleHeight, SSD1306_WHITE);
  display.fillRect(SCREEN_WIDTH - paddleWidth, paddle2Y, paddleWidth, paddleHeight, SSD1306_WHITE);
  display.fillRect(ballX, ballY, ballSize, ballSize, SSD1306_WHITE);
  display.display();
}

// Slave
void runPong() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("PONG GAME");
  display.display();
  delay(1000);

  bool isMaster = (deviceRole == MASTER);
  waitForConnection(isMaster);

  // Initialize game state
  ballX = SCREEN_WIDTH / 2;
  ballY = SCREEN_HEIGHT / 2;
  paddle1Y = SCREEN_HEIGHT / 2 - paddleHeight / 2;
  paddle2Y = SCREEN_HEIGHT / 2 - paddleHeight / 2;
  int score1 = 0;
  int score2 = 0;

  // Ball speed
  float ballSpeedX = 1.0;
  float ballSpeedY = (random(0,2) ? 1.0 : -1.0);
  const float MAX_BALL_SPEED = 5.0;

  // Paddle speed
  const int PADDLE_SPEED = 3; // pixels per frame

  // Time-based speed increase
  const unsigned long SPEED_INTERVAL = 10000; // 10 seconds
  const float SPEED_INCREMENT = 0.5;          // increase per interval
  unsigned long lastSpeedIncrease = millis();

  if (isMaster) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("MASTER PONG");
    display.display();
    delay(500);

    while (digitalRead(EXIT_PIN) == HIGH) {
      // ---- Smooth joystick with constant speed ----
      int joyY = analogRead(JOY_Y_PIN);
      int targetY = map(joyY, 0, 1023, 0, SCREEN_HEIGHT - paddleHeight);
      int diff = targetY - paddle1Y;
      if (diff > PADDLE_SPEED) diff = PADDLE_SPEED;
      if (diff < -PADDLE_SPEED) diff = -PADDLE_SPEED;
      paddle1Y += diff;

      // ---- Game physics ----
      ballX += ballSpeedX;
      ballY += ballSpeedY;

      if (ballY <= 0 || ballY >= SCREEN_HEIGHT - ballSize)
        ballSpeedY = -ballSpeedY;

      // Left paddle bounce
      if (ballX <= paddleWidth + 2 &&
          ballY + ballSize >= paddle1Y &&
          ballY <= paddle1Y + paddleHeight) {
        ballSpeedX = -ballSpeedX;
        ballX = paddleWidth + 3;
      }

      // Right paddle bounce
      if (ballX >= SCREEN_WIDTH - paddleWidth - 4 &&
          ballY + ballSize >= paddle2Y &&
          ballY <= paddle2Y + paddleHeight) {
        ballSpeedX = -ballSpeedX;
        ballX = SCREEN_WIDTH - paddleWidth - 5;
      }

      // Out of bounds → score
      if (ballX <= 0) {        // left missed
        score2++;
        ballX = SCREEN_WIDTH / 2;
        ballY = SCREEN_HEIGHT / 2;
        ballSpeedX = 1.0;
        ballSpeedY = (random(0,2)?1.0:-1.0);
        lastSpeedIncrease = millis();
      } else if (ballX >= SCREEN_WIDTH - ballSize) { // right missed
        score1++;
        ballX = SCREEN_WIDTH / 2;
        ballY = SCREEN_HEIGHT / 2;
        ballSpeedX = -1.0;
        ballSpeedY = (random(0,2)?1.0:-1.0);
        lastSpeedIncrease = millis();
      }

      // ---- Time-based speed increase ----
      unsigned long now = millis();
      if (now - lastSpeedIncrease >= SPEED_INTERVAL) {
        lastSpeedIncrease = now;
        if (abs(ballSpeedX) < MAX_BALL_SPEED) ballSpeedX += (ballSpeedX > 0 ? SPEED_INCREMENT : -SPEED_INCREMENT);
        if (abs(ballSpeedY) < MAX_BALL_SPEED) ballSpeedY += (ballSpeedY > 0 ? SPEED_INCREMENT : -SPEED_INCREMENT);
      }

      // ---- Send game state ----
      LoRa.beginPacket();
      LoRa.print("BX:"); LoRa.print(ballX);
      LoRa.print(",BY:"); LoRa.print(ballY);
      LoRa.print(",P1:"); LoRa.print(paddle1Y);
      LoRa.print(",P2:"); LoRa.print(paddle2Y);
      LoRa.print(",S1:"); LoRa.print(score1);
      LoRa.print(",S2:"); LoRa.print(score2);
      LoRa.endPacket();

      // ---- Wait for slave paddle ----
      String data = "";
      unsigned long start = millis();
      bool received = false;
      while (millis() - start < 50) {
        int packetSize = LoRa.parsePacket();
        if (packetSize) {
          while (LoRa.available()) data += (char)LoRa.read();
          received = true;
          break;
        }
      }
      if (received) {
        int py;
        if (sscanf(data.c_str(), "PY:%d", &py) == 1) {
          paddle2Y = py;
        }
      }

      // ---- Draw frame ----
      display.clearDisplay();

      // Center score
      display.setTextSize(1);
      String scoreStr = String(score1) + " | " + String(score2);
      int16_t x1, y1;
      uint16_t w, h;
      display.getTextBounds(scoreStr, 0, 0, &x1, &y1, &w, &h);
      display.setCursor((SCREEN_WIDTH - w) / 2, 0);
      display.println(scoreStr);

      display.fillRect(2, paddle1Y, paddleWidth, paddleHeight, SSD1306_WHITE);
      display.fillRect(SCREEN_WIDTH - paddleWidth - 2, paddle2Y, paddleWidth, paddleHeight, SSD1306_WHITE);
      display.fillRect(ballX, ballY, ballSize, ballSize, SSD1306_WHITE);
      display.display();
    }

  } else {
    // Slave
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("SLAVE PONG");
    display.display();
    delay(500);

    while (digitalRead(EXIT_PIN) == HIGH) {
      int packetSize = LoRa.parsePacket();
      if (packetSize) {
        String data = "";
        while (LoRa.available()) data += (char)LoRa.read();

        int bx, by, p1, p2, s1, s2;
        if (sscanf(data.c_str(), "BX:%d,BY:%d,P1:%d,P2:%d,S1:%d,S2:%d", &bx, &by, &p1, &p2, &s1, &s2) == 6) {
          ballX = bx;
          ballY = by;
          paddle1Y = p1;
          paddle2Y = p2;
          score1 = s1;
          score2 = s2;

          // ---- Constant speed joystick for slave ----
          int joyY = analogRead(JOY_Y_PIN);
          int targetY = map(joyY, 0, 1023, 0, SCREEN_HEIGHT - paddleHeight);
          int diff = targetY - paddle2Y;
          if (diff > PADDLE_SPEED) diff = PADDLE_SPEED;
          if (diff < -PADDLE_SPEED) diff = -PADDLE_SPEED;
          paddle2Y += diff;

          // ---- Send back paddle ----
          LoRa.beginPacket();
          LoRa.print("PY:"); LoRa.print(paddle2Y);
          LoRa.endPacket();

          // ---- Draw frame ----
          display.clearDisplay();

          // Center score
          display.setTextSize(1);
          String scoreStr = String(score1) + " | " + String(score2);
          int16_t x1, y1;
          uint16_t w, h;
          display.getTextBounds(scoreStr, 0, 0, &x1, &y1, &w, &h);
          display.setCursor((SCREEN_WIDTH - w) / 2, 0);
          display.println(scoreStr);

          display.fillRect(2, paddle1Y, paddleWidth, paddleHeight, SSD1306_WHITE);
          display.fillRect(SCREEN_WIDTH - paddleWidth - 2, paddle2Y, paddleWidth, paddleHeight, SSD1306_WHITE);
          display.fillRect(ballX, ballY, ballSize, ballSize, SSD1306_WHITE);
          display.display();
        }
      }
    }
  }
}

void runDrawing() {
  // initialize canvas
  for (int x = 0; x < SCREEN_WIDTH; x++) {
    for (int y = 0; y < SCREEN_HEIGHT; y++) {
      canvas[x][y] = 0;
    }
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("DRAW MODE");
  display.display();
  delay(600);

  int cursorX = SCREEN_WIDTH / 2;
  int cursorY = SCREEN_HEIGHT / 2;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Select = toggle brush 2x2");
  display.println("Exit = back");
  display.display();
  delay(700);

  unsigned long lastSelectMillis = 0;
  const unsigned long selectDebounce = 200;

  while (digitalRead(EXIT_PIN) == HIGH) {

    // ----- joystick movement -----
    int joyX = analogRead(JOY_X_PIN);
    int joyY = analogRead(JOY_Y_PIN);

    if (joyX < 350 && cursorX > 0) cursorX--;
    else if (joyX > 670 && cursorX < SCREEN_WIDTH - 1) cursorX++;

    if (joyY < 350 && cursorY > 0) cursorY--;
    else if (joyY > 670 && cursorY < SCREEN_HEIGHT - 1) cursorY++;

    // ===== BRUSH SIZE =====
    const int BRUSH_SIZE = 3;

    // ----- SELECT: toggle 2x2 brush -----
    if (digitalRead(SELECT_PIN) == LOW && (millis() - lastSelectMillis > selectDebounce)) {
      lastSelectMillis = millis();

      bool newState = !canvas[cursorX][cursorY]; // toggle from the first pixel

      for (int dx = 0; dx < BRUSH_SIZE; dx++) {
        for (int dy = 0; dy < BRUSH_SIZE; dy++) {
          int px = cursorX + dx;
          int py = cursorY + dy;
          if (px >= 0 && px < SCREEN_WIDTH && py >= 0 && py < SCREEN_HEIGHT) {
            canvas[px][py] = newState;
          }
        }
      }

      // Send packet: include EV:1 or EV:0 and cursor position
      LoRa.beginPacket();
      LoRa.print("PX:"); LoRa.print(cursorX);
      LoRa.print(",PY:"); LoRa.print(cursorY);
      LoRa.print(",EV:"); LoRa.print(newState ? 1 : 0);
      LoRa.endPacket();
    }

    // ----- receive remote brush events -----
    int packetSize = LoRa.parsePacket();
    if (packetSize) {
      String data = "";
      while (LoRa.available()) data += (char)LoRa.read();
      int rx, ry, ev;
      if (sscanf(data.c_str(), "PX:%d,PY:%d,EV:%d", &rx, &ry, &ev) == 3) {

        for (int dx = 0; dx < BRUSH_SIZE; dx++) {
          for (int dy = 0; dy < BRUSH_SIZE; dy++) {
            int px = rx + dx;
            int py = ry + dy;
            if (px >= 0 && px < SCREEN_WIDTH && py >= 0 && py < SCREEN_HEIGHT) {
              canvas[px][py] = (ev == 1);
            }
          }
        }
      }
    }

    // ----- RENDER -----
    display.clearDisplay();

    // Draw stored pixels
    for (int x = 0; x < SCREEN_WIDTH; x++) {
      for (int y = 0; y < SCREEN_HEIGHT; y++) {
        if (canvas[x][y]) display.drawPixel(x, y, SSD1306_WHITE);
      }
    }

    // Inverted 2x2 cursor
    for (int dx = 0; dx < BRUSH_SIZE; dx++) {
      for (int dy = 0; dy < BRUSH_SIZE; dy++) {
        int px = cursorX + dx;
        int py = cursorY + dy;
        if (px >= 0 && px < SCREEN_WIDTH && py >= 0 && py < SCREEN_HEIGHT) {
          bool stored = canvas[px][py];
          display.drawPixel(px, py, stored ? SSD1306_BLACK : SSD1306_WHITE);
        }
      }
    }

    display.display();
    delay(25);
  }
}
