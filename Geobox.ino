#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SoftwareSerial.h>
#include <TinyGPS.h>
#include <Servo.h>
#include <EEPROM.h>
#include <Adafruit_NeoPixel.h>


// =====================================================
// OLED
// =====================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);


// =====================================================
// GPS
// =====================================================

TinyGPS gps;

// GPS RX = D5
// GPS TX = D6
SoftwareSerial ss(D5, D6);


// =====================================================
// WS2812B
// =====================================================

#define LED_PIN D4
#define LED_COUNT 1


Adafruit_NeoPixel led(
  LED_COUNT,
  LED_PIN,
  NEO_GRB + NEO_KHZ800
);


// =====================================================
// PINS
// =====================================================

// Button for opening/closing the box
#define OPEN_CLOSE_PIN D3

// Servo signal
#define SERVO_PIN D8

#define RESET_PIN D7



// =====================================================
// CONFIGURATION
// =====================================================

#define TOLERANCE_METERS 5.0

#define REQUIRED_HITS 3

#define GPS_AVERAGE_READINGS 5

#define MIN_SATELLITES 4


// Servo positions
#define SERVO_LOCK 0
#define SERVO_UNLOCK 90


// =====================================================
// LED DISTANCE SETTINGS
// =====================================================

#define LED_RED_DISTANCE 100.0
#define LED_ORANGE_DISTANCE 50.0
#define LED_GREEN_DISTANCE 15.0
#define LED_WHITE_DISTANCE 5.0

#define LED_FLASH_INTERVAL 300


// =====================================================
// BUTTON
// =====================================================

// Button must be held for 3 seconds
#define BUTTON_HOLD_TIME 3000


// =====================================================
// SERVO
// =====================================================

Servo servo;

bool servoAttached = false;


// =====================================================
// STAGES
// =====================================================

struct Stage {
  float lat;
  float lon;
  const char* clue;
};


// Stage stages[] =
// {
//   {51.91084, -2.07935, "P is for William"},

//   {51.90836, -2.07441, "Pittville United’s golden bird"},

//   {51.91046, -2.07015, "Follow the rules cos some dont"},

//   {51.91097, -2.06852, "An Audioslave song, a Jeep SUV and an open source software watch an Alfred Hitchcock movie"},

//   {51.90950, -2.06604, "You wouldn't steal a DVD. You wouldn't steal a plant. Piracy. It's a crime."},

//   {51.90753, -2.06865, "Electric starter"},

//   {51.90427, -2.06872, "Best in the west since 1760"}
// };

Stage stages[] =
{
  //{51.91334, -2.07755, "Pop and dont stop"},

  {51.91084, -2.07935, "P is for William"},

  {51.90836, -2.07441, "Pittville United’s golden bird"},

  //{51.90914, -2.07599, "Thanks Montpellier Legal!"},

  //{51.91046, -2.07015, "Follow the rules cos some dont"},

  {51.91054, -2.06966, "Only humans can deuce here"},

  //{51.91097, -2.06852, "An Audioslave song, a Jeep SUV and an open source software watch an Alfred Hitchcock movie"},
  
  {51.91171, -2.06758, "H's band"},

  {51.90950, -2.06604, "You wouldn't steal a DVD. You wouldn't steal a plant. Piracy. It's a crime."},

  {51.90782, -2.06876, "Remember Ron Smith Cycling"},

  //{51.90753, -2.06865, "Electric starter"},

  {51.90427, -2.06872, "Best in the west since 1760"}
};
// Stage stages[] =
// {
//   {51.91334, -2.07755, "Pop and dont stop"},

//   {51.90914, -2.07599, "Thanks Montpellier Legal!"},

//   {51.91054, -2.06966, "Only humans can deuce here"},

//   {51.91171, -2.06758, "H's band"},

//   {51.90950, -2.06604, "You wouldn't steal a DVD. You wouldn't steal a plant. Piracy. It's a crime."},

