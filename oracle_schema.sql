-- FashioNova : ajout du module Machines au schéma commun EXISTANT.
-- Se connecter dans SQL Developer avec fashionova_user, puis exécuter avec F5.
-- Aucun DROP, aucun changement dans les tables des collègues, aucune donnée écrasée.
-- Arrêter les écritures Machines pendant cette préparation et une éventuelle importation.
-- Oracle valide les DDL indépendamment du COMMIT final : sauvegarder avant migration.
SET SERVEROUTPUT ON;
SET DEFINE OFF;
WHENEVER SQLERROR EXIT SQL.SQLCODE ROLLBACK;

BEGIN
    IF USER <> 'FASHIONOVA_USER' THEN
        RAISE_APPLICATION_ERROR(-20001, 'Connexion requise : fashionova_user sur la base commune du groupe.');
    END IF;
END;
/

DECLARE
    PROCEDURE creer_si_absente(p_table VARCHAR2, p_ddl VARCHAR2) IS
        n NUMBER;
    BEGIN
        SELECT COUNT(*) INTO n FROM USER_TABLES WHERE TABLE_NAME = p_table;
        IF n = 0 THEN
            EXECUTE IMMEDIATE p_ddl;
            DBMS_OUTPUT.PUT_LINE('Table ajoutée : ' || p_table);
        ELSE
            DBMS_OUTPUT.PUT_LINE('Table conservée : ' || p_table);
        END IF;
    END;
    PROCEDURE compteur_si_absent(p_col VARCHAR2, p_type VARCHAR2) IS
        n NUMBER;
    BEGIN
        SELECT COUNT(*) INTO n FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = 'MACHINES' AND COLUMN_NAME = p_col;
        IF n = 0 THEN
            EXECUTE IMMEDIATE 'ALTER TABLE MACHINES ADD (' || p_col || ' ' || p_type || ' DEFAULT 0 NOT NULL)';
        END IF;
    END;
    PROCEDURE agrandir_texte(p_col VARCHAR2, p_longueur NUMBER) IS
        t VARCHAR2(128);
        n NUMBER;
    BEGIN
        SELECT DATA_TYPE, CHAR_LENGTH INTO t, n FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = 'MACHINES' AND COLUMN_NAME = p_col;
        IF t = 'VARCHAR2' AND n < p_longueur THEN
            EXECUTE IMMEDIATE 'ALTER TABLE MACHINES MODIFY (' || p_col || ' VARCHAR2(' ||
                TO_CHAR(p_longueur, 'FM9990') || ' CHAR))';
        END IF;
    END;
