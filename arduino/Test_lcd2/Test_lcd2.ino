#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>

constexpr byte SS_PIN = 10;
constexpr byte RST_PIN = 9;
constexpr byte SERVO_PIN = 3;

// Garde ici l'UID de ta carte autorisee.
const String UID_AUTORISE = "95101207";

hd44780_I2Cexp lcd;
MFRC522 lecteur(SS_PIN, RST_PIN);
Servo porte;

void afficher(const char* ligne1, const char* ligne2)
{
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print(ligne1);

    lcd.setCursor(0, 1);
    lcd.print(ligne2);
}

void setup()
{
    Serial.begin(9600);

    int erreur = lcd.begin(16, 2);

    if (erreur != 0) {
        Serial.print("Erreur LCD : ");
        Serial.println(erreur);

        while (true) {
            delay(1000);
        }
    }

    lcd.backlight();

    SPI.begin();
    lecteur.PCD_Init();

    porte.attach(SERVO_PIN);
    porte.write(0);

    delay(300);
    lecteur.PCD_DumpVersionToSerial();

    afficher("FashionNova", "Approchez carte");
    Serial.println("Systeme pret.");
}

void loop()
{
    if (!lecteur.PICC_IsNewCardPresent()) return;
    if (!lecteur.PICC_ReadCardSerial()) return;

    String uid;
    uid.reserve(20);

    for (byte i = 0; i < lecteur.uid.size; ++i) {
        if (lecteur.uid.uidByte[i] < 0x10) {
            uid += '0';
        }

        uid += String(lecteur.uid.uidByte[i], HEX);
    }

    uid.toUpperCase();

    Serial.print("UID: ");
    Serial.println(uid);

    lecteur.PICC_HaltA();
    lecteur.PCD_StopCrypto1();

    if (uid == UID_AUTORISE) {
        Serial.println("Acces autorise.");

        afficher("Bienvenue Amir", "Acces autorise");

        porte.write(90);
        delay(3000);

        porte.write(0);
        afficher("Bienvenue Amir", "Porte fermee");
        delay(1000);
    } else {
        Serial.println("Acces refuse.");

        porte.write(0);
        afficher("Acces refuse", "Carte inconnue");
        delay(2000);
    }

    afficher("FashionNova", "Approchez carte");
}