//   {51.90782, -2.06876, "Remember Ron Smith Cycling"},

//   {51.90427, -2.06872, "Best in the west since 1760"}

// };
// Stage stages[] =
// {
//   {51.87634, -2.05859, "Ditch"},
//   {51.87728, -2.05922, "Round Circle"}
// };

const int TOTAL_STAGES =
  sizeof(stages) / sizeof(stages[0]);


// =====================================================
// GLOBALS
// =====================================================

int currentStage = 0;

bool gpsLocked = false;

int targetHits = 0;

bool boxOpen = false;


// =====================================================
// LED FLASHING
// =====================================================

bool ledFlashState = false;

unsigned long lastLedFlash = 0;


// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(115200);


  // ---------------------------------------------------
  // GPS
  // ---------------------------------------------------

  ss.begin(9600);


  // ---------------------------------------------------
  // OLED I2C
  // ---------------------------------------------------

  Wire.begin(D2, D1);


  // ---------------------------------------------------
  // Button
  // ---------------------------------------------------

  pinMode(
    OPEN_CLOSE_PIN,
    INPUT_PULLUP
  );

  pinMode(RESET_PIN, INPUT_PULLUP);
  // ---------------------------------------------------
  // EEPROM
  // ---------------------------------------------------

  EEPROM.begin(512);

  currentStage = EEPROM.read(0);

  if (currentStage >= TOTAL_STAGES) {

    currentStage = 0;
  }


  // ---------------------------------------------------
  // WS2812B
  // ---------------------------------------------------

  led.begin();

  led.setBrightness(50);

  led.clear();

  led.show();


  // ---------------------------------------------------
  // OLED
  // ---------------------------------------------------

  display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_ADDR
  );

  display.clearDisplay();

  display.setTextColor(WHITE);


  // ---------------------------------------------------
  // Startup message
  // ---------------------------------------------------

  showMessage("Starting...");

  delay(1000);


  // ---------------------------------------------------
  // IMPORTANT:
  //
  // The servo is NOT attached here.
  //
  // This prevents the servo from moving or drawing
  // current during ESP8266 startup.
  // ---------------------------------------------------

  Serial.println(
    "System started - servo detached"
  );
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop() {

  float lat = 0.0;

  float lon = 0.0;

  int sats = 0;


  // ---------------------------------------------------
  // Read GPS
  // ---------------------------------------------------

  while (ss.available()) {

    char c = ss.read();

    gps.encode(c);
  }


  // ---------------------------------------------------
  // Current GPS position
  // ---------------------------------------------------

  gps.f_get_position(
    &lat,
    &lon
  );

  sats = gps.satellites();


  // ---------------------------------------------------
  // Serial debug
  // ---------------------------------------------------

  Serial.print("Sats: ");

  Serial.print(sats);

  Serial.print("   Lat: ");

  Serial.print(lat, 6);

  Serial.print("   Lon: ");

  Serial.println(lon, 6);


  // ---------------------------------------------------
  // Check open/close button
  // ---------------------------------------------------

  handleOpenCloseButton();
  handleReset();

  // ---------------------------------------------------
  // GPS lock
  // ---------------------------------------------------

  if (
    sats >= MIN_SATELLITES &&
    lat != TinyGPS::GPS_INVALID_F_ANGLE &&
    lon != TinyGPS::GPS_INVALID_F_ANGLE
  ) {

    gpsLocked = true;
  }


  // ---------------------------------------------------
  // GPS not locked
  // ---------------------------------------------------

  if (!gpsLocked) {

    if (boxOpen) {

      setLEDWhite();

    } else {

      setLEDRed();
    }


    showStatus(sats);

    delay(250);
  }


  // ---------------------------------------------------
  // GPS locked
  // ---------------------------------------------------

  else {

    handleMain();

    delay(250);
  }
}


// =====================================================
// MAIN PUZZLE LOGIC
// =====================================================

