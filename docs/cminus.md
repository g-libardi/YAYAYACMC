## Requisitos mínimos por módulo

### 1. Scanner (Léxico)

Ler o código-fonte e produzir a sequência de *tokens* com numeração de linhas. Deve reconhecer identificadores, palavras‑chave, números, operadores e delimitadores da linguagem C−. Em caso de erro léxico, interromper a compilação exibindo:

```
ERRO LEXICO: (''lexema'') - LINHA: X
```

### 2. Tabela de Símbolos

Estrutura central para a análise semântica. Deve registrar, no mínimo:
- nome do identificador;
- tipo (int ou void, conforme C−);
- escopo (função/bloco onde foi declarado).

A implementação pode usar *hash table* com pilha de escopos, listas encadeadas ou equivalente.

### 3. Parser (Sintático) & AST

Reconhecer a estrutura gramatical da linguagem e construir uma Árvore Sintática Abstrata (AST). Em erro sintático, exibir mensagem e realizar a melhor recuperação possível:

```
ERRO SINTATICO: token inesperado ''token'', esperado ''token'' - LINHA: X
```

## Gramática (BNF) para C−

1. program → declaration-list
2. declaration-list → declaration-list declaration | declaration
3. declaration → var-declaration | fun-declaration
4. var-declaration → type-specifier ID ; | type-specifier ID [ NUM ] ;
5. type-specifier → int | void
6. fun-declaration → type-specifier ID ( params ) compound-stmt
7. params → param-list | void
8. param-list → param-list , param | param
9. param → type-specifier ID | type-specifier ID [ ]
10. compound-stmt → { local-declarations statement-list }
11. local-declarations → local-declarations var-declaration | empty
12. statement-list → statement-list statement | empty
13. statement → expression-stmt | compound-stmt | selection-stmt | iteration-stmt | return-stmt
14. expression-stmt → expression ; | ;
15. selection-stmt → if ( expression ) statement | if ( expression ) statement else statement
16. iteration-stmt → while ( expression ) statement
17. return-stmt → return ; | return expression ;
18. expression → var = expression | simple-expression
19. var → ID | ID [ expression ]
20. simple-expression → additive-expression relop additive-expression | additive-expression
21. relop → <= | < | > | >= | == | !=
22. additive-expression → additive-expression addop term | term
23. addop → + | -
24. term → term mulop factor | factor
25. mulop → * | /
26. factor → ( expression ) | var | call | NUM
27. call → ID ( args )
28. args → arg-list | empty
29. arg-list → arg-list , expression | expression
