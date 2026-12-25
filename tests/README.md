# Verification PDF et logique Machines

Le projet `pdf_export_test.pro` s'ouvre dans Qt Creator avec le kit Qt 6.7.3
MinGW 64 bits. Il utilise Widgets, Sql, Svg, SerialPort, Testlib et Pdf.
Qt Pdf est une dependance du test uniquement ; le module principal ne change pas.

Compiler puis lancer le test. Il cree `pdf-results` dans son dossier d'execution,
ou utilise le dossier de sortie donne en premier argument.

Le test utilise exclusivement une base SQLite en memoire. Il ne se connecte pas
a Oracle et ne lit, ne modifie ni ne supprime les donnees de l'equipe.
Le selecteur de chemin est remplace par un chemin determine ; le vrai bouton
Exporter et le vrai moteur PDF sont executes. Le lecteur Qt Pdf controle ensuite
les fichiers et produit une image PNG de chaque page.

Cas controles :
- ajout, modification, validation du nom et suppression avec historique ;
- performance calculee sur des exemples aux resultats attendus de 90 et 45 % ;
- priorite aux machines indisponibles, week-ends, conflits par type et limite de 8 h ;
- transaction de planning : ecriture reussie et retour arriere en cas de machine absente ;
- export de 10 machines, de 75 machines avec noms jusqu'a 200 caracteres et d'une liste vide ;
- export complet meme si la recherche n'affiche qu'une machine ;
- identifiants sans coupure, noms et dates sur la meme page, titres repetes et pagination.

Le controle independant `check_pdf_layout.py` demande Python avec pypdf et
pdfplumber. Execution : `python tests/check_pdf_layout.py <dossier-des-PDF>`.
Il controle la presence de tous les textes, les marges, les identifiants et
l'alignement des dates. Les PNG servent a la verification visuelle finale.

Ces controles locaux ne remplacent pas les essais de connexion et de planning
sur le serveur Oracle ni la demonstration physique Arduino.
