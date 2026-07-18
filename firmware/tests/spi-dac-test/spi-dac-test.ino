#include <SPI.h>
#include <AlfredoCRSF.h>

#define PIN_RX 17
#define PIN_TX 16
#define SPI_MOSI  18   // GPIO 18 (MOSI)
#define SPI_SCK   19   // GPIO 19 (SCK)
#define SPI_CS    0   // GPIO 0  (Chip Select)

// Set up a new Serial object
HardwareSerial crsfSerial(1);
AlfredoCRSF crsf;

void setup() {
    Serial.begin(115200);

    // Initialize SPI
    SPI.begin(SPI_SCK, MISO, SPI_MOSI, SPI_CS);
    pinMode(SPI_CS, OUTPUT);
    digitalWrite(SPI_CS, HIGH);  // CS inactive by default

    Serial.println("MCP4921 DAC Initialized");

    crsfSerial.begin(CRSF_BAUDRATE, SERIAL_8N1, PIN_RX, PIN_TX);
    crsf.begin(crsfSerial);
}

void sendDAC(uint16_t value) {
    // MCP4921 16-bit SPI Frame:
    // 0b0011XXXXXXXXXXXX (Gain=1x, Active Mode)
    uint16_t command = (0x3000 | (value & 0x0FFF));

    // Select MCP4921 (CS Low)
    digitalWrite(SPI_CS, LOW);
    delayMicroseconds(1);  // Small delay to ensure timing stability

    // Send 16-bit command (MOSI)
    SPI.transfer16(command);

    // Deselect MCP4921 (CS High)
    digitalWrite(SPI_CS, HIGH);

    Serial.print("DAC Output Set to: ");
    Serial.println(value);
}

void loop() {
    // Must call crsf.update() in loop() to process data
    crsf.update();
    
    uint16_t dacValue = crsf.getChannel(2);
    sendDAC(dacValue);
    delay(10);
    }

