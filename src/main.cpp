#include "secret.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>
//#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#define ENUM_STRING(name) #name

#define ADMIN_BTN 37
#define BLINK_PIN 15

//#define DEBUG_MODE

#ifdef DEBUG_MODE
    #define debug(...) Serial.print(__VA_ARGS__)
    #define debug_ln(...) Serial.println(__VA_ARGS__)
#else
    #define debug(...)
    #define debug_ln(...)
#endif

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire);
Adafruit_AHTX0 aht;

constexpr char version[] = "1.1.0";
const char topic[] = "flat/meteo";

float _temperature, _humidity;
bool published = false;
unsigned long savedMillis = 0;

WiFiClientSecure secClient = WiFiClientSecure();
PubSubClient client(secClient);

//WiFiManager wm;

/*void connectToWiFi() {
    debug_ln("Connecting to WiFi");
    if (digitalRead(ADMIN_BTN) == LOW) {
        debug_ln("Switch on portal");
        wm.setEnableConfigPortal(true); // switch on portal
        // web portal screen
        display.clearDisplay();
        display.setCursor(0,0);
        display.print(String(ESP.getChipModel()) + "  ver. " + version);
        display.setCursor(0,20);
        display.print(F("Web Portal Mode..."));
        display.setCursor(0,40);
        display.print(F("SSID: ")); display.println(WIFI_SSID);
        display.print(F("PASS: ")); display.println(WIFI_PASSWORD);
        display.display();

        boolean res = wm.autoConnect(WIFI_SSID, WIFI_PASSWORD);
        display.clearDisplay();
        display.setCursor(0,0);
        if(!res) {
            debug_ln("Connect error");
            display.print(F("Connect: Error"));
        } else {
            debug_ln("Connected");
            display.print(F("Connect: OK"));
        }
    } else {
        wm.setEnableConfigPortal(false); // switch off portal
        WiFi.begin();
    }
}*/
void connectToWiFi() {
    debug_ln("Connecting to WiFi");
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("Connecting to WiFi");
    display.println(WiFi.localIP());
    display.println(WIFI_SSID);
    display.println(WIFI_PASSWORD);
    display.display();
    WiFi.persistent(true);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        debug("WiFi status: "); debug_ln(WiFi.status());
        delay(500);
    }
}

void connectToAWS() {
    secClient.setCACert(AWS_CERT_CA);
    secClient.setCertificate(AWS_CERT_PUBLIC);
    secClient.setPrivateKey(AWS_CERT_PRIVATE);

    client.setServer(AWS_IOT_ENDPOINT, 8883);
    debug("Connecting to AWS ");
    while (!client.connect(THING_NAME)) {
        debug(".");
        delay(250);
    }

    debug_ln("");
    if (!client.connected()) {
        debug_ln("Connecting to AWS failed");
    } else {
        debug_ln("Connected to AWS");
    }
}

void publishData() {
    if (!client.connected()) {
        debug_ln("Connecting to AWS failed");
        connectToAWS();
    }
    debug_ln("");
    debug_ln("Publishing data");
    JsonDocument doc;
    doc["temperature"] = _temperature;
    doc["humidity"] = _humidity;
    //doc["status"] = statusWork;
    char buffer[150];
    serializeJsonPretty(doc, buffer, sizeof(buffer));
    published = client.publish(topic, buffer);
    debug_ln("Published: " + String(published));
    debug_ln("Payload: " + String(buffer));
}

void setup() {
    Serial.begin(115200);
    pinMode(ADMIN_BTN, INPUT_PULLUP);
    pinMode(BLINK_PIN, OUTPUT);
    delay(2000);
    debug_ln("Start " + String(ESP.getChipModel()));

    // display settings
    display.setRotation(0);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

    connectToWiFi();
    connectToAWS();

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

void sendData() {
    display.setCursor(0,50);
    if (WiFi.status() == WL_CONNECTED) {
        display.print(WiFi.localIP());
        publishData();
    } else {
        display.print(F("WiFi reconnect..."));
        debug_ln("WiFi reconnect...");
        WiFi.reconnect();
    }
}

void loop() {
    //wm.process();

    debug("x");
    digitalWrite(BLINK_PIN, !digitalRead(BLINK_PIN));

    display.clearDisplay();
    sensors_event_t humidity, temp;

    aht.getEvent(&humidity, &temp);// populate temp and humidity objects with fresh data

    _temperature = temp.temperature;
    _humidity = humidity.relative_humidity;

    display.setCursor(0,0);
    display.printf("Meteo Station %s", version);
    display.setCursor(0,20);
    display.printf("Temp: %.2f C", _temperature);
    display.setCursor(0,30);
    display.printf("Hum: %.2f %%", _humidity);

    if (millis() - savedMillis >= 5*60*1000) {
        sendData();
        savedMillis = millis();
    } else {
        display.setCursor(0,55);
        if (published) {
            display.println(F("Published"));
        } else {
            display.println(F("Not Published"));
        }
    }

    yield();
    display.display();
    delay(900);
}