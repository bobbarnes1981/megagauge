#include <Arduino.h>

#define TD5_TX 22
#define TD5_RX 27

HardwareSerial td5Serial(2); // using uart no. 2

const uint8_t startComm[] = {
  0x81, // format byte, identitifes message format and addressing mode
  0x13, // target ECU address (engine ecu)
  0xF7, // source address (diagnostic tester)
  0x81, // 'start communication service'
  0x0C  // checksum - (0x81+0x13+0xF7+0x81) & 0xFF=0x0C
};

bool readBytes(uint8_t *buffer, size_t length, uint32_t timeoutMs) {
  size_t count = 0;
  uint32_t start = millis();
  while (count < length && millis() - start < timeoutMs) {
    if (td5Serial.available()) {
      buffer[count++] = td5Serial.read();
      start = millis();
    }
    yield();
  }
  return count == length;
}

void printHex(const char *label, uint8_t *data, size_t length) {
  Serial.print(label);
  for (size_t i = 0; i < length; i++) {
    if (data[i] < 0x10) Serial.print("0");
    Serial.print(data[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

void stopSerial() {
  td5Serial.end();
}

void startSerial() {
  td5Serial.begin(10400, SERIAL_8N1, TD5_RX, TD5_TX);

  // Allow UART and transceiver to settle
  delay(50);

  while (td5Serial.available()) {
    td5Serial.read();
  }

}

void fastInit() {
  Serial.println("Starting TD5 Fast Init...");

  // Stop UART before manually controlling TX
  stopSerial();

  pinMode(TD5_TX, OUTPUT);

  // K-Line idle HIGH
  digitalWrite(TD5_TX, HIGH);
  delay(300);

  // Fast Init pulse
  digitalWrite(TD5_TX, LOW);
  delay(25);

  digitalWrite(TD5_TX, HIGH);
  delay(25);

  // Return pin to UART control
  startSerial();

  Serial.println("Fast Init complete");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("TD5 ECU Communication Test");
  Serial.println("==========================");

  fastInit();

  Serial.println("Sending Start Communication request");

  td5Serial.write(startComm, sizeof(startComm));
  td5Serial.flush();

  // K-Line is half-duplex. Read transmitted echo.
  uint8_t echo[5];

  if (readBytes(echo, 5, 500)) {
    printHex("TX Echo: ", echo, 5);
  } else {
    Serial.println("ERROR: No TX echo received");
    return;
  }

  // Read ECU response
  uint8_t response[5];

  if (readBytes(response, 5, 1000)) {
    printHex("ECU Response: ", response, 5);

    const uint8_t expected[] = {
      0x03, // message length (3 bytes)
      0xC1, // positive response to 0x81 - 0x81 + 0x40 = 0xC1
      0x57, // 1st keyword byte
      0x8F, // 2nd keyword byte
      0xAA  // checksum - (0x03+0xC1+0x57+0x8F) & 0xFF = 0xAA
    };

    if (memcmp(response, expected, 5) == 0) {
      Serial.println();
      Serial.println("*** ECU COMMUNICATION SUCCESSFUL ***");
    } else {
      Serial.println("Response received, but unexpected.");
    }

  } else {
    Serial.println("ERROR: No ECU response received");
  }
}

void loop() {
  // Single-shot communication test
}

