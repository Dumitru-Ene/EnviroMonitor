#include <Adafruit_GFX.h>
#include <Adafruit_PCD8544.h>
#include <Adafruit_BME280.h>
#include <LowPower.h>

// ------------------ PIN CONFIG ------------------
#define BME280_ADDRESS 0x76

#define NOKIA_RST 6
#define NOKIA_CLK 5
#define NOKIA_DIN 4
#define NOKIA_DC 3
#define NOKIA_CE 8

#define LCD_LIGHT_PIN 7    
#define BUTTON_PIN    2     

// ------------------ OBJECTS ------------------
Adafruit_BME280 bme; // I2C

Adafruit_PCD8544 display(NOKIA_CLK, NOKIA_DIN, NOKIA_DC, NOKIA_CE, NOKIA_RST); // CLK, DIN, DC, CE, RST

// ------------------ VARIABLES ------------------
float temperature, humidity, pressure, altitude;
volatile bool buttonPressed = false;
unsigned long backlightOn = false;

// ------------------ BUTTON ISR ------------------
void wakeUpISR() {
  buttonPressed = true; // flag to process in loop()
}

// ------------------ SETUP ------------------
void setup() {
  // Backlight OFF initially
  pinMode(LCD_LIGHT_PIN, OUTPUT);
  digitalWrite(LCD_LIGHT_PIN, HIGH);
  // Button setup (active LOW, uses INT0 on D2)
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), wakeUpISR, FALLING);

  // Init display
  display.begin();
  display.setContrast(65);
  display.clearDisplay();
  display.display();

  // Init BME280
  if (!bme.begin(BME280_ADDRESS)) {
    display.setCursor(0, 0);
    display.print("BME280 ERR");
    display.display();
    while (1);
  }

  // Set BME280 to forced mode, lowest oversampling, no filter
  bme.setSampling(
    Adafruit_BME280::MODE_FORCED,
    Adafruit_BME280::SAMPLING_X1, // Temperature
    Adafruit_BME280::SAMPLING_X1, // Pressure
    Adafruit_BME280::SAMPLING_X1, // Humidity
    Adafruit_BME280::FILTER_OFF
  );
}

// ------------------ LOOP ------------------
void loop() {
  if (buttonPressed) {
    buttonPressed = false;
    digitalWrite(LCD_LIGHT_PIN, LOW); // backlight ON
    backlightOn = true;
  } else if (backlightOn) {
    digitalWrite(LCD_LIGHT_PIN, HIGH); // backlight OFF
    backlightOn = false;
  }

  // Take BME280 reading
  bme.takeForcedMeasurement();
  temperature = bme.readTemperature();
  humidity    = bme.readHumidity();
  pressure    = (bme.readPressure() / 100.0F) * 0.75006; // hPa → mmHg
  altitude    = bme.readAltitude(1013.25); // adjust for your location

  // Update display
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(BLACK);

  display.setCursor(0, 0);
  display.print("T: "); display.print(temperature, 1); display.print(" C");

  display.setCursor(0, 10);
  display.print("H: "); display.print(humidity, 0); display.print(" %");

  display.setCursor(0, 20);
  display.print("P: "); display.print(pressure, 1); display.print(" mmHg");

  display.setCursor(0, 30);
  display.print("Alt: "); display.print(altitude, 1); display.print(" m");

  display.display();

  // Sleep for 4s, wake on watchdog OR button press
  LowPower.powerDown(SLEEP_4S, ADC_OFF, BOD_OFF);
}
