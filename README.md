# Tractor Motometer Dashboard

A web-based virtual dashboard for monitoring tractor sensors, designed to replace a broken physical dashboard. The system uses an Arduino to read sensors and serves the dashboard interface via HTTP.

## 🎯 Features

- **Real-time Gauge Animations**: Smooth, animated needle movements for RPM, temperature, and fuel gauges
- **AJAX-based Updates**: Individual gauge updates without page reloads
- **Responsive Design**: Works on laptops, tablets, and phones
- **Rugged Design Philosophy**: If your display device breaks, just connect another device to the Arduino's HTTP server
- **Debug Controls**: Built-in sliders for testing without Arduino connection

## 📁 Project Structure

```
Motometer_Dash/
├── motometer_dash.html      # Main dashboard interface
├── Motometer_Color.svg      # SVG gauge graphics
├── arduino_example.ino      # Arduino web server sketch
└── README.md               # This file
```

## 🚀 Quick Start

### 1. Setup Arduino

1. Open `arduino_example.ino` in Arduino IDE
2. Install required libraries:
   - For ESP32: `WiFi.h`, `WebServer.h` (built-in)
   - For Arduino Ethernet: `Ethernet.h`, `SPI.h` (built-in)
3. Adjust configuration:

   ```cpp
   const char* ssid = "YOUR_WIFI_SSID";
   const char* password = "YOUR_WIFI_PASSWORD";

   // Adjust pin numbers for your sensors
   const int RPM_SENSOR_PIN = A0;
   const int TEMP_SENSOR_PIN = A1;
   const int FUEL_SENSOR_PIN = A2;
   ```

4. Upload to your Arduino/ESP32
5. Note the IP address displayed in Serial Monitor

### 2. Setup Dashboard

1. Edit `motometer_dash.html` and update the Arduino IP address:

   ```javascript
   const response = await fetch('http://YOUR_ARDUINO_IP/sensor-data', {
   ```

   Replace `YOUR_ARDUINO_IP` with your Arduino's IP address

2. Run `start_local_server.bat` (recommended) and open `http://localhost:8000/motometer_dash.html`

   Note: Opening the HTML directly from disk (`file://...`) can cause some browsers to block script access to the embedded SVG, which prevents the needles from being found/animated.

3. The dashboard should connect and display sensor data

### 3. Testing Without Arduino

The dashboard includes test controls:

- Use the sliders on the right side to manually control gauges
- Click "Test Animation" to run an automated test sequence

## 🔧 Configuration

### Gauge Ranges

Edit these values in `motometer_dash.html` to match your tractor's specifications:

```javascript
rpm: {
    min: 0,
    max: 3000,      // Maximum RPM
    minAngle: -135, // Leftmost needle position
    maxAngle: 135,  // Rightmost needle position
},
temperature: {
    min: 40,        // Minimum temperature (°C)
    max: 120,       // Maximum temperature (°C)
    minAngle: -135,
    maxAngle: 135,
},
fuel: {
    min: 0,
    max: 100,       // Fuel percentage
    minAngle: -135,
    maxAngle: 135,
}
```

### Update Frequency

Adjust polling interval in `startArduinoPolling()`:

```javascript
startArduinoPolling(100); // 100ms = 10 updates per second
```

### Animation Smoothness

Adjust the smoothing factor:

```javascript
this.animationSpeed = 0.1; // 0.1 = smooth, 1.0 = instant
```

## 🔍 Troubleshooting

### SVG Rotation Issues

**Problem**: Needles rotating around wrong point

**Solution**: The code now properly handles SVG rotation origins. Each needle has its center point defined:

```javascript
centerX: 148.37184,  // Pivot point X coordinate
centerY: 105.06209   // Pivot point Y coordinate
```

These are extracted from your SVG's `transform="rotate(angle, centerX, centerY)"` attributes.

### Connection Issues

**Problem**: Dashboard shows "Disconnected"

**Checks**:

1. Verify Arduino is powered and running
2. Check IP address is correct in the code
3. Ensure both devices are on the same network
4. Check Arduino serial monitor for error messages
5. Test Arduino endpoint directly: `http://YOUR_ARDUINO_IP/sensor-data`

