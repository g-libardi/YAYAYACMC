### Visão geral

Este repositório implementa um compilador didático para **C-** com as fases:

- **Scanner (Flex)**: tokenização com contagem de linhas, comentários `/* ... */` não aninhados e erro léxico.
- **Parser (Bison)**: reconhecimento da gramática e construção de **AST**.
- **Análise Semântica (percurso na AST)**: checagens mínimas exigidas (declarações/uso, duplicadas, tipos, regras mínimas de `main/input/output`).
- **Código Intermediário (3 endereços)**: linearização da AST para **TAC em quádruplas**, sem otimização.

Ao final de uma compilação bem-sucedida o compilador gera arquivos em `./out` e também imprime o resumo no `stdout`.

---

### Estrutura do projeto

```
.
├── lexer/
│   ├── lexer.l            # regras do Flex (scanner)
│   └── lexer.h            # enum de tokens (legado; tokens principais vêm do Bison)
├── parser/
│   └── parser.y           # gramática Bison + construção da AST
├── ast/
│   ├── ast.h, ast.c       # estrutura e helpers da AST
│   └── ast_dot.h, ast_dot.c
├── symtab/
│   ├── symtab.h, symtab.c # tabela de símbolos (escopos + funcs/vars/arrays)
│   └── symtab_dump.h, symtab_dump.c
├── semantic/
│   ├── semantic.h
│   └── semantic.c         # análise semântica (percurso da AST)
├── ir/
│   ├── ir.h, ir.c         # estrutura de quádruplas (IRProgram + emit/write)
│   └── ir_gen.h, ir_gen.c # geração de IR a partir da AST
├── tools/
│   └── lexdump.c          # utilitário para rodar apenas o lexer (dump de tokens)
├── tests/
│   ├── inputs/            # programas de teste (lexer + parser/semântico/IR)
│   ├── expected/          # goldens (.out/.err/.code)
│   └── run_tests.sh       # runner
├── Makefile
└── main.c                 # entrypoint do compilador
```

Arquivos gerados (build):
- `parser/parser.tab.c`, `parser/parser.tab.h` (Bison)
- `lexer/lex.yy.c` (Flex)

---

### Fluxo de compilação

1. **Parse** (Bison):
   - lê tokens do Flex (`yylex`)
   - constrói a **AST** e expõe `parser_ast_root`
   - em erro sintático, imprime `ERRO SINTATICO: ...`
2. **Semântico** (percurso na AST):
   - constrói a tabela de símbolos (com escopos)
   - checa e acumula erros semânticos no formato:
     - `ERRO SEMANTICO: identificador ''id'' - LINHA: X`
3. **Saídas** (apenas se parse+semântico não tiverem erros):
   - AST em Graphviz DOT
   - Tabela de símbolos completa
   - IR (quádruplas / TAC)

---

### Dependências

- `gcc`
- `flex`
- `bison`
- (opcional) `graphviz` (`dot`) para renderizar a AST
- `python3` (usado apenas pelo runner de testes para normalizar trailing newlines)

---

### Como compilar

```bash
make
```

Para limpar:

```bash
make clean
```

---

### Como executar

Compilar um arquivo C-:

```bash
./yayayacmc caminho/arquivo.cminus
```

Flags (podem aparecer antes ou depois do arquivo):
- `--lex` / `--scan`: roda apenas o lexer (sem parser)
- `--tokens`: imprime stream de tokens no `stdout`
- `-h` / `--help`: ajuda

Exemplos:

```bash
./yayayacmc --lex --tokens tests/inputs/t01_basic.cminus
./yayayacmc tests/inputs/p09_ir_if_while.cminus
./yayayacmc tests/inputs/p09_ir_if_while.cminus --tokens
```

---

### Outputs em `./out`

Quando a compilação é bem-sucedida (sem erros léxicos, sintáticos e semânticos), são gerados:
- `out/ast.dot`: AST em Graphviz DOT
- `out/symtab.txt`: tabela de símbolos completa
- `out/ir.quad`: IR em quádruplas (TAC)

Além disso, o `stdout` contém as seções:
- `=== SYMBOL TABLE ===`
- `=== AST (dot) ===`
- `=== IR (quadruples) ===`

Renderizar a AST:

```bash
dot -Tpng out/ast.dot -o out/ast.png
```

---

### Implementações/decisões usadas

- **Lexer (Flex)**:
  - whitespace é ignorado
  - comentários `/* ... */` são ignorados
  - comentário aninhado ou comentário não terminado gera `ERRO LEXICO`
  - `ID` e `NUM` preenchem `yylval` com o lexema
- **Parser (Bison)**:
  - constrói AST em `parser/parser.y`
  - `yyerror()` tenta extrair token inesperado e esperado e imprime no formato exigido
- **Semântico (Kenneth C-)**:
  - `input()` e `output(int)` são predefinidas globalmente e não podem ser redefinidas
  - a última declaração do programa deve ser `void main(void)`
- **IR (quádruplas)**:
  - sem otimização
  - controle de fluxo via `LAB`, `GOTO`, `IFF`
  - chamadas via `PARAM`/`CALL`
  - aritmética e relacionais com temporários `tN`

---

### Testes

Rodar todos os testes:

```bash
./tests/run_tests.sh
```

Convenção:
- `tests/inputs/t*.cminus` roda com `./lexdump` (lexer)
- `tests/inputs/p*.cminus` roda com `./yayayacmc` (parser/semântico/IR)



