#include <Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

unsigned long lastAnim = 0;
int dots = 0;



int currentPage = -1;
int rainOffset = 0;
uint16_t bgColor;

#define SKY_COLOR      0x867D  
#define SOIL_COLOR     0xA145  
#define CARD_BG        0xCE79  // Lighter soft pastel background for the text card
#define UI_SHADOW      0x2104  // Deep shadow color for 3D effects

// High-Contrast Text & Graphic Colors
#define DEEP_BROWN     0x3100  
#define DEEP_GREEN     0x0200  
#define DEEP_BLUE      0x0110  // Deep navy (also used for the cloud outline)
#define PLANT_GREEN    0x1462  // Rich leaf green
#define SUN_GOLD       0xFDE0  // Bright glowing gold


#define TFT_CS   10
#define TFT_DC    7
#define TFT_RST   8

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

#define RAIN_SENSOR   D5  
#define ROSE_SENSOR   A0


#define RELAY1 2


#define SERVO_PIN 9

Servo clothesServo;

void drawClouds()
{
  uint16_t cloud = tft.color565(240,240,240);

  // Main cloud
  tft.fillCircle(105, 60, 10, cloud);
  tft.fillCircle(120, 52, 14, cloud);
  tft.fillCircle(135, 60, 10, cloud);
  tft.fillRoundRect(98, 60, 45, 14, 6, cloud);

  // Left cloud
  tft.fillCircle(55, 70, 5, cloud);
  tft.fillCircle(63, 66, 7, cloud);
  tft.fillCircle(71, 70, 5, cloud);
  tft.fillRoundRect(52, 70, 22, 8, 4, cloud);

  // Right cloud
  tft.fillCircle(170, 70, 5, cloud);
  tft.fillCircle(178, 66, 7, cloud);
  tft.fillCircle(186, 70, 5, cloud);
  tft.fillRoundRect(167, 70, 22, 8, 4, cloud);
}

void drawStaticScreen()
{
  bgColor = tft.color565(5,15,60);

  tft.fillScreen(bgColor);

  // Border
  tft.drawRoundRect(3, 3, 234, 129, 8, ST77XX_CYAN);

  // Title Box
  tft.fillRoundRect(20, 8, 200, 24, 5, ST77XX_RED);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(55, 13);
  tft.print("RAIN ALERT");

  drawClouds();

  // Status Box
  tft.fillRoundRect(25, 105, 190, 20, 5, ST77XX_BLACK);
  tft.drawRoundRect(25, 105, 190, 20, 5, ST77XX_GREEN);

  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(35, 109);
  tft.print("RAIN DETECTED");
}

void animateRain()
{
  // Clear rain area only
  tft.fillRect(60, 80, 120, 16, bgColor);

  for(int x = 70; x <= 170; x += 15)
  {
    int y = 80 + ((x + rainOffset) % 14);

    tft.drawLine(x, y, x - 2, y + 6, ST77XX_CYAN);
    tft.drawLine(x + 1, y, x - 1, y + 6, ST77XX_CYAN);
  }

  rainOffset += 3;

  if(rainOffset > 14)
  {
    rainOffset = 0;
  }
}

void drawShadowText(const char* text, int x, int y, uint16_t color) {
  tft.setTextSize(3);
  
  // Draw Shadow first (shifted down and right)
  tft.setTextColor(UI_SHADOW);
  tft.setCursor(x + 2, y + 2);
  tft.print(text);
  
  // Draw Main Text over it
  tft.setTextColor(color);
  tft.setCursor(x, y);
  tft.print(text);
}

void drawBackground() {
  tft.fillScreen(SKY_COLOR);
  
  // Soil Layer
  tft.fillRect(0, 114, 240, 21, SOIL_COLOR);
  for (int x = 0; x < 240; x += 15) {
    tft.drawLine(x, 116, x + 4, 121, ST77XX_BLACK);
    tft.drawLine(x + 4, 121, x + 8, 117, ST77XX_BLACK);
  }
}

