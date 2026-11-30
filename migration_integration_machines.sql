-- Pour le schéma commun déjà installé : exécuter avec F5 dans SQL Developer.
-- Ne pas exécuter les scripts complets de création sur une base qui contient déjà les tables.
-- DDL Oracle : sauvegarder avant migration ; aucun DROP ni réinitialisation ici.
SET SERVEROUTPUT ON;
WHENEVER SQLERROR EXIT SQL.SQLCODE ROLLBACK;
@@migration_commandes.sql
@@migration_maquettes_v18.sql
@@migration_employes.sql
@@migration_machines.sql
COMMIT;
PROMPT Préparation de l'intégration terminée.
