# Installation de Fashionova

## 1. Préparer le schéma Oracle

Dans SQL Developer, connecte-toi avec `SYSTEM` et exécute les commandes suivantes. Remplace le mot de passe par celui que tu veux utiliser dans l'application :

```sql
ALTER USER FASHIONOVA_USER IDENTIFIED BY "TonMotDePasse" ACCOUNT UNLOCK;
ALTER USER FASHIONOVA_USER DEFAULT TABLESPACE USERS QUOTA 100M ON USERS;
GRANT CREATE SESSION, CREATE TABLE, CREATE SEQUENCE, CREATE TRIGGER TO FASHIONOVA_USER;
```

## 2. Créer les tables et les données de démonstration

Dans SQL Developer, ouvre une connexion **FASHIONOVA_USER**, puis lance `fashionova_oracle_unifie.sql` avec **Run Script (F5)**. Le script crée les tables, séquences, relations et données de démonstration.

Le script est destiné à un schéma vide. Il ne supprime pas les tables existantes.

Après le script unifié, exécute aussi `migration_commandes.sql` et `migration_maquettes_v18.sql` avec **Run Script (F5)** dans le même schéma `FASHIONOVA_USER`. Ces migrations ajoutent les colonnes attendues par les écrans Commandes et Maquettes dans les bases déjà créées; elles peuvent être relancées sans ajouter de doublons. Ne relance pas le script unifié sur un schéma déjà rempli.

## 3. Configurer ODBC

Dans l'administrateur ODBC 64 bits, crée ou modifie un DSN système nommé `fashionnova` qui pointe vers le même hôte/service Oracle que SQL Developer. Le projet Qt est 64 bits et utilise ce DSN. Pour choisir un autre nom, définis `FASHIONOVA_ODBC_DSN`.

## 4. Lancer l'application

L'utilisateur Oracle par défaut est `FASHIONOVA_USER`; l'application demande son mot de passe s'il n'est pas déjà configuré. Tu peux choisir un autre utilisateur avec `FASHIONOVA_DB_USER`, fournir le mot de passe via `FASHIONOVA_DB_PASSWORD` et changer le DSN avec `FASHIONOVA_ODBC_DSN`. Au démarrage, l'application vérifie les tables nécessaires dans le schéma avant d'ouvrir les modules.

Les pages Articles, Clients, Employés, Commandes, Maquettes et Machines lisent et modifient les tables Oracle.

