-- =====================================================================
--  FashioNova - Module MAQUETTES : CREATION DE LA TABLE (pour tout le groupe)
--  Oracle 11g / 12c / 18c / 21c - SQL Developer : ouvrir ce fichier puis F5.
--
--  ORDRE IMPORTANT : la table EMPLOYES doit exister AVANT (clé étrangère
--  ID_EMPLOYE). Lancer d'abord le script du module Employés, puis celui-ci.
--
--  Colonnes dans le même ordre que dans l'application :
--  ... DESCRIPTION, ID_EMPLOYE, mesures (TOUR_...), VIDEO, NB_VUES
-- =====================================================================
SET SERVEROUTPUT ON;

-- 0) OPTIONNEL : supprimer l'ancienne table MAQUETTES (enlever les tirets).
--    ATTENTION : efface toutes les maquettes déjà enregistrées.
-- DROP TABLE MAQUETTES CASCADE CONSTRAINTS;

-- 1) Table MAQUETTES
CREATE TABLE MAQUETTES (
    ID_MAQUETTE       NUMBER          CONSTRAINT PK_MAQUETTES PRIMARY KEY,
    NOM_MAQUETTE      VARCHAR2(50)    NOT NULL,
    TYPE_MAQUETTE     VARCHAR2(30),
    DATE_DE_CREATION  DATE,
    STATUT            VARCHAR2(30),
    TAILLE            VARCHAR2(5),
    LARGEUR           NUMBER(6,2),
    LONGUEUR          NUMBER(6,2),
    DESCRIPTION       VARCHAR2(500),
    ID_EMPLOYE        NUMBER          NOT NULL,
    -- Mesures en cm selon le type (le formulaire n'affiche que celles du type choisi)
    TOUR_POITRINE     NUMBER(6,2),    -- Robe, Veste, T-shirt, Chemise homme
    TOUR_TAILLE       NUMBER(6,2),    -- Robe, Veste, Jupe, Pantalon
    TOUR_HANCHES      NUMBER(6,2),    -- Robe, Jupe, Pantalon
    TOUR_COU          NUMBER(6,2),    -- Chemise homme
    LARGEUR_EPAULES   NUMBER(6,2),    -- Veste, T-shirt, Chemise homme
    LONGUEUR_MANCHE   NUMBER(6,2),    -- Veste, T-shirt, Chemise homme
    ENTREJAMBE        NUMBER(6,2),    -- Pantalon
    TOUR_TETE         NUMBER(6,2),    -- Chapeau
    VIDEO             VARCHAR2(255),  -- chemin de la vidéo de présentation
    NB_VUES           NUMBER DEFAULT 0,
    CONSTRAINT FK_MAQUETTES_EMPLOYE FOREIGN KEY (ID_EMPLOYE) REFERENCES EMPLOYES (ID_EMPLOYE),
    CONSTRAINT CK_MAQUETTES_TYPE CHECK (TYPE_MAQUETTE IN
        ('Robe', 'Veste', 'Jupe', 'Pantalon', 'T-shirt', 'Chapeau', 'Chemise homme')),
    CONSTRAINT CK_MAQUETTES_TAILLE CHECK (TAILLE IN ('XS', 'S', 'M', 'L', 'XL'))
);

-- 2) Données de test (seulement si EMPLOYES contient au moins un employé).
--    Statuts : 'En cours', 'Validée', 'En attente' (UNISTR : accent correct quel que soit l'encodage).
DECLARE
    v_emp     NUMBER;
    v_validee VARCHAR2(30) := UNISTR('Valid\00E9e');
BEGIN
    SELECT MIN(ID_EMPLOYE) INTO v_emp FROM EMPLOYES;
    IF v_emp IS NULL THEN
        DBMS_OUTPUT.PUT_LINE('EMPLOYES est vide : ajoutez un employé puis relancez la partie 2.');
        RETURN;
    END IF;

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_POITRINE, TOUR_TAILLE, TOUR_HANCHES)
    VALUES (1, 'Robe de soiree', 'Robe', TRUNC(SYSDATE) - 12, 'En cours', 'M', 45, 140,
            'Robe longue en satin', v_emp, 88, 68, 94);

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_POITRINE, TOUR_TAILLE,
                           LARGEUR_EPAULES, LONGUEUR_MANCHE)
    VALUES (2, 'Veste en lin', 'Veste', TRUNC(SYSDATE) - 30, v_validee, 'L', 52, 70,
            'Veste ete coupe droite', v_emp, 96, 84, 44, 62);

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_TAILLE, TOUR_HANCHES)
    VALUES (3, 'Jupe plissee', 'Jupe', TRUNC(SYSDATE) - 3, 'En attente', 'S', 36, 60,
            'Jupe midi plissee', v_emp, 64, 90);

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_TAILLE, TOUR_HANCHES, ENTREJAMBE)
    VALUES (4, 'Pantalon moderne', 'Pantalon', TRUNC(SYSDATE) - 5, v_validee, 'L', 45, 105,
            'Pantalon moderne homme', v_emp, 80, 100, 78);

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_POITRINE, LARGEUR_EPAULES, LONGUEUR_MANCHE)
    VALUES (5, 'T-shirt classique', 'T-shirt', TRUNC(SYSDATE) - 1, 'En cours', 'M', 48, 70,
            'T-shirt coton col rond', v_emp, 92, 44, 20);

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_TETE)
    VALUES (6, 'Chapeau de paille', 'Chapeau', TRUNC(SYSDATE) - 9, 'En attente', 'M', 30, 30,
            'Chapeau d ete', v_emp, 57);

    INSERT INTO MAQUETTES (ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, DATE_DE_CREATION, STATUT, TAILLE,
                           LARGEUR, LONGUEUR, DESCRIPTION, ID_EMPLOYE, TOUR_COU, TOUR_POITRINE,
                           LARGEUR_EPAULES, LONGUEUR_MANCHE)
    VALUES (7, 'Chemise blanche', 'Chemise homme', TRUNC(SYSDATE) - 2, 'En cours', 'L', 50, 78,
            'Chemise homme en popeline', v_emp, 40, 100, 46, 64);

    COMMIT;
    DBMS_OUTPUT.PUT_LINE('Table MAQUETTES créée avec 7 maquettes (employé ' || v_emp || ').');
END;
/

-- 3) Vérification
SELECT column_id, column_name, data_type FROM user_tab_columns
WHERE table_name = 'MAQUETTES' ORDER BY column_id;

SELECT ID_MAQUETTE, NOM_MAQUETTE, TYPE_MAQUETTE, STATUT, ID_EMPLOYE FROM MAQUETTES ORDER BY ID_MAQUETTE;
