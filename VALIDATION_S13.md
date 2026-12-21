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
4. Selectionner une image et montrer l'apercu. Expliquer que le fichier est local
   et que cette version Oracle ne conserve pas le chemin de la photo.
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

Le stockage durable de PHOTO dans Oracle et l'autorisation du servo decidee par
Qt constituent des evolutions distinctes ; ils ne sont pas annonces comme termines.
Le livrable contient uniquement le script de preparation Machines ; le schema
complet de l'equipe est gere dans le projet d'integration.

## Controles executes pendant la preparation

- qmake Qt 6.7.3 + MinGW 11.2 64 bits : compilation Release et edition de liens reussies.
- CMake avec le meme kit : configuration et compilation Release reussies.
- Arduino Builder 1.8.19, arduino:avr:uno, bibliotheques locales : verification reussie.
  Programme : 13 670 / 32 256 octets (42 %). RAM statique : 750 / 2 048 octets (36 %).
- Lecture du code PDF : requete complete Database::all, logo et A4 paysage presents.
- Les scripts SQL n'ont pas ete executes ; le montage n'a pas ete televerse ni actionne.
- Les essais interactifs Oracle, PDF visuel et materiels restent a refaire sur le PC
  de demonstration avec la base et le montage connectes.
