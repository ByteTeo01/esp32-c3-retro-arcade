#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

// ==========================================
// 1. DEFINE PINS (ESP32-C3 SUPERMINI)
// ==========================================
// 4-pin SSD1306 I2C (0x3C)
#define PIN_SDA     8
#define PIN_SCL     9

#define PIN_UP      6
#define PIN_DOWN    5
#define PIN_LEFT    10
#define PIN_RIGHT   20   // RX
#define PIN_ACTION  21   // TX

#define PIN_BUZZER  2

// ==========================================
// 2. SSD1306 SCREEN (128x64, I2C)
// ==========================================
U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// ==========================================
// 3. SYSTEM STATE & MENU
// ==========================================
enum ScreenState {
  STATE_MENU,
  STATE_SNAKE,
  STATE_TETRIS,
  STATE_GALAGA,
  STATE_PACMAN,
  STATE_INPUT_TEST
};

ScreenState currentState = STATE_MENU;
int menuIndex = 0;
const int MENU_ITEMS = 6;
bool isMuted = false;

// ==========================================
// 4. DEBOUNCE PER BUTTON
// ==========================================
struct DebouncedBtn {
  int pin;
  bool lastRaw;
  bool stableState;
  unsigned long lastChangeTime;
  unsigned long lastPressTrigger;
  bool consumedPress;
};

DebouncedBtn btnUp     = {PIN_UP,     HIGH, HIGH, 0, 0, false};
DebouncedBtn btnDown   = {PIN_DOWN,   HIGH, HIGH, 0, 0, false};
DebouncedBtn btnLeft   = {PIN_LEFT,   HIGH, HIGH, 0, 0, false};
DebouncedBtn btnRight  = {PIN_RIGHT,  HIGH, HIGH, 0, 0, false};
DebouncedBtn btnAction = {PIN_ACTION, HIGH, HIGH, 0, 0, false};

const unsigned long DEBOUNCE_MS    = 35;
const unsigned long REPEAT_LOCK_MS = 150;

void initButton(DebouncedBtn &b) {
  pinMode(b.pin, INPUT_PULLUP);
  bool r = digitalRead(b.pin);
  b.lastRaw = r;
  b.stableState = r;
  b.lastChangeTime = millis();
  b.lastPressTrigger = 0;
  b.consumedPress = false;
}

void updateButton(DebouncedBtn &b) {
  unsigned long now = millis();
  bool raw = digitalRead(b.pin);

  if (raw != b.lastRaw) {
    b.lastRaw = raw;
    b.lastChangeTime = now;
  }

  if ((now - b.lastChangeTime) >= DEBOUNCE_MS) {
    if (b.stableState != raw) {
      b.stableState = raw;
      if (b.stableState == HIGH) {
        b.consumedPress = false;
      }
    }
  }
}

void updateAllButtons() {
  updateButton(btnUp);
  updateButton(btnDown);
  updateButton(btnLeft);
  updateButton(btnRight);
  updateButton(btnAction);
}

bool buttonJustPressed(DebouncedBtn &b) {
  unsigned long now = millis();
  if (b.stableState == LOW && !b.consumedPress && (now - b.lastPressTrigger >= REPEAT_LOCK_MS)) {
    b.consumedPress = true;
    b.lastPressTrigger = now;
    return true;
  }
  return false;
}

bool buttonHeld(DebouncedBtn &b, unsigned long intervalMs, unsigned long &lastStepMs) {
  unsigned long now = millis();
  if (b.stableState == LOW && (now - lastStepMs >= intervalMs)) {
    lastStepMs = now;
    return true;
  }
  return false;
}

bool isBtnRawDown(DebouncedBtn &b) {
  return b.stableState == LOW;
}

// ==========================================
// 5. SOUND (BUZZER)
// ==========================================
void beep(int freq, int durationMs) {
  if (isMuted) return;
  tone(PIN_BUZZER, freq, durationMs);
}

// ==========================================
// 6. GAME 1: SNAKE
// ==========================================
const int SN_CELL = 4;
const int SN_COLS = 128 / SN_CELL;
const int SN_ROWS = 54 / SN_CELL;
const int SN_MAX  = 120;

