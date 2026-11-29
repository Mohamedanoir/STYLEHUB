# Connexion Oracle

L'application utilise le DSN ODBC `fashionnova` et l'utilisateur Oracle `FASHIONOVA_USER` par défaut.
Si aucun mot de passe correspondant n'est enregistré, elle le demande au démarrage. Pour changer
l'utilisateur, définir `FASHIONOVA_DB_USER`; pour changer le DSN, définir `FASHIONOVA_ODBC_DSN`.
Le mot de passe peut aussi être fourni via `FASHIONOVA_DB_PASSWORD`. Les tables requises sont
vérifiées avant l'ouverture des modules.
