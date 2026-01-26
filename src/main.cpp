#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>
#include <WiFiManager.h>
#include <HTTPClient.h>

#define ENUM_STRING(name) #name

#define ADMIN_BTN 37
#define BLINK_PIN 15

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire);
Adafruit_AHTX0 aht;

static String version = "1.0.2";
static char const *ssid = "MeteoStation";
static char const *pass = "Pass12345";

enum StateWork {
    START,
    CONNECT,
    DISCONNECT,
};

const char* stateNames[] = {
    ENUM_STRING(START),
    ENUM_STRING(CONNECT),
    ENUM_STRING(DISCONNECT)
  };


float _temperature, _humidity;
int statusCode = 0;
unsigned long savedMillis = 0;
StateWork statusWork = START;

WiFiManager wm;

void setup() {
    Serial.begin(115200);
    pinMode(ADMIN_BTN, INPUT_PULLUP);
    pinMode(BLINK_PIN, OUTPUT);

    // display settings
    display.setRotation(0);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

    WiFi.persistent(true);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);

    if (digitalRead(ADMIN_BTN) == LOW) {
        wm.setEnableConfigPortal(true); // switch on portal
        // web portal screen
        display.clearDisplay();
        display.setCursor(0,0);
        display.print(String(ESP.getChipModel()) + "  ver. " + version);
        display.setCursor(0,20);
        display.print("Web Portal Mode...");
        display.setCursor(0,40);
        display.print("SSID: "); display.println(ssid);
        display.print("PASS: "); display.println(pass);
        display.display();

        boolean res = wm.autoConnect(ssid, pass);
        display.clearDisplay();
        display.setCursor(0,0);
        if(!res) {
            display.print("Connect: Error");
        } else {
            display.print("Connect: OK");
        }
    } else {
        wm.setEnableConfigPortal(false); // switch off portal
        WiFi.begin();
    }

    display.display();
    delay(1000);

    // Clear the buffer.
    display.clearDisplay();
    display.display();

    display.setCursor(0,0);
    if (aht.begin()) {
        Serial.println("Found AHT20");
        display.println("AHT20 - OK");
    } else {
        Serial.println("Didn't find AHT20");
        display.println("Didn't find AHT20");
    }

    display.display();
    delay(2000);
    enableLoopWDT();
}

void sendDataToServer() {
    HTTPClient http;
    Serial.println("HTTP client start");
    http.begin("http://zarichna6k5.site/api/housePulse/index.php");
    Serial.println("HTTP started");
    String message = "{ \"t\": " + String(_temperature, 2) + ", \"h\": " + String(_humidity, 2) + ", \"status\": " + statusWork + " }";
    statusCode = http.POST(message);
    Serial.println("HTTP POST request succeeded. Code: " + String(statusCode) + " Message: " + message);
    http.end();
}

void sendData() {
    display.setCursor(0,50);
    if (WiFi.status() == WL_CONNECTED) {
        statusWork = CONNECT;
        display.print(WiFi.localIP());
        sendDataToServer();
        Serial.print("IP: "); Serial.println(WiFi.localIP());
    } else {
        statusWork = DISCONNECT;
        display.print("WiFi reconnect...");
        Serial.println("WiFi reconnect...");
        WiFi.reconnect();
    }
}

void loop() {
    wm.process();

    Serial.print("|");
    digitalWrite(BLINK_PIN, !digitalRead(BLINK_PIN));

    display.clearDisplay();
    sensors_event_t humidity, temp;

    aht.getEvent(&humidity, &temp);// populate temp and humidity objects with fresh data

    _temperature = temp.temperature;
    _humidity = humidity.relative_humidity;

    display.setCursor(0,0);
    display.print("Meteo Station " + version);
    display.setCursor(0,20);
    display.print("Temp: "); display.print(_temperature); display.println(" C");
    display.setCursor(0,30);
    display.print("Hum:  "); display.print(_humidity); display.println(" %");

    if (millis() - savedMillis >= 60000) {
        sendData();
        savedMillis = millis();
    } else {
        display.setCursor(0,45);
        display.print("Send code: " + String(statusCode));
        display.setCursor(0,55);
        display.print("Status: "); display.print(stateNames[statusWork]);
    }

    yield();
    display.display();
    delay(900);
}