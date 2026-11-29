# Fashionova Articles CRUD Oracle

Module Qt Widgets/Qt SQL Articles, présent dans la branche d'intégration STYLEHUB.

## Ouvrir et compiler

1. Ouvrir `Fashionova_Articles.pro` dans Qt Creator.
2. Sélectionner Qt 6.11.2 MinGW 64-bit (ou un kit Qt 6 compatible avec QODBC).
3. Configurer le projet, puis Build (`Ctrl+B`) et Run (`Ctrl+R`).

## Connexion Oracle

La connexion reste en QODBC. Elle utilise le DSN `Source_Projet2`, comme l'application principale. Le programme demande le mot de passe `FASHIONOVA_USER` au démarrage, ou peut le lire depuis les variables d'environnement dans Qt Creator, sous Projects > Run > Environment:

- `FASHIONOVA_ODBC_DSN` (par défaut `Source_Projet2`)
- `FASHIONOVA_DB_USER` (par défaut `FASHIONOVA_USER`)
- `FASHIONOVA_DB_PASSWORD` (à renseigner localement)

Le schéma unifié `../fashionova_oracle_unifie.sql` crée les modules du groupe et les données Articles de démonstration. Il est destiné à un schéma vide et se lance avec F5 depuis SQL Developer.