void drawCentralCardAndTitle() {
  // Center Dashboard "Card" to frame the text beautifully
  tft.fillRoundRect(14, 10, 212, 96, 6, CARD_BG);
  tft.drawRoundRect(14, 10, 212, 96, 6, DEEP_BROWN);
  tft.drawRoundRect(15, 11, 210, 94, 5, ST77XX_WHITE); // Inner white sheen line

  // Elegant UI Accent Dividers inside the card
  tft.drawFastHLine(45, 41, 150, DEEP_GREEN);
  tft.drawFastHLine(45, 73, 150, DEEP_BLUE);

  // 3D Shadowed Titles
  drawShadowText("SMART", 70, 16, DEEP_BROWN);
  drawShadowText("IRRIGATION", 35, 47, DEEP_GREEN);
  drawShadowText("SYSTEM", 65, 78, DEEP_BLUE);
}

// Drawn FORWARD: Sits on top of the box layout with crisp geometry
void drawWeatherForeground() {
  // 1. Stylized Sun (Overlaps Top Right)
  tft.fillCircle(225, 15, 16, SUN_GOLD);
  tft.drawCircle(225, 15, 20, SUN_GOLD);

  // 2. High-Contrast Premium Cloud (Overlaps Top Left)
  // --- STEP A: Outer Sharp Dark Outline Silhouette ---
  tft.fillCircle(24, 20, 11, DEEP_BLUE);
  tft.fillCircle(37, 15, 14, DEEP_BLUE);
  tft.fillCircle(50, 20, 10, DEEP_BLUE);
  tft.fillRect(24, 14, 26, 16, DEEP_BLUE); // Smooth baseline anchor

  // --- STEP B: Inner Clean White Fill (Creates the perfect 1-2px border) ---
  tft.fillCircle(24, 20, 9, ST77XX_WHITE);
  tft.fillCircle(37, 15, 12, ST77XX_WHITE);
  tft.fillCircle(50, 20, 8, ST77XX_WHITE);
  tft.fillRect(24, 15, 26, 14, ST77XX_WHITE);
}

void drawHeroPlants() {
  // Left Giant Accent Plant
  int p1X = 8;
  tft.fillRect(p1X - 1, 80, 3, 34, PLANT_GREEN); 
  tft.fillEllipse(p1X - 5, 100, 5, 3, PLANT_GREEN); 
  tft.fillEllipse(p1X + 5, 93, 6, 3, PLANT_GREEN);
  tft.fillEllipse(p1X - 6, 86, 6, 3, PLANT_GREEN);
  tft.fillTriangle(p1X, 80, p1X - 4, 74, p1X + 4, 74, PLANT_GREEN); 

  // Right Giant Accent Plant
  int p2X = 232;
  tft.fillRect(p2X - 1, 80, 3, 34, PLANT_GREEN);
  tft.fillEllipse(p2X + 5, 100, 5, 3, PLANT_GREEN);
  tft.fillEllipse(p2X - 5, 93, 6, 3, PLANT_GREEN);
  tft.fillEllipse(p2X + 6, 86, 6, 3, PLANT_GREEN);
  tft.fillTriangle(p2X, 80, p2X - 4, 74, p2X + 4, 74, PLANT_GREEN);
}


void drawFlower() {
  
  int cx = 95;
  int cy = 55;

  // Stem
  tft.fillRect(cx - 2, cy + 8, 4, 28, ST77XX_GREEN);

  // Leaves
  tft.fillCircle(cx - 8, cy + 18, 4, ST77XX_GREEN);
  tft.fillCircle(cx + 8, cy + 15, 4, ST77XX_GREEN);

  // Rose petals
  tft.fillCircle(cx, cy, 8, ST77XX_RED);
  tft.fillCircle(cx - 6, cy, 6, ST77XX_RED);
  tft.fillCircle(cx + 6, cy, 6, ST77XX_RED);
  tft.fillCircle(cx, cy - 6, 6, ST77XX_RED);
  tft.fillCircle(cx, cy + 6, 6, ST77XX_RED);

  // Center
  tft.fillCircle(cx, cy, 3, ST77XX_MAGENTA);
}

