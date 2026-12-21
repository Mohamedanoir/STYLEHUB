# Prototype Arduino individuel

Ouvrir `Test_lcd2/Test_lcd2.ino` dans Arduino IDE et selectionner Arduino UNO.
Bibliotheques : MFRC522 (miguelbalboa), hd44780 (Bill Perry), Servo.
Moniteur serie : 9600 bauds. Fermer Qt avant de televerser ou d'ouvrir le moniteur.

| Composant | Connexion |
|---|---|
| RC522 SDA/SS | D10 |
| RC522 SCK / MOSI / MISO | D13 / D11 / D12 |
| RC522 RST | D9 |
| RC522 alimentation | 3,3 V et GND ; IRQ inutilise |
| LCD I2C SDA / SCL | A4 / A5 |
| LCD alimentation | 5 V et GND ; cavalier de retroeclairage en place |
| Servo signal | D3 |
| Servo alimentation | alimentation regulee adaptee au servo, masse commune avec UNO |

Les entrees du RC522 doivent recevoir des niveaux compatibles 3,3 V ; utiliser
une adaptation des signaux SS, SCK, MOSI et RST depuis l'UNO 5 V.
Avec une alimentation externe pour le servo et l'UNO sur USB, relier les masses
sans relier ensemble les sorties +5 V des deux alimentations.

Le croquis fourni est le prototype autonome existant. L'UID de demonstration
est `95101207` ; il affiche Bienvenue Amir, ouvre a 90 degres pendant 3 secondes
puis revient a 0 degre. Une carte differente laisse le servo a 0 degre et affiche
Acces refuse. Aucun ajout de LED n'est prevu.

Protocole emis : `UID: <hexadecimal>` suivi d'une fin de ligne. `Arduino::lireDonnees`
reassemble les fragments USB jusqu'au caractere de fin de ligne et emet `ligneRecue`.
`envoyerLigne` prepare le sens Qt vers UNO, mais ce croquis ne traite pas ces commandes.
Les noms affiches par le croquis sont des textes de demonstration, pas des noms
obtenus depuis Oracle. Ce prototype ne constitue pas une serrure de production.

Diagnostic : une version RFID 0x00 ou 0xFF et une communication failure demandent
une verification de l'alimentation, du cablage et des contacts. Un LCD fonctionnel
ne prouve pas a lui seul la lecture RFID. Verifier la ligne UID dans le moniteur.
