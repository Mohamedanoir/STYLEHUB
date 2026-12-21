# Conservation des photos des machines

1. Fermer le module Machines. Dans SQL Developer, ouvrir
   `migration_photos_machines.sql` sur le compte `fashionova_user` de la base
   commune et executer avec **F5**. Le script ajoute PHOTO si elle manque et
   conserve les lignes existantes. Il peut etre relance.
2. Compiler le projet `GestionMachines.pro` puis lancer cette version.
3. Pour une machine existante : selectionner sa ligne, choisir une photo avec
   le crayon ou le bouton +, puis cliquer **Modifier**. Pour une nouvelle machine,
   choisir la photo puis cliquer **Ajouter**.
4. Relancer l'application et selectionner la machine : la photo doit reapparaitre.

Les anciennes images qui n'avaient jamais ete enregistrees doivent etre choisies
une nouvelle fois. La selection seule affiche un apercu sans valider le formulaire.

Le fichier est copie dans `photos/machines` du dossier de donnees FashioNova de
l'utilisateur. Le chemin de cette copie est enregistre dans PHOTO. Deplacer ou
supprimer l'original apres une sauvegarde reussie ne supprime pas la copie.
Conserver le dossier photos lors des sauvegardes ; Oracle ne contient que le
chemin. Pour plusieurs PC, definir `FASHIONOVA_PHOTO_DIR` avec le meme dossier
partage accessible par tous. Un chemin local sur le premier PC n'est pas partage
automatiquement avec les autres postes.

Formats du selecteur : PNG, JPG, JPEG et BMP. Maximum 10 Mo et 32 megapixels.
Aucune commande Oracle de modification de schema n'est executee automatiquement
au demarrage de l'application.