int snX[SN_MAX], snY[SN_MAX];
int snLen = 4;
int snDx = 1, snDy = 0;
int foodX = 16, foodY = 6;
int snScore = 0;
bool snGameOver = false;
unsigned long snLastMove = 0;

void snSpawnFood() {
  foodX = random(0, SN_COLS);
  foodY = random(0, SN_ROWS);
}

void snReset() {
  snLen = 4;
  snDx = 1;
  snDy = 0;
  snScore = 0;
  snGameOver = false;
  for (int i = 0; i < snLen; i++) {
    snX[i] = 8 - i;
    snY[i] = 6;
  }
  snSpawnFood();
  snLastMove = millis();
}

void updateSnake() {
  if (buttonJustPressed(btnAction)) {
    if (snGameOver) {
      snReset();
      beep(900, 50);
    } else {
      noTone(PIN_BUZZER);
      currentState = STATE_MENU;
      beep(600, 40);
    }
    return;
  }

  if (snGameOver) return;

  if (buttonJustPressed(btnUp) && snDy != 1)    { snDx = 0;  snDy = -1; }
  if (buttonJustPressed(btnDown) && snDy != -1)  { snDx = 0;  snDy = 1;  }
  if (buttonJustPressed(btnLeft) && snDx != 1)  { snDx = -1; snDy = 0;  }
  if (buttonJustPressed(btnRight) && snDx != -1) { snDx = 1;  snDy = 0;  }

  if (millis() - snLastMove < 130) return;
  snLastMove = millis();

  for (int i = snLen - 1; i > 0; i--) {
    snX[i] = snX[i - 1];
    snY[i] = snY[i - 1];
  }
  snX[0] += snDx;
  snY[0] += snDy;

  if (snX[0] < 0 || snX[0] >= SN_COLS || snY[0] < 0 || snY[0] >= SN_ROWS) {
    snGameOver = true;
    beep(220, 220);
    return;
  }

  for (int i = 1; i < snLen; i++) {
    if (snX[0] == snX[i] && snY[0] == snY[i]) {
      snGameOver = true;
      beep(220, 220);
      return;
    }
  }

  if (snX[0] == foodX && snY[0] == foodY) {
    if (snLen < SN_MAX) snLen++;
    snScore += 10;
    beep(1400, 55);
    snSpawnFood();
  }
}

void drawSnake() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_6x10_tf);
    char hdr[28];
    snprintf(hdr, sizeof(hdr), "SNAKE  PTS:%d", snScore);
    u8g2.drawStr(2, 9, hdr);
    u8g2.drawFrame(0, 11, 128, 53);

    u8g2.drawBox(foodX * SN_CELL + 1, 12 + foodY * SN_CELL + 1, SN_CELL - 2, SN_CELL - 2);
    for (int i = 0; i < snLen; i++) {
      u8g2.drawBox(snX[i] * SN_CELL, 12 + snY[i] * SN_CELL, SN_CELL - 1, SN_CELL - 1);
    }

    if (snGameOver) {
      u8g2.drawBox(18, 24, 92, 24);
      u8g2.setDrawColor(0);
      u8g2.drawStr(28, 35, "GAME OVER");
      u8g2.drawStr(22, 45, "ACT=RETRY");
      u8g2.setDrawColor(1);
    }
  } while (u8g2.nextPage());
}

// ==========================================
// 7. GAME 2: TETRIS
// ==========================================
const int T_COLS = 10;
const int T_ROWS = 16;
const int T_CELL = 4;
const int T_OX   = 10;
const int T_OY   = 0;

uint8_t board[T_ROWS][T_COLS];

const uint16_t SHAPES[7][4] = {
  { 0x0F00, 0x2222, 0x00F0, 0x4444 }, // I
  { 0x6600, 0x6600, 0x6600, 0x6600 }, // O
  { 0x4E00, 0x4640, 0x0E40, 0x4C40 }, // T
  { 0x6C00, 0x4620, 0x06C0, 0x8C40 }, // S
  { 0xC600, 0x2640, 0x0C60, 0x4620 }, // Z
  { 0x8E00, 0x6440, 0x0E20, 0x44C0 }, // J
  { 0x2E00, 0x4460, 0x0E80, 0xC440 }  // L
};

