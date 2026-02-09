/*
 * Adafruit Feather M4 CAN Receiver Example
 */

#include <CANSAME5x.h>

CANSAME5x CAN;

unsigned long lastDistanceTime = 0; // Tracks the timestamp of the last distance message

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  Serial.println("CAN Receiver");

  pinMode(PIN_CAN_STANDBY, OUTPUT);
  digitalWrite(PIN_CAN_STANDBY, false); // turn off STANDBY
  pinMode(PIN_CAN_BOOSTEN, OUTPUT);
  digitalWrite(PIN_CAN_BOOSTEN, true); // turn on booster

  // start the CAN bus at 250 kbps
  if (!CAN.begin(250000)) {
    Serial.println("Starting CAN failed!");
    while (1) delay(10);
  }
  Serial.println("Starting CAN!");
}

void loop() {
  // try to parse packet
  int packetSize = CAN.parsePacket();

  if (packetSize) {
    int data[8];
    int index = 0;
    while (CAN.available()) {
      if (index < 8) {
        data[index++] = CAN.read();
      } else {
        CAN.read(); // discard if more than 8 bytes
      }
    }

    int id = CAN.packetId();

    // Reconstruct the amplitude value from the first 4 bytes
    if (index >= 8) { // Ensure at least 8 bytes were received

      if (id == 1) {
        unsigned long temp = ((unsigned long)data[4] << 8) | 
                              ((unsigned long)data[5]);
        unsigned long divisor = ((unsigned long)data[6] << 8) | 
                                ((unsigned long)data[7]);

        Serial.print("Temp:");
        Serial.print(temp);
        Serial.print("<>Divisor:");
        Serial.println(divisor);
      } else {
        unsigned long distance = ((unsigned long)data[0] << 24) |
                                  ((unsigned long)data[1] << 16) |
                                  ((unsigned long)data[2] << 8) |
                                  (unsigned long)data[3];
        unsigned long amplitude = ((unsigned long)data[4] << 24) |
                                   ((unsigned long)data[5] << 16) |
                                   ((unsigned long)data[6] << 8) |
                                   (unsigned long)data[7];

        // Calculate the time interval between received messages
        unsigned long currentTime = millis();
        unsigned long interval = currentTime - lastDistanceTime;
        lastDistanceTime = currentTime;

        Serial.print("Distance:");
        Serial.print(distance);
        Serial.print("<>Amplitude:");
        Serial.print(amplitude);
        Serial.print("<>Interval(ms):");
        Serial.println(interval);
      }
    }
  }
}