void handleMain() {

  // ---------------------------------------------------
  // Puzzle complete
  // ---------------------------------------------------

  if (
    currentStage >= TOTAL_STAGES
  ) {

    if (!boxOpen) {

      moveServo(
        SERVO_UNLOCK
      );

      boxOpen = true;
    }


    setLEDWhite();

    showMessage(
      "Congrats on finishing the puzzle, come inside the pub!"
    );

    return;
  }


  // ---------------------------------------------------
  // Current stage
  // ---------------------------------------------------

  Stage s =
    stages[currentStage];


  // ---------------------------------------------------
  // Get averaged GPS
  // ---------------------------------------------------

  float lat;

  float lon;

  int sats;


  bool validGPS =
    getAverageGPS(
      lat,
      lon,
      sats
    );


  if (!validGPS) {

    Serial.println(
      "GPS averaging failed"
    );

    return;
  }


  // ---------------------------------------------------
  // Distance
  // ---------------------------------------------------

  float dist =
    distanceMeters(
      lat,
      lon,
      s.lat,
      s.lon
    );


  // ---------------------------------------------------
  // Update LED
  // ---------------------------------------------------

  updateLED(dist);


  // ---------------------------------------------------
  // Direction
  // ---------------------------------------------------

  String dir =
    directionHint(
      lat,
      lon,
      s.lat,
      s.lon
    );


  // ===================================================
  // OLED
  // ===================================================

  display.clearDisplay();

  display.setTextSize(1);


  // ---------------------------------------------------
  // Clue area
  // ---------------------------------------------------

  drawWrappedText(
    String("Clue: ") + s.clue,
    0,
    0,
    128,
    45
  );


  // ---------------------------------------------------
  // Bottom status
  // ---------------------------------------------------

  display.setCursor(
    0,
    54
  );

  display.print(
    (int)dist
  );

  display.print(
    "m "
  );

  display.print(
    dir
  );


  // Satellite count
  display.setCursor(
    88,
    54
  );

  display.print(
    "S:"
  );

  display.print(
    sats
  );


  display.display();


  // ===================================================
  // SERIAL DEBUG
  // ===================================================

  Serial.print(
    "Stage: "
  );

  Serial.print(
    currentStage + 1
  );

  Serial.print(
    "/"
  );

  Serial.print(
    TOTAL_STAGES
  );

  Serial.print(
    "   Distance: "
  );

  Serial.print(
    dist
  );

  Serial.print(
    "m   Direction: "
  );

  Serial.print(
    dir
  );

  Serial.print(
    "   Hits: "
  );

  Serial.print(
    targetHits
  );

  Serial.print(
    "/"
  );

  Serial.println(
    REQUIRED_HITS
  );


  // ===================================================
  // LOCATION CHECK
  // ===================================================

  if (
    dist <= TOLERANCE_METERS
  ) {

    targetHits++;


    Serial.print(
      "WITHIN 5 METRES - "
    );

    Serial.print(
      targetHits
    );

    Serial.print(
      "/"
    );

    Serial.println(
      REQUIRED_HITS
    );


    // -------------------------------------------------
    // Three successful readings
    // -------------------------------------------------

    if (
      targetHits >= REQUIRED_HITS
    ) {

      targetHits = 0;


      // -----------------------------------------------
      // Advance stage
      // -----------------------------------------------

      currentStage++;


      EEPROM.write(
        0,
        currentStage
      );

      EEPROM.commit();


      // -----------------------------------------------
      // Success flash
      // -----------------------------------------------

      flashWhite();


      // -----------------------------------------------
      // Well done
      // -----------------------------------------------

      showMessage(
        "Well done!"
      );

      delay(1500);


      // -----------------------------------------------
      // Puzzle complete
      // -----------------------------------------------

      if (
        currentStage >= TOTAL_STAGES
      ) {

        showMessage(
          "Puzzle Done!"
        );


        // Unlock the box
        moveServo(
          SERVO_UNLOCK
        );

        boxOpen = true;


        setLEDWhite();

        delay(2000);
      }


      // -----------------------------------------------
      // Next clue
      // -----------------------------------------------

      else {

        showMessage(
          "Next clue!"
        );

        delay(1000);
      }
    }
  }

  else {

    targetHits = 0;
  }
}


