# Guide d'explication pour la soutenance

Ce guide suit le code réel du projet. Il peut servir de fil conducteur pendant une présentation orale.

## 1. Idée générale du projet

Le programme est un mini-compilateur Pascal écrit en C. Il ne cherche pas à implémenter tout Pascal. Il reconnaît seulement la grammaire du sujet, vérifie les erreurs et affiche un code intermédiaire pour une machine à pile.

Phrase simple à retenir :

> Le lexer transforme les caractères en tokens, le parser vérifie l'ordre des tokens, l'analyse sémantique vérifie le sens des identificateurs et des types, puis le générateur produit des instructions de pile.

Le projet n'a pas de classes : il utilise des fonctions C, des variables globales limitées au lexer/parser et des tableaux simples.

## 2. Ordre d'exécution

### `main.c`

Fonction importante : `main()`.

Ce que fait la fonction :

1. elle choisit le fichier donné en argument;
2. si aucun argument n'est donné, elle utilise `exemple_code.txt`;
3. elle ouvre le fichier avec `fopen()`;
4. elle appelle `lexer_init(fp)`;
5. elle appelle `parse()`;
6. elle ferme le fichier.

À dire à l'oral :

> `main` ne contient pas la logique du compilateur. Il prépare le fichier puis donne le contrôle au lexer et au parser.

## 3. Analyse lexicale

### Données principales

Dans `lexer.c` :

- `source_file` est le fichier lu;
- `current_char` est le caractère courant;
- `current_line` sert aux messages d'erreur;
- `lexeme` contient le texte du token;
- `attribut` contient une valeur complémentaire;
- `identifier_table` contient les identificateurs rencontrés.

### Fonctions à comprendre

#### `lexer_init(FILE *fp)`

Initialise le fichier, le numéro de ligne et la table des identificateurs.

#### `read_char()` et `unread_char()`

`read_char()` lit un caractère et augmente le numéro de ligne lorsqu'il lit un retour à la ligne. `unread_char()` remet un caractère dans le fichier lorsqu'il appartenait au token suivant.

#### `append_to_lexeme()`

Ajoute un caractère au lexème courant. Les lettres sont converties en minuscules, ce qui rend les mots clés insensibles à la casse.

#### `analyLex()`

C'est l'automate lexical. La variable `state` indique l'état courant.

- l'état 0 cherche le début d'un token;
- les états 1 et 2 reconnaissent un identificateur ou un mot clé;
- les états 3 et 4 reconnaissent un nombre;
- les autres états reconnaissent les opérateurs, séparateurs et commentaires.

La fonction renvoie un code comme `T_ID`, `T_NB`, `T_OPREL` ou `T_PV`.

#### `RangerId()` et `UniLexId()`

`RangerId()` cherche le lexème dans la table des identificateurs et l'ajoute s'il est nouveau. `UniLexId()` compare le lexème à la liste des mots clés. Cette séparation permet de distinguer `program` d'un identificateur ordinaire.

#### `next_token()`

Appelle `analyLex()` jusqu'à obtenir un token qui n'est pas un commentaire. Le parser n'a donc pas besoin de traiter les commentaires.

À dire à l'oral :

> Le lexer ne vérifie pas encore si une variable est déclarée. Il reconnaît seulement la forme des mots et donne leurs informations au parser.

## 4. Analyse syntaxique

### Données principales

Dans `parser.c`, `tok` est le token courant. Le texte et l'attribut du token viennent directement des variables globales `lexeme` et `attribut` du lexer.

### Fonctions générales

#### `advance_token()`

Demande le prochain token avec `next_token()`.

#### `consume(int expected)`

Vérifie que `tok` est le token attendu, puis avance. Si ce n'est pas le cas, `syntax_error()` arrête le programme avec le numéro de ligne.

À dire à l'oral :

> `consume` est le point de contrôle de la syntaxe. Chaque règle du parser indique les tokens qu'elle attend.

### Fonctions correspondant à la grammaire

#### `declarations()`

Reconnaît les déclarations après `var`. Elle stocke temporairement les noms de la liste, lit le type, puis appelle `declare_symbol()` pour chaque nom.

#### `compound_instruction()`

Reconnaît un bloc `begin ... end`. Les instructions sont séparées par des points-virgules.

#### `instruction()`

Choisit la règle à appliquer selon le token courant :

- `T_ID` : affectation;
- `T_IF` : condition;
- `T_WHILE` : boucle;
- `T_READ`, `T_READLN`, `T_WRITE`, `T_WRITELN` : entrée/sortie.

#### `factor()`, `term()`, `simple_expression()` et `expression()`

Ces fonctions gèrent la priorité des opérateurs :

1. `factor()` reconnaît une variable, un nombre, une parenthèse ou `not`;
2. `term()` traite `*`, `/`, `%` et `&&`;
3. `simple_expression()` traite `+`, `-` et `||`;
4. `expression()` ajoute une comparaison comme `=`, `<>`, `<` ou `>`.

À dire à l'oral :

> La priorité est obtenue par l'appel des fonctions : une expression appelle une expression simple, qui appelle un terme, qui appelle un facteur.

## 5. Analyse sémantique

### Table des symboles

La structure `Symbol` contient :

- `name` : le nom de la variable;
- `type` : `TYPE_INTEGER` ou `TYPE_CHAR`.

Le tableau `symbol_table` contient toutes les variables du programme. Le sujet ne possède pas de procédures ni de blocs avec portée différente, donc une seule table suffit.

### Fonctions importantes

#### `find_symbol()`

Parcourt la table et renvoie la déclaration correspondant à un nom.

#### `declare_symbol()`

