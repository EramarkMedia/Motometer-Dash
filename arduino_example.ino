/*
 * Tractor Dashboard - Arduino Web Server
 * 
 * This sketch reads sensor data from the tractor and serves it via HTTP
 * Compatible with ESP32 or Arduino with Ethernet/WiFi shield
 * 
 * Adjust the pin assignments and sensor reading logic for your specific setup
 */

#ifdef ESP32
  #include <WiFi.h>
  #include <WebServer.h>
  WebServer server(80);
#else
  #include <SPI.h>
  #include <Ethernet.h>
  EthernetServer server(80);
#endif

// WiFi credentials (for ESP32)
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Sensor pin definitions - adjust for your tractor
const int RPM_SENSOR_PIN = A0;
const int TEMP_SENSOR_PIN = A1;
const int FUEL_SENSOR_PIN = A2;

// Sensor calibration values
const float RPM_CALIBRATION = 3000.0 / 1023.0;  // Max RPM / Max ADC value
const float TEMP_MIN = 40.0;  // Minimum temperature (°C)
const float TEMP_MAX = 120.0; // Maximum temperature (°C)
const float FUEL_CALIBRATION = 100.0 / 1023.0; // Fuel percentage

// Sensor data structure
struct SensorData {
  int rpm;
  float temperature;
  float fuel;
  unsigned long timestamp;
};

SensorData currentData;

// Moving average filter for smoothing sensor readings
const int FILTER_SIZE = 10;
int rpmReadings[FILTER_SIZE];
int tempReadings[FILTER_SIZE];
int fuelReadings[FILTER_SIZE];
int readIndex = 0;

void setup() {
  Serial.begin(115200);
  
  // Initialize sensor pins
  pinMode(RPM_SENSOR_PIN, INPUT);
  pinMode(TEMP_SENSOR_PIN, INPUT);
  pinMode(FUEL_SENSOR_PIN, INPUT);
  
  // Initialize filter arrays
  for (int i = 0; i < FILTER_SIZE; i++) {
    rpmReadings[i] = 0;
    tempReadings[i] = 0;
    fuelReadings[i] = 0;
  }
  
  #ifdef ESP32
    // Connect to WiFi
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.println();
    Serial.print("Connected! IP address: ");
    Serial.println(WiFi.localIP());
    
    // Setup web server routes
    server.on("/", handleRoot);
    server.on("/sensor-data", handleSensorData);
    server.onNotFound(handleNotFound);
    
    server.begin();
    Serial.println("HTTP server started");
  #else
    // Ethernet setup for Arduino
    byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
    IPAddress ip(192, 168, 1, 177);
    
    Ethernet.begin(mac, ip);
    server.begin();
    Serial.print("Server is at ");
    Serial.println(Ethernet.localIP());
  #endif
}

void loop() {
  // Read sensors
  readSensors();
  
  #ifdef ESP32
    // Handle client requests (ESP32)
    server.handleClient();
  #else
    // Handle client requests (Arduino Ethernet)
    handleEthernetClient();
  #endif
  
  // Small delay to prevent overwhelming the sensors
  delay(50);
}

void readSensors() {
  // Read raw sensor values with moving average filter
  rpmReadings[readIndex] = analogRead(RPM_SENSOR_PIN);
  tempReadings[readIndex] = analogRead(TEMP_SENSOR_PIN);
  fuelReadings[readIndex] = analogRead(FUEL_SENSOR_PIN);
  
  readIndex = (readIndex + 1) % FILTER_SIZE;
  
  // Calculate averages
  long rpmSum = 0, tempSum = 0, fuelSum = 0;
  for (int i = 0; i < FILTER_SIZE; i++) {
    rpmSum += rpmReadings[i];
    tempSum += tempReadings[i];
    fuelSum += fuelReadings[i];
  }
  
  int avgRpm = rpmSum / FILTER_SIZE;
  int avgTemp = tempSum / FILTER_SIZE;
  int avgFuel = fuelSum / FILTER_SIZE;
  
  // Convert to actual values
  currentData.rpm = (int)(avgRpm * RPM_CALIBRATION);
  currentData.temperature = TEMP_MIN + (avgTemp * (TEMP_MAX - TEMP_MIN) / 1023.0);
  currentData.fuel = avgFuel * FUEL_CALIBRATION;
  currentData.timestamp = millis();
  
  // Clamp values to reasonable ranges
  currentData.rpm = constrain(currentData.rpm, 0, 3000);
  currentData.temperature = constrain(currentData.temperature, TEMP_MIN, TEMP_MAX);
  currentData.fuel = constrain(currentData.fuel, 0, 100);
}

