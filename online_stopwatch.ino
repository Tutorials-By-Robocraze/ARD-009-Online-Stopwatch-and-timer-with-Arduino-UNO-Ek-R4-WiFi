// FINAL VERSION - Web-Based Stopwatch & Timer with Buzzer
// Includes all fixes: compilation, buttons, timer display, and correct IST Time.

#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <NTPClient.h>

// --- WIFI AND NTP CONFIGURATION ---
char ssid[] = "Indushree’s iPhone";       // Your WiFi network name
char pass[] = "tiflabs@123";   // Your WiFi network password
int status = WL_IDLE_STATUS;

WiFiServer server(80); // Web server will be on port 80

// --- NTP (Network Time Protocol) Client Setup ---
WiFiUDP ntpUDP;
// Time offset for IST (UTC+5:30) in seconds (5.5 hours * 3600 seconds/hour)
const long utcOffsetInSeconds = 19800; 
NTPClient ntpClient(ntpUDP, "pool.ntp.org", utcOffsetInSeconds);


// --- HARDWARE PIN CONFIGURATION ---
const int BUZZER_PIN = 8;

// --- GLOBAL VARIABLES for Timer and Stopwatch ---
// Timer variables
unsigned long timerDuration = 0;      // How long the timer should run in milliseconds
unsigned long timerStartTime = 0;     // When the timer started
bool isTimerActive = false;           // Is the timer currently running?

// Stopwatch variables
unsigned long stopwatchStartTime = 0; // When the stopwatch started
unsigned long stopwatchElapsedTime = 0; // Current elapsed time
bool isStopwatchRunning = false;    // Is the stopwatch currently running?

void setup() {
  // Start Serial for debugging
  Serial.begin(115200);
  while (!Serial); // Wait for serial port to connect

  // Setup the buzzer pin
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW); // Ensure buzzer is off

  // --- Connect to WiFi ---
  Serial.print("Connecting to ");
  Serial.println(ssid);
  status = WiFi.begin(ssid, pass);
  while (status != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    status = WiFi.begin(ssid, pass);
  }
  Serial.println("\nWiFi connected!");

  // --- Print IP Address and Start Server ---
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);
  server.begin();
  Serial.println("Web server started. Open the IP address in your browser.");

  // --- Start NTP Client ---
  ntpClient.begin();
}

void loop() {
  // Update the NTP client to fetch the time
  ntpClient.update();
  
  // --- Check Timer ---
  if (isTimerActive && (millis() - timerStartTime >= timerDuration)) {
    isTimerActive = false; // Stop the timer
    soundBuzzer();         // Sound the alarm!
    Serial.println("Timer finished!");
  }

  // --- Update Stopwatch ---
  if (isStopwatchRunning) {
    stopwatchElapsedTime = millis() - stopwatchStartTime;
  }

  // --- Listen for Web Clients ---
  WiFiClient client = server.available();
  if (client) {
    String currentLine = "";
    // Wait for the client to send data, but don't wait forever
    unsigned long timeout = millis();
    while (client.connected() && millis() - timeout < 100) {
      if (client.available()) {
        char c = client.read();
        if (c == '\n') { // If we've got a new line, we have the request header
          break; // Exit the loop since we only need the first line
        } else if (c != '\r') {
          currentLine += c; // Add character to the current line
        }
        timeout = millis(); // Reset timeout
      }
    }

    // --- NEW, MORE RELIABLE PARSING LOGIC ---
    if (currentLine.indexOf("GET /set-timer") >= 0) {
      // Example URL: /set-timer?seconds=10
      int secondsIndex = currentLine.indexOf("?seconds=") + 9;
      int httpIndex = currentLine.indexOf(" HTTP/");
      String secondsStr = currentLine.substring(secondsIndex, httpIndex);
      int seconds = secondsStr.toInt();
      if (seconds > 0) {
        timerDuration = seconds * 1000L; // Convert to milliseconds
        timerStartTime = millis();
        isTimerActive = true;
        Serial.print("Timer set for ");
        Serial.print(seconds);
        Serial.println(" seconds.");
      }
    } else if (currentLine.indexOf("GET /stopwatch-start") >= 0) {
      if (!isStopwatchRunning) {
        stopwatchStartTime = millis() - stopwatchElapsedTime; // Resume from where it was
        isStopwatchRunning = true;
        Serial.println("Stopwatch started.");
      }
    } else if (currentLine.indexOf("GET /stopwatch-stop") >= 0) {
      isStopwatchRunning = false;
      Serial.println("Stopwatch stopped.");
    } else if (currentLine.indexOf("GET /stopwatch-reset") >= 0) {
      isStopwatchRunning = false;
      stopwatchElapsedTime = 0;
      Serial.println("Stopwatch reset.");
    }

    // After parsing, always serve the webpage
    handleClientRequest(client);

    // Close the connection
    client.stop();
  }
}

// --- Function to sound the buzzer ---
void soundBuzzer() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(1000); // Buzzer on for 1 second
  digitalWrite(BUZZER_PIN, LOW);
}

