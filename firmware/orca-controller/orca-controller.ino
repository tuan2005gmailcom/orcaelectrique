#include <AlfredoCRSF.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <SPI.h>

// ------------------ Protocol & Pin Definitions ------------------

// UART (CRSF)
#define PIN_RX      17
#define PIN_TX      16

// I2C (PCF8574)
#define I2C_ADDRESS 0x38

// SPI (DAC)
#define SPI_MOSI    18    // GPIO 18 (MOSI)
#define SPI_SCK     19    // GPIO 19 (SCK)
#define SPI_CS      0     // GPIO 0 (Chip Select)

// ------------------ Global Objects & Variables ------------------

HardwareSerial crsfSerial(1);
AlfredoCRSF    crsf;

int  lastReverseMode = -1;       // -1 => “first run”
bool waitingForReset = false;
unsigned long resetStartTime = 0;
const int COOLDOWN_TIME = 7000;  // 7 seconds “cool-down” when changing direction

// We'll keep our relay state and channel readings in global scope
byte relayState       = 0;
int rawKeySwitch      = 0;  // CRSF channel 5  (1000=OFF, 2000=ON)
int throttle          = 0;  // CRSF channel 3  (~990..2011)
int rawSpeedMode      = 0;  // CRSF channel 6  (1000=Eco, 1503=Normal, 2000=Max)
int emergencyStop     = 0;  // CRSF channel 8  (1000 or 2000)
int reverseMode       = 0;  // CRSF channel 7  (1000 or 2000)
int direction         = 0;  // CRSF channel 1

// ------------------ State Machine Definition ------------------
enum State {
  INIT,                  // 0
  CHECK_PCF8574,         // 1
  READ_CRSF,             // 2
  CHECK_KEYSWITCH,       // 3
  HANDLE_EMERGENCY_STOP, // 4
  HANDLE_REVERSE,        // 5
  HANDLE_SPEED_MODE,     // 6
  HANDLE_DIRECTION,      // 7
  UPDATE_OUTPUTS         // 8
};

// We'll start in INIT state
State currentState = INIT;

// ------------------ Helper: Send Throttle to DAC ------------------
void sendDAC(uint16_t throttleValue)
{
  // Map CRSF throttle channel range to DAC range
  // Original map: from [990..2011] to [906..3479]
  uint16_t dacValue = map(throttleValue, 990, 2011, 906, 3479);

  // Build 16-bit command for typical MCP4921 (0x3000 for config bits)
  uint16_t command = (0x3000 | (dacValue & 0x0FFF));

  digitalWrite(SPI_CS, LOW);
  delayMicroseconds(1);

  // Transfer MSB then LSB
  SPI.transfer(command >> 8);
  SPI.transfer(command & 0xFF);

  digitalWrite(SPI_CS, HIGH);

  Serial.print("Sortie DAC définie sur : ");
  Serial.println(dacValue);
}

// ------------------ Arduino Setup ------------------
void setup()
{
  Serial.begin(115200);
  Serial.println("Port série COM initialisé");

  // Initialize I2C
  Wire.begin();

  // Initialize CRSF on UART
  crsfSerial.begin(CRSF_BAUDRATE, SERIAL_8N1, PIN_RX, PIN_TX);
  crsf.begin(crsfSerial);

  // Initialize SPI for DAC
  SPI.begin(SPI_SCK, -1, SPI_MOSI, SPI_CS);
  pinMode(SPI_CS, OUTPUT);
  digitalWrite(SPI_CS, HIGH); // CS inactive by default

  Serial.println("Setup terminé");
}

