-- Photos Machines : executer avec F5 sur le compte fashionova_user.
-- Ajout d'un chemin texte ; aucune machine ni autre table n'est supprimee.
SET SERVEROUTPUT ON;
SET DEFINE OFF;
WHENEVER SQLERROR EXIT SQL.SQLCODE ROLLBACK;
DECLARE
    n NUMBER;
    t VARCHAR2(128);
    taille NUMBER;
BEGIN
    IF USER <> 'FASHIONOVA_USER' THEN
        RAISE_APPLICATION_ERROR(-20001, 'Connexion requise : fashionova_user.');
    END IF;
    SELECT COUNT(*) INTO n FROM USER_TABLES WHERE TABLE_NAME='MACHINES';
    IF n=0 THEN
        RAISE_APPLICATION_ERROR(-20002, 'Table MACHINES absente : preparer le schema Machines avant les photos.');
    END IF;
    SELECT COUNT(*) INTO n FROM USER_TAB_COLUMNS WHERE TABLE_NAME='MACHINES' AND COLUMN_NAME='PHOTO';
    IF n=0 THEN
        EXECUTE IMMEDIATE 'ALTER TABLE MACHINES ADD (PHOTO VARCHAR2(1000 CHAR))';
        DBMS_OUTPUT.PUT_LINE('Colonne MACHINES.PHOTO ajoutee.');
    ELSE
        SELECT DATA_TYPE, CHAR_LENGTH INTO t, taille FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME='MACHINES' AND COLUMN_NAME='PHOTO';
        IF t='VARCHAR2' AND taille<1000 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE MACHINES MODIFY (PHOTO VARCHAR2(1000 CHAR))';
        ELSIF t NOT IN ('VARCHAR2','CLOB') THEN
            RAISE_APPLICATION_ERROR(-20003, 'PHOTO doit etre une colonne texte ; aucune conversion automatique realisee.');
        END IF;
        DBMS_OUTPUT.PUT_LINE('Colonne MACHINES.PHOTO conservee.');
    END IF;
END;
/
SELECT ID_MACHINE, NOM_MACHINE, PHOTO FROM MACHINES ORDER BY ID_MACHINE;
