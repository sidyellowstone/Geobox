# Geobox
Code from ChatGPT for a Geobox

## Setup 

- Download and install Arduino IDE 1.x or 2.x
- Start Arduino and open the Preferences window
- Enter https://arduino.esp8266.com/stable/package_esp8266com_index.json into the File>Preferences>Additional Boards Manager URLs field of the Arduino IDE. You can add multiple URLs, separating them with commas.
- Open Boards Manager from Tools > Board menu and install esp8266 platform (and don't forget to select your ESP8266 board from Tools > Board menu after installation).

## Libraries 
Within Tools --> Manage libraries you will need to install these

- Wire <-- For the buttons
- Adafruit_GFX <-- For pretty things on the display
- Adafruit_SSD1306 <-- To control the display
- SoftwareSerial <-- might be pre-installed?
- TinyGPS <-- To control the GPS device GT-U7 
- Servo <-- To control the servo motor SG-9
- EEPROM <-- To allow saving state of where you are in the puzzle
- Adafruit_NeoPixel <-- For lighting up an LED