// --- Function to handle client requests and serve the webpage ---
void handleClientRequest(WiFiClient client) {
  // Send HTTP headers
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html");
  client.println("Connection: close");
  client.println();

  // --- HTML & JavaScript for the Webpage ---
  client.println("<!DOCTYPE html><html><head><title>Arduino Web Timer</title>");
  client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  client.println("<style>");
  client.println("body { font-family: Arial, sans-serif; background-color: #2c3e50; color: #ecf0f1; text-align: center; margin-top: 50px; }");
  client.println("h1, h2 { color: #1abc9c; }");
  client.println(".container { max-width: 500px; margin: auto; background: #34495e; padding: 20px; border-radius: 10px; box-shadow: 0 0 10px rgba(0,0,0,0.5); }");
  client.println("button, input { padding: 15px; margin: 5px; border-radius: 5px; border: none; font-size: 1em; cursor: pointer; }");
  client.println("button { background-color: #1abc9c; color: white; } button:hover { background-color: #16a085; }");
  client.println(".stop { background-color: #e74c3c; } .stop:hover { background-color: #c0392b; }");
  client.println(".reset { background-color: #f1c40f; } .reset:hover { background-color: #f39c12; }");
  client.println("#timerDisplay, #stopwatchDisplay { font-size: 2.5em; margin: 20px; color: #ffffff; font-family: 'Courier New', monospace; }");
  client.println("</style></head><body>");

  // --- Webpage Content ---
  client.println("<div class='container'>");
  client.println("<h1>Arduino Web Controller</h1>");
  client.println("<h2>NTP Time: <span id='ntpTime'>" + ntpClient.getFormattedTime() + "</span></h2>");
  
  // Stopwatch Section
  client.println("<hr><h2>Stopwatch</h2>");
  client.println("<div id='stopwatchDisplay'>00:00:00.0</div>");
  client.println("<button onclick=\"sendCmd('/stopwatch-start')\">Start</button>");
  client.println("<button class='stop' onclick=\"sendCmd('/stopwatch-stop')\">Stop</button>");
  client.println("<button class='reset' onclick=\"sendCmd('/stopwatch-reset')\">Reset</button>");
  
  // Timer Section
  client.println("<hr><h2>Timer</h2>");
  client.println("<div id='timerDisplay'>00:00</div>");
  client.println("<input type='number' id='timerInput' placeholder='Seconds' min='1' value='10'>");
  client.println("<button onclick='setTimer()'>Set Timer</button>");

  client.println("</div>");

  // --- JavaScript Logic ---
  client.println("<script>");
  // We add location.reload() to refresh the page after a command is sent.
  // The setTimeout provides a small delay to ensure the server processes the request.
  client.println("function sendCmd(cmd) { fetch(cmd).then(() => { setTimeout(() => location.reload(), 150); }); }");
  client.println("function setTimer() { var secs = document.getElementById('timerInput').value; sendCmd('/set-timer?seconds=' + secs); }");

  // This part passes Arduino variables to JavaScript to sync the display.
  client.print("let stopwatchTime = ");
  client.print(stopwatchElapsedTime);
  client.println(";");

  client.print("let stopwatchRunning = ");
  client.print(isStopwatchRunning ? "true" : "false");
  client.println(";");
  
  // Calculate the remaining time accurately on the Arduino.
  long remainingMillis = 0;
  if (isTimerActive) {
    remainingMillis = (timerStartTime + timerDuration) - millis();
    if (remainingMillis < 0) remainingMillis = 0;
  }
  client.print("let timerRemainingMillis = ");
  client.print(remainingMillis);
  client.println(";");

  client.println("setInterval(function() {");
  client.println("if (stopwatchRunning) { stopwatchTime += 100; }");
  client.println("let sw_ms = stopwatchTime % 1000;");
  client.println("let sw_s = Math.floor(stopwatchTime / 1000) % 60;");
  client.println("let sw_m = Math.floor(stopwatchTime / 60000);");
  client.println("document.getElementById('stopwatchDisplay').innerText = sw_m.toString().padStart(2,'0') + ':' + sw_s.toString().padStart(2,'0') + ':' + Math.floor(sw_ms/100).toString();");

  // New JavaScript logic to handle the timer countdown smoothly.
  client.println("if (timerRemainingMillis > 0) {");
  client.println("timerRemainingMillis -= 100;"); // Decrement by the interval time
  client.println("if (timerRemainingMillis < 0) timerRemainingMillis = 0;");
  client.println("let t_s = Math.ceil(timerRemainingMillis / 1000) % 60;");
  client.println("let t_m = Math.floor(timerRemainingMillis / 60000);");
  client.println("document.getElementById('timerDisplay').innerText = t_m.toString().padStart(2,'0') + ':' + t_s.toString().padStart(2,'0');");
  client.println("}");
  client.println("}, 100);");
  client.println("</script>");

  client.println("</body></html>");
  client.println(); // The HTTP response ends with a blank line
}