// =====================================================
// SERVO MOVE
// =====================================================
//
// The servo is only powered/attached while moving.
// It is then detached.
//
// This should reduce:
// - Startup problems
// - Servo buzzing
// - Unnecessary current draw
//
// =====================================================
void handleReset() {
  if (digitalRead(RESET_PIN) == LOW) {
    delay(3000); // long press to reset
    if (digitalRead(RESET_PIN) == LOW) {
      EEPROM.write(0, 0);
      EEPROM.commit();
      currentStage = 0;
      servo.write(SERVO_LOCK);
      showMessage("Reset Done");
      delay(1500);
    }
  }
}
void moveServo(
  int position
) {

  Serial.print(
    "Moving servo to "
  );

  Serial.println(
    position
  );


  // ---------------------------------------------------
  // Attach servo
  // ---------------------------------------------------

  servo.attach(
    SERVO_PIN
  );

  servoAttached = true;


  // Give servo electronics a moment
  delay(100);


  // ---------------------------------------------------
  // Move servo
  // ---------------------------------------------------

  servo.write(
    position
  );


  // Allow time for servo to reach position
  delay(700);


  // ---------------------------------------------------
  // Detach servo
  // ---------------------------------------------------

  servo.detach();

  servoAttached = false;


  Serial.println(
    "Servo detached"
  );
}


// =====================================================
// GPS AVERAGING
// =====================================================

bool getAverageGPS(
  float &averageLat,
  float &averageLon,
  int &averageSats
) {

  double totalLat = 0.0;

  double totalLon = 0.0;

  int validReadings = 0;

  int highestSats = 0;


  unsigned long startTime =
    millis();


  // ---------------------------------------------------
  // Collect GPS samples
  // ---------------------------------------------------

  while (
    validReadings < GPS_AVERAGE_READINGS &&
    millis() - startTime < 3000
  ) {

    while (ss.available()) {

      char c = ss.read();

      gps.encode(c);
    }


    float lat;

    float lon;

    int sats;


    gps.f_get_position(
      &lat,
      &lon
    );

    sats =
      gps.satellites();


    // -------------------------------------------------
    // Valid GPS reading
    // -------------------------------------------------

    if (
      sats >= MIN_SATELLITES &&
      lat != TinyGPS::GPS_INVALID_F_ANGLE &&
      lon != TinyGPS::GPS_INVALID_F_ANGLE
    ) {

      totalLat += lat;

      totalLon += lon;

      validReadings++;


      if (
        sats > highestSats
      ) {

        highestSats = sats;
      }


      Serial.print(
        "GPS sample "
      );

      Serial.print(
        validReadings
      );

      Serial.print(
        ": "
      );

      Serial.print(
        lat,
        6
      );

      Serial.print(
        ", "
      );

      Serial.println(
        lon,
        6
      );


      delay(100);
    }

    else {

      delay(50);
    }
  }


  // ---------------------------------------------------
  // No valid readings
  // ---------------------------------------------------

  if (
    validReadings == 0
  ) {

    return false;
  }


  // ---------------------------------------------------
  // Calculate average
  // ---------------------------------------------------

  averageLat =
    totalLat / validReadings;

  averageLon =
    totalLon / validReadings;

  averageSats =
    highestSats;


  Serial.print(
    "AVERAGED GPS: "
  );

  Serial.print(
    averageLat,
    6
  );

  Serial.print(
    ", "
  );

  Serial.println(
    averageLon,
    6
  );


  return true;
}


