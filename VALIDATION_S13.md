# Validation individuelle S13 - Gestion des Machines

## Perimetre

Livraison du module Machines, de ses metiers, des sources serie Qt et du croquis
Arduino existant. La presentation collective dans l'application integree et
l'evaluation individuelle par le professeur restent a realiser par l'equipe.
La branche utilisee est `gestion-des-machines`. Le choix de Master ou d'une branche
d'integration doit suivre la consigne confirmee par le professeur.

## Parcours de demonstration

1. Ouvrir GestionMachines.pro et compiler avec le kit Qt 6.7.3 MinGW 64 bits.
2. Se connecter a la base commune et verifier les memes machines dans SQL Developer.
3. Ajouter une machine de test, rechercher son nom, modifier un champ, relancer
   l'application et verifier la persistance. Supprimer seulement la machine de test.
4. Executer migration_photos_machines.sql si la base Oracle ne possede pas PHOTO.
   Choisir une image, cliquer Ajouter ou Modifier, relancer et verifier la photo.
   Verifier aussi le chemin PHOTO dans MACHINES.
5. Montrer les propositions de maintenance, appliquer un planning apres confirmation
   et controler les dates dans MACHINES et les lignes MAINTENANCE apres rechargement.
6. Rechercher une machine, exporter le PDF et verifier que le document contient
   toutes les machines, le logo, les compteurs et un tableau lisible.
7. Televerser le croquis UNO et verifier les deux cartes : bienvenue et ouverture
   pour l'UID configure, refus et porte fermee pour une carte inconnue.
8. Pour presenter la presence Oracle et la notification RFID de l'application
   integree, utiliser ce projet integre : cette logique n'est pas branchee dans
   le main() du module Machines individuel fourni ici.

## Preuves et limites

La presence du code ne constitue pas une preuve d'execution sur Oracle ou du
mouvement du montage physique. Les resultats de compilation et de verification
realises pendant la preparation sont consignes dans le compte rendu de livraison.
Aucune validation materielle ni modification de la base Oracle n'est effectuee
par les commandes de construction de ce depot.

Les photos sont copiees dans un dossier gere et leur chemin est enregistre dans
PHOTO. Les fichiers restent sur le PC ou le dossier partage configure ; ce ne sont
pas des images binaires stockees dans Oracle. L'autorisation du servo decidee par
Qt reste une evolution distincte non annoncee comme terminee.
Le livrable contient uniquement le script de preparation Machines ; le schema
complet de l'equipe est gere dans le projet d'integration.

## Controles executes pendant la preparation

- qmake Qt 6.7.3 + MinGW 11.2 64 bits : compilation Release et edition de liens reussies.
- CMake avec le meme kit : configuration et compilation Release reussies.
- Arduino Builder 1.8.19, arduino:avr:uno, bibliotheques locales : verification reussie.
  Programme : 13 670 / 32 256 octets (42 %). RAM statique : 750 / 2 048 octets (36 %).
- PDF : export reel teste avec 10 machines, 75 machines et une liste vide, meme avec recherche active.
  Identifiants complets, noms de 200 caracteres, dates sur la meme page, en-tetes et pagination verifies.
- Aucun script Oracle ni televersement du montage effectue par la validation automatique.
- L'utilisateur a confirme l'ajout TEST S13, sa modification, sa recherche et sa conservation apres redemarrage.
- Les essais du planning sur Oracle et du montage materiel restent a effectuer sur le PC de demonstration.

## Harmonisation de l'interface avec l'integration

Reference locale : STYLEHUB-integration-machines-apercu, navigation commune de
CommandesPage::creerNavigation et page MachinesModulePage. L'image de navigation,
les icones dessinees, les dimensions du menu et les styles de cartes ont ete repris.
Le formulaire Machines conserve ses controles et ses fonctions metier.
Le module individuel n'ajoute pas le login ni les modules des autres membres :
Deconnexion ferme sa fenetre et les autres entrees affichent les pages reservees.

Verification isolee sur SQLite en memoire : recherche synchronisee entre les deux
champs, selection d'une ligne, repli du menu, affichage du message et fermeture.
Le rendu a ete compare a la construction de reference de la page integree.
La fenetre a ete controlee a 1540 x 960 et 1180 x 720 avec defilement.
Le code de connexion, les requetes CRUD, le planning et le calcul de performance
n'ont pas ete modifies pour cet ajustement visuel.

## Correction de la conservation des photos

Lecture et ecriture de PHOTO ajoutees pour Oracle ; migration additive preparee.
Les anciennes bases restent lisibles sans PHOTO, mais une sauvegarde avec image
explique clairement qu'il faut executer la migration avant de reessayer.
Les fichiers sont copies de facon atomique dans photos/machines du dossier de
l'application (ou FASHIONOVA_PHOTO_DIR). Le nom base sur le contenu evite les
collisions entre images de meme nom et les copies identiques inutiles.
La selection d'une photo reste a valider par Ajouter ou Modifier.

Test isole avec une base SQLite sur disque : ajout, fermeture/reouverture,
suppression du fichier source de test, remplacement, modification d'un autre
champ, relecture des couleurs, rejet d'une image invalide, photo vide et
connexion fermee. Ces tests ont reussi. Aucune suppression de photo utilisateur.
La migration et les liaisons de parametres ODBC restent a verifier sur Oracle ;
aucune migration n'a ete executee dans la base de l'equipe depuis cette session.

## Pagination PDF et regression finale

Le document est construit page par page apres mesure de chaque ligne. Une machine
reste entiere sur une page ; le logo, les totaux et les titres du tableau sont
repetes. La colonne ID est elargie et ne coupe plus l'identifiant. Les noms longs
reviennent a la ligne dans leur cellule. Le fichier reste ecrit de facon atomique.

Controles reussis sur Qt 6.7.3 MinGW :
- 10 machines : une page ; 75 machines avec noms longs : 21 pages ; liste vide : une page.
- Recherche active sur une seule ligne : l'export contient toujours l'inventaire complet.
- Les identifiants, noms complets et dates sont retrouves sur la meme page.
- Les pages sont rendues et controlees ; aucune sortie de texte hors des marges.
- Une seconde lecture avec pypdf et pdfplumber confirme le contenu et les positions.
- CRUD, refus d'un nom vide, performances attendues a 90 et 45 pour cent,
  priorites de maintenance, week-ends, conflits par type et capacite de huit heures.
- Enregistrement d'un planning et annulation integrale si une machine manque,
  puis suppression de la machine de test et de son historique, sur SQLite prive.

Les tests n'utilisent pas les donnees Oracle de l'equipe. La boite de choix du
chemin est remplacee par un chemin de test ; le moteur d'export reel est exerce.
Les essais d'ajout, modification, recherche et redemarrage dans l'application
ont ete confirmes par l'utilisateur ; le montage reste debranche pour cette seance.
Reproduction : tests/README.md.