Ajoute une variable après avoir vérifié qu'elle n'existe pas déjà.

#### `require_symbol()`

Réutilise `find_symbol()` pour vérifier qu'une variable utilisée est déclarée.

### Types renvoyés par les expressions

Chaque fonction d'expression renvoie un `Type`. Cela permet au niveau supérieur de vérifier les opérandes :

- un nombre a le type `integer`;
- une variable renvoie son type de la table;
- les opérations arithmétiques renvoient `integer`;
- une comparaison renvoie `integer`, utilisé comme condition;
- une parenthèse conserve le type de son expression.

À dire à l'oral :

> Le parser ne se contente pas de reconnaître une expression. Il renvoie aussi son type pour que l'affectation, l'opérateur ou la condition puisse être vérifié.

## 6. Génération du code intermédiaire

### `emit()`

`emit()` ajoute une ligne dans le tableau `intermediate_code`. Le code est gardé en mémoire jusqu'à la fin afin qu'une erreur sémantique n'affiche pas un programme partiellement généré.

### Traduction des expressions

Pour `x := 2 + 3`, le parser effectue les actions suivantes :

1. `factor()` reconnaît `2` et produit `PUSHI 2`;
2. `factor()` reconnaît `3` et produit `PUSHI 3`;
3. `simple_expression()` reconnaît `+` et produit `ADD`;
4. `instruction()` vérifie le type puis produit `STORE x`.

Résultat :

```text
PUSHI 2
PUSHI 3
ADD
STORE x
```

Le principe est postfixé : les valeurs sont empilées avant l'opération.

### Traduction du contrôle

Pour un `if`, `instruction()` crée deux étiquettes :

```text
condition
JZ L_else
code du then
JMP L_fin
L_else:
code du else
L_fin:
```

Pour un `while`, la première étiquette est placée avant la condition et le `JMP` revient à cette étiquette.

À dire à l'oral :

> Les labels remplacent les adresses numériques. Cela rend le code intermédiaire lisible et évite de calculer manuellement les positions des instructions.

## 7. Déroulement complet sur un exemple

Considérons ce programme minimal :

```text
program demo;
var x : integer;
begin
    x := 2 + 3;
    writeln(x)
end.
```

### Étape 1 : lexer

Le lexer produit notamment :

```text
program, id, ;, var, id, :, integer, ;,
begin, id, :=, nb, +, nb, ;, writeln, (, id, ), end, .
```

Les tokens `id` et `nb` gardent aussi leur lexème ou leur valeur dans `lexeme` et `attribut`.

### Étape 2 : parser

`parse()` consomme `program`, le nom du programme et `;`, puis appelle `declarations()` et `compound_instruction()`. `instruction()` reconnaît ensuite l'affectation puis `writeln`.

### Étape 3 : table des symboles

Après la déclaration, la table contient :

| Nom | Type |
| --- | --- |
| `x` | `integer` |

Quand `x` est utilisé, `require_symbol("x")` retrouve cette entrée.

### Étape 4 : vérification des types

`2 + 3` est une expression `integer`, donc elle peut être affectée à `x`, qui est aussi `integer`. L'appel `writeln(x)` est accepté car `x` est déclaré.

### Étape 5 : code intermédiaire

Le résultat affiché est de la forme :

```text
PUSHI 2
PUSHI 3
ADD
STORE x
LOAD x
WRITELN
```

Le compilateur ne calcule pas la valeur et ne l'exécute pas. Il décrit les opérations qui seraient exécutées par la machine à pile.

## 8. Erreurs à savoir expliquer

### Erreur lexicale

Un caractère inconnu ou un commentaire non terminé déclenche `lexical_error()` dans `lexer.c`.

### Erreur syntaxique

Un token qui ne correspond pas à la grammaire déclenche `syntax_error()` dans `parser.c`.

Exemple : une instruction oubliant le point-virgule avant une autre instruction.

### Erreur sémantique

Une variable inconnue, une double déclaration ou un mauvais type déclenche `semantic_error()` ou `semantic_error_identifier()`.

Exemple : affecter une variable `char` à une variable `integer`.

Phrase finale à retenir :

> Une erreur lexicale concerne les caractères, une erreur syntaxique concerne la forme du programme, et une erreur sémantique concerne sa signification.

## 9. Démonstration pratique

Depuis Git Bash :

```bash
gcc -Wall -Wextra -pedantic -std=c11 -o pascal.exe main.c lexer.c parser.c
./pascal.exe ./tests/valid_control.pas
```

Les tests utiles pour la présentation sont :

- `tests/valid_types.pas` pour les types et les expressions;
- `tests/valid_control.pas` pour `while` et `if/else`;
- `tests/invalid_undeclared.pas` pour la table des symboles;
- `tests/invalid_type.pas` pour le contrôle des types;
- `tests/invalid_duplicate.pas` pour les doublons;
- `tests/invalid_syntax.pas` pour la syntaxe.

## 10. Fichiers et fonctions à connaître en priorité

1. `main.c` : `main()`;
2. `lexer.c` : `analyLex()`, `next_token()`, `RangerId()`, `UniLexId()`;
3. `parser.c` : `parse()`, `declarations()`, `instruction()`;
4. `parser.c` : `factor()`, `term()`, `simple_expression()`, `expression()`;
5. `parser.c` : `find_symbol()`, `declare_symbol()`, `require_symbol()`, `emit()`.

Les noms historiques `analyLex`, `RangerId` et `UniLexId` sont conservés pour rester compatibles avec les parties précédentes du projet. Les commentaires et les noms internes expliquent leur rôle sans modifier l'interface existante.
