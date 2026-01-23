#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_AHTX0.h>
#include <WiFiManager.h>
#include <HTTPClient.h>

Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &Wire);
Adafruit_AHTX0 aht;

float _temperature, _humidity;
int statusCode = 0;
unsigned long savedMillis = 0;
int statusWork = 1;

void setup() {
    Serial.begin(115200);

    WiFiManager wm;
    bool res;
    res = wm.autoConnect("AutoConnectAP","password");
    if(!res) {
        Serial.println("Failed to connect or hit timeout");
        // ESP.restart();
    }
    else {
        //if you get here you have connected to the WiFi
        Serial.println("connected...yeey :)");
    }

    Serial.println("128x64 OLED FeatherWing test");
    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

    Serial.println("OLED begun");

    display.display();
    delay(3000);

    // Clear the buffer.
    display.clearDisplay();
    display.display();

    display.setRotation(0);
    //display.setFont(&FreeSans9pt7b);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0,30);
    if (aht.begin()) {
        Serial.println("Found AHT20");
        display.print("AHT20 - OK");
    } else {
        Serial.println("Didn't find AHT20");
        display.print("AHT20 - ERR");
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

void loop() {
    display.clearDisplay();
    sensors_event_t humidity, temp;

    aht.getEvent(&humidity, &temp);// populate temp and humidity objects with fresh data

    _temperature = temp.temperature;
    _humidity = humidity.relative_humidity;

    display.setCursor(0,5);
    display.print("Meteo Station");
    display.setCursor(0,20);
    display.print("Temp: "); display.print(_temperature); display.println(" C");
    display.setCursor(0,30);
    display.print("Hum:  "); display.print(_humidity); display.println(" %");
    display.setCursor(0,50);
    display.print(WiFi.localIP());

    display.setCursor(0,40);
    if (millis() - savedMillis >= 60000) {
        sendDataToServer();
        savedMillis = millis();
        display.print("Send data. Code: " + String(statusCode));
    }

    yield();
    display.display();
    statusWork = 2;
    delay(1000);
}

/*void loop() {
    byte error, address;
    int nDevices;

    Serial.println("Scanning...");

    nDevices = 0;
    for(address = 8; address < 127; address++ ){
        Wire.beginTransmission(address);
        error = Wire.endTransmission();

        if (error == 0){
            Serial.print("I2C device found at address 0x");
            if (address<16)
                Serial.print("0");
            Serial.print(address,HEX);
            Serial.println(" !");

            nDevices++;
        }
        else if (error==4) {
            Serial.print("Unknow error at address 0x");
            if (address<16)
                Serial.print("0");
            Serial.println(address,HEX);
        }
    }
    if (nDevices == 0)
        Serial.println("No I2C devices found\n");
    else
        Serial.println("done\n");

    delay(5000);
}*/