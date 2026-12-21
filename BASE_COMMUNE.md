# Connexion Oracle du module Machines

Le module utilise QODBC 64 bits et le compte `fashionova_user`.
Le nom de source ODBC est saisi au lancement et memorise localement.
Le mot de passe est saisi localement ou fourni par `FASHIONOVA_DB_PASSWORD` ;
il n'est pas enregistre dans le depot. `FASHIONOVA_ORACLE_DSN` fixe facultativement
le nom de la source. Tous les PC doivent viser le meme serveur et le meme service.

## Preparation

Examiner `oracle_schema.sql`, puis l'executer avec F5 dans SQL Developer sur
la connexion commune. Ce script est limite a MACHINES, RELEVE_MACHINE,
MAINTENANCE et leurs sequences. Il conserve les donnees existantes et refuse
les colonnes incompatibles. Les DDL Oracle valident implicitement leurs changements.
Aucun script complet des modules des collegues n'est requis pour livrer Machines.
Le demarrage de l'application verifie le schema sans executer de DDL.

## Controle de la connexion

SELECT USER, SYS_CONTEXT('USERENV','DB_NAME') AS BASE,
       SYS_CONTEXT('USERENV','SERVICE_NAME') AS SERVICE FROM DUAL;
SELECT ID_MACHINE, NOM_MACHINE, ETAT, DATE_PROCHAINE_MAINTENANCE
FROM MACHINES ORDER BY ID_MACHINE;

Comparer les machines avec l'application. Les donnees du compte personnel
FASHIONOVA ne sont pas transferees automatiquement vers fashionova_user.
Un transfert doit conserver les cles et leurs references et etre examine a part.

Les anciennes connexions peuvent devenir invalides apres une coupure reseau
ou serveur (ORA-03114). Retablir le serveur/reseau, puis relancer l'application.

## Mode de demonstration local

FASHIONOVA_DB_DRIVER=SQLITE active explicitement la base locale de demonstration.
Ce mode n'est pas la base commune Oracle et ses donnees ne sont pas partagees.
