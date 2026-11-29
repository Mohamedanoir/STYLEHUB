-- =====================================================================
--  FashioNova - Script Oracle unifie (11g / 12c / 18c / 21c)
--  Schema : fashionova_user
--  A executer avec F5 (Executer le script) dans SQL Developer.
--
--  Statut des modules
--    COMMANDES, CONTENIR, MAQUETTES : confirmes (non modifies)
--    CLIENTS, EMPLOYES               : modules reels integres
--    MACHINES, ARTICLES              : squelettes PROVISOIRES du groupe
--
--  Ordre de creation (parents avant enfants) :
--    EMPLOYES, CLIENTS, MACHINES -> MAQUETTES, ARTICLES, COMMANDES -> CONTENIR
-- =====================================================================
SET DEFINE OFF;

-- ---------------------------------------------------------------------
--  (OPTIONNEL) Remise a zero : decommenter UNIQUEMENT sur un schema de
--  test. Ordre inverse des cles etrangeres. Les erreurs ORA-00942 sont
--  sans gravite si les tables n'existent pas encore.
-- ---------------------------------------------------------------------
-- DROP TABLE CONTENIR   CASCADE CONSTRAINTS PURGE;
-- DROP TABLE COMMANDES  CASCADE CONSTRAINTS PURGE;
-- DROP TABLE ARTICLES   CASCADE CONSTRAINTS PURGE;
-- DROP TABLE MAQUETTES  CASCADE CONSTRAINTS PURGE;
-- DROP TABLE MACHINES   CASCADE CONSTRAINTS PURGE;
-- DROP TABLE CLIENTS    CASCADE CONSTRAINTS PURGE;
-- DROP TABLE EMPLOYES   CASCADE CONSTRAINTS PURGE;
-- DROP SEQUENCE FASHIONOVA_CLIENT_SEQ;
-- DROP SEQUENCE SEQ_EMPLOYES;

-- =====================================================================
--  1) EMPLOYES  (module Employes integre)
--     ID_EMPLOYE NUMBER est conserve pour la FK MAQUETTES.ID_EMPLOYE.
--     ID=1 reste l'administrateur initial; SEQ_EMPLOYES commence a 2.
-- =====================================================================
CREATE TABLE EMPLOYES (
    ID_EMPLOYE                  NUMBER          NOT NULL,
    NOM_EMPLOYE                 VARCHAR2(50)    NOT NULL,
    PRENOM_EMPLOYE              VARCHAR2(50)    NOT NULL,
    POSTE                       VARCHAR2(50),
    SALAIRE                     NUMBER(10,3)
                                CONSTRAINT CK_EMP_SALAIRE CHECK (SALAIRE >= 0),
    MOT_DE_PASSE                VARCHAR2(100)   NOT NULL,
    ETAT_PRESENCE               VARCHAR2(10)    DEFAULT 'ABSENT' NOT NULL,
    NB_TELECHARGEMENTS_CONTRAT  NUMBER(1)       DEFAULT 0 NOT NULL,
    CONSTRAINT PK_EMPLOYES PRIMARY KEY (ID_EMPLOYE),
    CONSTRAINT CK_EMP_PRESENCE
        CHECK (ETAT_PRESENCE IN ('PRESENT', 'ABSENT')),
    CONSTRAINT CK_EMP_CONTRAT_DL
        CHECK (NB_TELECHARGEMENTS_CONTRAT BETWEEN 0 AND 3)
);

INSERT INTO EMPLOYES
    (ID_EMPLOYE, NOM_EMPLOYE, PRENOM_EMPLOYE, POSTE, SALAIRE, MOT_DE_PASSE, ETAT_PRESENCE)
VALUES
    (1, 'Admin', 'Systeme', 'Administrateur', 0, 'admin123', 'ABSENT');

CREATE SEQUENCE SEQ_EMPLOYES
    START WITH 2
    INCREMENT BY 1
    NOCACHE;
-- =====================================================================
--  2) CLIENTS  (MODULE REEL - remplace le squelette)
--     PK : ID_CLIENT VARCHAR2(20)  (reference par COMMANDES.ID_CLIENT)
--     ID_APP = identifiant affiche et utilise par l'application Qt
--              (format CL-001 ; WHERE ID_APP = ? dans client.cpp)
-- =====================================================================
CREATE SEQUENCE FASHIONOVA_CLIENT_SEQ
    START WITH 1000
    INCREMENT BY 1
    NOCACHE;

CREATE TABLE CLIENTS (
    ID_CLIENT          VARCHAR2(20)   NOT NULL,
    ID_APP             VARCHAR2(10)   NOT NULL,
    NOM_CLIENT         VARCHAR2(50)   NOT NULL,
    PRENOM_CLIENT      VARCHAR2(50)   NOT NULL,
    TELEPHONE          VARCHAR2(20),
    EMAIL              VARCHAR2(100),
    HISTORIQUE_ACHATS  VARCHAR2(500),
    ADRESSE            VARCHAR2(200),
    TYPE_CLIENT        VARCHAR2(10)   DEFAULT 'Standard',
    DATE_INSCRIPTION   DATE           DEFAULT SYSDATE,
    REMARQUES          VARCHAR2(500),
    CONSTRAINT PK_CLIENTS          PRIMARY KEY (ID_CLIENT),
    CONSTRAINT UK_CLIENTS_ID_APP   UNIQUE (ID_APP),
    CONSTRAINT CK_CLIENTS_TYPE     CHECK (TYPE_CLIENT IN ('Standard', 'VIP', 'Premium'))
);

