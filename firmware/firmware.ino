#include "arduino_secrets.h"

#include <cmath>
#include <cstring>
#include <ctime>

#include <Adafruit_GFX.h>
#include <Adafruit_SHT4x.h>
#include <Adafruit_SSD1306.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

constexpr uint8_t SDA_PIN = 8;
constexpr uint8_t SCL_PIN = 9;
constexpr uint8_t BUTTON_PIN = 4;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr uint32_t MEASURE_INTERVAL_MS = 60'000;
constexpr uint32_t RETRY_INTERVAL_MS = 10'000;
constexpr uint32_t WIFI_TIMEOUT_MS = 15'000;
constexpr uint32_t HTTP_CONNECT_TIMEOUT_MS = 5'000;
constexpr uint32_t HTTP_TIMEOUT_MS = 10'000;
constexpr uint32_t NETWORK_TASK_STACK_SIZE = 12 * 1024;
constexpr size_t BACKLOG_CAPACITY = 120;
constexpr size_t MAX_BATCH = 20;
constexpr size_t PAYLOAD_BUFFER_SIZE = 4096;
constexpr time_t SANE_EPOCH = 1'735'689'600;  // 2025-01-01T00:00:00Z
constexpr char NTP_SERVER_PRIMARY[] = "pool.ntp.org";
constexpr char NTP_SERVER_SECONDARY[] = "time.nist.gov";

struct Reading {
  float temperature;
  float humidity;
  int64_t capturedUptimeUs;
  uint32_t sequence;
};

Adafruit_SHT4x sht4x;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

Reading backlog[BACKLOG_CAPACITY];
size_t backlogHead = 0;
size_t backlogCount = 0;
uint32_t nextSequence = 1;
uint32_t droppedReadings = 0;
SemaphoreHandle_t backlogMutex = nullptr;
SemaphoreHandle_t uploadWake = nullptr;

bool sensorReady = false;
bool displayReady = false;
bool displayOn = true;
bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;
float lastTemperature = 0;
float lastHumidity = 0;
uint32_t nextMeasureAt = 0;
uint32_t buttonChangedAt = 0;

bool due(uint32_t deadline) {
  return static_cast<int32_t>(millis() - deadline) >= 0;
}

bool clockValid() {
  return time(nullptr) > SANE_EPOCH;
}