#ifdef ESP32
// Handle root request (serve the dashboard HTML)
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><title>Tractor Dashboard</title></head><body>";
  html += "<h1>Tractor Sensor Dashboard</h1>";
  html += "<p>Access the dashboard HTML file from your device</p>";
  html += "<p>Current Sensor Data:</p>";
  html += "<ul><li>RPM: " + String(currentData.rpm) + "</li>";
  html += "<li>Temperature: " + String(currentData.temperature, 1) + " C</li>";
  html += "<li>Fuel: " + String(currentData.fuel, 1) + " %</li></ul>";
  html += "</body></html>";
  
  server.send(200, "text/html", html);
}

// Handle sensor data request (JSON API)
void handleSensorData() {
  // Enable CORS for cross-origin requests
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  
  // Build JSON response
  String json = "{";
  json += "\"rpm\":" + String(currentData.rpm) + ",";
  json += "\"temperature\":" + String(currentData.temperature, 1) + ",";
  json += "\"fuel\":" + String(currentData.fuel, 1) + ",";
  json += "\"timestamp\":" + String(currentData.timestamp);
  json += "}";
  
  server.send(200, "application/json", json);
  
  // Debug output
  Serial.println("Sensor data sent: " + json);
}

// Handle 404 errors
void handleNotFound() {
  server.send(404, "text/plain", "404: Not found");
}

#else
// Handle Ethernet client requests (Arduino)
void handleEthernetClient() {
  EthernetClient client = server.available();
  
  if (client) {
    Serial.println("New client");
    boolean currentLineIsBlank = true;
    String request = "";
    
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;
        
        if (c == '\n' && currentLineIsBlank) {
          // Parse request
          if (request.indexOf("GET /sensor-data") >= 0) {
            // Send JSON response
            client.println("HTTP/1.1 200 OK");
            client.println("Content-Type: application/json");
            client.println("Access-Control-Allow-Origin: *");
            client.println("Connection: close");
            client.println();
            
            // JSON data
            client.print("{");
            client.print("\"rpm\":");
            client.print(currentData.rpm);
            client.print(",\"temperature\":");
            client.print(currentData.temperature, 1);
            client.print(",\"fuel\":");
            client.print(currentData.fuel, 1);
            client.print(",\"timestamp\":");
            client.print(currentData.timestamp);
            client.println("}");
          } else {
            // Default response
            client.println("HTTP/1.1 200 OK");
            client.println("Content-Type: text/html");
            client.println("Connection: close");
            client.println();
            client.println("<!DOCTYPE HTML>");
            client.println("<html><h1>Tractor Dashboard</h1></html>");
          }
          break;
        }
        
        if (c == '\n') {
          currentLineIsBlank = true;
        } else if (c != '\r') {
          currentLineIsBlank = false;
        }
      }
    }
    
    delay(1);
    client.stop();
    Serial.println("Client disconnected");
  }
}
#endif

// Alternative: Read RPM from frequency input (pulse counter)
// Uncomment and adjust if your RPM sensor provides pulses
/*
volatile unsigned long pulseCount = 0;
unsigned long lastTime = 0;

void setupRPMCounter() {
  pinMode(RPM_SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(RPM_SENSOR_PIN), countPulse, RISING);
}

void countPulse() {
  pulseCount++;
}

int calculateRPM() {
  unsigned long currentTime = millis();
  unsigned long timeDiff = currentTime - lastTime;
  
  if (timeDiff >= 1000) { // Calculate RPM every second
    // Adjust multiplier based on your sensor (pulses per revolution)
    int rpm = (pulseCount * 60) / (timeDiff / 1000.0);
    pulseCount = 0;
    lastTime = currentTime;
    return rpm;
  }
  return currentData.rpm; // Return last known value
}
*/
