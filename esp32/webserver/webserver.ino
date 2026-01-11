#include <WiFi.h>
#include <WebServer.h>

// ================== WIFI (STA) ==================
const char* ssid = "AndroidAPf5ea";
const char* password = "12345678";

// ================== UART to NUCLEO ==================
static const int UART_RX = 16;  // ESP32 RX (do TX Nucleo)
static const int UART_TX = 17;  // ESP32 TX (do RX Nucleo)
static const uint32_t UART_BAUD = 115200;

// ================== Web server ==================
WebServer server(80);

// ================== State ==================
float last_sp = 30.0f;
String last_uart_msg = "(brak)";
float last_temp = NAN;
unsigned long last_temp_ms = 0;
float nucleo_sp = NAN;
unsigned long nucleo_sp_ms = 0;

// Prosty parser float z "35,5" i "35.5" + minimalna walidacja
static bool parseFloatFromString(String s, float& out) {
  s.trim();
  s.replace(",", ".");
  if (s.length() == 0) return false;

  // prosta walidacja znaków: cyfry, ., +, -
  for (size_t i = 0; i < (size_t)s.length(); i++) {
    char c = s[i];
    bool ok = (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '+';
    if (!ok) return false;
  }

  out = s.toFloat(); // Arduino: jak nie umie, da 0.0
  return true;
}

// HTML strony (UTF-8)
static String htmlPage() {
  String s;
  s += "<!doctype html><html><head>";
  s += "<meta charset='utf-8'>";
  s += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  s += "<meta http-equiv='refresh' content='2'>";  // auto-odświeżanie co 2 s
  s += "<title>Regulator temperatury</title>";
  s += "</head><body style='font-family:Arial;max-width:560px;margin:30px auto;'>";
  s += "<h2>Ustaw temperaturę zadaną</h2>";

  s += "<p>Ostatni setpoint: <b>" + String(last_sp, 2) + " °C</b></p>";
  s += "<form action='/set' method='GET' style='margin-top:10px;'>";
  s += "<input name='sp' type='number' step='0.01' min='25' max='50' value='" + String(last_sp, 2) + "'";
  s += " style='font-size:18px;padding:8px;width:180px;'>";
  s += "<button type='submit' style='font-size:18px;padding:8px 14px;margin-left:8px;'>Wyślij</button>";
  s += "</form>";
  if (!isnan(nucleo_sp)) {
  unsigned long age = (millis() - nucleo_sp_ms) / 1000UL;
  s += "<p>Setpoint na Nucleo: <b>" + String(nucleo_sp, 2) + " °C</b>";
  s += " <span style='color:#666;'>(" + String(age) + " s temu)</span></p>";
} else {
  s += "<p>Setpoint na Nucleo: <i>brak danych</i></p>";
}

  if (!isnan(last_temp)) {
    unsigned long age = (millis() - last_temp_ms) / 1000UL;
    s += "<p>Aktualna temperatura: <b>" + String(last_temp, 2) + " °C</b>";
    s += " <span style='color:#666;'>(" + String(age) + " s temu)</span></p>";
  } else {
    s += "<p>Aktualna temperatura: <i>brak danych</i></p>";
  }

  s += "<p style='color:#666;margin-top:16px;'>Zakres: 25–50 °C</p>";
  s += "<hr style='margin:18px 0;'>";

  s += "<h3>Status UART</h3>";
  s += "<p>Ostatnia wiadomość z Nucleo:</p>";
  s += "<pre style='background:#f4f4f4;padding:12px;border-radius:8px;white-space:pre-wrap;'>";
  s += last_uart_msg;
  s += "</pre>";

  s += "<p style='color:#666;'>Strona odświeża się automatycznie co 2 sekundy.</p>";
  s += "</body></html>";
  return s;
}

static void handleRoot() {
  server.send(200, "text/html; charset=utf-8", htmlPage());
}

// ======= wysyłanie SP do Nucleo (protokół linii) =======
static void sendSetpointToNucleo(float sp) {
  char buf[32];
  // Format: SP:xx.xx\n
  snprintf(buf, sizeof(buf), "SP:%.2f\n", (double)sp);
  Serial.println(buf); 
  Serial2.print(buf);
}

static void handleSet() {
  if (!server.hasArg("sp")) {
    server.send(400, "text/plain; charset=utf-8", "Brak parametru sp");
    return;
  }

  float sp = 0.0f;
  if (!parseFloatFromString(server.arg("sp"), sp)) {
    server.send(400, "text/plain; charset=utf-8", "Niepoprawny format liczby");
    return;
  }

  if (sp < 25.0f || sp > 50.0f) {
    server.send(400, "text/plain; charset=utf-8", "Setpoint poza zakresem 25..50");
    return;
  }

  last_sp = sp;

  // wyślij do Nucleo
  sendSetpointToNucleo(sp);

  // redirect na stronę główną
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "");
}

// Debug: prosta strona tekstowa z IP i parametrami
static void handleInfo() {
  String s;
  s += "ESP32 OK\n";
  s += "IP: " + WiFi.localIP().toString() + "\n";
  s += "Last SP: " + String(last_sp, 2) + "\n";
  s += "Last UART: " + last_uart_msg + "\n";
  server.send(200, "text/plain; charset=utf-8", s);
}

// ======= odbiór linii z Nucleo =======
// Obsługujemy tylko \n jako koniec linii (żeby nie dublować przy \r\n).
static void pollUartLines() {
  static String line = "";

  while (Serial2.available() > 0) {
    char c = (char)Serial2.read();

    if (c == '\n') {
      line.trim();

      if (line.length() > 0) {

        // 1) Temperatura z Nucleo: "T:xx.xx"
        if (line.startsWith("T:")) {
          String v = line.substring(2);
          v.replace(",", ".");
          last_temp = v.toFloat();
          last_temp_ms = millis();
        }
        // 2) Setpoint z Nucleo (stan): "SP:xx.xx"
        else if (line.startsWith("SP:")) {
          String v = line.substring(3);
          v.replace(",", ".");
          nucleo_sp = v.toFloat();
          nucleo_sp_ms = millis();
        }

        // zapamiętaj ostatnią linię (do statusu)
        last_uart_msg = line;
      }

      line = "";
    }
    else if (c != '\r') {
      if (line.length() < 120) line += c;
      else line = ""; // overflow protection
    }
  }
}


static void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect(true, true);
  delay(300);

  Serial.print("Connecting to: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  const unsigned long t0 = millis();
  const unsigned long TIMEOUT_MS = 20000;

  while (WiFi.status() != WL_CONNECTED && millis() - t0 < TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
    Serial.print(" status=");
    Serial.println((int)WiFi.status());
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi FAILED.");
    Serial.print("Final status=");
    Serial.println((int)WiFi.status());
    Serial.println("Tip: upewnij sie, ze to 2.4GHz i poprawne haslo.");
    return;
  }

  Serial.println("WiFi connected.");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  delay(300);

  // UART do Nucleo
  Serial2.begin(UART_BAUD, SERIAL_8N1, UART_RX, UART_TX);

  connectWiFi();

  // Endpointy WWW
  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/info", handleInfo);
  server.begin();

  Serial.println("HTTP server started.");
}

void loop() {
  server.handleClient();
  pollUartLines();  // odbiór z Nucleo (temperatura/status)
}
