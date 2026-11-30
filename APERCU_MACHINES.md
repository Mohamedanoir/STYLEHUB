# Aperçu local — intégration Machines

Projet : HighFashionWorkshop.pro, branche integration-anwer-nour-ela-aziz-mahmoud.
Cette copie reprend les cinq modules de la branche du groupe et intègre la version Machines locale (CRUD, contrôles de saisie, performance, planning, PDF complet avec logo et légende corrigée).
Aucun push réalisé : cet aperçu est local.

## Avant lancement

Pour la base commune existante fashionova_user, ouvrir migration_integration_machines.sql dans SQL Developer et exécuter avec F5 (tables et données existantes conservées). Il réutilise les migrations de Commandes, Maquettes et Employés de la branche, et ajoute seulement la migration Machines. Le schéma installé précédemment peut nécessiter les nouvelles colonnes des collègues. Le script complet de création d'une autre version ne doit pas être réexécuté sur ces tables.

Dans Qt Creator ouvrir HighFashionWorkshop.pro. Le kit MinGW est pris en charge : la carte de Commandes possède déjà une alternative native si WebEngine est absent. Qt Multimedia, Qt Pdf et Qt Svg sont requis par les modules existants/Machines.

Au lancement : la source ODBC locale confirmée est FASHIONOVA_XE, le compte commun fashionova_user et le mot de passe Oracle que tu as créé. Les variables FASHIONOVA_ORACLE_DSN, FASHIONOVA_DB_USER et FASHIONOVA_DB_PASSWORD peuvent les fournir. Le mot de passe saisi dans la fenêtre n'est pas sauvegardé.

Puis apparaît le login Employé du groupe. Il utilise ID employé + mot de passe + poste enregistré dans EMPLOYES. Avec les données de démonstration installées précédemment : EMP001, mot de passe admin123, rôle Administrateur. Ce login est distinct du mot de passe Oracle. Les comptes employés restent ceux de la base commune ; aucun compte collègue n'est modifié par l'intégration.

Cliquer Machines dans le menu commun. Les opérations de la page Machines sont accessibles à l'employé connecté, sans restriction administrateur supplémentaire. La déconnexion utilise celle de l'application commune.

## Vérifications à faire avec Oracle

Tester ajout/modification/suppression avec une machine de test non référencée par un article, recherche et tri, PDF après recherche (toutes les machines), application du planning et retour entre les six modules. Oracle empêche normalement la suppression d'une machine utilisée par ARTICLES.

Seul le contenu du module Machines est dupliqué dans machines/src (5 fichiers). Les classes et ressources Machines ont des noms distincts pour éviter les conflits avec les autres modules. Le main() et la fenêtre principale indépendants du projet Machines ont été retirés de la version embarquée.

## État de validation

La configuration qmake réussit avec Qt 6.7.3 MinGW. La vérification de syntaxe C++ des sources d’intégration et de Machines réussit, ainsi que celle du code de signaux généré par moc. Les formulaires et chemins des ressources ont été contrôlés. La compilation complète dans la session Codex est bloquée par l'exécution de l'assembleur MinGW as.exe (erreur Windows de chargement de DLL). Aucun exécutable neuf ne peut être annoncé comme validé ici. Le lancement et les opérations sur Oracle sont à vérifier dans Qt Creator après préparation du schéma.
