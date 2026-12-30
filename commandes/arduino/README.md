# Arduino et gestion des commandes StyleHub

## Installation

1. Ouvrir `StyleHubCommandes.ino` dans l’IDE Arduino et installer la bibliothèque **Keypad**.
2. Garder le câblage du clavier 4 × 4 indiqué dans le sketch : lignes sur D9, D8, D7, D6 ; colonnes sur D5, D4, D3, D2.
3. Relier les entrées REC, PLAYE et PLAYL du module ISD1820 respectivement aux broches D11, D12 et D13. Relier les LED verte et rouge aux sorties A0 et A1 avec une résistance en série, puis relier les masses ensemble.
4. Téléverser le sketch. Fermer le Moniteur série Arduino, puis dans StyleHub sélectionner le port COM de la carte et cliquer sur **Connecter**. La liaison est à 9600 bauds.

## Utilisation du clavier

Entrer le numéro numérique de la commande, sans `CMD-`, puis choisir une action :

- `D` : rechercher la commande. Une commande existante « En cours » allume la LED verte pendant 1,5 seconde ; une commande « Annulée » allume la rouge pendant 1,5 seconde. Une commande « Prête en atelier » déclenche l’ISD1820.
- `A` : passer une commande existante à « Prête en atelier » et jouer le message. Si elle est déjà prête, le message est joué sans nouvelle mise à jour.
- `B` : passer une commande existante à « En cours » et allumer brièvement la LED verte.
- `#` : passer une commande existante à « Annulée » et allumer brièvement la LED rouge.
- `C` : supprimer définitivement la commande sélectionnée, uniquement si son statut en base est « Annulée ».
- `*` : effacer le numéro saisi.

Chaque action qui modifie le statut est vérifiée dans la base Oracle avant l’allumage de la LED ou la lecture audio. Les changements sont aussi rafraîchis dans le tableau de l’application. Les commandes introuvables ne changent pas de statut et ne déclenchent pas le son.

Le contrôle manuel d’enregistrement R/S via le Moniteur série est possible uniquement quand StyleHub est déconnecté du port COM, car Windows ne permet pas aux deux applications d’ouvrir simultanément le même port.
