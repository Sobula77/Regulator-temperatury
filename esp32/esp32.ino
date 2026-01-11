#include <WiFi.h>
#include <WebServer.h>

// ================== WIFI (STA) ==================
const char* ssid     = "AndroidAPf5ea";
const char* password = "12345678";

// ================== UART to NUCLEO ==================
// Najczęściej na ESP32: RX2=16, TX2=17 (ale zależy od płytki)
static const int UART_RX = 16; // ESP32 RX (do TX Nucleo)  [opcjonalnie]
static const int UART_TX = 17; // ESP32 TX (do RX Nucleo)

// Baudrate musi się zgadzać z Nucleo
static const uint32_t UART_BAUD = 115200;

// ================== Web server ==================
WebServer server(80);

// ================== State ==================
float last_sp = 30.0f;
String last_uart_msg = "(brak)";
float last_temp = NAN;
// Prosty parser float z "35,5" i "35.5"
static bool parseFloatFromString(String s, float &out) {
  s.trim();
  s.replace(",", ".");
  // Arduino String::toFloat() zwraca 0.0 gdy nie umie — ale 0 jest poza zakresem 25..50
  out = s.toFloat();
  return true;
}

// HTML strony (UTF-8)
static String htmlPage() {
  String s;
  s += "<!doctype html><html><head>";
  s += "<meta charset='utf-8'>";  // <-- kluczowe dla polskich znaków
  s += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  s += "<title>Regulator temperatury</title>";
  s += "</head><body style='font-family:Arial;max-width:560px;margin:30px auto;'>";
  s += "<h2>Ustaw temperaturę zadaną</h2>";

  s += "<p>Ostatni setpoint: <b>" + String(last_sp, 2) + " °C</b></p>";
  s += "<form action='/set' method='GET' style='margin-top:10px;'>";
  s += "<input name='sp' type='number' step='0.01' min='25' max='50' value='" + String(last_sp, 2) + "'";
  s += " style='font-size:18px;padding:8px;width:180px;'>";
  s += "<button type='submit' style='font-size:18px;padding:8px 14px;margin-left:8px;'>Wyślij</button>";
  s += "</form>";
  if (!isnan(last_temp)) {
    s += "<p>Aktualna temperatura: <b>" + String(last_temp, 2) + " °C</b></p>";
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

  s += "<p style='color:#666;'>Odśwież stronę, żeby zobaczyć nowsze dane.</p>";
  s += "</body></html>";
  return s;
}

static void handleRoot() {
  // <-- ważne: dodaj charset w odpowiedzi HTTP
  server.send(200, "text/html; charset=utf-8", htmlPage());
}


static void handleSet() {
  if (!server.hasArg("sp")) {
    server.send(400, "text/plain", "Brak parametru sp");
    return;
  }

  float sp = 0.0f;
  parseFloatFromString(server.arg("sp"), sp);

  if (sp < 25.0f || sp > 50.0f) {
    server.send(400, "text/plain", "Setpoint poza zakresem 25..50");
    return;
  }

  last_sp = sp;

  // Wyślij do Nucleo w formacie: SP:xx.xx\n
  char buf[32];
  snprintf(buf, sizeof(buf), "SP:%.2f\n", (double)sp);
  Serial2.print(buf);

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
  server.send(200, "text/plain", s);
}

// Czytanie linii z UART (opcjonalnie) i trzymanie ostatniej wiadomości
static void pollUartLines() {
  static String line = "";

  while (Serial2.available() > 0) {
    char c = (char)Serial2.read();

    if (c == '\n' || c == '\r') {
      if (line.length() > 0) {

        // jeśli przyszło T:xx.xx
        if (line.startsWith("T:")) {
          String v = line.substring(2);
          v.replace(",", ".");
          last_temp = v.toFloat();
        }

        // zapamiętaj ostatnią linię (do statusu)
        last_uart_msg = line;
        line = "";
      }
    } else {
      if (line.length() < 120)
        line += c;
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
  pollUartLines();  // jeśli Nucleo coś wysyła do ESP32
}
