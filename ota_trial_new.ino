#include <Arduino.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

// Fill these before uploading the first time over USB.
static constexpr const char* WIFI_SSID = "Medina 2.4";
static constexpr const char* WIFI_PASSWORD = "AOT451123";

// Upload your compiled .bin to GitHub Releases with this asset name.
// Example:
// https://github.com/your-user/your-repo/releases/latest/download/firmware.bin
static constexpr const char* OTA_FIRMWARE_URL =
    "https://github.com/FIKARDAVBI/try_ota_githubrelase/releases/latest/download/firmware.bin";

static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000;
static constexpr uint32_t SERIAL_BAUD = 115200;

bool connectWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }

  Serial.print("Connecting WiFi to ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const uint32_t startMs = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startMs < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("WiFi failed, status: ");
    Serial.println(WiFi.status());
    return false;
  }

  Serial.print("WiFi connected, IP: ");
  Serial.println(WiFi.localIP());
  return true;
}

bool runOtaUpdate() {
  if (!connectWifi()) {
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure();  // Simple GitHub HTTPS support. Use a root CA for production.

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(30000);

  Serial.print("OTA URL: ");
  Serial.println(OTA_FIRMWARE_URL);

  if (!http.begin(client, OTA_FIRMWARE_URL)) {
    Serial.println("HTTP begin failed.");
    return false;
  }
  http.addHeader("User-Agent", "esp32-github-ota");

  const int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.print("HTTP GET failed, code: ");
    Serial.println(httpCode);
    http.end();
    return false;
  }

  const int contentLength = http.getSize();
  if (contentLength <= 0) {
    Serial.println("Invalid firmware size.");
    http.end();
    return false;
  }

  Serial.print("Firmware bytes: ");
  Serial.println(contentLength);

  if (!Update.begin(contentLength)) {
    Serial.print("Update begin failed: ");
    Update.printError(Serial);
    http.end();
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  const size_t written = Update.writeStream(*stream);
  if (written != static_cast<size_t>(contentLength)) {
    Serial.print("Written bytes mismatch: ");
    Serial.print(written);
    Serial.print(" / ");
    Serial.println(contentLength);
    Update.abort();
    http.end();
    return false;
  }

  if (!Update.end(true)) {
    Serial.print("Update end failed: ");
    Update.printError(Serial);
    http.end();
    return false;
  }

  if (!Update.isFinished()) {
    Serial.println("Update did not finish.");
    http.end();
    return false;
  }

  http.end();
  Serial.println("OTA update complete. Rebooting...");
  delay(1000);
  ESP.restart();
  return true;
}

void handleSerialCommand() {
  if (!Serial.available()) {
    return;
  }

  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();

  if (command == "ota") {
    runOtaUpdate();
  } else if (command == "wifi") {
    connectWifi();
  } else if (command.length() > 0) {
    Serial.println("Commands: ota, wifi");
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1000);

  Serial.println();
  Serial.println("ESP32 GitHub Releases OTA trial");
  Serial.println("Commands: ota, wifi");
  connectWifi();
}

void loop() {
  handleSerialCommand();

  if (WiFi.status() != WL_CONNECTED) {
    static uint32_t lastReconnectMs = 0;
    const uint32_t now = millis();
    if (now - lastReconnectMs >= 10000) {
      lastReconnectMs = now;
      connectWifi();
    }
  }

  delay(10);
}
