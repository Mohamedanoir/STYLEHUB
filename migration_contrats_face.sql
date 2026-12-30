-- Exécuter dans le schéma qui contient EMPLOYES.
WHENEVER SQLERROR EXIT SQL.SQLCODE
DECLARE
    PROCEDURE ajouter_colonne(nom VARCHAR2, definition VARCHAR2) IS
        deja_presente NUMBER;
    BEGIN
        SELECT COUNT(*) INTO deja_presente FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = 'EMPLOYES' AND COLUMN_NAME = nom;
        IF deja_presente = 0 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE EMPLOYES ADD (' || nom || ' ' || definition || ')';
        END IF;
    END;
BEGIN
    ajouter_colonne('DATE_NAISSANCE', 'DATE');
    ajouter_colonne('FACE_TEMPLATE', 'VARCHAR2(768 BYTE)');
    ajouter_colonne('FACE_REFERENCE', 'VARCHAR2(4000 BYTE)');
END;
/