int curPiece = 0, curRot = 0, curX = 3, curY = 0;
int tetScore = 0;
bool tetGameOver = false;
unsigned long tetLastDrop = 0;
unsigned long tetMoveTimer = 0;

bool shapeCell(int p, int r, int px, int py) {
  uint16_t mask = SHAPES[p][r % 4];
  int bit = 15 - (py * 4 + px);
  return (mask >> bit) & 1;
}

bool tetFits(int p, int r, int nx, int ny) {
  for (int py = 0; py < 4; py++) {
    for (int px = 0; px < 4; px++) {
      if (shapeCell(p, r, px, py)) {
        int gx = nx + px;
        int gy = ny + py;
        if (gx < 0 || gx >= T_COLS || gy >= T_ROWS) return false;
        if (gy >= 0 && board[gy][gx]) return false;
      }
    }
  }
  return true;
}

void tetSpawn() {
  curPiece = random(0, 7);
  curRot = 0;
  curX = 3;
  curY = 0;
  if (!tetFits(curPiece, curRot, curX, curY)) {
    tetGameOver = true;
    beep(200, 250);
  }
}

void tetLockAndClear() {
  for (int py = 0; py < 4; py++) {
    for (int px = 0; px < 4; px++) {
      if (shapeCell(curPiece, curRot, px, py)) {
        int gx = curX + px;
        int gy = curY + py;
        if (gy >= 0 && gy < T_ROWS && gx >= 0 && gx < T_COLS) {
          board[gy][gx] = 1;
        }
      }
    }
  }

  int cleared = 0;
  for (int y = T_ROWS - 1; y >= 0; y--) {
    bool full = true;
    for (int x = 0; x < T_COLS; x++) {
      if (!board[y][x]) { full = false; break; }
    }
    if (full) {
      cleared++;
      for (int yy = y; yy > 0; yy--) {
        for (int x = 0; x < T_COLS; x++) {
          board[yy][x] = board[yy - 1][x];
        }
      }
      for (int x = 0; x < T_COLS; x++) board[0][x] = 0;
      y++;
    }
  }

  if (cleared > 0) {
    tetScore += cleared * 100;
    beep(1300 + cleared * 200, 90);
  } else {
    beep(550, 25);
  }

  tetSpawn();
}

void tetReset() {
  memset(board, 0, sizeof(board));
  tetScore = 0;
  tetGameOver = false;
  tetLastDrop = millis();
  tetSpawn();
}

void updateTetris() {
  if (tetGameOver) {
    if (buttonJustPressed(btnAction)) {
      tetReset();
      beep(900, 50);
    } else if (buttonJustPressed(btnLeft)) {
      currentState = STATE_MENU;
      beep(600, 40);
    }
    return;
  }

  if (buttonJustPressed(btnUp) || buttonJustPressed(btnAction)) {
    int nr = (curRot + 1) % 4;
    if (tetFits(curPiece, nr, curX, curY)) {
      curRot = nr;
      beep(850, 25);
    }
  }

  if (buttonJustPressed(btnLeft)) {
    if (tetFits(curPiece, curRot, curX - 1, curY)) { curX--; beep(650, 20); }
    tetMoveTimer = millis() + 120;
  } else if (buttonHeld(btnLeft, 95, tetMoveTimer)) {
    if (tetFits(curPiece, curRot, curX - 1, curY)) curX--;
  }

  if (buttonJustPressed(btnRight)) {
    if (tetFits(curPiece, curRot, curX + 1, curY)) { curX++; beep(650, 20); }
    tetMoveTimer = millis() + 120;
  } else if (buttonHeld(btnRight, 95, tetMoveTimer)) {
    if (tetFits(curPiece, curRot, curX + 1, curY)) curX++;
  }

  unsigned long dropInterval = isBtnRawDown(btnDown) ? 90 : 520;
  if (millis() - tetLastDrop >= dropInterval) {
    tetLastDrop = millis();
    if (tetFits(curPiece, curRot, curX, curY + 1)) {
      curY++;
    } else {
      tetLockAndClear();
    }
  }
}

