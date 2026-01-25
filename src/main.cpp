#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>
#include <WiFiManager.h>
#include <HTTPClient.h>

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire);
Adafruit_AHTX0 aht;

static String version = "1.0.2";
static char const *ssid = "MeteoStation";
static char const *pass = "Pass12345";

float _temperature, _humidity;
int statusCode = 0;
unsigned long savedMillis = 0;
int statusWork = 1;

void setup() {
    Serial.begin(115200);

    // display settings
    display.setRotation(0);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

    // start screen
    display.clearDisplay();
    display.setCursor(0,0);
    display.print(String(ESP.getChipModel()) + "  ver. " + version);
    display.setCursor(0,20);
    display.print("Web Portal Mode...");
    display.setCursor(0,40);
    display.print("SSID: "); display.println(ssid);
    display.print("PASS: "); display.println(pass);

    display.display();
    Serial.println("Start...");

    WiFiManager wm;
    WiFi.persistent(true);
    wm.setConfigPortalTimeout(2*60); // 2 minutes

    bool res;
    res = wm.autoConnect(ssid, pass);
    if(!res) {
        Serial.println("Failed to connect or hit timeout");
        display.clearDisplay();
        display.setCursor(0,0);
        display.print("Restarting... ");
        display.display();
        delay(3000);
        ESP.restart();
    }
    else {
        //if you get here you have connected to the WiFi
        Serial.println("connected...yeey :)");
        display.setCursor(0, 15);
        display.print("Connect: OK");
    }

    Serial.println("128x64 OLED FeatherWing test");

    Serial.println("OLED begun");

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
    delay(3000);
}

void sendDataToServer() {
    HTTPClient http;
    Serial.println("HTTP client start");
    http.begin("http://zarichna6k5.site/api/housePulse/index.php");
    Serial.println("HTTP started");
    String message = "{ \"t\": " + String(_temperature, 2) + ", \"h\": " + String(_humidity, 2) + ", \"status\": " + String(statusWork) + " }";
    statusCode = http.POST(message);
    Serial.println("HTTP POST request succeeded. Code: " + String(statusCode));
    http.end();
}

void displayConnectStatus() {
    display.setCursor(0,50);
    if (WiFi.status() == WL_CONNECTED) {
        display.print(WiFi.localIP());
    } else {
        display.print("Connection lost");
        WiFi.reconnect();
    }
}

void loop() {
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

    display.setCursor(0,40);
    if (millis() - savedMillis >= 60000) {
        //sendDataToServer();
        savedMillis = millis();
        display.print("Send data. Code: " + String(statusCode));
    }

    displayConnectStatus();

    yield();
    display.display();
    statusWork = 2;
    delay(1000);
}