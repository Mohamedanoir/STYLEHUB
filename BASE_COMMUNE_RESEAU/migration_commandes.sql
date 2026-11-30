-- Lancer dans le schema Oracle commun, apres la creation de COMMANDES.
DECLARE
    PROCEDURE ajouter_colonne(nom VARCHAR2, definition VARCHAR2) IS
        presente NUMBER;
    BEGIN
        SELECT COUNT(*) INTO presente
        FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = 'COMMANDES' AND COLUMN_NAME = nom;
        IF presente = 0 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE COMMANDES ADD (' || nom || ' ' || definition || ')';
        END IF;
    END;
BEGIN
    ajouter_colonne('DATE_LIVRAISON_ESTIMEE', 'DATE');
    ajouter_colonne('ARTICLE', 'VARCHAR2(200)');
    ajouter_colonne('TELEPHONE', 'VARCHAR2(30)');
    ajouter_colonne('NOM_CONTACT', 'VARCHAR2(100 CHAR)');
END;
/