void drawTetris() {
  u8g2.firstPage();
  do {
    u8g2.drawFrame(T_OX - 1, T_OY, T_COLS * T_CELL + 2, T_ROWS * T_CELL);

    for (int y = 0; y < T_ROWS; y++) {
      for (int x = 0; x < T_COLS; x++) {
        if (board[y][x]) {
          u8g2.drawBox(T_OX + x * T_CELL, T_OY + y * T_CELL, T_CELL - 1, T_CELL - 1);
        }
      }
    }

    for (int py = 0; py < 4; py++) {
      for (int px = 0; px < 4; px++) {
        if (shapeCell(curPiece, curRot, px, py)) {
          int gx = curX + px;
          int gy = curY + py;
          if (gy >= 0) {
            u8g2.drawBox(T_OX + gx * T_CELL, T_OY + gy * T_CELL, T_CELL - 1, T_CELL - 1);
          }
        }
      }
    }

    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(56, 12, "TETRIS");
    char sc[20];
    snprintf(sc, sizeof(sc), "PTS:%d", tetScore);
    u8g2.drawStr(56, 26, sc);
    u8g2.drawStr(56, 42, "UP:ROT");
    u8g2.drawStr(56, 54, "DN:DROP");

    if (tetGameOver) {
      u8g2.drawBox(54, 30, 73, 32);
      u8g2.setDrawColor(0);
      u8g2.drawStr(57, 41, "GAME OVER");
      u8g2.drawStr(57, 53, "ACT:RETRY");
      u8g2.setDrawColor(1);
    }
  } while (u8g2.nextPage());
}

// ==========================================
// 8. GAME 3: GALAGA
// ==========================================
const int G_MAX_BULLETS = 3;
const int G_ENEMY_COLS  = 6;
const int G_ENEMY_ROWS  = 2;

int shipX = 60;
const int shipY = 56;
int bulX[G_MAX_BULLETS], bulY[G_MAX_BULLETS];
bool bulActive[G_MAX_BULLETS];

bool enemyAlive[G_ENEMY_ROWS][G_ENEMY_COLS];
int enemyBaseX = 14;
int enemyBaseY = 14;
int enemyDir = 1;
unsigned long enemyLastStep = 0;
int galScore = 0;
bool galGameOver = false;

void galSpawnWave() {
  for (int r = 0; r < G_ENEMY_ROWS; r++) {
    for (int c = 0; c < G_ENEMY_COLS; c++) {
      enemyAlive[r][c] = true;
    }
  }
  enemyBaseX = 14;
  enemyBaseY = 14;
  enemyDir = 1;
}

void galReset() {
  shipX = 60;
  galScore = 0;
  galGameOver = false;
  for (int i = 0; i < G_MAX_BULLETS; i++) bulActive[i] = false;
  galSpawnWave();
  enemyLastStep = millis();
}

void galFire() {
  for (int i = 0; i < G_MAX_BULLETS; i++) {
    if (!bulActive[i]) {
      bulActive[i] = true;
      bulX[i] = shipX + 3;
      bulY[i] = shipY - 3;
      beep(1200, 25);
      return;
    }
  }
}

void updateGalaga() {
  if (buttonJustPressed(btnDown)) {
    noTone(PIN_BUZZER);
    currentState = STATE_MENU;
    beep(600, 40);
    return;
  }

  if (galGameOver) {
    if (buttonJustPressed(btnAction)) {
      galReset();
      beep(900, 50);
    }
    return;
  }

  if (isBtnRawDown(btnLeft) && shipX > 2) shipX -= 2;
  if (isBtnRawDown(btnRight) && shipX < 119) shipX += 2;

  if (buttonJustPressed(btnAction) || buttonJustPressed(btnUp)) {
    galFire();
  }

  for (int i = 0; i < G_MAX_BULLETS; i++) {
    if (bulActive[i]) {
      bulY[i] -= 4;
      if (bulY[i] < 11) {
        bulActive[i] = false;
      }
    }
  }

  if (millis() - enemyLastStep >= 240) {
    enemyLastStep = millis();
    enemyBaseX += enemyDir * 3;
    if (enemyBaseX <= 4 || enemyBaseX >= 36) {
      enemyDir = -enemyDir;
      enemyBaseY += 4;
    }
  }

  int aliveCount = 0;
  for (int r = 0; r < G_ENEMY_ROWS; r++) {
    for (int c = 0; c < G_ENEMY_COLS; c++) {
      if (!enemyAlive[r][c]) continue;
      aliveCount++;

      int ex = enemyBaseX + c * 15;
      int ey = enemyBaseY + r * 9;

      if (ey + 5 >= shipY) {
        galGameOver = true;
        beep(200, 250);
        return;
      }

      for (int i = 0; i < G_MAX_BULLETS; i++) {
        if (bulActive[i] &&
            bulX[i] >= ex && bulX[i] <= ex + 8 &&
            bulY[i] >= ey && bulY[i] <= ey + 5) {
          bulActive[i] = false;
          enemyAlive[r][c] = false;
          aliveCount--;
          galScore += 25;
          beep(1700, 40);
          break;
        }
      }
    }
  }

  if (aliveCount == 0) {
    galSpawnWave();
    beep(1500, 100);
  }
}

