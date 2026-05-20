#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

constexpr char WIFI_SSID[] = "ESP8266_Car";
constexpr char WIFI_PASSWORD[] = "12345678";
constexpr uint16_t UDP_PORT = 4210;

// Bit order: AIN1 AIN2 AIN3 AIN4
constexpr uint8_t AIN1_PIN = 2; // GPIO2 / D4
constexpr uint8_t AIN2_PIN = 0; // GPIO0 / D3
constexpr uint8_t AIN3_PIN = 4; // GPIO4 / D2
constexpr uint8_t AIN4_PIN = 5; // GPIO5 / D1

constexpr unsigned long AUTO_BRAKE_MS = 500;
constexpr int PWM_MAX = 1023;
constexpr int DEFAULT_DUTY = PWM_MAX / 2;

WiFiUDP udp;
char packet[16];
unsigned long lastCommandMs = 0;
bool moving = false;

void outputBits(bool ain1, bool ain2, bool ain3, bool ain4) {
  analogWrite(AIN1_PIN, ain1 ? DEFAULT_DUTY : 0);
  analogWrite(AIN2_PIN, ain2 ? DEFAULT_DUTY : 0);
  analogWrite(AIN3_PIN, ain3 ? DEFAULT_DUTY : 0);
  analogWrite(AIN4_PIN, ain4 ? DEFAULT_DUTY : 0);
}

void stopCar() {
  outputBits(0, 0, 0, 0);
  moving = false;
}

void reply(const char *text) {
  udp.beginPacket(udp.remoteIP(), udp.remotePort());
  udp.print(text);
  udp.endPacket();
}

String readCommand() {
  String command(packet);
  command.trim();
  command.toUpperCase();
  command.replace(" ", "");
  command.replace("\r", "");
  command.replace("\n", "");
  return command;
}

void runCommand(const String &command) {
  if (command == "F") {
    outputBits(1, 0, 1, 0); // 1010
    moving = true;
    reply("OK F 1010");
  } else if (command == "B") {
    outputBits(0, 1, 0, 1); // 0101
    moving = true;
    reply("OK B 0101");
  } else if (command == "L") {
    outputBits(0, 1, 1, 0); // 0110
    moving = true;
    reply("OK L SPIN 0110");
  } else if (command == "R") {
    outputBits(1, 0, 0, 1); // 1001
    moving = true;
    reply("OK R SPIN 1001");
  } else if (command == "FL") {
    outputBits(0, 0, 1, 0); // 0010
    moving = true;
    reply("OK FL RIGHT_ANGLE 0010");
  } else if (command == "FR") {
    outputBits(1, 0, 0, 0); // 1000
    moving = true;
    reply("OK FR RIGHT_ANGLE 1000");
  } else if (command == "S") {
    stopCar();              // 0000
    reply("OK S 0000");
  } else {
    reply("ERR");
    return;
  }

  lastCommandMs = millis();
  Serial.print("CMD ");
  Serial.println(command);
}

void handleUdp() {
  const int packetSize = udp.parsePacket();
  if (packetSize <= 0) {
    return;
  }

  const int len = udp.read(packet, sizeof(packet) - 1);
  if (len <= 0) {
    return;
  }

  packet[len] = '\0';
  const String command = readCommand();
  if (command.length() > 0) {
    runCommand(command);
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(AIN1_PIN, OUTPUT);
  pinMode(AIN2_PIN, OUTPUT);
  pinMode(AIN3_PIN, OUTPUT);
  pinMode(AIN4_PIN, OUTPUT);
  analogWriteRange(PWM_MAX);
  analogWriteFreq(1000);
  stopCar();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
  udp.begin(UDP_PORT);

  lastCommandMs = millis();

  Serial.println();
  Serial.println("ESP8266 UDP Car");
  Serial.print("WiFi: ");
  Serial.println(WIFI_SSID);
  Serial.print("UDP: ");
  Serial.print(WiFi.softAPIP());
  Serial.print(':');
  Serial.println(UDP_PORT);
  Serial.println("F=1010 B=0101 L=0110 R=1001 FL=0010 FR=1000 S=0000");
}

void loop() {
  handleUdp();

  if (moving && millis() - lastCommandMs > AUTO_BRAKE_MS) {
    stopCar();
    Serial.println("AUTO BRAKE 0000");
  }
}
