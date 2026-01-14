#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo360.h>

const char* ssid = "TBF";
const char* password = "this14me";

WebServer server(80);

const int servoPin = 19;
const int feedbackPin = 34;

ESP32Servo360 servo;

float desiredAngle = 0.0;
bool inputReady = false;

void handleRoot() {
  String page = "<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
  page += "<style>body{font-family:Arial; padding:12px;} input[type=number]{width:100px;}</style></head><body>";
  page += "<h3>Compass servo — set angle (0–360)</h3>";
  page += "<form action='/set' method='GET'>Angle: <input type='number' name='angle' min='0' max='360' step='0.1'> ";
  page += "<input type='submit' value='Go'></form>";
  page += "<p>Or use <code>/set?angle=NUMBER</code></p>";
  page += "</body></html>";
  server.send(200, "text/html", page);
}

void handleSet() {
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "Missing angle");
    return;
  }

  float input = server.arg("angle").toFloat();
  if (!(input >= 0.0 && input <= 360.0)) {
    server.send(400, "text/plain", "Angle out of range");
    return;
  }

  desiredAngle = input;
  inputReady = true;

  Serial.print("Target set to: ");
  Serial.println(desiredAngle);
  server.send(200, "text/plain", "Target set to " + String(desiredAngle));
  return;
}

void setup() {
  Serial.begin(115200);
  servo.attach(servoPin, feedbackPin);

  // Connect WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
    // optional timeout (e.g., 15s)
    if (millis() - start > 15000) break;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("WiFi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("WiFi not connected (timeout). You can still set angle via /set if network becomes available.");
  }

  // web routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/set", HTTP_GET, handleSet);

  server.begin();
  Serial.println("HTTP server started");
  Serial.println("Visit / or /set?angle=NNN");
}

void loop() {
  // always handle client requests
  server.handleClient();

  // if there's no command pending, just continue waiting
  if (!inputReady) {
    delay(10);
    return;
  }

  float currentAngle = servo.getOrientation();

  Serial.print("Desired: ");
  Serial.print(desiredAngle);
  Serial.print(" | Current: ");
  Serial.print(currentAngle);

  servo.easeRotateTo(desiredAngle);
  inputReady = false;
}