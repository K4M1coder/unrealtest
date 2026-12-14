# Installation et désinstallation de Spec Kit

## Besoin
Cette fonctionnalité permet d'ajouter Spec Kit à un projet, neuf ou déjà existant, sans jamais écraser un fichier que le projet possède déjà, puis de retirer plus tard exactement ce qui a été ajouté. Un fichier ajouté mais ensuite modifié par le projet est conservé plutôt que supprimé en aveugle. Le suivi de ce qui a été installé est gardé hors du projet, pour qu'un fichier déposé dans le projet ne puisse ni tromper la désinstallation ni y échapper.

## Exigences
- E1 [observé] L'installation en mode « adopt » exige un dossier de projet déjà existant, sinon elle est refusée (specfactory/install.py:75-76, tests/test_install.py:61-63)
- E2 [observé] L'installation en mode « new » exige un dossier absent ou vide, sinon elle est refusée (specfactory/install.py:77-78, tests/test_install.py:55-59)
- E3 [observé] Spec Kit est d'abord généré dans un dossier temporaire séparé, puis ses fichiers sont copiés un par un dans le projet (specfactory/install.py:81-83,86-104)
- E4 [observé] Le dossier .git produit lors de la génération n'est jamais copié dans le projet (specfactory/install.py:88-89, tests/test_install.py:28,53)
- E5 [observé] Chaque fichier copié est ouvert en écriture exclusive (mode « xb »), ce qui empêche d'écraser un fichier déjà présent (specfactory/install.py:102-103)
- E6 [observé] Un fichier déjà présent dans le projet et non ajouté par une installation précédente est laissé intact et signalé dans « kept » (specfactory/install.py:90-97, tests/test_install.py:47-52)
- E7 [observé] L'empreinte sha256 d'un fichier est enregistrée avant son écriture, afin qu'un échec pendant la copie ne laisse aucun fichier ajouté sans trace (specfactory/install.py:98-103, specfactory/inventory.py:111-116)
- E8 [observé] Après un échec en cours d'installation, le fichier resté incomplet n'est pas confondu avec un fichier déjà installé correctement : il réapparaît dans « kept » à la tentative suivante (specfactory/install.py:94-97, tests/test_install.py:105-123)
- E9 [observé] L'enregistrement des fichiers installés est conservé hors du projet, dans SPECFACTORY_STATE ou à défaut ~/.specfactory, nommé par le hachage sha256 du chemin du projet (specfactory/install.py:44-46)
- E10 [observé] Un fichier imitant l'enregistrement et déposé dans le projet n'a aucun effet sur la désinstallation, puisque seul l'enregistrement externe est lu (specfactory/install.py:44-60, tests/test_install.py:82-90)
- E11 [observé] L'enregistrement est lié à l'identité du dossier (périphérique, inode, date de création) pour qu'un autre dossier recréé au même chemin ne perde aucun fichier lors d'une désinstallation (specfactory/install.py:49-60, tests/test_install.py:92-98)
- E12 [observé] La désinstallation supprime uniquement les fichiers ajoutés dont l'empreinte actuelle correspond encore à celle enregistrée à l'installation (specfactory/install.py:116,119-120, tests/test_install.py:65-73)
- E13 [observé] Un fichier ajouté mais modifié depuis par le projet est conservé par la désinstallation et reste dans l'enregistrement (specfactory/install.py:116-118,125-126, tests/test_install.py:68,71)
- E14 [observé] Après suppression d'un fichier, les dossiers devenus vides que Spec Kit avait créés sont supprimés, en s'arrêtant à la racine du projet ou à un dossier non vide (specfactory/install.py:121-124, tests/test_install.py:73)
- E15 [observé] Installer deux fois de suite ne duplique pas l'enregistrement : une désinstallation retrouve l'ensemble des fichiers de la première installation (specfactory/install.py:85,105, tests/test_install.py:75-80)
- E16 [observé] Un chemin qui sortirait du projet, via « .. », un lien ou une jonction, n'est jamais écrit ni supprimé (specfactory/install.py:38-41, tests/test_install.py:131-138)
- E17 [observé] Une installation ne crée pas de fichier si un de ses dossiers parents est en réalité un fichier existant du projet (specfactory/install.py:91-92, tests/test_install.py:140-144)
- E18 [observé] Si l'enregistrement ne peut pas être écrit, aucun fichier n'est ajouté au projet (specfactory/install.py:98-100, tests/test_install.py:125-129)
- E19 [observé] Lorsque l'enregistrement ne contient plus aucun fichier conservé après désinstallation, le fichier d'enregistrement lui-même est supprimé (specfactory/install.py:127-128)
- E20 [observé] La génération de Spec Kit passe par la commande externe « specify init », refusée si cette commande est introuvable sur la machine (specfactory/install.py:26-28)
- E21 [observé] La commande « specify init » est lancée avec une entrée standard coupée, un délai maximal de 600 secondes et un encodage de sortie forcé en UTF-8 (specfactory/install.py:29-32)
- E22 [déduit] Un échec de « specify init » interrompt l'installation avant toute copie de fichier dans le projet, puisque la génération a lieu entièrement dans le dossier temporaire avant la boucle de copie (specfactory/install.py:23-35,81-104)
- E23 [inconnu] Les valeurs acceptées pour le paramètre « integration » ne sont validées nulle part dans ce fichier : on ignore si une valeur invalide est rejetée avant ou pendant l'appel à « specify »

## Questions ouvertes
- Que fait l'appelant du rapport { 'kept': [...] } après une installation : avertit-il l'utilisateur, ou ce rapport sert-il seulement aux tests ?
- Le format exact du fichier d'enregistrement (clés « project », « folder », « files ») est-il garanti stable d'une version à l'autre de Spec Kit, par exemple pour une migration ?
- Que se passe-t-il si deux installations ou désinstallations tournent en même temps sur le même projet (aucun verrou visible dans ce fichier) ?