void drawGalaga() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_6x10_tf);
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "GALAGA PTS:%d DN:MENU", galScore);
    u8g2.drawStr(2, 9, hdr);
    u8g2.drawHLine(0, 11, 128);

    for (int r = 0; r < G_ENEMY_ROWS; r++) {
      for (int c = 0; c < G_ENEMY_COLS; c++) {
        if (enemyAlive[r][c]) {
          int ex = enemyBaseX + c * 15;
          int ey = enemyBaseY + r * 9;
          u8g2.drawBox(ex + 1, ey, 6, 3);
          u8g2.drawPixel(ex, ey + 3);
          u8g2.drawPixel(ex + 7, ey + 3);
        }
      }
    }

    for (int i = 0; i < G_MAX_BULLETS; i++) {
      if (bulActive[i]) {
        u8g2.drawVLine(bulX[i], bulY[i], 3);
      }
    }

    u8g2.drawTriangle(shipX + 3, shipY, shipX, shipY + 5, shipX + 6, shipY + 5);

    if (galGameOver) {
      u8g2.drawBox(16, 22, 96, 24);
      u8g2.setDrawColor(0);
      u8g2.drawStr(32, 33, "GAME OVER");
      u8g2.drawStr(22, 43, "ACT=RESTART");
      u8g2.setDrawColor(1);
    }
  } while (u8g2.nextPage());
}

// ==========================================
// 8B. GAME 4: PAC-MAN
// ==========================================
const int P_COLS = 21;
const int P_ROWS = 8;
const int P_CELL = 6;
const int P_OX   = 1;
const int P_OY   = 14;

const char PAC_MAP_BASE[P_ROWS][P_COLS + 1] = {
  "#####################",
  "#.........#.........#",
  "#.###.###.#.###.###.#",
  "#...................#",
  "#.###.#.#####.#.###.#",
  "#.....#...#...#.....#",
  "#.#######.#.#######.#",
  "#####################"
};

char pacGrid[P_ROWS][P_COLS + 1];
int pacX = 10, pacY = 5, pacDx = 0, pacDy = 0;
int ghoX = 10, ghoY = 1, ghoDx = -1, ghoDy = 0;
int pacScore = 0;
bool pacGameOver = false;
unsigned long pacLastMove = 0;

void pacLoadDots() {
  for (int y = 0; y < P_ROWS; y++) {
    strcpy(pacGrid[y], PAC_MAP_BASE[y]);
  }
  pacGrid[3][10] = ' ';
}

void pacReset() {
  pacLoadDots();
  pacX = 10; pacY = 5;
  pacDx = 0; pacDy = 0;
  ghoX = 10; ghoY = 1;
  ghoDx = -1; ghoDy = 0;
  pacScore = 0;
  pacGameOver = false;
  pacLastMove = millis();
}

bool pacWalkable(int x, int y) {
  if (x < 0 || x >= P_COLS || y < 0 || y >= P_ROWS) return false;
  return pacGrid[y][x] != '#';
}

