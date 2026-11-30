-- Pour la base existante du groupe : F5 dans FASHIONOVA_USER sur le serveur.
-- Ne pas lancer le script de creation initiale sur cette base.
SET DEFINE OFF;
SET SERVEROUTPUT ON;
WHENEVER SQLERROR EXIT SQL.SQLCODE ROLLBACK;
DECLARE
    n NUMBER;
    t VARCHAR2(128);
BEGIN
    IF USER <> 'FASHIONOVA_USER' THEN
        RAISE_APPLICATION_ERROR(-20001, 'Utilisez la connexion FASHIONOVA_USER du serveur.');
    END IF;
    SELECT COUNT(*) INTO n FROM USER_TABLES WHERE TABLE_NAME IN
      ('CLIENTS','EMPLOYES','ARTICLES','MACHINES','COMMANDES','CONTENIR','MAQUETTES');
    IF n <> 7 THEN
        RAISE_APPLICATION_ERROR(-20002, 'Tables principales manquantes : ne pas continuer.');
    END IF;
    SELECT DATA_TYPE INTO t FROM USER_TAB_COLUMNS
      WHERE TABLE_NAME='COMMANDES' AND COLUMN_NAME='ID_COMMANDE';
    IF t <> 'NUMBER' THEN
        RAISE_APPLICATION_ERROR(-20003, 'COMMANDES.ID_COMMANDE doit etre NUMBER pour ce code Qt. Aucune conversion automatique des donnees.');
    END IF;
    SELECT DATA_TYPE INTO t FROM USER_TAB_COLUMNS
      WHERE TABLE_NAME='CONTENIR' AND COLUMN_NAME='ID_COMMANDE';
    IF t <> 'NUMBER' THEN
        RAISE_APPLICATION_ERROR(-20004, 'CONTENIR.ID_COMMANDE doit etre NUMBER pour ce code Qt.');
    END IF;
END;
/
@@migration_commandes.sql
@@migration_maquettes_v18.sql
@@migration_employes.sql
@@migration_machines.sql
COMMIT;
PROMPT Migrations terminees. Les donnees existantes sont conservees.