-- Securite : si ID_CLIENT / ID_APP ne sont pas fournis a l'insertion.
-- (client.cpp fournit ID_APP et laisse FASHIONOVA_CLIENT_SEQ.NEXTVAL
--  alimenter ID_CLIENT ; la sequence demarre a 1000 pour ne jamais
--  entrer en collision avec les identifiants CL-001 a CL-999.)
CREATE OR REPLACE TRIGGER TRG_CLIENTS_APP_ID
BEFORE INSERT ON CLIENTS
FOR EACH ROW
BEGIN
    IF :NEW.ID_CLIENT IS NULL THEN
        :NEW.ID_CLIENT := TO_CHAR(FASHIONOVA_CLIENT_SEQ.NEXTVAL);
    END IF;
    IF :NEW.ID_APP IS NULL THEN
        IF REGEXP_LIKE(:NEW.ID_CLIENT, '^CL-[0-9]{3}$') THEN
            :NEW.ID_APP := :NEW.ID_CLIENT;
        ELSE
            :NEW.ID_APP := 'CL-' || LPAD(:NEW.ID_CLIENT, 3, '0');
        END IF;
    END IF;
END;
/

-- Valeurs initiales imposees (CL-002 a CL-005) + jeu de test
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-001', 'CL-001', 'Ben Salah', 'Amine', '+216 20 123 456', 'amine.bensalah@mail.tn',
        '12 Rue de la Liberte, Tunis 1000', 'Standard', TO_DATE('05/01/2026','DD/MM/YYYY'), 'Client fidele');
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-002', 'CL-002', 'Trabelsi', 'Salma', '+216 22 234 567', 'salma.trabelsi@mail.tn',
        '8 Avenue Habib Bourguiba, Sousse', 'VIP', TO_DATE('12/01/2026','DD/MM/YYYY'), 'Commandes en gros');
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-003', 'CL-003', 'Jebali', 'Karim', '+216 25 345 678', 'karim.jebali@mail.tn',
        '25 Rue Ibn Khaldoun, Sfax 3000', 'Premium', TO_DATE('20/01/2026','DD/MM/YYYY'), 'Prefere la livraison express');
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-004', 'CL-004', 'Mansouri', 'Ines', '+216 27 456 789', 'ines.mansouri@mail.tn',
        '3 Rue de Marseille, Bizerte 7000', 'Standard', TO_DATE('02/02/2026','DD/MM/YYYY'), NULL);
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-005', 'CL-005', 'Gharbi', 'Mehdi', '+216 29 567 890', 'mehdi.gharbi@mail.tn',
        '17 Avenue de Carthage, Tunis 1001', 'VIP', TO_DATE('14/02/2026','DD/MM/YYYY'), 'Boutique partenaire');
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-006', 'CL-006', 'Chaabane', 'Yasmine', '+216 50 678 901', 'yasmine.chaabane@mail.tn',
        '45 Rue du Lac Leman, Tunis 1053', 'Premium', TO_DATE('01/03/2026','DD/MM/YYYY'), 'Retouches frequentes');
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-007', 'CL-007', 'Hamdi', 'Walid', '+216 52 789 012', 'walid.hamdi@mail.tn',
        '9 Rue de Palestine, Nabeul 8000', 'Standard', TO_DATE('18/03/2026','DD/MM/YYYY'), NULL);
INSERT INTO CLIENTS (ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TELEPHONE, EMAIL, ADRESSE, TYPE_CLIENT, DATE_INSCRIPTION, REMARQUES)
VALUES ('CL-008', 'CL-008', 'Ayari', 'Rania', '+216 54 890 123', 'rania.ayari@mail.tn',
        '30 Avenue Taieb Mhiri, Monastir 5000', 'VIP', TO_DATE('25/03/2026','DD/MM/YYYY'), 'Contact par e-mail uniquement');

-- =====================================================================
--  3) MACHINES  (squelette PROVISOIRE - requis par ARTICLES)
-- =====================================================================
CREATE TABLE MACHINES (
    ID_MACHINE                  NUMBER         NOT NULL,
    NOM_MACHINE                 VARCHAR2(50)   NOT NULL,
    TYPE_MACHINE                VARCHAR2(50),
    ETAT                        VARCHAR2(30),
    DATE_PROCHAINE_MAINTENANCE  DATE,
    HEURES_FONCTIONNEMENT       NUMBER         DEFAULT 0,
    PIECES_PRODUITES            NUMBER         DEFAULT 0,
    HEURES_ARRET                NUMBER         DEFAULT 0,
    CONSTRAINT PK_MACHINES PRIMARY KEY (ID_MACHINE)
);