void updatePacMan() {
  if (pacGameOver) {
    if (buttonJustPressed(btnAction)) {
      pacReset();
      beep(900, 50);
    } else if (buttonJustPressed(btnLeft)) {
      currentState = STATE_MENU;
      beep(600, 40);
    }
    return;
  }

  if (buttonJustPressed(btnUp) && pacWalkable(pacX, pacY - 1))    { pacDx = 0;  pacDy = -1; }
  if (buttonJustPressed(btnDown) && pacWalkable(pacX, pacY + 1))  { pacDx = 0;  pacDy = 1;  }
  if (buttonJustPressed(btnLeft) && pacWalkable(pacX - 1, pacY))  { pacDx = -1; pacDy = 0;  }
  if (buttonJustPressed(btnRight) && pacWalkable(pacX + 1, pacY)) { pacDx = 1;  pacDy = 0;  }

  if (millis() - pacLastMove < 165) return;
  pacLastMove = millis();

  if (pacWalkable(pacX + pacDx, pacY + pacDy)) {
    pacX += pacDx;
    pacY += pacDy;
  }

  if (pacGrid[pacY][pacX] == '.') {
    pacGrid[pacY][pacX] = ' ';
    pacScore += 10;
    beep(1300, 20);
  }

  int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
  int bestX = ghoX, bestY = ghoY, bestD = 9999;
  for (int i = 0; i < 4; i++) {
    int nx = ghoX + dirs[i][0];
    int ny = ghoY + dirs[i][1];
    if (pacWalkable(nx, ny)) {
      if (dirs[i][0] == -ghoDx && dirs[i][1] == -ghoDy) continue;
      int d = abs(pacX - nx) + abs(pacY - ny);
      if (d < bestD) {
        bestD = d;
        bestX = nx;
        bestY = ny;
        ghoDx = dirs[i][0];
        ghoDy = dirs[i][1];
      }
    }
  }
  if (bestX == ghoX && bestY == ghoY) {
    for (int i = 0; i < 4; i++) {
      int nx = ghoX + dirs[i][0];
      int ny = ghoY + dirs[i][1];
      if (pacWalkable(nx, ny)) {
        ghoX = nx; ghoY = ny;
        ghoDx = dirs[i][0]; ghoDy = dirs[i][1];
        break;
      }
    }
  } else {
    ghoX = bestX;
    ghoY = bestY;
  }

  if (pacX == ghoX && pacY == ghoY) {
    pacGameOver = true;
    beep(200, 250);
    return;
  }

  bool anyDot = false;
  for (int y = 0; y < P_ROWS; y++) {
    for (int x = 0; x < P_COLS; x++) {
      if (pacGrid[y][x] == '.') { anyDot = true; break; }
    }
  }
  if (!anyDot) {
    pacScore += 200;
    beep(1500, 100);
    pacLoadDots();
    pacX = 10; pacY = 5;
    ghoX = 10; ghoY = 1;
  }
}

void drawPacMan() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_6x10_tf);
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "PACMAN PTS:%d", pacScore);
    u8g2.drawStr(2, 9, hdr);
    u8g2.drawHLine(0, 11, 128);

    for (int y = 0; y < P_ROWS; y++) {
      for (int x = 0; x < P_COLS; x++) {
        int px = P_OX + x * P_CELL;
        int py = P_OY + y * P_CELL;
        if (pacGrid[y][x] == '#') {
          u8g2.drawBox(px, py, P_CELL, P_CELL);
        } else if (pacGrid[y][x] == '.') {
          u8g2.drawBox(px + 2, py + 2, 2, 2);
        }
      }
    }

    u8g2.drawFrame(P_OX + ghoX * P_CELL, P_OY + ghoY * P_CELL, P_CELL, P_CELL);
    u8g2.drawDisc(P_OX + pacX * P_CELL + 3, P_OY + pacY * P_CELL + 3, 2);

    if (pacGameOver) {
      u8g2.drawBox(16, 22, 96, 24);
      u8g2.setDrawColor(0);
      u8g2.drawStr(32, 33, "GAME OVER");
      u8g2.drawStr(20, 43, "ACT=RETRY L=MENU");
      u8g2.setDrawColor(1);
    }
  } while (u8g2.nextPage());
}

