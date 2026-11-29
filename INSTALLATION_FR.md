# Installation de Fashionova

## 1. Préparer le schéma Oracle

Dans SQL Developer, connecte-toi avec `SYSTEM` et exécute les commandes suivantes. Remplace le mot de passe par celui que tu veux utiliser dans l'application :

```sql
ALTER USER FASHIONOVA_USER IDENTIFIED BY "TonMotDePasse" ACCOUNT UNLOCK;
ALTER USER FASHIONOVA_USER DEFAULT TABLESPACE USERS QUOTA 100M ON USERS;
GRANT CREATE SESSION, CREATE TABLE, CREATE SEQUENCE, CREATE TRIGGER TO FASHIONOVA_USER;
```

## 2. Créer les tables et les données de démonstration

Dans SQL Developer, ouvre une connexion **FASHIONOVA_USER**, puis lance `export_fashionova_groupe_complet.sql` avec **Run Script (F5)**. Le script crée les tables, séquences, relations et données de démonstration.

Le script est destiné à un schéma vide. Il ne supprime pas les tables existantes.

## 3. Configurer ODBC

Dans l'administrateur ODBC 64 bits, crée ou modifie un DSN système nommé `fashionnova` qui pointe vers le même hôte/service Oracle que SQL Developer. Le projet Qt est 64 bits et utilise ce DSN. Pour choisir un autre nom, définis `FASHIONOVA_ODBC_DSN`.

## 4. Lancer l'application

L'application demande le mot de passe Oracle au démarrage. L'utilisateur est `FASHIONOVA_USER`. Le mot de passe n'est pas enregistré dans les sources. Tu peux aussi le fournir via la variable d'environnement `FASHIONOVA_DB_PASSWORD`; pour modifier le DSN, utilise `FASHIONOVA_ODBC_DSN`.

Les pages Articles, Clients, Employés, Commandes, Maquettes et Machines lisent et modifient les tables Oracle.