INSERT INTO MACHINES (ID_MACHINE, NOM_MACHINE, TYPE_MACHINE, ETAT)
VALUES (1, 'Machine temporaire', 'Couture', 'Disponible');

-- =====================================================================
--  4) MAQUETTES  (CONFIRME)
-- =====================================================================
CREATE TABLE MAQUETTES (
    ID_MAQUETTE      NUMBER         NOT NULL,
    NOM_MAQUETTE     VARCHAR2(50)   NOT NULL,
    TYPE_MAQUETTE    VARCHAR2(30),
    DATE_DE_CREATION DATE           DEFAULT SYSDATE,
    STATUT           VARCHAR2(30),
    TAILLE           VARCHAR2(10),
    LARGEUR          NUMBER(6,2),
    LONGUEUR         NUMBER(6,2),
    DESCRIPTION      VARCHAR2(500),
    VIDEO            VARCHAR2(255),
    ID_EMPLOYE       NUMBER         NOT NULL,
    CONSTRAINT PK_MAQUETTES PRIMARY KEY (ID_MAQUETTE),
    CONSTRAINT FK_MAQ_EMPLOYE FOREIGN KEY (ID_EMPLOYE) REFERENCES EMPLOYES (ID_EMPLOYE)
);

-- =====================================================================
--  5) ARTICLES  (squelette PROVISOIRE - requis par CONTENIR)
-- =====================================================================
CREATE TABLE ARTICLES (
    ID_ARTICLE      NUMBER          NOT NULL,
    NOM_ARTICLE     VARCHAR2(50)    NOT NULL,
    CATEGORIE       VARCHAR2(50),
    PRIX            NUMBER(10,3),
    QUANTITE_STOCK  NUMBER          DEFAULT 0,
    DATE_AJOUT      DATE            DEFAULT SYSDATE,
    STATUT          VARCHAR2(30),
    DEMANDE         NUMBER          DEFAULT 0,
    IMAGE           VARCHAR2(255),
    DESCRIPTION     VARCHAR2(500),
    ID_MAQUETTE     NUMBER          NOT NULL,
    ID_MACHINE      NUMBER          NOT NULL,
    CONSTRAINT PK_ARTICLES PRIMARY KEY (ID_ARTICLE),
    CONSTRAINT FK_ART_MAQUETTE FOREIGN KEY (ID_MAQUETTE) REFERENCES MAQUETTES (ID_MAQUETTE),
    CONSTRAINT FK_ART_MACHINE  FOREIGN KEY (ID_MACHINE)  REFERENCES MACHINES (ID_MACHINE)
);

-- =====================================================================
--  6) COMMANDES  (CONFIRME)
--     ID_CLIENT : VARCHAR2(20), aligne sur CLIENTS.ID_CLIENT
-- =====================================================================
CREATE TABLE COMMANDES (
    ID_COMMANDE        NUMBER         NOT NULL,
    DATE_COMMANDE      DATE           DEFAULT SYSDATE NOT NULL,
    STATUT             VARCHAR2(30),
    MONTANT_TOTAL      NUMBER(10,3),
    ADRESSE_LIVRAISON  VARCHAR2(200),
    LATITUDE           NUMBER(9,6),
    LONGITUDE          NUMBER(9,6),
    MODE_PAIEMENT      VARCHAR2(30),
    ID_CLIENT          VARCHAR2(20)   NOT NULL,
    CONSTRAINT PK_COMMANDES PRIMARY KEY (ID_COMMANDE),
    CONSTRAINT FK_CMD_CLIENT FOREIGN KEY (ID_CLIENT) REFERENCES CLIENTS (ID_CLIENT)
);

-- =====================================================================
--  7) CONTENIR  (CONFIRME)
-- =====================================================================
CREATE TABLE CONTENIR (
    ID_COMMANDE  NUMBER  NOT NULL,
    ID_ARTICLE   NUMBER  NOT NULL,
    QUANTITE     NUMBER  NOT NULL,
    CONSTRAINT PK_CONTENIR PRIMARY KEY (ID_COMMANDE, ID_ARTICLE),
    CONSTRAINT FK_CONT_COMMANDE FOREIGN KEY (ID_COMMANDE) REFERENCES COMMANDES (ID_COMMANDE) ON DELETE CASCADE,
    CONSTRAINT FK_CONT_ARTICLE  FOREIGN KEY (ID_ARTICLE)  REFERENCES ARTICLES (ID_ARTICLE)
);

COMMIT;

-- =====================================================================
--  Verification (facultatif)
-- =====================================================================
SELECT ID_CLIENT, ID_APP, NOM_CLIENT, PRENOM_CLIENT, TYPE_CLIENT FROM CLIENTS ORDER BY ID_APP;

SELECT table_name, constraint_name, r_constraint_name
  FROM user_constraints
 WHERE constraint_type = 'R'
   AND table_name IN ('COMMANDES', 'MAQUETTES', 'ARTICLES', 'CONTENIR')
 ORDER BY table_name;
