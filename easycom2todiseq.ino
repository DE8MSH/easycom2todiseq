// EasyComm 2 to DiSEqC 1.2 Bridge for Arduino Nano
// Supports Azimuth and Elevation (Two-Motor Setup)

#include <util/parity.h>

const int pinAZ = 8;
const int pinEL = 9;
const float maxRange = 80.0;

float targetAZ = 180.0;
float targetEL = 0.0;
String serialBuffer = "";

void setup() {
  Serial.begin(9600);
  pinMode(pinAZ, OUTPUT);
  pinMode(pinEL, OUTPUT);
  digitalWrite(pinAZ, LOW);
  digitalWrite(pinEL, LOW);
  Serial.println("System Ready");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      processCommand(serialBuffer);
      serialBuffer = "";
    } else {
      serialBuffer += c;
    }
  }
}

void processCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd == "AZ EL") {
    reportStatus();
  } else if (cmd.startsWith("AZ")) {
    targetAZ = cmd.substring(2).toFloat();
    float mappedAZ = targetAZ - 180.0; 
    if (mappedAZ > maxRange) mappedAZ = maxRange;
    if (mappedAZ < -maxRange) mappedAZ = -maxRange;
    sendToMotor(mappedAZ, pinAZ);
    Serial.println("AZ OK"); 
  } else if (cmd.startsWith("EL")) {
    targetEL = cmd.substring(2).toFloat();
    if (targetEL > 90.0) targetEL = 90.0;
    if (targetEL < 0.0) targetEL = 0.0;
    sendToMotor(targetEL, pinEL);
    Serial.println("EL OK");
  }
}

void reportStatus() {
  Serial.print("AZ");
  Serial.print(targetAZ, 1);
  Serial.print(" EL");
  Serial.println(targetEL, 1);
}

void sendToMotor(float angle, int pin) {
  byte n1, d1;
  if (angle < 0) {
    n1 = 0xE0;
    angle = -angle;
  } else {
    n1 = 0xD0;
  }
  
  int angleSteps = (int)(angle * 16.0 + 0.5);
  byte highByte = (angleSteps & 0xF00) >> 8;
  byte lowByte = angleSteps & 0xFF;
  
  n1 |= highByte;
  d1 = lowByte;

  noInterrupts();
  write_diseqc_byte(0xE0, pin);
  write_diseqc_byte(0x31, pin);
  write_diseqc_byte(0x6E, pin);
  write_diseqc_byte(n1, pin);
  write_diseqc_byte(d1, pin);
  interrupts();
}

void write_diseqc_byte(byte b, int pin) {
  for (int i = 7; i >= 0; i--) {
    if (bitRead(b, i)) write_bit_1(pin);
    else write_bit_0(pin);
  }
  if (parity_even_bit(b)) write_bit_0(pin); else write_bit_1(pin);
  delayMicroseconds(6000);
}

void write_bit_1(int pin) {
  modulate22kHz(500, pin);
  delayMicroseconds(1000);
}

void write_bit_0(int pin) {
  modulate22kHz(1000, pin);
  delayMicroseconds(500);
}

void modulate22kHz(int durationUs, int pin) {
  long start = micros();
  while (micros() - start < durationUs) {
    digitalWrite(pin, HIGH);
    delayMicroseconds(14);
    digitalWrite(pin, LOW);
    delayMicroseconds(14);
  }
}
