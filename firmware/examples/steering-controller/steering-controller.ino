#include <AlfredoCRSF.h>
#include <HardwareSerial.h>
#include <Wire.h>

#define PCF_ADDRESS 0x38 // Adresse du PCF8574
#define PIN_RX 17
#define PIN_TX 16

HardwareSerial crsfSerial(1);
AlfredoCRSF crsf;

// Position cible en PWM (à ajuster en fonction du matériel)
const int POSITION_MOYENNE = 1500; 

// Énumération pour le fonctionnement par étapes
enum {ETAPE0, ETAPE1, ETAPE2};
uint8_t etape = ETAPE0;

void setup() {
    Serial.begin(115200);
    delay(3000);
    Serial.println("Démarrage...");

    Wire.begin();

    // Vérification de la connexion avec le PCF8574
    Wire.beginTransmission(PCF_ADDRESS);
    byte error = Wire.endTransmission();
    if (error != 0) {
        Serial.println("PCF8574 non détecté !");
        while (1);
    }

    // Configurer toutes les broches comme entrées (pull-ups activées)
    Wire.beginTransmission(PCF_ADDRESS);
    Wire.write(0b11111111); 
    Wire.endTransmission();

    Serial.println("I2C initialisé avec succès.");
    
    // Initialisation du protocole CRSF
    crsfSerial.begin(CRSF_BAUDRATE, SERIAL_8N1, PIN_RX, PIN_TX);
    if (!crsfSerial) while (1) Serial.println("Erreur CRSF");

    crsf.begin(crsfSerial);
}

void loop() {
    switch (etape) {
        case ETAPE0:
            lireI2C();    // Lire les entrées I2C du PCF8574
            etape = ETAPE1;
            break;

        case ETAPE1:
            crsf.update(); // Mise à jour des données de la manette
            etape = ETAPE2;
            break;

        case ETAPE2:
            controlVerin(); // Contrôle du vérin
            etape = ETAPE0;
            break;
    }
    delay(50);  // Petit délai pour éviter une exécution trop rapide
}

// Fonction pour lire les entrées du PCF8574
void lireI2C() {
    Wire.requestFrom(PCF_ADDRESS, 1);
    if (Wire.available()) {
        byte data = Wire.read();
    }
}

// Fonction pour contrôler le vérin en fonction de la commande CRSF
void controlVerin() {
    int valeurCommande = crsf.getChannel(1);  

    Serial.print("Valeur Canal 2 : ");
    Serial.println(valeurCommande);

    byte valeurPCF = 0b00000000; // Par défaut, toutes les broches en entrée

    if (valeurCommande > 1600) {
        valeurPCF = 0b00100000;  // Activer le vérin en avant
        Serial.println("Vérin avance (R) !");
    } 
    else if (valeurCommande < 1200) {
        valeurPCF = 0b01000000;  // Activer le vérin en arrière
        Serial.println("Vérin recule (L) !");
    } 

    // Envoyer la commande au PCF8574
    Wire.beginTransmission(PCF_ADDRESS);
    Wire.write(valeurPCF);
    Wire.endTransmission();


}

// Fonction pour afficher les bits d'une valeur
void afficheLes8bitsDeLaValeur(byte valeur) {
    for (int i = 7; i >= 0; i--) {
        Serial.print(bitRead(valeur, i));
    }
    Serial.println();
}