// ==========================================
// 9. MENU & TEST BUTTONS
// ==========================================
void updateMenu() {
  if (buttonJustPressed(btnUp)) {
    menuIndex = (menuIndex - 1 + MENU_ITEMS) % MENU_ITEMS;
    beep(900, 30);
  }
  if (buttonJustPressed(btnDown)) {
    menuIndex = (menuIndex + 1) % MENU_ITEMS;
    beep(700, 30);
  }

  if (buttonJustPressed(btnAction)) {
    if (menuIndex == 0) {
      snReset();
      currentState = STATE_SNAKE;
      beep(1200, 60);
    } else if (menuIndex == 1) {
      tetReset();
      currentState = STATE_TETRIS;
      beep(1200, 60);
    } else if (menuIndex == 2) {
      galReset();
      currentState = STATE_GALAGA;
      beep(1200, 60);
    } else if (menuIndex == 3) {
      pacReset();
      currentState = STATE_PACMAN;
      beep(1200, 60);
    } else if (menuIndex == 4) {
      isMuted = !isMuted;
      if (!isMuted) beep(1000, 70);
      else noTone(PIN_BUZZER);
    } else if (menuIndex == 5) {
      currentState = STATE_INPUT_TEST;
      beep(800, 45);
    }
  }
}

void drawMenu() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 9, "C3 SUPERMINI ARCADE");
    u8g2.drawHLine(0, 11, 128);

    int startIdx = (menuIndex >= 4) ? (menuIndex - 3) : 0;
    if (startIdx > MENU_ITEMS - 4) startIdx = MENU_ITEMS - 4;

    for (int i = 0; i < 4; i++) {
      int idx = startIdx + i;
      int y = 22 + i * 10;
      char line[28];
      if (idx == 0) snprintf(line, sizeof(line), "%s 1. Snake", menuIndex == 0 ? ">" : " ");
      else if (idx == 1) snprintf(line, sizeof(line), "%s 2. Tetris", menuIndex == 1 ? ">" : " ");
      else if (idx == 2) snprintf(line, sizeof(line), "%s 3. Galaga", menuIndex == 2 ? ">" : " ");
      else if (idx == 3) snprintf(line, sizeof(line), "%s 4. Pac-Man", menuIndex == 3 ? ">" : " ");
      else if (idx == 4) snprintf(line, sizeof(line), "%s 5. Sound: %s", menuIndex == 4 ? ">" : " ", isMuted ? "MUTED" : "ON");
      else snprintf(line, sizeof(line), "%s 6. Test Buttons", menuIndex == 5 ? ">" : " ");
      u8g2.drawStr(0, y, line);
    }
  } while (u8g2.nextPage());
}

void updateInputTest() {
  if (buttonJustPressed(btnAction)) {
    currentState = STATE_MENU;
    beep(700, 35);
  }
}

void drawInputTest() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(0, 10, "BUTTON TEST (ACT=BACK)");

    char buf[32];
    snprintf(buf, sizeof(buf), "U:%d D:%d L:%d R:%d A:%d",
             isBtnRawDown(btnUp) ? 1 : 0,
             isBtnRawDown(btnDown) ? 1 : 0,
             isBtnRawDown(btnLeft) ? 1 : 0,
             isBtnRawDown(btnRight) ? 1 : 0,
             isBtnRawDown(btnAction) ? 1 : 0);
    u8g2.drawStr(0, 28, buf);

    snprintf(buf, sizeof(buf), "Sound: %s", isMuted ? "MUTED" : "ON");
    u8g2.drawStr(0, 46, buf);
  } while (u8g2.nextPage());
}

// ==========================================
// 10. SETUP & LOOP
// ==========================================
void setup() {
  initButton(btnUp);
  initButton(btnDown);
  initButton(btnLeft);
  initButton(btnRight);
  initButton(btnAction);

  pinMode(PIN_BUZZER, OUTPUT);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000); // 400 kHz I2C
  u8g2.begin();
  randomSeed(micros());

  beep(1000, 70);
}

void loop() {
  updateAllButtons();

  if (currentState == STATE_MENU) {
    updateMenu();
    drawMenu();
  } else if (currentState == STATE_SNAKE) {
    updateSnake();
    drawSnake();
  } else if (currentState == STATE_TETRIS) {
    updateTetris();
    drawTetris();
  } else if (currentState == STATE_GALAGA) {
    updateGalaga();
    drawGalaga();
  } else if (currentState == STATE_PACMAN) {
    updatePacMan();
    drawPacMan();
  } else if (currentState == STATE_INPUT_TEST) {
    updateInputTest();
    drawInputTest();
  }
}