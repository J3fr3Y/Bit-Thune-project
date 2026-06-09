# Bit-Thune-project

## Membres de l'équipe
- CARLIER Brendan
- BUI Emmanuel
- SANCHEZ REYES Jefrey
- LAZARRO Guillermo

## Pré-requis

La compilation du projet nécessite :

gnumake (version testée, 4.4.1)
gcc (version testée, 16.1.1)
glibc (version testée, 2.43)
libopenssl/openssl (version testée, 3.6.2)

Si macOS, clang

## Compilation 

`make bitthunes`

## Execution

### Génération de la documentation

`make doc`

## Notes suplémentaires

- Le répertoire git est contenu dans le fichier, soyez libre de regarder les commits avec git log (a vos risques et périls pour les messages du commit)
- Plusieurs branches existent sur le répositoire, vous pouvez consulter les différentes branches
  - `git switch cc2` pour la branche du cc2
  - `git switch cc3` pour la branche du cc3
  - `git switch cc4` pour la branche contenant le cc4

### Limitations du projet

- Les frais de minage sont un entier écrit en dur (10).
- Les frais de minage ne partent pas vers le mineur.
- Par soucis de clarté du sujet, nous avons pris les adresses pour faire office de (TX Sign X), (pubKey X).
- Les fuites mémoires n'ont pas été géré complètement dans la dernière partie du projet.

### Performances

- 950 blocks ont été atteint en moins de 5 minutes avec un halving tous les 60 cycles.
