#include <AlfredoCRSF.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <SPI.h>

// Protocole UART
#define PIN_RX 17
#define PIN_TX 16

// Protocole I2C
#define I2C_ADDRESS 0x38

// Protocole SPI
#define SPI_MOSI  18   // GPIO 18 (MOSI)
#define SPI_SCK   19   // GPIO 19 (SCK)
#define SPI_CS    0    // GPIO 0 (Sélection de la puce)

HardwareSerial crsfSerial(1);
AlfredoCRSF crsf;

// At global scope
int lastReverseMode = -1;  // Impossible CRSF channel value (indicates "first run")
bool waitingForReset = false;
unsigned long resetStartTime = 0;
const int COOLDOWN_TIME = 7000; // 7 seconds

void setup() {
    Serial.begin(115200);
    Serial.println("Port série COM initialisé");
    Wire.begin(); // Initialiser I2C

    // Initialiser CRSF
    crsfSerial.begin(CRSF_BAUDRATE, SERIAL_8N1, PIN_RX, PIN_TX);
    crsf.begin(crsfSerial);

    // Initialiser SPI
    SPI.begin(SPI_SCK, MISO, SPI_MOSI, SPI_CS);
    pinMode(SPI_CS, OUTPUT);
    digitalWrite(SPI_CS, HIGH);  // CS inactif par défaut

    Serial.println("Setup terminé");
}

void sendDAC(uint16_t throttleValue) {
    uint16_t dacValue = map(throttleValue, 990, 2011, 906, 3479);

    uint16_t command = (0x3000 | (dacValue & 0x0FFF));

    digitalWrite(SPI_CS, LOW);

    // Send 16-bit command
    SPI.transfer(command >> 8);   // MSB
    SPI.transfer(command & 0xFF); // LSB

    digitalWrite(SPI_CS, HIGH);

    Serial.print("Sortie DAC définie sur : ");
    Serial.println(dacValue);
}

void loop() {
    // Must call crsf.update() in loop() to process data
    crsf.update();

    // Check PCF8574 connection
    Wire.beginTransmission(I2C_ADDRESS);
    byte error = Wire.endTransmission();
    if (error != 0) {
        Serial.print("PCF8574 non détecté à l'adresse 0x");
        Serial.println(I2C_ADDRESS, HEX);
        Serial.println("Vérifiez le câblage/adresse/résistances de pull-up !");
        while (1); // Halt
    }

    // 1) Start with all relays OFF each loop
    byte relayState = 0b00000000; // Change this to all 0 for "inactive"

    // 2) Read CRSF channels
    int keySwitch     = crsf.getChannel(5);  
    int throttle      = crsf.getChannel(3); // 990-2011
    int speedMode     = crsf.getChannel(6); 
    int emergencyStop = crsf.getChannel(8);
    int reverseMode   = crsf.getChannel(7);

    // 3) Check Key Switch
    if (keySwitch == 1000) {
        // Machine OFF => All relays stay OFF
        Serial.println("Machine éteinte");
    }
    else if (keySwitch == 2000) {
        // Machine ON => Turn ON relay 0
        Serial.println("Machine allumée");
        relayState |= 0b00000001; // bit 0 = 1 => ON

        // 3a) Emergency Stop
        if (emergencyStop == 2000) {
            Serial.println("Arrêt d'urgence activé !");
            // Turn ON relay 4 (bit 4 = 1)
            relayState |= 0b00010000;
        }
        else {
            // 3b) FIRST RUN Scenario
            if (lastReverseMode < 0) {
                // If we never set lastReverseMode, we handle the startup condition
                if (reverseMode > 1000) {
                    Serial.println("Démarrage en marche arrière !");
                    throttle = 990;
                    sendDAC(throttle);

                    // Keep relay 3 ON
                    relayState |= 0b00001000;
                } else {
                    Serial.println("Démarrage en marche avant/point mort !");
                    throttle = 990;
                    sendDAC(throttle);

                    // Keep relay 3 OFF
                    relayState &= 0b11110111; // bit 3 = 0 => OFF
                }
                // Mark first run as done
                lastReverseMode = reverseMode;
            }

            // 4) Handle Reverse / Forward transitions (for throttle resets)
            if (reverseMode > 1000 && lastReverseMode <= 1000) {
                // Just switched from forward to reverse
                Serial.println("Mode marche arrière activé !");
                throttle = 990;
                sendDAC(throttle);

                // One-time actions
                waitingForReset = true;
                resetStartTime  = millis();
            }
            else if (reverseMode <= 1000 && lastReverseMode > 1000) {
                // Just switched from reverse to forward/neutral
                Serial.println("Mode marche arrière désactivé !");
                throttle = 990;
                sendDAC(throttle);

                waitingForReset = true;
                resetStartTime  = millis();
            }

            // 4a) Always update lastReverseMode
            lastReverseMode = reverseMode;

            // 5) COOL-DOWN Handling (throttle lock)
            if (waitingForReset) {
                unsigned long elapsed = millis() - resetStartTime;
                if (elapsed < COOLDOWN_TIME) {
                    Serial.print("Attente avant la reprise de l'accélération... (");
                    Serial.print(elapsed);
                    Serial.println(" ms)");
                    throttle = 990; // Force throttle = 0
                } else {
                    Serial.println("Temps d'attente écoulé. Contrôle de l'accélérateur rétabli.");
                    waitingForReset = false;
                }
            }

            // 6) **STATE-BASED** Relay: Reverse
            //    If reverseMode > 1000 => keep relay 3 ON, else OFF
            if (reverseMode > 1000) {
                relayState |= 0b00001000; // bit 3 = 1 => ON
            } else {
                relayState &= 0b11110111; // bit 3 = 0 => OFF
            }

            // 7) **STATE-BASED** Relay: Speed Mode
            //    If speedMode == 1000 => Eco => turn ON relay 2
            //    If speedMode == 1503 => Normal => turn ON relay 1
            //    If speedMode == 2000 => Max => turn OFF relay 1 & 2
            if (speedMode == 1000) {
                Serial.println("Mode Éco activé");
                relayState |= 0b00000100; // Relay 2 ON
            }
            else if (speedMode == 1503) {
                Serial.println("Mode Normal activé");
                // Relay 1 & Relay 2 OFF => bits 1 & 2 = 0
                relayState &= 0b11111001;
            }
            else if (speedMode == 2000) {
                Serial.println("Mode Vitesse Maximale activé");
                relayState |= 0b00000010; // Relay 1 ON
            }

            // 8) Send throttle to DAC
            sendDAC(throttle);
        }
    }

    // 9) Send relayState to PCF8574
    Wire.beginTransmission(I2C_ADDRESS);
    Wire.write(relayState);
    Wire.endTransmission();

    // Debug print
    Serial.print("relayState = ");
    Serial.print(relayState);
    Serial.print(" (dec),  ");
    Serial.print(relayState, BIN);
    Serial.println(" (bin)");
}

