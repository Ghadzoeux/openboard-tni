# Modifications par rapport à OpenBoard 1.7.7

Chaque version livrée porte un numéro **tni-N** (fichier `version.txt`, ligne `VERSION_TNI`),
affiché dans le nom des zips et dans la version de l'application (`1.7.7-tni.N`).

Base : OpenBoard, étiquette `v1.7.7` (https://github.com/OpenBoard-org/OpenBoard).

## tni-1 — Phase 1

- **Palette de 16 couleurs** (stylo et marqueur, fonds clair et foncé) au lieu de 5.
  Les 5 premières couleurs sont celles d'origine. Un seul bouton « Couleur » dans la barre d'outils
  ouvre une grille de 2 lignes x 8 colonnes. Les raccourcis des 5 couleurs d'origine fonctionnent toujours.
  Un ancien profil (palette de 5 couleurs) est automatiquement migré vers les 16 couleurs :
  la palette personnalisée éventuelle est remplacée.
- **Barre de menus classique**, toujours visible : Fichier, Édition, Page, Outils, Affichage, Aide.
  Elle réutilise les actions existantes (mêmes raccourcis, même état que les boutons de la barre d'outils).
  Le menu d'origine (bouton OpenBoard de la barre d'outils) reste en place.

Fichiers principaux : `src/gui/UBColorPaletteButton.*` (nouveau), `src/gui/UBMainWindow.cpp`,
`src/board/UBBoardController.cpp`, `src/core/UBSettings.cpp`, `src/core/UBSetting.*`,
`resources/etc/OpenBoard.config`, traductions `resources/i18n/OpenBoard_fr*.ts`.

## tni-2 — Correctif Windows

- Ajout de `zlib.dll`, du runtime Visual C++ et de `xpdfrc` dans le dossier Windows.

## tni-3 — Phase 2

- **Outil Formes** : rectangle, carré et cercle, tracés en tirant au stylet. Coins droits ou arrondis
  (rectangle et carré), contour et/ou remplissage au choix.
  - Bouton « Forme » dans la barre d'outils du haut : choix de la forme, coins arrondis, contour,
    couleur de remplissage (16 couleurs de la palette ou « Aucun »). Choisir une forme active l'outil.
  - Icône de l'outil dans la palette des stylets, et entrée « Formes » dans le menu Outils.
  - Contour : couleur et épaisseur du stylo (bouton « Couleur » et « Trait »).
  - Une forme terminée se comporte comme un trait : déplaçable et redimensionnable avec l'outil
    de sélection, effaçable à la gomme, annulable.
  - Sans remplissage, le contour est toujours tracé (sinon la forme serait invisible).
- **Fond clair / foncé** : les traits sont recolorés polygone par polygone (une forme garde
  la couleur de son contour et celle de son remplissage).
- **Enregistrement** : un polygone dont la couleur diffère de celle de son groupe garde ses propres
  couleurs dans le fichier (compatible avec OpenBoard d'origine).

Fichiers principaux : `src/gui/UBShapeToolButton.*` (nouveau), `src/domain/UBGraphicsScene.cpp`,
`src/board/UBDrawingController.cpp`, `src/adaptors/UBSvgSubsetAdaptor.cpp`, `src/core/UB.h`,
icônes `resources/images/stylusPalette/shape*.png`.

## tni-4 — Correctifs après le premier test en classe

- **Outil Formes plus robuste** : la prévisualisation n'appartient plus à aucun trait pendant le geste ;
  elle n'est rattachée qu'au relâchement. Un geste interrompu (stylet décroché, relâchement perdu)
  est nettoyé au prochain appui au lieu de laisser un état incohérent.
- **Journal de plantage (Windows)** : en cas d'arrêt brutal, un fichier `OpenBoard-plantage.txt`
  est écrit sur le Bureau avec la pile des fonctions en cours. Le zip contient `OpenBoard.pdb`
  (informations de débogage), nécessaire pour que ce journal soit lisible.

## tni-5 — Couleurs dans la barre

- Les 16 couleurs sont directement dans la barre d'outils, sur une ligne (environ 550 px),
  sans menu à ouvrir. La couleur choisie est entourée.
- Numéro de livraison dans la version de l'application et dans le nom des zips.

## tni-6 — Pastilles plus grandes, traductions

- Pastilles de couleur plus grandes (36 px) et jointives, anneau de sélection plus épais.
- Les traductions (français) sont désormais incluses dans les zips Windows et macOS :
  elles étaient générées trop tard pendant la compilation et manquaient.

## tni-7 — Objets duplicables (phase 3)

- Nouvelle case **« Duplicable (glisser une copie) »** dans le menu de chaque objet (à côté de « Verrouillé »).
- Glisser un objet duplicable laisse l'original en place : c'est une copie qui part avec le stylet.
  Les copies ne sont pas duplicables. Fonctionne avec l'outil de sélection et l'outil d'interaction.
- Une réserve **verrouillée** reste duplicable (elle ne bouge pas, mais on peut en tirer des copies).
  Pour déplacer la réserve elle-même : décocher « Duplicable » (et « Verrouillé »).
- Petit **logo bleu** en haut à droite des objets duplicables (affiché à l'écran seulement,
  absent des exports et vignettes). Icône d'état dans le menu.
- Propriété enregistrée dans le document (attribut `ub:duplicable`) et conservée à la réouverture.
- Annuler supprime la dernière copie tirée.

## tni-8 — Bouton Masquer, barre d'outils personnalisable

- Bouton **« Masquer »** dans la barre, à côté de « Bureau » : même effet que Ctrl+H
  (réduit OpenBoard ; « Bureau » garde son mode d'annotation transparente).
- Nouvel onglet **« Barre d'outils »** dans les Préférences : ordre des éléments (▲ / ▼),
  case pour afficher ou masquer chacun, bouton « Ordre d'origine ». Appliqué immédiatement
  et mémorisé (réglages `Board/ToolbarOrder` et `Board/ToolbarHidden`).
- Les éléments ajoutés par le fork (couleurs, forme, épaisseurs, espace) sont désormais des actions
  réordonnables au même titre que les boutons d'origine.

## tni-9 — Correctif du plantage au démarrage (tni-8)

- **Plantage au démarrage corrigé** (observé sur macOS) : la réorganisation de la barre recrée ses boutons ;
  les groupes « Trait » et « Gomme » gardaient un pointeur vers l'ancien bouton « Stylets », détruit.
  Le pointeur est désormais surveillé (`QPointer`) et un bouton valide est retrouvé au besoin.
- Après chaque réorganisation, le bouton « OpenBoard » retrouve son menu et les boutons « Effacer »
  et « Pages » leur palette (appui long) : ces réglages, faits sur les boutons eux-mêmes, sont rejoués.

## tni-10 — Textes-étiquettes, zip Windows simple

- Nouvelle case **« Étiquette (encadrer) »** dans le menu d'un texte : cadre arrondi de la couleur du texte,
  texte centré. Hauteur fixée par la taille de police ; largeur au moins égale à la hauteur,
  donc **toutes les lettres seules donnent des carrés identiques** ; un mot élargit le cadre.
- Sous-menu **« Fond de l'étiquette »** : aucun, ou une des 16 couleurs de la palette.
- Le cadre fait partie du texte : il suit déplacement, taille de police, duplication (bouton copie
  et objets duplicables). Enregistré dans le document (`ub:label`, `ub:label-fill`).
- Windows : l'artefact contient directement le dossier du programme (un seul zip à extraire).

## tni-11 — Thème clair, fenêtres en français, toutes les polices

- OpenBoard reste toujours en **thème clair**, même si Windows est en mode sombre
  (avant : texte gris sur fond sombre dans le choix de police et d'autres fenêtres, illisible).
- Les fenêtres standard (choix de police, ouverture de fichier…) sont **en français** :
  les traductions de Qt sont désormais livrées.
- Le choix de police propose **toutes les polices installées** sur l'ordinateur
  (avant : 9 polices « web » et celles du dossier `customizations\fonts` seulement).
  Une police installée dans Windows (ex. Belle Allure) apparaît directement. Fenêtre agrandie.
