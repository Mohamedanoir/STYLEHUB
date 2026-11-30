-- A exécuter dans le schéma Oracle utilisé par l'application,
-- après la création de la table MAQUETTES.
DECLARE
    PROCEDURE ajouter_colonne(nom VARCHAR2, definition VARCHAR2) IS
        presente NUMBER;
    BEGIN
        SELECT COUNT(*) INTO presente
        FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = 'MAQUETTES' AND COLUMN_NAME = nom;

        IF presente = 0 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE MAQUETTES ADD (' || nom || ' ' || definition || ')';
        END IF;
    END;
BEGIN
    ajouter_colonne('TOUR_POITRINE', 'NUMBER(6,2)');
    ajouter_colonne('TOUR_TAILLE', 'NUMBER(6,2)');
    ajouter_colonne('TOUR_HANCHES', 'NUMBER(6,2)');
    ajouter_colonne('TOUR_COU', 'NUMBER(6,2)');
    ajouter_colonne('LARGEUR_EPAULES', 'NUMBER(6,2)');
    ajouter_colonne('LONGUEUR_MANCHE', 'NUMBER(6,2)');
    ajouter_colonne('ENTREJAMBE', 'NUMBER(6,2)');
    ajouter_colonne('TOUR_TETE', 'NUMBER(6,2)');
    ajouter_colonne('VIDEO', 'VARCHAR2(255)');
    ajouter_colonne('NB_VUES', 'NUMBER DEFAULT 0');
END;
/
