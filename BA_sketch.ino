#include <SPI.h>
#include <WiFiNINA.h> // Correct library for Nano 33 IoT

// === WiFi Configuration ===
const char* ssid = "Gansca";          
const char* password = "Password";  

// DRV8833 Channel B inputs (controlling OUT3/OUT4)
const int BIN1 = A0;
const int BIN2 = A1;

// Web Server
WiFiServer server(80);
uint8_t currentSpeed = 0;

void setup() {
  Serial.begin(115200);
  
  // Wait for Serial Monitor to open (Native USB requirement)
  while (!Serial) {
    ; 
  }

  Serial.println("System starting...");

  // Initialize motor pins
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  analogWrite(BIN1, 0);
  digitalWrite(BIN2, LOW);

  // Check for the WiFi module
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    while (true);
  }

  // Connect to WiFi
  Serial.print("Connecting to SSID: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);

  // Attempt to connect
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(1000);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    server.begin();
    Serial.println("Server started on port 80");
  } else {
    Serial.println("\nFailed to connect. Check your SSID/Password.");
  }
}

void loop() {
  WiFiClient client = server.available();

  if (client) {
    Serial.println("New Client Connected");
    String currentLine = "";
    String request = "";

    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;

        if (c == '\n') {
          if (currentLine.length() == 0) {
            break; // End of HTTP request
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }

    // Handle API: Get Speed
    if (request.indexOf("GET /api/speed") >= 0) {
      sendJsonResponse(client, currentSpeed);
    }
    // Handle API: Set Speed
    else if (request.indexOf("GET /api/set/") >= 0) {
      int startIdx = request.indexOf("/api/set/") + 9;
      int endIdx = request.indexOf(" ", startIdx);
      String speedStr = request.substring(startIdx, endIdx);
      int newSpeed = speedStr.toInt();

      if (newSpeed >= 0 && newSpeed <= 255) {
        currentSpeed = newSpeed;
        analogWrite(BIN1, currentSpeed);
        digitalWrite(BIN2, LOW);
        Serial.print("Fan speed set to: ");
        Serial.println(currentSpeed);
      }
      sendJsonResponse(client, currentSpeed);
    }
    // Serve HTML
    else {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: text/html");
      client.println("Connection: close");
      client.println();
      client.println(getHTML());
    }

    delay(1);
    client.stop();
    Serial.println("Client Disconnected");
  }
}

void sendJsonResponse(WiFiClient& client, int speed) {
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: application/json");
  client.println("Access-Control-Allow-Origin: *");
  client.println("Connection: close");
  client.println();
  client.print("{\"speed\":");
  client.print(speed);
  client.println("}");
}

String getHTML() {
  // Keeping your original HTML structure as it was well-designed
  return R"HTML(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Fan Controller</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body {
      font-family: sans-serif;
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 20px;
    }
    .container {
      background: white;
      border-radius: 20px;
      padding: 40px;
      box-shadow: 0 20px 60px rgba(0,0,0,0.3);
      max-width: 400px;
      width: 100%;
    }
    h1 { text-align: center; color: #333; margin-bottom: 30px; }
    .speed-display { text-align: center; margin-bottom: 30px; }
    .speed-value { font-size: 48px; font-weight: bold; color: #667eea; }
    .slider-container { margin-bottom: 30px; }
    input[type="range"] { width: 100%; height: 8px; cursor: pointer; }
    .presets { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    button { padding: 12px; border: none; border-radius: 10px; cursor: pointer; background: #f0f0f0; font-weight: bold; }
    button.off { grid-column: 1 / 3; background: #ffeded; }
    .status { text-align: center; color: #4caf50; font-size: 12px; margin-top: 20px; }
  </style>
</head>
<body>
  <div class="container">
    <h1>🌀 Fan Control</h1>
    <div class="speed-display">
      <div class="speed-value" id="speedValue">0</div>
      <div>Speed (%)</div>
    </div>
    <div class="slider-container">
      <input type="range" id="speedSlider" min="0" max="255" value="0">
    </div>
    <div class="presets">
      <button class="off" onclick="setSpeed(0)">OFF</button>
      <button onclick="setSpeed(64)">Low</button>
      <button onclick="setSpeed(128)">Mid</button>
      <button onclick="setSpeed(192)">High</button>
      <button onclick="setSpeed(255)">Max</button>
    </div>
    <div class="status">✓ Connected to Nano 33 IoT</div>
  </div>
  <script>
    const slider = document.getElementById('speedSlider');
    const speedValue = document.getElementById('speedValue');

    slider.addEventListener('change', (e) => setSpeed(e.target.value));

    function setSpeed(speed) {
      slider.value = speed;
      speedValue.textContent = Math.round((speed / 255) * 100);
      fetch(`/api/set/${speed}`).catch(e => console.error(e));
    }

    setInterval(() => {
      fetch('/api/speed')
        .then(r => r.json())
        .then(data => {
          slider.value = data.speed;
          speedValue.textContent = Math.round((data.speed / 255) * 100);
        });
    }, 3000);
  </script>
</body>
</html>
)HTML";
}