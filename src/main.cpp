#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>
#include <WiFiManager.h>
#include <HTTPClient.h>

#define ENUM_STRING(name) #name

#define ADMIN_BTN 37
#define BLINK_PIN 15

#define DEBUG_MODE

#ifdef DEBUG_MODE
    #define debug(...) Serial.print(__VA_ARGS__)
    #define debug_ln(...) Serial.println(__VA_ARGS__)
#else
    #define debug(...)
    #define debug_ln(...)
#endif

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire);
Adafruit_AHTX0 aht;

const char *version = "1.0.2";
const char *ssid = "MeteoStation";
const char *pass = "Pass12345";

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
        display.print(F("Web Portal Mode..."));
        display.setCursor(0,40);
        display.print(F("SSID: ")); display.println(ssid);
        display.print(F("PASS: ")); display.println(pass);
        display.display();

        boolean res = wm.autoConnect(ssid, pass);
        display.clearDisplay();
        display.setCursor(0,0);
        if(!res) {
            display.print(F("Connect: Error"));
        } else {
            display.print(F("Connect: OK"));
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
        debug_ln("Found AHT20");
        display.println(F("AHT20 - OK"));
    } else {
        debug_ln("Didn't find AHT20");
        display.println(F("Didn't find AHT20"));
    }

    display.display();
    delay(2000);
    enableLoopWDT();
}

void sendDataToServer() {
    HTTPClient http;
    debug_ln("HTTP client start");
    http.begin(F("http://zarichna6k5.site/api/housePulse/index.php"));
    debug_ln("HTTP started");
    String message = "{ \"t\": " + String(_temperature, 2) + ", \"h\": " + String(_humidity, 2) + ", \"status\": " + statusWork + " }";
    statusCode = http.POST(message);
    debug_ln("HTTP POST request succeeded. Code: " + String(statusCode) + " Message: " + message);
    http.end();
}

void sendData() {
    display.setCursor(0,50);
    if (WiFi.status() == WL_CONNECTED) {
        statusWork = CONNECT;
        display.print(WiFi.localIP());
        sendDataToServer();
        debug("IP: "); debug_ln(WiFi.localIP());
    } else {
        statusWork = DISCONNECT;
        display.print(F("WiFi reconnect..."));
        debug_ln("WiFi reconnect...");
        WiFi.reconnect();
    }
}

void loop() {
    wm.process();

    debug("|");
    digitalWrite(BLINK_PIN, !digitalRead(BLINK_PIN));

    display.clearDisplay();
    sensors_event_t humidity, temp;

    aht.getEvent(&humidity, &temp);// populate temp and humidity objects with fresh data

    _temperature = temp.temperature;
    _humidity = humidity.relative_humidity;

    display.setCursor(0,0);
    display.printf("Meteo Station %s", version);
    display.setCursor(0,20);
    display.printf("Temp: %f C", _temperature);
    display.setCursor(0,30);
    display.printf("Hum: %f %%", _humidity);

    if (millis() - savedMillis >= 60000) {
        sendData();
        savedMillis = millis();
    } else {
        display.setCursor(0,45);
        display.printf("Send code: %i", statusCode);
        display.setCursor(0,55);
        display.printf("Status: %s", stateNames[statusWork]);
    }

    yield();
    display.display();
    delay(900);
}