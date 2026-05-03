#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include "web_page.h"

#define PIN_TRIG 17
#define PIN_ECHO 16
#define MOTOR 4

const char *SSID = "Wokwi-GUEST";
const char *PASSWORD = "";

WebServer server(80);
WebSocketsServer webSocket(81);

// Kalibrasi simulasi level air:
const float DISTANCE_EMPTY_CM = 400.0F;
const float DISTANCE_FULL_CM = 20.0F;
int thresholdOnPercent = 30;
int thresholdOffPercent = 70;
bool autoMode = true;

float distanceCm = 0.0F;
int waterLevelPercent = 0;
bool motorOn = false;
bool sensorValid = false;

float readDistanceCm()
{
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  const unsigned long duration = pulseIn(PIN_ECHO, HIGH, 30000UL);

  if (duration == 0)
  {
    return -1.0F;
  }

  return (duration * 0.0343F) / 2.0F;
}

int convertDistanceToPercent(float measuredDistanceCm)
{
  const float span = DISTANCE_EMPTY_CM - DISTANCE_FULL_CM;

  if (span <= 0.0F)
  {
    return 0;
  }

  const float rawPercent = ((DISTANCE_EMPTY_CM - measuredDistanceCm) / span) * 100.0F;

  if (rawPercent < 0.0F)
  {
    return 0;
  }

  if (rawPercent > 100.0F)
  {
    return 100;
  }

  return (int)(rawPercent + 0.5F);
}

String makeStatusJson()
{
  return String("{\"distanceCm\":") + String(distanceCm, 2) +
         ",\"levelPercent\":" + String(waterLevelPercent) +
         ",\"motorOn\":" + (motorOn ? "true" : "false") +
         ",\"sensorValid\":" + (sensorValid ? "true" : "false") +
         ",\"thresholdOnPercent\":" + String(thresholdOnPercent) +
         ",\"thresholdOffPercent\":" + String(thresholdOffPercent) +
         ",\"autoMode\":" + (autoMode ? "true" : "false") +
         "}";
}

void setMotorState(bool turnOn)
{
  motorOn = turnOn;
  digitalWrite(MOTOR, motorOn ? HIGH : LOW);
}

void applyMotorLogic()
{
  if (autoMode)
  {
    if (!motorOn && waterLevelPercent <= thresholdOnPercent)
    {
      setMotorState(true);
    }

    if (motorOn && waterLevelPercent >= thresholdOffPercent)
    {
      setMotorState(false);
    }
  }
}

void updateSensorAndControl()
{
  float newDistance = readDistanceCm();

  if (newDistance <= 0.0F)
  {
    sensorValid = false;
    return;
  }

  sensorValid = true;
  distanceCm = newDistance;
  waterLevelPercent = convertDistanceToPercent(distanceCm);
  applyMotorLogic();
}

void broadcastStatus()
{
  String payload = makeStatusJson();
  webSocket.broadcastTXT(payload);
}

void handleRoot()
{
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus()
{
  server.send(200, "application/json", makeStatusJson());
}

void normalizeThresholds()
{
  thresholdOnPercent = constrain(thresholdOnPercent, 0, 100);
  thresholdOffPercent = constrain(thresholdOffPercent, 0, 100);

  if (thresholdOffPercent < thresholdOnPercent)
  {
    thresholdOffPercent = thresholdOnPercent;
  }
}

void handleTextMessage(const String &message)
{
  if (message.startsWith("set_threshold_on:"))
  {
    thresholdOnPercent = message.substring(17).toInt();
    normalizeThresholds();
    applyMotorLogic();
    return;
  }

  if (message.startsWith("set_threshold_off:"))
  {
    thresholdOffPercent = message.substring(18).toInt();
    normalizeThresholds();
    applyMotorLogic();
    return;
  }

  if (message == "mode:auto")
  {
    autoMode = true;
    applyMotorLogic();
    return;
  }

  if (message == "mode:manual")
  {
    autoMode = false;
    return;
  }

  if (message == "motor:on" && !autoMode)
  {
    setMotorState(true);
    return;
  }

  if (message == "motor:off" && !autoMode)
  {
    setMotorState(false);
    return;
  }

  if (message == "motor:toggle" && !autoMode)
  {
    setMotorState(!motorOn);
  }
}

void handleWebSocketEvent(uint8_t clientNumber, WStype_t type, uint8_t *payload, size_t length)
{
  switch (type)
  {
  case WStype_CONNECTED:
  {
    IPAddress ip = webSocket.remoteIP(clientNumber);
    Serial.printf("WebSocket client #%u connected from %s\n", clientNumber, ip.toString().c_str());
    String payload = makeStatusJson();
    webSocket.sendTXT(clientNumber, payload);
    break;
  }

  case WStype_TEXT:
  {
    String message = "";
    message.reserve(length);

    for (size_t i = 0; i < length; i++)
    {
      message += (char)payload[i];
    }

    message.trim();
    handleTextMessage(message);
    broadcastStatus();
    break;
  }

  case WStype_DISCONNECTED:
    Serial.printf("WebSocket client #%u disconnected\n", clientNumber);
    break;

  default:
    break;
  }
}

void connectWiFi()
{
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASSWORD, 6);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(250);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());
}

void setup()
{
  Serial.begin(115200);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(MOTOR, OUTPUT);

  digitalWrite(PIN_TRIG, LOW);
  setMotorState(false);

  normalizeThresholds();
  updateSensorAndControl();

  connectWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(handleWebSocketEvent);

  Serial.println("HTTP server started on port 80");
  Serial.println("WebSocket server started on port 81");
}

void loop()
{
  server.handleClient();
  webSocket.loop();

  static unsigned long lastSensorRead = 0;
  static unsigned long lastBroadcast = 0;

  const unsigned long now = millis();

  if (now - lastSensorRead >= 500)
  {
    lastSensorRead = now;
    updateSensorAndControl();
  }

  if (now - lastBroadcast >= 500)
  {
    lastBroadcast = now;
    broadcastStatus();
  }
}