// =====================================================
// WS2812B LED
// =====================================================

void updateLED(
  float dist
) {

  // ---------------------------------------------------
  // Box is open
  // ---------------------------------------------------

  if (boxOpen) {

    setLEDWhite();

    return;
  }


  // ---------------------------------------------------
  // Within 5 metres
  // Flash white
  // ---------------------------------------------------

  if (
    dist <= LED_WHITE_DISTANCE
  ) {

    if (
      millis() - lastLedFlash >=
      LED_FLASH_INTERVAL
    ) {

      lastLedFlash =
        millis();


      ledFlashState =
        !ledFlashState;


      if (
        ledFlashState
      ) {

        setLEDWhite();

      }

      else {

        led.clear();

        led.show();
      }
    }

    return;
  }


  // ---------------------------------------------------
  // 5 - 15 metres
  // Green
  // ---------------------------------------------------

  if (
    dist <= LED_GREEN_DISTANCE
  ) {

    setLEDGreen();

    return;
  }


  // ---------------------------------------------------
  // 15 - 50 metres
  // Orange
  // ---------------------------------------------------

  if (
    dist <= LED_ORANGE_DISTANCE
  ) {

    setLEDOrange();

    return;
  }


  // ---------------------------------------------------
  // 50 metres+
  // Red
  // ---------------------------------------------------

  setLEDRed();
}


// =====================================================
// LED COLOURS
// =====================================================

void setLEDRed() {

  led.setPixelColor(
    0,
    led.Color(
      255,
      0,
      0
    )
  );

  led.show();
}


void setLEDOrange() {

  led.setPixelColor(
    0,
    led.Color(
      255,
      70,
      0
    )
  );

  led.show();
}


void setLEDGreen() {

  led.setPixelColor(
    0,
    led.Color(
      0,
      255,
      0
    )
  );

  led.show();
}


void setLEDWhite() {

  led.setPixelColor(
    0,
    led.Color(
      255,
      255,
      255
    )
  );

  led.show();
}


// =====================================================
// SUCCESS FLASH
// =====================================================

void flashWhite() {

  for (
    int i = 0;
    i < 3;
    i++
  ) {

    setLEDWhite();

    delay(150);


    led.clear();

    led.show();

    delay(150);
  }
}


// =====================================================
// GPS STATUS
// =====================================================

void showStatus(
  int sats
) {

  display.clearDisplay();

  display.setTextSize(1);


  display.setCursor(
    0,
    18
  );

  display.println(
    "Searching GPS..."
  );


  display.setCursor(
    0,
    32
  );

  display.print(
    "Satellites: "
  );

  display.println(
    sats
  );


  display.display();
}


// =====================================================
// DISTANCE CALCULATION
// =====================================================

float distanceMeters(
  float lat1,
  float lon1,
  float lat2,
  float lon2
) {

  const float R =
    6371000.0;


  float dLat =
    radians(
      lat2 - lat1
    );


  float dLon =
    radians(
      lon2 - lon1
    );


  float a =
    sin(dLat / 2) *
    sin(dLat / 2) +

    cos(
      radians(lat1)
    ) *

    cos(
      radians(lat2)
    ) *

    sin(dLon / 2) *
    sin(dLon / 2);


  float c =
    2 *
    atan2(
      sqrt(a),
      sqrt(1 - a)
    );


  return R * c;
}


// =====================================================
// DIRECTION
// =====================================================

String directionHint(
  float lat1,
  float lon1,
  float lat2,
  float lon2
) {

  String dir = "";


  if (
    lat2 > lat1
  ) {

    dir += "N";

  }

  else {

    dir += "S";
  }


  if (
    lon2 > lon1
  ) {

    dir += "E";

  }

  else {

    dir += "W";
  }


  return dir;
}


// =====================================================
// OLED TEXT WRAPPING
// =====================================================

