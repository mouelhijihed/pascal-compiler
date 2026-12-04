# Mini-compilateur Pascal

Projet de compilation réalisé en C pour la section ENSI II2. Le compilateur lit un petit sous-ensemble de Pascal, vérifie sa syntaxe et ses types, puis affiche un code intermédiaire pour une machine abstraite à pile.

Le projet reprend les trois parties du sujet :

- analyse lexicale par automate à états;
- analyse syntaxique descendante prédictive;
- analyse sémantique et génération de code intermédiaire.

## 1. Architecture générale

```mermaid
flowchart LR
    A[Programme Pascal] --> B[Lexer<br/>lexer.c]
    B -->|token + lexeme + attribut| C[Parser LL(1)<br/>parser.c]
    C --> D[Table des symboles<br/>et contrôles de types]
    C --> E[Code intermédiaire<br/>machine à pile]
    D --> E
    E --> F[Affichage dans le terminal]
```

Le lexer produit un token à la fois. Le parser demande ces tokens au fur et à mesure de sa descente dans la grammaire. Pendant cette même descente, il construit la table des symboles, vérifie les types et ajoute les instructions du code intermédiaire.

Le projet ne construit pas d'arbre syntaxique et ne contient pas d'interpréteur de la machine à pile : le résultat de la génération est affiché comme une liste d'instructions.

## 2. Structure des fichiers

| Fichier | Rôle |
| --- | --- |
| `main.c` | Ouvre le fichier source, initialise le lexer et lance `parse()`. |
| `lexer.h` | Déclare les codes des tokens, les attributs et les fonctions du lexer. |
| `lexer.c` | Reconnaît les unités lexicales et remplit la table des identificateurs. |
| `parser.h` | Déclare le point d'entrée `parse()`. |
| `parser.c` | Analyse la grammaire, gère la table des symboles, vérifie les types et génère le code. |
| `exemple_code.txt` | Programme PGCD utilisé comme exemple par défaut. |
| `tests/` | Programmes valides et invalides utilisés pour la validation. |
| `output/pdf/rapport_final.pdf` | Rapport final en français. |

Le fichier `projet TC.pdf` est le sujet fourni. Les images `automate.png` et `automate.svg` représentent l'automate utilisé pour la partie lexicale.

## 3. Analyse lexicale

L'analyse lexicale est réalisée par `analyLex()` dans `lexer.c`. La variable `state` représente l'état courant de l'automate. Selon le caractère lu, l'automate reconnaît :

- les mots clés comme `program`, `var`, `begin` ou `while`;
- les identificateurs et les nombres;
- les opérateurs relationnels, additifs et multiplicatifs;
- les séparateurs `;`, `.`, `,`, `:`, `:=`, `(` et `)`;
- les commentaires entre `(*` et `*)`.

Pour chaque token, le lexer met à jour :

- `lexeme`, le texte reconnu;
- `attribut`, la valeur du nombre ou le code de l'opérateur;
- le numéro de ligne retourné par `get_line()`.

Les identificateurs sont rangés par `RangerId()`. `UniLexId()` compare ensuite le lexème aux mots clés; s'il ne correspond à aucun mot clé, il devient un token `T_ID`. `next_token()` filtre les commentaires avant de donner le token au parser.

## 4. Analyse syntaxique

Le parser utilise une descente récursive prédictive. La variable globale `tok` contient le token courant. Les fonctions `advance_token()` et `consume()` permettent respectivement d'avancer et de vérifier un token attendu.

Les fonctions suivent directement la structure de la grammaire :

- `declarations()` reconnaît les déclarations;
- `compound_instruction()` reconnaît `begin ... end`;
- `instruction()` reconnaît une affectation, un `if`, un `while` ou une instruction d'entrée/sortie;
- `factor()`, `term()`, `simple_expression()` et `expression()` reconnaissent les expressions par niveau de priorité.

Une erreur de syntaxe arrête le programme et affiche le numéro de ligne, le symbole attendu et le token trouvé. Le parser accepte plusieurs déclarations après le mot clé `var`, ce qui correspond à la forme utilisée dans le programme PGCD fourni.

## 5. Analyse sémantique

La table des symboles de `parser.c` contient le nom et le type de chaque variable. Le type interne est représenté par `Type`, avec `TYPE_INTEGER` et `TYPE_CHAR`.

Les contrôles principaux sont les suivants :

