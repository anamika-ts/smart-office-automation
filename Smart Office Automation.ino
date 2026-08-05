#include <WiFi.h>
#include <DHT.h>
#include <ESP32Servo.h>

const char* ssid = "Evolve_4G";
const char* password = "Evolve@7272";

WiFiServer server(80);

// Pin Definitions
#define DHTPIN 4
#define DHTTYPE DHT11
#define TRIG_PIN 5
#define ECHO_PIN 18
#define SERVO_PIN 19

DHT dht(DHTPIN, DHTTYPE);
Servo fanServo;

bool lightStatus = true;
bool fanStatus = false;

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  fanServo.attach(SERVO_PIN);
  fanServo.write(0);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

long readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH);
  return duration * 0.034 / 2;
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    String request = client.readStringUntil('\r');
    client.flush();

    // Route actions
    if (request.indexOf("/LIGHT=ON") != -1) lightStatus = true;
    if (request.indexOf("/LIGHT=OFF") != -1) lightStatus = false;
    if (request.indexOf("/FAN=ON") != -1) { fanStatus = true; fanServo.write(90); }
    if (request.indexOf("/FAN=OFF") != -1) { fanStatus = false; fanServo.write(0); }

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    long dist = readDistance();
    bool occupied = (dist > 0 && dist < 50);

    // Build Web Interface
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html; charset=UTF-8");
    client.println("Connection: close");
    client.println();

    client.println("<!DOCTYPE html><html><head><meta charset='UTF-8'>");
    client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
    client.println("<meta http-equiv='refresh' content='2'>");
    client.println("<title>Smart Office</title>");
    client.println("<style>");
    client.println("body { background:#131722; color:#fff; font-family:Arial, sans-serif; text-align:center; margin:0; padding:20px; }");
    client.println("h1 { margin-bottom:5px; font-size:28px; }");
    client.println("p { color:#9ea0a8; font-size:14px; margin-top:0; }");
    client.println(".grid { display:grid; grid-template-columns: repeat(auto-fit, minmax(220px, 1fr)); gap:15px; max-width:850px; margin:25px auto; }");
    client.println(".card { background:#22293d; padding:20px; border-radius:12px; box-shadow:0 4px 10px rgba(0,0,0,0.3); text-align:left; }");
    client.println(".title { font-size:14px; color:#8d93a5; font-weight:bold; }");
    client.println(".val { font-size:32px; font-weight:bold; margin-top:10px; }");
    client.println(".status-on { color:#10b981; } .status-off { color:#ef4444; }");
    client.println(".btn { padding:8px 16px; border:none; border-radius:6px; font-weight:bold; cursor:pointer; text-decoration:none; display:inline-block; margin-top:10px; margin-right:5px; }");
    client.println(".btn-on { background:#10b981; color:#fff; } .btn-off { background:#ef4444; color:#fff; }");
    client.println("</style></head><body>");

    client.println("<h1>🏢 Smart Office Automation</h1>");
    client.println("<p>Industrial IoT Monitoring Dashboard</p>");

    client.println("<div class='grid'>");
    
    // Cards
    client.printf("<div class='card'><div class='title'>🌡️ Temperature</div><div class='val'>%.1f °C</div></div>", temp);
    client.printf("<div class='card'><div class='title'>💧 Humidity</div><div class='val'>%.1f %%</div></div>", hum);
    client.printf("<div class='card'><div class='title'>📏 Distance</div><div class='val'>%ld.0 cm</div></div>", dist);
    
    client.printf("<div class='card'><div class='title'>👤 Occupancy</div><div class='val %s'>%s</div></div>", occupied ? "status-on" : "status-off", occupied ? "🟢 PERSON DETECTED" : "VACANT");
    
    client.printf("<div class='card'><div class='title'>💡 Light Status</div><div class='val %s'>%s</div><a href='/LIGHT=ON' class='btn btn-on'>ON</a><a href='/LIGHT=OFF' class='btn btn-off'>OFF</a></div>", lightStatus ? "status-on" : "status-off", lightStatus ? "ON" : "OFF");
    
    client.printf("<div class='card'><div class='title'>🌀 Fan Status</div><div class='val %s'>%s</div><a href='/FAN=ON' class='btn btn-on'>ON</a><a href='/FAN=OFF' class='btn btn-off'>OFF</a></div>", fanStatus ? "status-on" : "status-off", fanStatus ? "ON" : "OFF");

    client.println("</div>");
    client.println("<hr style='border:0.5px solid #2a3147; max-width:850px;'>");
    client.println("<p>WiFi Connected ✅ | ESP32 Smart Office Automation | Auto Refresh : 2 Seconds</p>");
    client.println("</body></html>");

    client.stop();
  }
}