void drawWrappedText(
  String text,
  int x,
  int y,
  int width,
  int height
) {

  display.setTextSize(1);


  int cursorX = x;

  int cursorY = y;


  String word = "";


  for (
    int i = 0;
    i <= text.length();
    i++
  ) {

    char c;


    if (
      i < text.length()
    ) {

      c =
        text.charAt(i);

    }

    else {

      c = ' ';
    }


    // -------------------------------------------------
    // Build word
    // -------------------------------------------------

    if (
      c != ' ' &&
      c != '\n'
    ) {

      word += c;
    }


    // -------------------------------------------------
    // End of word
    // -------------------------------------------------

    else {

      if (
        word.length() > 0
      ) {

        int16_t x1;

        int16_t y1;

        uint16_t w;

        uint16_t h;


        display.getTextBounds(
          word,
          cursorX,
          cursorY,
          &x1,
          &y1,
          &w,
          &h
        );


        // ---------------------------------------------
        // Word doesn't fit
        // ---------------------------------------------

        if (
          cursorX != x &&
          cursorX + w > width
        ) {

          cursorX = x;

          cursorY += 8;
        }


        // ---------------------------------------------
        // Only draw inside clue area
        // ---------------------------------------------

        if (
          cursorY + 8 <=
          y + height
        ) {

          display.setCursor(
            cursorX,
            cursorY
          );

          display.print(
            word
          );


          cursorX +=
            w + 3;
        }


        word = "";
      }


      // ------------------------------------------------
      // New line
      // ------------------------------------------------

      if (
        c == '\n'
      ) {

        cursorX = x;

        cursorY += 8;
      }
    }
  }
}


// =====================================================
// OPEN / CLOSE BUTTON
// =====================================================
//
// Hold button for 3 seconds.
//
// Closed -> Open
// Open   -> Closed
//
// Does NOT affect puzzle progress.
//
// =====================================================

void handleOpenCloseButton() {

  // ---------------------------------------------------
  // Nothing pressed
  // ---------------------------------------------------

  if (
    digitalRead(
      OPEN_CLOSE_PIN
    ) != LOW
  ) {

    return;
  }


  Serial.println(
    "Button pressed - hold for 3 seconds..."
  );


  unsigned long pressStart =
    millis();


  // ---------------------------------------------------
  // Wait while held
  // ---------------------------------------------------

  while (
    digitalRead(
      OPEN_CLOSE_PIN
    ) == LOW
  ) {

    if (
      millis() - pressStart >=
      BUTTON_HOLD_TIME
    ) {

      break;
    }


    delay(20);
  }


  // ---------------------------------------------------
  // Was it held long enough?
  // ---------------------------------------------------

  if (
    millis() - pressStart <
    BUTTON_HOLD_TIME
  ) {

    Serial.println(
      "Short press ignored"
    );

    return;
  }


  // ===================================================
  // OPEN
  // ===================================================

  if (!boxOpen) {

    Serial.println(
      "Opening box..."
    );


    moveServo(
      SERVO_UNLOCK
    );


    boxOpen = true;


    setLEDWhite();


    showMessage(
      "Box Open!"
    );
  }


  // ===================================================
  // CLOSE
  // ===================================================

  else {

    Serial.println(
      "Closing box..."
    );


    moveServo(
      SERVO_LOCK
    );


    boxOpen = false;


    showMessage(
      "Box Closed!"
    );


    delay(500);
  }


  // ---------------------------------------------------
  // Wait for release
  // ---------------------------------------------------

  while (
    digitalRead(
      OPEN_CLOSE_PIN
    ) == LOW
  ) {

    delay(20);
  }


  // Debounce
  delay(250);
}


// =====================================================
// DISPLAY MESSAGE
// =====================================================

void showMessage(
  String msg
) {

  display.clearDisplay();

  display.setTextSize(1);


  display.setCursor(
    0,
    25
  );


  display.println(
    msg
  );


  display.display();
}