// ------------------ Arduino Loop (State Machine) ------------------
void loop()
{
  // We'll keep looping through states in a "while" until we reach UPDATE_OUTPUTS.
  // Then, we jump back to INIT to replicate the entire sequence on the next pass.

  bool continueProcessing = true;
  while (continueProcessing) {
    switch (currentState) {

      // ---------------- State: INIT ----------------
      case INIT:
        // Reset relayState to OFF at the start of each "full" cycle
        relayState = 0b00000000; 
        // Next
        currentState = CHECK_PCF8574;
        break;

      // ---------------- State: CHECK_PCF8574 ----------------
      case CHECK_PCF8574:
      {
        // Confirm that PCF8574 is connected
        Wire.beginTransmission(I2C_ADDRESS);
        byte error = Wire.endTransmission();
        if (error != 0) {
          Serial.print("PCF8574 non détecté à l'adresse 0x");
          Serial.println(I2C_ADDRESS, HEX);
          Serial.println("Vérifiez le câblage/adresse/résistances de pull-up !");
          while (1); // Halt if not found
        }
        // Next
        currentState = READ_CRSF;
      }
      break;

      // ---------------- State: READ_CRSF ----------------
      case READ_CRSF:
      {
        // Must call update() to process CRSF data
        crsf.update();

        // Read CRSF channels into globals for next states
        rawKeySwitch  = crsf.getChannel(5);
        throttle      = crsf.getChannel(3);
        rawSpeedMode  = crsf.getChannel(6);
        emergencyStop = crsf.getChannel(8);
        reverseMode   = crsf.getChannel(7);
        direction     = crsf.getChannel(1);

        // Next
        currentState = CHECK_KEYSWITCH;
      }
      break;

      // ---------------- State: CHECK_KEYSWITCH ----------------
      case CHECK_KEYSWITCH:
      {
        // If keySwitch == 1000 => machine OFF, else if == 2000 => ON
        if (rawKeySwitch == 1000) {
          // Machine OFF => keep relayState=0
          Serial.println("Machine éteinte");
        } else {
          // Machine ON => turn on relay 0 (bit 0 = 1)
          Serial.println("Machine allumée");
          relayState |= 0b00000001;
        }
        // Next
        currentState = HANDLE_EMERGENCY_STOP;
      }
      break;

      // ---------------- State: HANDLE_EMERGENCY_STOP ----------------
      case HANDLE_EMERGENCY_STOP:
      {
        // Only relevant if the machine is ON (relay 0 is set).
        // If E-Stop is active => turn ON relay 4
        bool machineOn = (relayState & 0b00000001);
        if (machineOn) {
          if (emergencyStop == 2000) {
            Serial.println("Arrêt d'urgence activé !");
            relayState |= 0b00010000; // bit 4 = 1
          }
        }
        // Next
        currentState = HANDLE_REVERSE;
      }
      break;

      // ---------------- State: HANDLE_REVERSE ----------------
      case HANDLE_REVERSE:
      {
        bool machineOn   = (relayState & 0b00000001);
        bool emergencyOn = (relayState & 0b00010000);

        // If machine is OFF or E-stop is active, skip
        if (!machineOn || emergencyOn) {
          // No further reverse logic needed
          currentState = HANDLE_SPEED_MODE;
          break;
        }

        // FIRST RUN scenario
        if (lastReverseMode < 0) {
          if (reverseMode > 1000) {
            Serial.println("Démarrage en marche arrière !");
            throttle = 990; // Force throttle=0
            sendDAC(throttle);
            relayState |= 0b00001000; // bit 3 => reverse ON
          } else {
            Serial.println("Démarrage en marche avant/point mort !");
            throttle = 990; // Force throttle=0
            sendDAC(throttle);
            relayState &= 0b11110111; // bit 3 => reverse OFF
          }
          lastReverseMode = reverseMode;
        }

        // Check direction changes
        if (reverseMode > 1000 && lastReverseMode <= 1000) {
          Serial.println("Mode marche arrière activé !");
          throttle = 990;
          sendDAC(throttle);
          waitingForReset = true;
          resetStartTime  = millis();
        }
        else if (reverseMode <= 1000 && lastReverseMode > 1000) {
          Serial.println("Mode marche arrière désactivé !");
          throttle = 990;
          sendDAC(throttle);
          waitingForReset = true;
          resetStartTime  = millis();
        }  

        lastReverseMode = reverseMode;

        // If waiting for “cool-down,” lock throttle=0
        if (waitingForReset) {
          unsigned long elapsed = millis() - resetStartTime;
          if (elapsed < COOLDOWN_TIME) {
            Serial.print("Attente avant la reprise de l'accélération... (");
            Serial.print(elapsed);
            Serial.println(" ms)");
            throttle = 990; // Force throttle=0
          } else {
            Serial.println("Temps d'attente écoulé. Contrôle de l'accélérateur rétabli.");
            waitingForReset = false;
          }
        }

        // Set reverse relay based on reverseMode
        if (reverseMode > 1000) {
          relayState |= 0b00001000;  // bit 3 => ON
        } else {
          relayState &= 0b11110111;  // bit 3 => OFF
        }

        // Update DAC with (possibly forced) throttle
        sendDAC(throttle);

        // Next
        currentState = HANDLE_SPEED_MODE;
      }
      break;

      // ---------------- State: HANDLE_SPEED_MODE ----------------
      case HANDLE_SPEED_MODE:
      {
        // Only if machine is ON and not in E-Stop
        bool machineOn   = (relayState & 0b00000001);
        bool emergencyOn = (relayState & 0b00010000);

        if (machineOn && !emergencyOn) {
          // speedMode channel: 1000 => Éco, 1503 => Normal, 2000 => Max
          if (rawSpeedMode == 1000) {
            Serial.println("Mode Éco activé");
            // Relay 2 => ON (bit 2)
            relayState |= 0b00000100; 
            // Relay 1 => OFF (bit 1)
            relayState &= 0b11111101;
          }
          else if (rawSpeedMode == 1503) {
            Serial.println("Mode Normal activé");
            // Relay 1 & Relay 2 => OFF (bits 1 & 2)
            relayState &= 0b11111001;
          }
          else if (rawSpeedMode == 2000) {
            Serial.println("Mode Vitesse Maximale activé");
            // Relay 1 => ON (bit 1)
            relayState |= 0b00000010;
            // Relay 2 => OFF (bit 2)
            relayState &= 0b11111011;
          }
        }
        // Next
        currentState = HANDLE_DIRECTION;
      }
      break;

      case HANDLE_DIRECTION:
      {
        if (direction > 1600) {
          relayState |= 0b00100000; // Relay 5 => ON (bit 5) 
          relayState &= 0b10111111; // Relay 6 => OFF (bit 6)
          Serial.println("Vérin avance (R) !");
        } 
        else if (direction < 1200) {
          relayState |= 0b01000000; // Relay 6 => ON (bit 6) 
          relayState &= 0b11011111; // Relay 5 => OFF (bit 5)
          Serial.println("Vérin recule (L) !");
      }
        else {
          // Both OFF for neutral
          relayState &= ~0b00100000;
          relayState &= ~0b01000000;
          Serial.println("Vérin neutre");
        }
 
        //Next
        currentState = UPDATE_OUTPUTS; 
      }
      break;  

      // ---------------- State: UPDATE_OUTPUTS ----------------
      case UPDATE_OUTPUTS:
      {
        // Send final relayState to PCF8574
        Wire.beginTransmission(I2C_ADDRESS);
        Wire.write(relayState);
        Wire.endTransmission();

        // Debug
        Serial.print("relayState = ");
        Serial.print(relayState);
        Serial.print(" (dec),  ");
        Serial.print(relayState, BIN);
        Serial.println(" (bin)");

        // A small delay to avoid spamming
        delay(10);

        // Return to INIT for next loop
        currentState = INIT;
        continueProcessing = false;
      }
      break;
    } // end switch (currentState)
  } // end while (continueProcessing)
}