- `declare_symbol()` refuse une double déclaration;
- `require_symbol()` refuse l'utilisation d'une variable non déclarée;
- une affectation exige le même type à gauche et à droite;
- `+`, `-`, `*`, `/`, `%`, `||`, `&&` et `not` exigent des expressions `integer`;
- une comparaison exige deux opérandes de même type et produit une valeur `integer`;
- la condition d'un `if` ou d'un `while` doit être `integer`;
- les instructions `read`, `readln`, `write` et `writeln` exigent un identificateur déclaré.

Les erreurs sémantiques sont signalées séparément des erreurs lexicales et syntaxiques.

## 6. Génération de code

La génération est faite pendant l'analyse, grâce à `emit()`. Les instructions sont stockées dans `intermediate_code` puis affichées seulement lorsque tout le programme a été accepté.

Le code suit une notation simple pour machine à pile :

| Construction | Code produit |
| --- | --- |
| Nombre | `PUSHI n` |
| Lecture d'une variable | `READ` puis `STORE nom` |
| Utilisation d'une variable | `LOAD nom` |
| Affectation | `STORE nom` |
| Calcul | `ADD`, `SUB`, `MUL`, `DIV`, `MOD`, `AND`, `OR`, `NOT` |
| Comparaison | `CMP_EQ`, `CMP_NE`, `CMP_LT`, `CMP_LE`, `CMP_GT`, `CMP_GE` |
| Contrôle | `JZ`, `JMP` et étiquettes `L0:`, `L1:`, ... |
| Sortie | `WRITE` ou `WRITELN` |

Par exemple, l'affectation `x := 2 + 3` produit conceptuellement :

```text
PUSHI 2
PUSHI 3
ADD
STORE x
```

Pour un `if`, le parser crée une étiquette pour le `else` et une autre pour la fin. Pour un `while`, il crée une étiquette de début, teste la condition avec `JZ`, puis revient au début avec `JMP`.

## 7. Communication entre les phases

Les phases communiquent sans structure intermédiaire complexe :

1. `main()` ouvre le fichier et appelle `lexer_init()`;
2. le parser appelle `next_token()`;
3. le lexer fournit le code du token, `lexeme` et `attribut`;
4. le parser utilise ces informations pour reconnaître la grammaire;
5. les déclarations alimentent la table des symboles;
6. les expressions renvoient leur `Type` au niveau supérieur;
7. les mêmes fonctions ajoutent les instructions de pile;
8. le code est affiché après l'acceptation complète du programme.

Cette organisation évite de recopier le programme dans un arbre et reste adaptée à la taille du langage demandé.

## 8. Compilation et exécution

### Git Bash

```bash
gcc -Wall -Wextra -pedantic -std=c11 -o pascal.exe main.c lexer.c parser.c
./pascal.exe ./tests/valid_control.pas
```

### PowerShell

```powershell
gcc -Wall -Wextra -pedantic -std=c11 -o pascal.exe main.c lexer.c parser.c
.\pascal.exe .\tests\valid_control.pas
```

Sans argument, le compilateur lit `exemple_code.txt` :

```bash
./pascal.exe
```

La commande attend au plus un fichier source. Le code intermédiaire est écrit dans le terminal; aucun fichier de sortie supplémentaire n'est nécessaire.

## 9. Exemple d'entrée et de sortie

Avec `exemple_code.txt`, le programme est accepté et le début de la sortie est :

```text
Analyse syntaxique reussie.
Analyse semantique reussie.
Code intermediaire (machine a pile) :
000  READ
001  STORE nombre_1
002  READ
003  STORE nombre_2
```

La suite contient les instructions de comparaison, de soustraction et les sauts du calcul du PGCD.

## 10. Détection des erreurs

Le compilateur s'arrête à la première erreur :

- erreur lexicale : caractère ou commentaire incorrect;
- erreur syntaxique : token inattendu par rapport à la grammaire;
- erreur sémantique : variable inconnue, doublon ou type incompatible.

Exemples testés : `tests/invalid_undeclared.pas`, `tests/invalid_type.pas`, `tests/invalid_duplicate.pas` et `tests/invalid_syntax.pas`. Un programme valide termine avec le code 0; un programme rejeté termine avec le code 1.

## 11. Limites du sujet

- pas de chaînes;
- pas de littéraux caractères;
- pas de procédures ni de fonctions;
- pas d'interpréteur pour exécuter le code à pile.

Ces éléments ne sont pas ajoutés car ils ne sont pas demandés par la grammaire fournie.
