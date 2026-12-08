WHENEVER SQLERROR EXIT SQL.SQLCODE
DECLARE
    PROCEDURE ajouter(nom VARCHAR2, definition VARCHAR2) IS
        existe NUMBER;
    BEGIN
        SELECT COUNT(*) INTO existe FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = 'EMPLOYES' AND COLUMN_NAME = nom;
        IF existe = 0 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE EMPLOYES ADD (' || nom || ' ' || definition || ')';
        END IF;
    END;
BEGIN
    ajouter('VOICE_TEMPLATE', 'VARCHAR2(1024 BYTE)');
    ajouter('VOICE_REFERENCE', 'CLOB');
END;
/