BEGIN
    creer_si_absente('MACHINES', q'[CREATE TABLE MACHINES (
        ID_MACHINE NUMBER(10) CONSTRAINT PK_MACHINES PRIMARY KEY,
        NOM_MACHINE VARCHAR2(200 CHAR) NOT NULL,
        TYPE_MACHINE VARCHAR2(60 CHAR),
        ETAT VARCHAR2(30 CHAR),
        DATE_PROCHAINE_MAINTENANCE DATE,
        PHOTO VARCHAR2(1000 CHAR),
        HEURES_FONCTIONNEMENT NUMBER(10,2) DEFAULT 0 NOT NULL,
        PIECES_PRODUITES NUMBER(10) DEFAULT 0 NOT NULL,
        HEURES_ARRET NUMBER(10,2) DEFAULT 0 NOT NULL
    )]');
    compteur_si_absent('HEURES_FONCTIONNEMENT', 'NUMBER(10,2)');
    compteur_si_absent('PIECES_PRODUITES', 'NUMBER(10)');
    compteur_si_absent('HEURES_ARRET', 'NUMBER(10,2)');
    agrandir_texte('NOM_MACHINE', 200);
    agrandir_texte('TYPE_MACHINE', 60);
    creer_si_absente('RELEVE_MACHINE', q'[CREATE TABLE RELEVE_MACHINE (
        ID_RELEVE NUMBER(10) CONSTRAINT PK_RELEVE_MACHINE PRIMARY KEY,
        ID_MACHINE NUMBER(10) NOT NULL,
        DATE_RELEVE VARCHAR2(10) NOT NULL,
        HEURES_PLANIFIEES NUMBER(10,2) NOT NULL,
        HEURES_FONCTIONNEMENT NUMBER(10,2) NOT NULL,
        HEURES_ARRET NUMBER(10,2) NOT NULL,
        QUANTITE_PRODUITE NUMBER(10) NOT NULL,
        OBJECTIF_PRODUCTION NUMBER(10) NOT NULL,
        CAUSE_ARRET VARCHAR2(1000 CHAR),
        CONSTRAINT UQ_RELEVE_MACHINE_DATE UNIQUE(ID_MACHINE, DATE_RELEVE),
        CONSTRAINT FK_RELEVE_MACHINE FOREIGN KEY(ID_MACHINE) REFERENCES MACHINES(ID_MACHINE) ON DELETE CASCADE
    )]');
    creer_si_absente('MAINTENANCE', q'[CREATE TABLE MAINTENANCE (
        ID_MAINTENANCE NUMBER(10) CONSTRAINT PK_MAINTENANCE PRIMARY KEY,
        ID_MACHINE NUMBER(10) NOT NULL,
        DATE_PREVUE VARCHAR2(10) NOT NULL,
        TYPE_INTERVENTION VARCHAR2(30 CHAR) NOT NULL,
        PRIORITE NUMBER(2) NOT NULL,
        DUREE_ESTIMEE_HEURES NUMBER(10,2) NOT NULL,
        STATUT VARCHAR2(30 CHAR) NOT NULL,
        DESCRIPTION VARCHAR2(1000 CHAR),
        DATE_REALISEE VARCHAR2(10),
        DUREE_REELLE_HEURES NUMBER(10,2) DEFAULT 0,
        COUT NUMBER(12,2) DEFAULT 0,
        CONSTRAINT FK_MAINTENANCE_MACHINE FOREIGN KEY(ID_MACHINE) REFERENCES MACHINES(ID_MACHINE) ON DELETE CASCADE
    )]');
END;
/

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

-- Contrôler les tables déjà présentes : ne pas convertir leurs données implicitement.
DECLARE
    PROCEDURE verifier_col(p_table VARCHAR2, p_col VARCHAR2, p_type VARCHAR2, p_len NUMBER DEFAULT NULL) IS
        t VARCHAR2(128);
        taille NUMBER;
    BEGIN
        SELECT DATA_TYPE, CHAR_LENGTH INTO t, taille FROM USER_TAB_COLUMNS
        WHERE TABLE_NAME = p_table AND COLUMN_NAME = p_col;
        IF t <> p_type OR (p_len IS NOT NULL AND taille < p_len) THEN
            RAISE_APPLICATION_ERROR(-20002, 'Colonne incompatible : ' || p_table || '.' || p_col || '. Comparer le schéma avant migration.');
        END IF;
    EXCEPTION WHEN NO_DATA_FOUND THEN
        RAISE_APPLICATION_ERROR(-20003, 'Colonne manquante : ' || p_table || '.' || p_col);
    END;
