/*
 * Adafruit Feather M4 CAN Receiver Example
 */

#include <CANSAME5x.h>

CANSAME5x CAN;

volatile unsigned long amplitudes[400]; // Array to store amplitude values for 400 points
volatile bool amplitudeReceived[400] = {false}; // Array to track which indexes have been received
unsigned int lastReceivedIndex = 0; // Keep track of the last index to detect skipped packets
unsigned int currentSweepID = 0xFFFF; // Initial value for sweep ID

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

    // Reconstruct the amplitude value from the first 4 bytes
    if (index >= 8) { // Ensure at least 8 bytes were received
      unsigned long amplitudeValue = ((unsigned long)data[0] << 24) |
                                     ((unsigned long)data[1] << 16) |
                                     ((unsigned long)data[2] << 8) |
                                     (unsigned long)data[3];

      // Reconstruct the index from the next 2 bytes
      unsigned int sweepIndex = ((unsigned int)data[4] << 8) |
                                (unsigned int)data[5];

      // Check if the index is 0, indicating a new sweep
      if (sweepIndex == 0) {
        lastReceivedIndex = 0; // Reset last received index for new sweep

        // Reset amplitudeReceived array for new sweep
        for (int i = 0; i < 400; i++) {
          amplitudeReceived[i] = false;
        }
      }

      // Store data only if the sweep ID matches
      if (sweepIndex < 400) {
        // Check for missing packets
        if (sweepIndex > lastReceivedIndex + 1) {
          Serial.print("Warning: Missing packet(s) between index ");
          Serial.print(lastReceivedIndex);
          Serial.print(" and ");
          Serial.println(sweepIndex - 1);
        }

        // Update the last received index
        lastReceivedIndex = sweepIndex;

        // Store the amplitude in the array using the index
        amplitudes[sweepIndex] = amplitudeValue;
        amplitudeReceived[sweepIndex] = true;

        // Check if the entire sweep has been received
        bool sweepComplete = true;
        for (int i = 0; i < 400; i++) {
          if (!amplitudeReceived[i]) {
            sweepComplete = false;
            break;
          }
        }

        // If the entire sweep has been received, print all amplitudes and reset
        if (sweepComplete) {
          Serial.println("Full sweep received. Printing all amplitudes and indexes:");
          for (int i = 0; i < 400; i++) {
            Serial.print("Index ");
            Serial.print(i);
            Serial.print(": Amplitude ");
            Serial.println(amplitudes[i]);
            amplitudeReceived[i] = false; // Reset for next sweep
          }
          Serial.println("End of sweep.");
          lastReceivedIndex = 0; // Reset last received index for the next sweep
        }
      } else {
        Serial.println("Error: Received index out of range.");
      }
    }
  }
}
