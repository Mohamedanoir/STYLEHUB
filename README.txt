FashioNova - Gestion des Machines - livraison individuelle S13

Ouvrir GestionMachines.pro dans Qt Creator (Qt 6.7.3 MinGW 64 bits),
executer qmake puis compiler. Modules requis : Widgets, Sql, Svg, SerialPort.
CMakeLists.txt est egalement fourni et declare les memes sources et modules.

Contenu
- src/machine.h, machine.cpp, machine.ui : modele, CRUD, interface,
  controles de saisie, statistiques, performance et planning de maintenance.
- src/connection.h et connection.cpp : connexion Oracle commune QODBC.
- src/arduino.h et arduino.cpp : reception serie par lignes et emission USB.
- arduino/Test_lcd2/Test_lcd2.ino : prototype UNO + RC522 + LCD I2C + SG90.
- resources/ et forms/ : images, icones, styles et formulaires Qt Designer.
- oracle_schema.sql : preparation incrementale du module Machines.
- BASE_COMMUNE.md : connexion, schema et transfert des anciennes donnees.
- VALIDATION_S13.md : parcours de demonstration et limites connues.

Interface harmonisee avec l'integration
La presentation reprend la page Machines de STYLEHUB-integration-machines-apercu :
menu commun de 208 px, meme image, memes icones et selection doree,
barre de recherche, bandeau, cartes, tableau et statistiques.
Le bouton menu replie la navigation. Dans ce module individuel, Deconnexion
ferme la fenetre ; les autres modules du menu restent des pages reservees.

Oracle
Utiliser un pilote Oracle ODBC 64 bits, la source ODBC du groupe et le compte
fashionova_user. La source est demandee au lancement puis memorisee ; le mot
de passe est demande localement et n'est pas enregistre dans ce depot.
FASHIONOVA_ORACLE_DSN et FASHIONOVA_DB_PASSWORD permettent une configuration
locale facultative. Les scripts SQL sont a examiner puis executer sur la
bonne connexion SQL Developer. Aucun script Oracle n'est lance par la livraison.

Metiers et PDF
Le planning propose des dates selon l'etat, le retard, les jours ouvrables
et les conflits par type. Son enregistrement utilise une transaction Oracle.
Le PDF relit toutes les machines en base, meme apres une recherche, et
contient le logo, les compteurs et un tableau au format A4 paysage. Les lignes
restent entieres, avec un en-tete repete et une numerotation des pages.
Les photos choisies sont copiees dans le dossier de l'application et leur chemin
est conserve dans MACHINES.PHOTO (Oracle) ou machine.Photo (SQLite). Executer
migration_photos_machines.sql sur une ancienne base Oracle. Voir PHOTOS.md.

Arduino
Les fichiers de communication sont disponibles et compiles. Le programme
individuel Machines n'instancie pas de controleur de presence RFID dans main().
La notification de presence realisee dans l'application integree se trouve
sur son propre projet ; elle n'est pas annoncee comme active dans cet executable.
Le croquis autonome compare l'UID a une valeur de demonstration, commande le
servo et le LCD. Il ne consulte pas Oracle et n'attend pas de reponse Qt.
Voir arduino/README.md pour le cablage et les essais.

Git
Branche individuelle : gestion-des-machines. Publication par commit/push.
Les constructions build*/ et les reglages Qt Creator locaux sont ignores.

Validation de regression PDF et metiers : voir tests/README.md.