bool formatCapturedAt(int64_t capturedUptimeUs, time_t epochNow, int64_t nowUs, char *out, size_t size) {
  int64_t ageUs = nowUs - capturedUptimeUs;
  time_t captured = epochNow - static_cast<time_t>((ageUs + 500'000) / 1'000'000);

  struct tm utc;
  if (gmtime_r(&captured, &utc) == nullptr) {
    return false;
  }

  return strftime(out, size, "%Y-%m-%dT%H:%M:%SZ", &utc) > 0;
}

void releaseBacklog() {
  if (backlogMutex != nullptr) {
    vSemaphoreDelete(backlogMutex);
    backlogMutex = nullptr;
  }
  if (uploadWake != nullptr) {
    vSemaphoreDelete(uploadWake);
    uploadWake = nullptr;
  }
}

void backlogPush(const Reading &reading) {
  if (backlogMutex == nullptr) {
    Serial.println("Backlog unavailable, reading discarded");
    return;
  }

  xSemaphoreTake(backlogMutex, portMAX_DELAY);

  bool dropped = backlogCount == BACKLOG_CAPACITY;
  if (dropped) {
    backlogHead = (backlogHead + 1) % BACKLOG_CAPACITY;
    backlogCount--;
    droppedReadings++;
  }

  Reading &slot = backlog[(backlogHead + backlogCount) % BACKLOG_CAPACITY];
  slot = reading;
  slot.sequence = nextSequence++;
  backlogCount++;
  uint32_t droppedTotal = droppedReadings;

  xSemaphoreGive(backlogMutex);

  if (dropped) {
    Serial.printf("Backlog full, dropped oldest reading (%u dropped total)\n", droppedTotal);
  }

  xSemaphoreGive(uploadWake);
}

size_t backlogPeek(Reading *out, size_t max) {
  if (backlogMutex == nullptr) {
    return 0;
  }

  xSemaphoreTake(backlogMutex, portMAX_DELAY);
  size_t copied = backlogCount < max ? backlogCount : max;
  for (size_t i = 0; i < copied; i++) {
    out[i] = backlog[(backlogHead + i) % BACKLOG_CAPACITY];
  }
  xSemaphoreGive(backlogMutex);

  return copied;
}

size_t backlogCommit(uint32_t lastSentSequence) {
  if (backlogMutex == nullptr) {
    return 0;
  }

  xSemaphoreTake(backlogMutex, portMAX_DELAY);
  while (backlogCount > 0 && backlog[backlogHead].sequence <= lastSentSequence) {
    backlogHead = (backlogHead + 1) % BACKLOG_CAPACITY;
    backlogCount--;
  }
  size_t remaining = backlogCount;
  xSemaphoreGive(backlogMutex);

  return remaining;
}

size_t backlogPending() {
  if (backlogMutex == nullptr) {
    return 0;
  }

  xSemaphoreTake(backlogMutex, portMAX_DELAY);
  size_t pending = backlogCount;
  xSemaphoreGive(backlogMutex);

  return pending;
}

void renderReading() {
  if (!displayReady || !displayOn) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 8);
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

  if (reading == stableButtonState || now - buttonChangedAt < 50) {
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
  if (displayOn) {
    renderReading();
  }
}

bool ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  Serial.println("Connecting WiFi...");
  uint32_t deadline = millis() + WIFI_TIMEOUT_MS;
  while (WiFi.status() != WL_CONNECTED && !due(deadline)) {
    delay(100);
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi connection failed");
    WiFi.disconnect();
    WiFi.begin(SENSOR_WIFI_SSID, SENSOR_WIFI_PASSWORD);
    return false;
  }

  Serial.print("WiFi connected: ");
  Serial.println(WiFi.localIP());
  return true;
}

char payloadBuffer[PAYLOAD_BUFFER_SIZE];

bool postBatch(const Reading *readings, size_t count, size_t &sentCount) {
  sentCount = 0;

  if (!ensureWifi()) {
    return false;
  }

  constexpr const char *PAYLOAD_HEAD = "{\"readings\":[";
  constexpr const char *PAYLOAD_TAIL = "]}";
  const size_t tailLength = strlen(PAYLOAD_TAIL);

  size_t length = strlen(PAYLOAD_HEAD);
  memcpy(payloadBuffer, PAYLOAD_HEAD, length);

  time_t epochNow = time(nullptr);
  int64_t nowUs = esp_timer_get_time();

  for (size_t i = 0; i < count; i++) {
    char capturedAt[32];
    if (!formatCapturedAt(readings[i].capturedUptimeUs, epochNow, nowUs, capturedAt, sizeof(capturedAt))) {
      Serial.println("Timestamp formatting failed");
      break;
    }

    char entry[192];
    int entryLength = snprintf(
      entry,
      sizeof(entry),
      "%s{\"room\":\"wohnung\",\"sensor\":\"sht45\",\"temperature\":%.2f,\"humidity\":%.2f,\"capturedAt\":\"%s\"}",
      i == 0 ? "" : ",",
      readings[i].temperature,
      readings[i].humidity,
      capturedAt
    );
    if (entryLength < 0 || static_cast<size_t>(entryLength) >= sizeof(entry)) {
      Serial.println("Payload formatting failed");
      break;
    }

    if (length + static_cast<size_t>(entryLength) + tailLength >= PAYLOAD_BUFFER_SIZE) {
      break;
    }

    memcpy(payloadBuffer + length, entry, entryLength);
    length += entryLength;
    sentCount++;
  }

  if (sentCount == 0) {
    Serial.println("No reading could be serialized");
    return false;
  }

  memcpy(payloadBuffer + length, PAYLOAD_TAIL, tailLength + 1);
  length += tailLength;

  HTTPClient http;
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(SENSOR_API_URL)) {
    Serial.println("HTTP initialization failed");
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  int status = http.POST(reinterpret_cast<uint8_t *>(payloadBuffer), length);
  http.end();

  if (status < 200 || status >= 300) {
    if (status < 0) {
      Serial.printf("POST failed: %s\n", HTTPClient::errorToString(status).c_str());
    } else {
      Serial.printf("POST failed: HTTP %d\n", status);
    }
    return false;
  }

  Serial.printf("POST succeeded: HTTP %d\n", status);
  return true;
}

void networkTask(void *) {
  Reading batch[MAX_BATCH];
  bool clockAnnounced = false;

  while (true) {
    xSemaphoreTake(uploadWake, pdMS_TO_TICKS(RETRY_INTERVAL_MS));

    if (!clockValid()) {
      if (backlogPending() > 0) {
        Serial.println("Clock not synchronized, holding readings");
      }
      continue;
    }

    if (!clockAnnounced) {
      int64_t nowUs = esp_timer_get_time();
      char now[32];
      if (formatCapturedAt(nowUs, time(nullptr), nowUs, now, sizeof(now))) {
        Serial.printf("Clock synchronized: %s\n", now);
      }
      clockAnnounced = true;
    }

    size_t count = backlogPeek(batch, MAX_BATCH);
    if (count == 0) {
      continue;
    }

    size_t sentCount = 0;
    if (!postBatch(batch, count, sentCount)) {
      continue;
    }

    size_t remaining = backlogCommit(batch[sentCount - 1].sequence);
    Serial.printf("Uploaded %u readings, %u pending, heap %u\n", sentCount, remaining, ESP.getFreeHeap());
    if (remaining > 0) {
      xSemaphoreGive(uploadWake);
    }
  }
}

void measure() {
  if (!sensorReady) {
    sensorReady = sht4x.begin();
    if (sensorReady) {
      sht4x.setPrecision(SHT4X_HIGH_PRECISION);
      Serial.println("SHT4x ready");
    } else {
      Serial.println("SHT4x unavailable");
      nextMeasureAt = millis() + RETRY_INTERVAL_MS;
      return;
    }
  }

  sensors_event_t humidity;
  sensors_event_t temperature;
  bool read = sht4x.getEvent(&humidity, &temperature);
  int64_t capturedUptimeUs = esp_timer_get_time();
  if (!read) {
    Serial.println("SHT4x read failed");
    sensorReady = false;
    nextMeasureAt = millis() + RETRY_INTERVAL_MS;
    return;
  }

  if (!std::isfinite(temperature.temperature) || !std::isfinite(humidity.relative_humidity)) {
    Serial.println("SHT4x returned invalid values");
    nextMeasureAt = millis() + RETRY_INTERVAL_MS;
    return;
  }

  lastTemperature = temperature.temperature;
  lastHumidity = humidity.relative_humidity;
  nextMeasureAt = millis() + MEASURE_INTERVAL_MS;
  Serial.printf("T=%.2f C RH=%.2f %%\n", lastTemperature, lastHumidity);
  renderReading();

  backlogPush(Reading{lastTemperature, lastHumidity, capturedUptimeUs, 0});
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayReady) {
    Serial.println("SSD1306 unavailable");
  }

  sensorReady = sht4x.begin();
  if (sensorReady) {
    sht4x.setPrecision(SHT4X_HIGH_PRECISION);
  } else {
    Serial.println("SHT4x unavailable");
  }

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(SENSOR_WIFI_SSID, SENSOR_WIFI_PASSWORD);
  configTime(0, 0, NTP_SERVER_PRIMARY, NTP_SERVER_SECONDARY);

  backlogMutex = xSemaphoreCreateMutex();
  uploadWake = xSemaphoreCreateBinary();
  if (backlogMutex == nullptr || uploadWake == nullptr) {
    Serial.println("Backlog synchronization creation failed");
    releaseBacklog();
    return;
  }

  if (xTaskCreate(networkTask, "network", NETWORK_TASK_STACK_SIZE, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Network task creation failed");
    releaseBacklog();
  }
}

void loop() {
  updateButton();

  if (due(nextMeasureAt)) {
    measure();
  }

  delay(20);
}
