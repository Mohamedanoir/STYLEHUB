-- Executer dans le schema Oracle qui contient ARTICLES, MAQUETTES et MACHINES.
WHENEVER SQLERROR EXIT SQL.SQLCODE ROLLBACK

DECLARE
    maquette NUMBER;
    machine NUMBER;
    prochain_id NUMBER;
BEGIN
    LOCK TABLE ARTICLES IN SHARE ROW EXCLUSIVE MODE;
    SELECT MIN(ID_MACHINE) INTO machine FROM MACHINES;
    IF machine IS NULL THEN
        RAISE_APPLICATION_ERROR(-20011, 'Une machine est requise avant l''import du catalogue.');
    END IF;
    SELECT NVL(MAX(ID_ARTICLE), 0) + 1 INTO prochain_id FROM ARTICLES;

    FOR produit IN (
        SELECT 'Robe' nom, 'robe' fichier, 'Vêtements' categorie FROM DUAL UNION ALL
        SELECT 'Veste', 'veste', 'Vêtements' FROM DUAL UNION ALL
        SELECT 'Jupe', 'jupe', 'Vêtements' FROM DUAL UNION ALL
        SELECT 'Pantalon', 'pantalon', 'Vêtements' FROM DUAL UNION ALL
        SELECT 'T-shirt', 't_shirt', 'Vêtements' FROM DUAL UNION ALL
        SELECT 'Chapeau', 'chapeau', 'Accessoires' FROM DUAL UNION ALL
        SELECT 'Chemise homme', 'chemise_homme', 'Vêtements' FROM DUAL
    ) LOOP
        SELECT MAX(ID_MAQUETTE) KEEP (
            DENSE_RANK FIRST ORDER BY
                CASE WHEN UPPER(STATUT) LIKE 'VALID%' THEN 0 ELSE 1 END,
                DATE_DE_CREATION DESC NULLS LAST, ID_MAQUETTE DESC
        ) INTO maquette FROM MAQUETTES
        WHERE UPPER(TRIM(TYPE_MAQUETTE)) = UPPER(produit.nom);

        IF maquette IS NULL THEN
            RAISE_APPLICATION_ERROR(-20012, 'Maquette introuvable pour ' || produit.nom);
        END IF;

        UPDATE ARTICLES
        SET IMAGE = ':/maquettes/images/' || produit.fichier || '_avant.png'
        WHERE UPPER(TRIM(NOM_ARTICLE)) = UPPER(produit.nom);

        IF SQL%ROWCOUNT = 0 THEN
            INSERT INTO ARTICLES (ID_ARTICLE, NOM_ARTICLE, CATEGORIE, PRIX, QUANTITE_STOCK,
                DATE_AJOUT, STATUT, DEMANDE, IMAGE, ID_MAQUETTE, ID_MACHINE)
            VALUES (prochain_id, produit.nom, produit.categorie, NULL, 0,
                SYSDATE, 'Rupture de stock', 0,
                ':/maquettes/images/' || produit.fichier || '_avant.png', maquette, machine);
            prochain_id := prochain_id + 1;
        END IF;
    END LOOP;
END;
/
COMMIT;
