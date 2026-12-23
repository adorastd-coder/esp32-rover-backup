#include <WiFi.h>
#include <WebServer.h>
#include "Dashboard.h"

// GPIO assignments

const int ENA = 25;
const int IN1 = 26;
const int IN2 = 27;

const int ENB = 14;
const int IN3 = 32;
const int IN4 = 33;

const int RADAR = 34;

// WiFi configuration

const char* ssid = "Rover_ESP";
#include "Config.h"
const char* password = ROVER_AP_PASSWORD;

WebServer server(80);

unsigned long lastCommand = 0;
unsigned long stoppedAt = 0;

const unsigned long timeout = 500;

int leftPWM = 0;
int rightPWM = 0;

bool serverReady = false;

// MOTOR CONTROL

void driveMotor(int en, int inA, int inB, int speed) {

    speed = constrain(speed, -255, 255);

    analogWrite(en, 0);

    digitalWrite(inA, speed > 0 ? HIGH : LOW);
    digitalWrite(inB, speed < 0 ? HIGH : LOW);

    analogWrite(en, abs(speed));
}

void driveMotors(int left, int right) {

    bool wasMoving = leftPWM != 0 || rightPWM != 0;

    if (left != leftPWM)
        driveMotor(ENA, IN1, IN2, left);

    if (right != rightPWM)
        driveMotor(ENB, IN3, IN4, right);

    leftPWM = left;
    rightPWM = right;

    if (wasMoving && left == 0 && right == 0)
        stoppedAt = millis();
}

void stopMotors() {
    driveMotors(0, 0);
}

// RADAR AND MOTOR TELEMETRY

void sendStatus() {

    bool motion = digitalRead(RADAR) == HIGH;

    bool scanning = leftPWM == 0 &&
                    rightPWM == 0 &&
                    millis() - stoppedAt >= 2500;

    String json = "{";

    json += "\"left\":" + String(leftPWM) + ",";
    json += "\"right\":" + String(rightPWM) + ",";
    json += "\"radar\":" + String(motion ? 1 : 0) + ",";
    json += "\"scanning\":" + String(scanning ? 1 : 0);

    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

// JOYSTICK INPUT VALIDATION

bool readCoordinate(const char* name, int &result) {

    if (!server.hasArg(name))
        return false;

    String value = server.arg(name);

    if (value.length() == 0 || value.length() > 4)
        return false;

    int start = value[0] == '-' ? 1 : 0;

    if (start == value.length())
        return false;

    for (int i = start; i < value.length(); i++) {

        if (value[i] < '0' || value[i] > '9')
            return false;
    }

    long n = value.toInt();

    if (n < -255 || n > 255)
        return false;

    result = n;

    return true;
}

// DIFFERENTIAL STEERING

void handleDrive() {

    int x, y;

    if (!readCoordinate("x", x) ||
        !readCoordinate("y", y)) {

        stopMotors();

        server.send(400, "text/plain", "Invalid command");

        return;
    }

    int left = y + x;
    int right = y - x;

    int peak = max(abs(left), abs(right));

    if (peak > 255) {

        left = left * 255 / peak;
        right = right * 255 / peak;
    }

    driveMotors(left, right);

    lastCommand = millis();

    sendStatus();
}

// ESP32 INITIALIZATION

void setup() {

    Serial.begin(115200);

    pinMode(ENA, OUTPUT);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);

    pinMode(ENB, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    pinMode(RADAR, INPUT);

    driveMotor(ENA, IN1, IN2, 0);
    driveMotor(ENB, IN3, IN4, 0);

    stoppedAt = millis();

    // Create WiFi access point

    WiFi.mode(WIFI_AP);

    IPAddress ip(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);

    WiFi.softAPConfig(ip, ip, subnet);

    if (!WiFi.softAP(ssid, password)) {

        Serial.println("WiFi AP failed");

        return;
    }

    Serial.println("Rover WiFi started");

    Serial.println(WiFi.softAPIP());

    // Dashboard endpoint

    server.on("/", HTTP_GET, []() {

        server.send_P(200, "text/html", webpage);
    });

    server.on("/drive", HTTP_POST, handleDrive);

    server.on("/status", HTTP_GET, sendStatus);

    server.on("/stop", HTTP_POST, []() {

        stopMotors();

        sendStatus();
    });

    server.begin();

    serverReady = true;

    Serial.println("Rover dashboard ready");
}

// MAIN LOOP

void loop() {

    if (millis() - lastCommand >= timeout)
        stopMotors();

    if (serverReady)
        server.handleClient();

    if (millis() - lastCommand >= timeout ||
        WiFi.softAPgetStationNum() == 0) {

        stopMotors();
    }

    delay(1);
}

/*
====================================================
                 GPIO CONNECTIONS
====================================================

GPIO       MODULE PIN       FUNCTION
----------------------------------------------------
25         L298N ENA        Left PWM
26         L298N IN1        Left direction 1
27         L298N IN2        Left direction 2

14         L298N ENB        Right PWM
32         L298N IN3        Right direction 1
33         L298N IN4        Right direction 2

34         RCWL OUT         Radar motion input
GND        GND              Common ground

MOTOR CONNECTIONS

OUT1, OUT2     Left motor pair
OUT3, OUT4     Right motor pair

RADAR CONNECTIONS

VIN            Regulated 5V
GND            Common ground
OUT            GPIO 34
3V3            Not connected
CDS            Not connected

NETWORK

SSID           Rover_ESP
Password       Set in Config.h
IP             192.168.4.1
Port           80

====================================================
*/
