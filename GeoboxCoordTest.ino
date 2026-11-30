#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SoftwareSerial.h>
#include <TinyGPS.h>

// ===== OLED SETTINGS =====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ===== GPS =====
TinyGPS gps;
SoftwareSerial ss(D5, D6); // RX, TX

// ===== SETUP =====
void setup()
{
  Serial.begin(115200);
  ss.begin(9600);

  Wire.begin(D2, D1);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found");
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);

  display.setCursor(20, 25);
  display.setTextSize(1);
  display.println("Starting GPS...");
  display.display();
  delay(2000);
}

// ===== LOOP =====
void loop()
{
  bool newData = false;

  for (unsigned long start = millis(); millis() - start < 1000;)
  {
    while (ss.available())
    {
      char c = ss.read();
      if (gps.encode(c))
        newData = true;
    }
  }

  float lat = 0.0, lon = 0.0;
  unsigned long age;
  int sats = 0;

  if (newData)
  {
    gps.f_get_position(&lat, &lon, &age);
    sats = gps.satellites();

    if (lat == TinyGPS::GPS_INVALID_F_ANGLE) lat = 0.0;
    if (lon == TinyGPS::GPS_INVALID_F_ANGLE) lon = 0.0;
    if (sats == TinyGPS::GPS_INVALID_SATELLITES) sats = 0;
  }

  drawUI(lat, lon, sats);
}

// ===== SIGNAL BARS =====
void drawSignalBars(int sats)
{
  int bars = 0;

  if (sats >= 1) bars = 1;
  if (sats >= 3) bars = 2;
  if (sats >= 5) bars = 3;
  if (sats >= 8) bars = 4;

  int x = 96;
  int baseY = 60;

  for (int i = 0; i < 4; i++)
  {
    int height = (i + 1) * 10;

    if (i < bars)
      display.fillRect(x + (i * 6), baseY - height, 5, height, WHITE);
    else
      display.drawRect(x + (i * 6), baseY - height, 5, height, WHITE);
  }
}

// ===== UI =====
void drawUI(float lat, float lon, int sats)
{
  display.clearDisplay();

  // ===== LEFT SIDE (BIG COORDS) =====
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("LAT:");

  display.setTextSize(2);
  display.setCursor(0, 10);
  display.println(lat, 5);

  display.setTextSize(1);
  display.setCursor(0, 35);
  display.print("LON:");

  display.setTextSize(2);
  display.setCursor(0, 45);
  display.println(lon, 5);

  // ===== RIGHT SIDE =====
  display.drawLine(90, 0, 90, 64, WHITE);

  // Status text
  display.setTextSize(1);
  display.setCursor(95, 5);

  if (sats < 2)
    display.println("SRCH");
  else
    display.println("LOCK");

  // Signal bars
  drawSignalBars(sats);

  display.display();
}