BEGIN
    verifier_col('MACHINES', 'ID_MACHINE', 'NUMBER');
    verifier_col('MACHINES', 'NOM_MACHINE', 'VARCHAR2', 200);
    verifier_col('MACHINES', 'TYPE_MACHINE', 'VARCHAR2', 60);
    verifier_col('MACHINES', 'ETAT', 'VARCHAR2', 30);
    verifier_col('MACHINES', 'DATE_PROCHAINE_MAINTENANCE', 'DATE');
    verifier_col('MACHINES', 'HEURES_FONCTIONNEMENT', 'NUMBER');
    verifier_col('MACHINES', 'PIECES_PRODUITES', 'NUMBER');
    verifier_col('MACHINES', 'HEURES_ARRET', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'ID_RELEVE', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'ID_MACHINE', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'DATE_RELEVE', 'VARCHAR2', 10);
    verifier_col('RELEVE_MACHINE', 'HEURES_PLANIFIEES', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'HEURES_FONCTIONNEMENT', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'HEURES_ARRET', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'QUANTITE_PRODUITE', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'OBJECTIF_PRODUCTION', 'NUMBER');
    verifier_col('RELEVE_MACHINE', 'CAUSE_ARRET', 'VARCHAR2', 1000);
    verifier_col('MAINTENANCE', 'ID_MAINTENANCE', 'NUMBER');
    verifier_col('MAINTENANCE', 'ID_MACHINE', 'NUMBER');
    verifier_col('MAINTENANCE', 'DATE_PREVUE', 'VARCHAR2', 10);
    verifier_col('MAINTENANCE', 'TYPE_INTERVENTION', 'VARCHAR2', 30);
    verifier_col('MAINTENANCE', 'PRIORITE', 'NUMBER');
    verifier_col('MAINTENANCE', 'DUREE_ESTIMEE_HEURES', 'NUMBER');
    verifier_col('MAINTENANCE', 'STATUT', 'VARCHAR2', 30);
    verifier_col('MAINTENANCE', 'DESCRIPTION', 'VARCHAR2', 1000);
    verifier_col('MAINTENANCE', 'DATE_REALISEE', 'VARCHAR2', 10);
    verifier_col('MAINTENANCE', 'DUREE_REELLE_HEURES', 'NUMBER');
    verifier_col('MAINTENANCE', 'COUT', 'NUMBER');
END;
/

-- Séquences : conserver celles qui existent, créer les absentes au-delà des IDs actuels.
-- Si une séquence est en retard après import, l'avancer sans supprimer l'objet (Oracle 11g+).
DECLARE
    PROCEDURE assurer_sequence(p_nom VARCHAR2, p_table VARCHAR2, p_id VARCHAR2) IS
        n NUMBER;
        maximum NUMBER;
        valeur NUMBER;
        pas NUMBER;
    BEGIN
        EXECUTE IMMEDIATE 'SELECT NVL(MAX(' || p_id || '),0) FROM ' || p_table INTO maximum;
        SELECT COUNT(*) INTO n FROM USER_SEQUENCES WHERE SEQUENCE_NAME = p_nom;
        IF n = 0 THEN
            EXECUTE IMMEDIATE 'CREATE SEQUENCE ' || p_nom || ' START WITH ' ||
                TO_CHAR(maximum + 1, 'FM9999999999999999999999999990') || ' INCREMENT BY 1 NOCACHE NOCYCLE';
        ELSE
            EXECUTE IMMEDIATE 'SELECT ' || p_nom || '.NEXTVAL FROM DUAL' INTO valeur;
            IF valeur < maximum THEN
                pas := maximum - valeur;
                EXECUTE IMMEDIATE 'ALTER SEQUENCE ' || p_nom || ' INCREMENT BY ' ||
                    TO_CHAR(pas, 'FM9999999999999999999999999990');
                BEGIN
                    EXECUTE IMMEDIATE 'SELECT ' || p_nom || '.NEXTVAL FROM DUAL' INTO valeur;
                EXCEPTION WHEN OTHERS THEN
                    EXECUTE IMMEDIATE 'ALTER SEQUENCE ' || p_nom || ' INCREMENT BY 1';
                    RAISE;
                END;
                EXECUTE IMMEDIATE 'ALTER SEQUENCE ' || p_nom || ' INCREMENT BY 1';
            END IF;
        END IF;
    END;
BEGIN
    assurer_sequence('SEQ_RELEVE_MACHINE', 'RELEVE_MACHINE', 'ID_RELEVE');
    assurer_sequence('SEQ_MAINTENANCE', 'MAINTENANCE', 'ID_MAINTENANCE');
END;
/

COMMIT;
SELECT USER AS UTILISATEUR, SYS_CONTEXT('USERENV', 'DB_NAME') AS BASE_ORACLE,
       SYS_CONTEXT('USERENV', 'SERVICE_NAME') AS SERVICE_ORACLE FROM DUAL;
SELECT TABLE_NAME FROM USER_TABLES
WHERE TABLE_NAME IN ('MACHINES', 'RELEVE_MACHINE', 'MAINTENANCE') ORDER BY TABLE_NAME;
PROMPT Module Machines préparé dans la base commune. Aucune donnée de démonstration ajoutée.
