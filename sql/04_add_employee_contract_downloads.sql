-- Run as the owner of EMPLOYES, once, if the column is not already present.
-- Existing employees start with zero contract downloads.
ALTER TABLE EMPLOYES ADD (
    NB_TELECHARGEMENTS_CONTRAT NUMBER(1) DEFAULT 0 NOT NULL
);

ALTER TABLE EMPLOYES ADD CONSTRAINT CK_EMP_CONTRAT_DL
    CHECK (NB_TELECHARGEMENTS_CONTRAT BETWEEN 0 AND 3);
