#include "arduino_secrets.h"

#include <cmath>

#include <Adafruit_GFX.h>
#include <Adafruit_SHT4x.h>
#include <Adafruit_SSD1306.h>
#include <HomeSpan.h>
#include <Wire.h>

static_assert(sizeof(SENSOR_HOMEKIT_SETUP_CODE) == 9, "SENSOR_HOMEKIT_SETUP_CODE must be exactly 8 digits");

constexpr uint8_t SDA_PIN = 8;
constexpr uint8_t SCL_PIN = 9;
constexpr uint8_t BUTTON_PIN = 4;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint32_t MEASURE_INTERVAL_MS = 60'000;
constexpr uint32_t RETRY_INTERVAL_MS = 10'000;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;
constexpr float MIN_TEMPERATURE_C = -40;
constexpr float MAX_TEMPERATURE_C = 125;

Adafruit_SHT4x sht4x;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

SpanCharacteristic *temperatureValue = nullptr;
SpanCharacteristic *temperatureFault = nullptr;
SpanCharacteristic *humidityValue = nullptr;
SpanCharacteristic *humidityFault = nullptr;

bool sensorReady = false;
bool displayReady = false;
bool displayOn = true;
bool hasReading = false;
bool sensorFault = false;
bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;
float lastTemperature = 0;
float lastHumidity = 0;
uint32_t nextMeasureAt = 0;
uint32_t buttonChangedAt = 0;

bool due(uint32_t deadline) {
  return static_cast<int32_t>(millis() - deadline) >= 0;
}

void renderDisplay() {
  if (!displayReady || !displayOn || (!hasReading && !sensorFault)) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 8);
  if (sensorFault) {
    display.println("Sensor");
    display.setCursor(0, 38);
    display.println("error");
    display.display();
    return;
  }

  display.print("T: ");
  display.print(lastTemperature, 1);
  display.println(" C");
  display.setCursor(0, 38);
  display.print("H: ");
  display.print(lastHumidity, 1);
  display.println(" %");
  display.display();
}

void updateButton() {
  bool reading = digitalRead(BUTTON_PIN);
  uint32_t now = millis();

  if (reading != lastButtonReading) {
    lastButtonReading = reading;
    buttonChangedAt = now;
  }

  if (reading == stableButtonState || now - buttonChangedAt < BUTTON_DEBOUNCE_MS) {
    return;
  }

  stableButtonState = reading;
  if (stableButtonState != LOW) {
    return;
  }

  displayOn = !displayOn;
  Serial.printf("OLED %s\n", displayOn ? "on" : "off");
  if (!displayReady) {
    return;
  }

  display.ssd1306_command(displayOn ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
  renderDisplay();
}

void setFault(bool fault) {
  sensorFault = fault;
  int value = fault ? 1 : 0;
  // setVal always notifies HomeKit, so only send real changes.
  if (temperatureFault->getVal() != value) {
    temperatureFault->setVal(value);
    humidityFault->setVal(value);
  }
}

void measurementFailed(const char *reason) {
  Serial.println(reason);
  setFault(true);
  renderDisplay();
  nextMeasureAt = millis() + RETRY_INTERVAL_MS;
}

void measure() {
  if (!sensorReady) {
    sensorReady = sht4x.begin();
    if (!sensorReady) {
      measurementFailed("SHT4x unavailable");
      return;
    }
    sht4x.setPrecision(SHT4X_HIGH_PRECISION);
    Serial.println("SHT4x ready");
  }

  sensors_event_t humidity;
  sensors_event_t temperature;
  if (!sht4x.getEvent(&humidity, &temperature)) {
    sensorReady = false;
    measurementFailed("SHT4x read failed");
    return;
  }

  if (!std::isfinite(temperature.temperature) || !std::isfinite(humidity.relative_humidity)) {
    measurementFailed("SHT4x returned invalid values");
    return;
  }

  lastTemperature = constrain(temperature.temperature, MIN_TEMPERATURE_C, MAX_TEMPERATURE_C);
  lastHumidity = constrain(humidity.relative_humidity, 0.0f, 100.0f);
  hasReading = true;
  nextMeasureAt = millis() + MEASURE_INTERVAL_MS;
  Serial.printf("T=%.2f C RH=%.2f %%\n", lastTemperature, lastHumidity);

  temperatureValue->setVal(lastTemperature);
  humidityValue->setVal(lastHumidity);
  setFault(false);
  renderDisplay();
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // Start from the real idle level, otherwise a button that idles LOW counts as a press at boot.
  delay(10);
  lastButtonReading = stableButtonState = digitalRead(BUTTON_PIN);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (displayReady) {
    display.clearDisplay();
    display.display();
  } else {
    Serial.println("SSD1306 unavailable");
  }

  homeSpan.begin(Category::Sensors, "Climate Sensor");
  homeSpan.setWifiCredentials(SENSOR_WIFI_SSID, SENSOR_WIFI_PASSWORD);
  homeSpan.setPairingCode(SENSOR_HOMEKIT_SETUP_CODE);

  new SpanAccessory();
  new Service::AccessoryInformation();
  new Characteristic::Identify();

  new Service::TemperatureSensor();
  temperatureValue = (new Characteristic::CurrentTemperature(0))->setRange(MIN_TEMPERATURE_C, MAX_TEMPERATURE_C);
  temperatureFault = new Characteristic::StatusFault(0);

  new Service::HumiditySensor();
  humidityValue = new Characteristic::CurrentRelativeHumidity(0);
  humidityFault = new Characteristic::StatusFault(0);
}

void loop() {
  homeSpan.poll();
  updateButton();

  if (due(nextMeasureAt)) {
    measure();
  }
}