void drawSun() {

  tft.fillCircle(25, 52, 10, ST77XX_YELLOW);

  for (int i = 0; i < 12; i++) {

    float angle = i * 30 * 3.14159 / 180;

    int x1 = 25 + cos(angle) * 13;
    int y1 = 52 + sin(angle) * 13;

    int x2 = 25 + cos(angle) * 18;
    int y2 = 52 + sin(angle) * 18;

    tft.drawLine(x1, y1, x2, y2, ST77XX_YELLOW);
  }
}

void drawScreen(const char* name) {

  // BLACK BACKGROUND
  tft.fillScreen(ST77XX_BLACK);

  // HEADER
  tft.drawRoundRect(5, 5, 230, 25, 5, ST77XX_CYAN);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(12, 11);
  tft.print(name);

  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(115, 11);
  tft.print("DRY");

  // MAIN PANEL
  tft.drawRoundRect(5, 35, 230, 60, 5, ST77XX_CYAN);

  drawSun();
  drawFlower();

  // DRY SOIL STRIP
  uint16_t soilColor = 0x79E0;

  tft.fillRect(10, 82, 220, 8, soilColor);

  // Soil cracks
  for (int x = 15; x < 220; x += 18) {

    tft.drawLine(x, 82, x + 4, 88, ST77XX_BLACK);
    tft.drawLine(x + 4, 88, x + 8, 83, ST77XX_BLACK);
  }

  // STATUS TEXT
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);

  tft.setCursor(145, 48);
  tft.print("DRY");

  tft.setCursor(145, 68);
  tft.print("SOIL");

  // WATERING PANEL
  tft.drawRoundRect(5, 100, 230, 30, 5, ST77XX_CYAN);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(15, 108);
  tft.print("WATERING");
}

void setup() {

  pinMode(RELAY1, OUTPUT);
  pinMode(5, INPUT_PULLUP);
  digitalWrite(RELAY1, HIGH);


  
  clothesServo.attach(SERVO_PIN);
  clothesServo.write(90);

  tft.init(135,240);
  tft.setRotation(1);// TFT INIT HERE
}

void loop() {

  int rainValue   = digitalRead(RAIN_SENSOR);
  int roseValue   = analogRead(ROSE_SENSOR);


  // ==========================
  // RELAY CONTROL
  // ==========================

  if (roseValue > 750) {
    digitalWrite(RELAY1, LOW);
  } else {
    digitalWrite(RELAY1, HIGH);
  }


  // ==========================
  // DISPLAY PRIORITY
  // ==========================

  if (rainValue == LOW)
{   
    clothesServo.write(0);
    if(currentPage != 1)
    {
        currentPage = 1;
        drawStaticScreen();
    }

        animateRain();
}
  else {

    clothesServo.write(90);


if (roseValue > 750)
{
    // 1. Check page first
    if(currentPage != 2)
    {
        currentPage = 2;

        // 2. Draw the page ONCE
        drawScreen("Plant: ");
    }

    // 3. Then run the animation
    if (millis() - lastAnim > 400)
    {
        lastAnim = millis();

        dots++;
        if (dots > 5) dots = 0;

        tft.fillRect(145, 105, 80, 20, ST77XX_BLACK);

        for (int i = 0; i < 5; i++)
        {
            if (i < dots)
                tft.fillCircle(155 + i * 12, 118, 4, ST77XX_BLUE);
            else
                tft.drawCircle(155 + i * 12, 118, 4, ST77XX_WHITE);
        }
    }
}

  
    else
{
    if(currentPage != 0)
    {
        currentPage = 0;

        drawBackground();
        drawCentrakvlCardAndTitle();
        drawWeatherForeground();
        drawHeroPlants();
    }
}
}

  

  delay(200);
}