**CORS Issues**: The Arduino sketch includes CORS headers. If you still have issues:

```cpp
server.sendHeader("Access-Control-Allow-Origin", "*");
```

### Sensor Reading Issues

**Problem**: Readings are noisy or incorrect

**Solutions**:

1. Adjust the filter size:

   ```cpp
   const int FILTER_SIZE = 10; // Increase for more smoothing
   ```

2. Calibrate sensor values:

   ```cpp
   const float RPM_CALIBRATION = 3000.0 / 1023.0;
   ```

3. For frequency-based RPM sensors, use the pulse counter code (commented in Arduino sketch)

## 📊 Sensor Connections

### Typical Tractor Sensor Types

**RPM Sensor**:

- **Type**: Hall effect or inductive pickup
- **Connection**: Sensor → Arduino analog/digital pin
- **Notes**: May need pull-up resistor or signal conditioning

**Temperature Sensor**:

- **Type**: Usually thermistor or thermocouple
- **Connection**: Sensor → Arduino analog pin with voltage divider
- **Notes**: May need calibration curve

**Fuel Sensor**:

- **Type**: Variable resistor (float-based)
- **Connection**: Sensor → Arduino analog pin with voltage divider
- **Notes**: Resistance varies with fuel level

### Wiring Example (ESP32)

```
Sensor          ESP32
─────────────────────────
RPM Signal   →  GPIO 34 (A0)
Temp Signal  →  GPIO 35 (A1)
Fuel Signal  →  GPIO 32 (A2)
Ground       →  GND
Power        →  3.3V or 5V (check sensor specs)
```

## 🎨 Customizing SVG Gauges

### Adding Warning Lights

To add warning lights to your SVG:

1. Open `Motometer_Color.svg` in Inkscape
2. Create shapes/icons for warning lights
3. Give them unique IDs (e.g., `oil_warning`, `battery_warning`)
4. In the HTML, add control code:

```javascript
// Get warning light element
const oilWarning = this.svgDoc.getElementById("oil_warning");

// Set visibility
oilWarning.style.display = "block"; // Show
oilWarning.style.display = "none"; // Hide

// Or change opacity for glow effect
oilWarning.style.opacity = "1.0"; // On
oilWarning.style.opacity = "0.3"; // Dim
```

### Finding Needle Center Points

If you add new gauges:

1. Open SVG in text editor
2. Find the needle's `<g>` element
3. Look for `transform="rotate(angle, X, Y)"`
4. Use X, Y values as `centerX`, `centerY` in the config

## 📱 Mobile Access

The dashboard is responsive and works on mobile devices:

1. Ensure your device is on the same network as Arduino
2. Open browser and navigate to: `file:///path/to/motometer_dash.html`
3. Or host the HTML file on the Arduino itself for direct access

## 🛠️ Advanced Features

### Local Storage for Calibration

Save calibration values:

```javascript
localStorage.setItem("rpm_max", "3000");
const rpmMax = localStorage.getItem("rpm_max") || 3000;
```

### Data Logging

Add to Arduino sketch:

```cpp
// Log to SD card
File dataFile = SD.open("log.txt", FILE_WRITE);
dataFile.println(currentData.rpm);
dataFile.close();
```

### Multiple Warning Indicators

Extend the Arduino sketch:

```cpp
struct SensorData {
  int rpm;
  float temperature;
  float fuel;
  bool oilPressureLow;
  bool batteryCharging;
  bool checkEngine;
};
```

## 🤝 Contributing

Feel free to modify and improve this project for your specific tractor model!

## 📝 Notes

- The original dashboard hasn't worked for 10-15 years
- Replacement parts are no longer available
- This solution is designed to survive rough riding conditions
- If display device breaks, just connect a new one - no reconfiguration needed

## ⚠️ Safety

- Test thoroughly before relying on this dashboard
- Keep factory warning systems operational if possible
- Consider this a secondary monitoring system
- Ensure proper electrical isolation for automotive use

## 📜 License

This project is open source and free to use for personal projects.
