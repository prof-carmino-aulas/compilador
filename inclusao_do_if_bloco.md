## Gramática da linguagem em BNF

```bnf
<programa> ::= <lista_comandos>

<lista_comandos> ::= <comando>
                   | <comando> <lista_comandos>

<comando> ::= <declaracao>
            | <atribuicao>
            | <impressao>
            | <condicional>
            | <bloco>

<declaracao> ::= <tipo> <identificador> "=" <expressao> ";"

<tipo> ::= "int"
         | "float"
         | "double"

<atribuicao> ::= <identificador> "=" <expressao> ";"

<impressao> ::= "print" "(" <expressao> ")" ";"
              | "print" "(" <string> ")" ";"

<condicional> ::= "if" "(" <expressao> ")" <bloco_ou_comando>
                | "if" "(" <expressao> ")" <bloco_ou_comando> "else" <bloco_ou_comando>

<bloco_ou_comando> ::= <bloco>
                     | <comando>

<bloco> ::= "{" <lista_comandos> "}"

<expressao> ::= <comparacao>

<comparacao> ::= <aditiva>
               | <aditiva> <operador_relacional> <aditiva>

<operador_relacional> ::= "<"
                        | ">"
                        | "<="
                        | ">="
                        | "=="
                        | "!="

<aditiva> ::= <termo>
            | <aditiva> "+" <termo>
            | <aditiva> "-" <termo>

<termo> ::= <fator>
          | <termo> "*" <fator>
          | <termo> "/" <fator>

<fator> ::= <numero>
          | <identificador>
          | "(" <expressao> ")"

<identificador> ::= <letra> <resto_identificador>

<resto_identificador> ::= ""
                        | <caractere_identificador> <resto_identificador>

<caractere_identificador> ::= <letra>
                            | <digito>
                            | "_"

<numero> ::= <inteiro>
           | <real>

<inteiro> ::= <digito>
            | <digito> <inteiro>

<real> ::= <inteiro> "." <inteiro>

<string> ::= "\"" <conteudo_string> "\""

<conteudo_string> ::= ""
                    | <caractere_string> <conteudo_string>

<letra> ::= "a" | "b" | "c" | ... | "z"
          | "A" | "B" | "C" | ... | "Z"
          | "_"

<digito> ::= "0" | "1" | "2" | "3" | "4"
           | "5" | "6" | "7" | "8" | "9"
```


A gramática mostra que a linguagem é formada por uma sequência de comandos. Cada comando pode ser uma declaração de variável, uma atribuição, uma impressão, um comando condicional ou um bloco. A inclusão do comando `if/else` exige alterações coordenadas em todas as etapas do compilador: o lexer passa a reconhecer novos tokens, o parser passa a reconhecer a nova estrutura sintática, a AST recebe um nó próprio para representar o comando condicional e o evaluator passa a executar a escolha entre os ramos `then` e `else`.

## Objetivo da alteração

Em conjunto, as alterações seguem a sequência natural de um compilador/interpretador simples: primeiro o lexer reconhece novos tokens; depois o parser organiza esses tokens em uma árvore sintática; em seguida a AST recebe um nó próprio para representar o `if`; por fim, o evaluator interpreta esse novo nó e decide qual bloco executar.

Do ponto de vista didático, a mudança principal é a inclusão de controle de fluxo condicional na linguagem. Para isso, o projeto precisou ser alterado em quatro camadas:

1. **Léxico**: reconhecer `if`, `else`, operadores relacionais e chaves.
2. **Sintaxe**: montar a estrutura do comando condicional e dos blocos.
3. **AST**: representar o `if` como nó próprio.
4. **Execução**: avaliar a condição e decidir qual ramo executar.

## 1. Arquivo `src/ast.h`

### 1.1. Padronização visual das estruturas da AST

A primeira parte da alteração reorganiza visualmente as estruturas da árvore sintática abstrata. Estruturas como `Node`, `NumLiteral`, `StringLiteral`, `VarRef`, `BinOp`, `PrintStmt`, `DeclStmt` e `AssignStmt` deixam de ficar em uma única linha e passam a seguir um padrão mais legível, com abertura e fechamento de chaves em linhas próprias.

Essa alteração não muda o comportamento do compilador. Ela melhora a leitura do código e facilita a explicação em aula, porque cada estrutura passa a ter seus atributos e construtores visualmente separados.

```diff
-struct Node { virtual ~Node() = default; };
+struct Node
+{
+    virtual ~Node() = default;
+};
```

```diff
-struct NumLiteral : Node { 
+struct NumLiteral : Node
+{
```

```diff
-struct StringLiteral : Node { 
+struct StringLiteral : Node
+{
```

```diff
-struct VarRef : Node { 
+struct VarRef : Node
+{
```

```diff
-struct BinOp : Node {
+struct BinOp : Node
+{
```

```diff
-struct PrintStmt : Node { 
+struct PrintStmt : Node
+{
```

```diff
-struct DeclStmt : Node {
+struct DeclStmt : Node
+{
```

```diff
-struct AssignStmt : Node {
+struct AssignStmt : Node
+{
```

### 1.2. Inclusão do nó `IfStmt` na AST

No `ast.h`, a estrutura `IfStmt` foi incluída para representar o comando `if` dentro da árvore sintática abstrata. Ela possui três partes: `condition`, que armazena a expressão condicional; `thenBranch`, que armazena o bloco executado quando a condição é verdadeira; e `elseBranch`, que armazena o bloco alternativo, podendo ser nulo.

Essa estrutura é necessária porque o `if` não é apenas uma expressão matemática. Ele é uma instrução de controle de fluxo. Por isso, precisa de um nó próprio na AST.

```diff
-struct Program : Node {
+struct IfStmt : Node
+{
+    std::unique_ptr<Node> condition;
+    std::unique_ptr<Node> thenBranch;
+    std::unique_ptr<Node> elseBranch; // pode ser nulo
+
+    IfStmt(
+        std::unique_ptr<Node> c,
+        std::unique_ptr<Node> t,
+        std::unique_ptr<Node> e = nullptr)
+        : condition(std::move(c)),
+          thenBranch(std::move(t)),
+          elseBranch(std::move(e)) {}
+};
+
+struct Program : Node
+{
```

---

## 2. Arquivo `src/evaluator.cpp`

### 2.1. Reconhecimento do nó `IfStmt` durante a execução

No `evaluator.cpp`, a atualização de `run` é necessária para que o interpretador reconheça o nó `IfStmt` durante a execução. O `dynamic_cast` verifica o tipo real do nó recebido. Se for uma declaração, executa `executeDecl`; se for uma atribuição, executa `executeAssign`; se for um `print`, executa `executePrint`; e, agora, se for um `if`, executa `executeIf`.

A ordem segue a mesma lógica de reconhecimento dos demais comandos e mantém a execução baseada no tipo do nó da AST.

```diff
+        else if (auto* ifStmt = dynamic_cast<IfStmt*>(root.get())) executeIf(ifStmt);
```

### 2.2. Avaliação dos operadores relacionais

A atualização de `eval` para operadores relacionais permite que expressões como `x > 5`, `a == b` e `idade <= 18` retornem um valor numérico. Como o interpretador trabalha com `double`, o resultado da comparação foi definido como `1.0` para verdadeiro e `0.0` para falso.

Isso simplifica a execução do `if`, porque basta avaliar a condição e verificar se o resultado é diferente de zero.

A comparação com `std::abs(left - right) < 1e-9` em `==` evita problemas comuns de precisão com números de ponto flutuante. Em vez de exigir que dois valores `double` sejam exatamente iguais, o código considera que eles são iguais se a diferença for muito pequena. O mesmo critério é invertido em `!=`. Isso é importante porque operações com `float` e `double` podem produzir pequenas imprecisões internas.

```diff
+        if (bin->op == "<") return left < right ? 1.0 : 0.0;
+        if (bin->op == ">") return left > right ? 1.0 : 0.0;
+        if (bin->op == "<=") return left <= right ? 1.0 : 0.0;
+        if (bin->op == ">=") return left >= right ? 1.0 : 0.0;
+        if (bin->op == "==") return std::abs(left - right) < 1e-9 ? 1.0 : 0.0;
+        if (bin->op == "!=") return std::abs(left - right) >= 1e-9 ? 1.0 : 0.0;
```

### 2.3. Implementação do método `executeIf`

Por fim, o método `executeIf` executa a lógica do comando condicional. Primeiro, ele avalia a condição com `eval`. Se o resultado for diferente de zero, executa `thenBranch`. Caso contrário, se existir `elseBranch`, executa o bloco do `else`.

A ordem é obrigatória: a condição precisa ser avaliada antes da escolha do caminho; o bloco verdadeiro só pode ser executado se a condição for verdadeira; o bloco alternativo só pode ser executado se a condição for falsa e se realmente existir um `else`.

```diff
+void Evaluator::executeIf(const IfStmt* stmt) {
+    double condition = eval(stmt->condition.get());
+
+    if (std::abs(condition) >= 1e-9) {
+        run(stmt->thenBranch);
+    } else if (stmt->elseBranch) {
+        run(stmt->elseBranch);
+    }
+}
+
```

---

## 3. Arquivo `src/evaluator.h`

### 3.1. Declaração do método `executeIf`

No `evaluator.h`, a inclusão de `executeIf` declara que o interpretador agora sabe executar um novo tipo de instrução. Como já existiam métodos específicos para declaração, atribuição e impressão, a criação de um método próprio para `if` mantém o mesmo padrão de organização.

Cada tipo de nó executável tem sua própria função.

```diff
+    void executeIf(const IfStmt* stmt);
```

---

## 4. Arquivo `src/lexer.cpp`

### 4.1. Reconhecimento de `if` e `else` como palavras reservadas

No `lexer.cpp`, a atualização de `isKeyword` tem o objetivo de informar ao analisador léxico que `if` e `else` são palavras reservadas da linguagem. Isso impede que o programador crie variáveis com esses nomes e permite que o parser reconheça essas palavras como comandos de controle de fluxo.

A ordem aparece junto de `int`, `float`, `double` e `print` porque todas essas palavras pertencem ao mesmo grupo conceitual: termos reservados pela gramática da linguagem.

```diff
-bool Lexer::isKeyword(const std::string& s) {
-    if (s == "int") return true;
-    if (s == "float") return true;
-    if (s == "double") return true;
-    if (s == "print") return true;
+bool Lexer::isKeyword(const std::string &s)
+{
+    if (s == "int")
+        return true;
+    if (s == "float")
+        return true;
+    if (s == "double")
+        return true;
+    if (s == "print")
+        return true;
+    if (s == "if")
+        return true;
+    if (s == "else")
+        return true;
```

### 4.2. Classificação de identificadores e palavras reservadas

Ainda no `lexer.cpp`, a atualização da parte dos identificadores em `nextToken` transforma o texto lido em um token específico. Quando o lexer encontra uma sequência de letras, ele inicialmente não sabe se aquilo é uma variável ou uma palavra da linguagem.

Por isso, o valor textual é comparado com as palavras reservadas conhecidas. Se for `if`, o token gerado será `TokenType::IF`; se for `else`, será `TokenType::ELSE`; caso contrário, será `TokenType::IDENTIFIER`.

A ordem é importante porque a verificação de palavras reservadas precisa acontecer antes da classificação como identificador genérico.

```diff
-        if (tok.value == "int") tok.type = TokenType::INT;
-        else if (tok.value == "float") tok.type = TokenType::FLOAT;
-        else if (tok.value == "double") tok.type = TokenType::DOUBLE;
-        else if (tok.value == "print") tok.type = TokenType::PRINT;
-        else tok.type = TokenType::IDENTIFIER;
+        if (tok.value == "int")
+            tok.type = TokenType::INT;
+        else if (tok.value == "float")
+            tok.type = TokenType::FLOAT;
+        else if (tok.value == "double")
+            tok.type = TokenType::DOUBLE;
+        else if (tok.value == "print")
+            tok.type = TokenType::PRINT;
+        else if (tok.value == "if")
+            tok.type = TokenType::IF;
+        else if (tok.value == "else")
+            tok.type = TokenType::ELSE;
+        else
+            tok.type = TokenType::IDENTIFIER;
```

### 4.3. Reconhecimento de operadores relacionais e chaves

A atualização do `switch(c)` em `nextToken` serve para reconhecer operadores e delimitadores formados por caracteres individuais ou por pares de caracteres. Os operadores `+`, `-`, `*` e `/` continuam simples, pois usam apenas um caractere.

Já `==`, `!=`, `<=` e `>=` exigem uma verificação adicional do próximo caractere. Por isso, nos casos de `=`, `!`, `<` e `>`, o código olha para `src[pos + 1]` antes de decidir qual token produzir. Essa ordem evita erros como interpretar `==` como dois sinais de atribuição ou `<=` como apenas `<`.

A inclusão de `{` e `}` no `switch(c)` permite representar blocos de comandos. Isso é necessário porque o `if` normalmente controla não apenas uma instrução isolada, mas um conjunto de instruções. As chaves indicam onde o bloco começa e termina. Sem esses tokens, o parser não teria como saber quais comandos pertencem ao corpo do `if` ou ao corpo do `else`.

```diff
-            case '=': tok.type = TokenType::ASSIGN; break;
+        case '=':
+            if (pos + 1 < src.size() && src[pos + 1] == '=')
+            {
+                tok.type = TokenType::EQ;
+                tok.value = "==";
+                pos += 2;
+                return tok;
+            }
+            tok.type = TokenType::ASSIGN;
+            break;
+
+        case '!':
+            if (pos + 1 < src.size() && src[pos + 1] == '=')
+            {
+                tok.type = TokenType::NE;
+                tok.value = "!=";
+                pos += 2;
+                return tok;
+            }
+            throw std::runtime_error("Caractere inválido na linha " + std::to_string(line));
+
+        case '<':
+            if (pos + 1 < src.size() && src[pos + 1] == '=')
+            {
+                tok.type = TokenType::LE;
+                tok.value = "<=";
+                pos += 2;
+                return tok;
+            }
+            tok.type = TokenType::LT;
+            break;
+
+        case '>':
+            if (pos + 1 < src.size() && src[pos + 1] == '=')
+            {
+                tok.type = TokenType::GE;
+                tok.value = ">=";
+                pos += 2;
+                return tok;
+            }
+            tok.type = TokenType::GT;
+            break;
```

```diff
+        case '{':
+            tok.type = TokenType::LBRACE;
+            break;
+        case '}':
+            tok.type = TokenType::RBRACE;
+            break;
```

### 4.4. Ajustes de formatação em métodos auxiliares

As demais alterações em `lexer.cpp` ajustam a formatação dos métodos `nextToken`, `skipWhitespace`, `readIdentifier`, `readNumber` e `readString`. Essas mudanças tornam o código mais legível, mas não alteram diretamente a lógica principal do analisador léxico.

```diff
-void Lexer::skipWhitespace() {
-    while (pos < src.size() && std::isspace(src[pos])) {
-        if (src[pos] == '\n') line++;
+void Lexer::skipWhitespace()
+{
+    while (pos < src.size() && std::isspace(src[pos]))
+    {
+        if (src[pos] == '\n')
+            line++;
```

---

## 5. Arquivo `src/lexer.h`

### 5.1. Inclusão dos novos tipos de token

A alteração começa conceitualmente pelo `lexer.h` porque o compilador precisa reconhecer novos tipos de símbolos antes de qualquer análise sintática. Ao incluir `IF`, `ELSE`, operadores relacionais (`EQ`, `NE`, `LT`, `GT`, `LE`, `GE`) e chaves (`LBRACE`, `RBRACE`) no `TokenType`, o analisador léxico passa a ter categorias formais para representar esses elementos.

Sem essa etapa, palavras como `if` e `else` seriam tratadas como identificadores comuns, e símbolos como `<=` ou `==` não poderiam ser diferenciados corretamente de operadores simples. Essa ordem é necessária porque o léxico é a primeira fase do compilador: tudo que vem depois depende dos tokens produzidos por ele.

```diff
-    INT, FLOAT, DOUBLE, PRINT,
+    INT, FLOAT, DOUBLE, PRINT, IF, ELSE,
```

```diff
-    ASSIGN, SEMICOLON, LPAREN, RPAREN,
+    ASSIGN, EQ, NE, LT, GT, LE, GE, 
+    SEMICOLON, LPAREN, RPAREN, LBRACE, RBRACE,
```

---

## 6. Arquivo `src/parser.cpp`

### 6.1. Melhoria das mensagens de erro em `expect`

No `parser.cpp`, a atualização de `expect` serve para melhorar a mensagem de erro quando o parser espera encontrar `if`, `else`, `{` ou `}`. Isso não muda a lógica principal do compilador, mas torna os erros mais compreensíveis.

Por exemplo, se o usuário esquecer uma chave de fechamento, a mensagem poderá indicar que era esperado `}`. Essa atualização acompanha os novos tokens adicionados ao `lexer.h`.

```diff
+            case TokenType::IF:       expected = "'if'"; break;
+            case TokenType::ELSE:     expected = "'else'"; break;
+            case TokenType::LBRACE:   expected = "'{'"; break;
+            case TokenType::RBRACE:   expected = "'}'"; break;
```

### 6.2. Atualização de `parseStatement`

A atualização de `parseStatement` é necessária porque o parser precisa decidir qual tipo de instrução está lendo. Antes, ele reconhecia declarações, atribuições e `print`. Com a nova linguagem, ele também precisa reconhecer `if` e blocos iniciados por `{`.

A ordem é importante: primeiro são verificados comandos que começam com palavras específicas (`int`, `float`, `double`, `print`, `if`), depois blocos, e, caso nada seja reconhecido, é gerado erro de instrução inválida.

```diff
+    if (current().type == TokenType::IF)
+        return parseIfStmt();
+
+    if (current().type == TokenType::LBRACE)
+        return parseBlock();
```

### 6.3. Inclusão de `parseIfStmt`

O método `parseIfStmt` descreve a estrutura esperada do comando condicional. Ele exige a palavra `if`, depois `(`, em seguida uma expressão condicional, depois `)`, e finalmente o bloco ou instrução que será executado se a condição for verdadeira.

Depois disso, ele verifica se existe um `else`. Caso exista, lê também o bloco ou instrução alternativa. Essa ordem segue diretamente a sintaxe da linguagem C:

```c
if (condicao) {
    comandos
} else {
    comandos
}
```

```diff
+std::unique_ptr<Node> Parser::parseIfStmt() {
+    expect(TokenType::IF);
+    expect(TokenType::LPAREN);
+
+    auto condition = parseExpression();
+
+    expect(TokenType::RPAREN);
+
+    auto thenBranch = parseBlockOrStatement();
+
+    std::unique_ptr<Node> elseBranch = nullptr;
+
+    if (current().type == TokenType::ELSE) {
+        advance();
+        elseBranch = parseBlockOrStatement();
+    }
+
+    return std::make_unique<IfStmt>(
+        std::move(condition),
+        std::move(thenBranch),
+        std::move(elseBranch)
+    );
+}
```

### 6.4. Inclusão de `parseBlock`

O método `parseBlock` existe para reunir várias instruções dentro de um único nó `Program`. Ele começa exigindo `{`, depois lê instruções enquanto não encontra `}` ou fim de arquivo, e finalmente exige `}`.

Essa ordem é essencial porque o bloco precisa ter início e fim bem definidos. Assim, o compilador sabe exatamente quais comandos pertencem ao corpo do `if` ou do `else`.

```diff
+std::unique_ptr<Node> Parser::parseBlock() {
+    expect(TokenType::LBRACE);
+
+    std::vector<std::unique_ptr<Node>> stmts;
+
+    while (current().type != TokenType::RBRACE &&
+           current().type != TokenType::EOF_) {
+        stmts.push_back(parseStatement());
+    }
+
+    expect(TokenType::RBRACE);
+
+    return std::make_unique<Program>(std::move(stmts));
+}
```

### 6.5. Inclusão de `parseBlockOrStatement`

O método `parseBlockOrStatement` foi incluído para permitir duas formas de uso do `if`. A primeira é com bloco:

```c
if (x > 5) {
    print("maior");
}
```

A segunda é com uma única instrução:

```c
if (x > 5)
    print("maior");
```

Esse método verifica se o próximo token é `{`. Se for, chama `parseBlock`; se não for, chama `parseStatement`. A ordem evita duplicação de código dentro de `parseIfStmt`.

```diff
+std::unique_ptr<Node> Parser::parseBlockOrStatement() {
+    if (current().type == TokenType::LBRACE) {
+        return parseBlock();
+    }
+
+    return parseStatement();
+}
```

### 6.6. Alteração do ponto de entrada das expressões

A substituição de `parseExpression` por uma chamada a `parseComparison` muda o ponto de entrada das expressões. Antes, a expressão começava diretamente pela soma e subtração. Agora, ela precisa considerar também comparações como `x > 5`, `a == b` e `idade <= 18`.

Por isso, `parseExpression` passa a delegar para `parseComparison`, que fica no nível mais externo da hierarquia de precedência.

```diff
+    return parseComparison();
+}
+
+std::unique_ptr<Node> Parser::parseComparison() {
```

### 6.7. Inclusão de `parseComparison`

O método `parseComparison` trata operadores relacionais. Ele primeiro chama `parseAdditive`, porque cada lado de uma comparação pode conter uma expressão aritmética.

Por exemplo:

```c
if (x + 2 > y - 3)
```

Nesse caso, `x + 2` e `y - 3` precisam ser resolvidos como expressões aritméticas antes da comparação `>`. Essa ordem preserva a precedência correta: primeiro operações aritméticas internas, depois comparação.

```diff
+std::unique_ptr<Node> Parser::parseComparison() {
+    auto left = parseAdditive();
+
+    while (current().type == TokenType::LT ||
+           current().type == TokenType::GT ||
+           current().type == TokenType::LE ||
+           current().type == TokenType::GE ||
+           current().type == TokenType::EQ ||
+           current().type == TokenType::NE) {
+
+        auto op = current().value;
+        advance();
+
+        auto right = parseAdditive();
+
+        left = std::make_unique<BinOp>(
+            op,
+            std::move(left),
+            std::move(right)
+        );
+    }
+
+    return left;
+}
```

### 6.8. Separação de `parseAdditive`

O método `parseAdditive` mantém a responsabilidade anterior de analisar `+` e `-`, mas agora ele fica abaixo de `parseComparison`. Ele chama `parseTerm`, que normalmente trata `*` e `/`.

Isso mantém a precedência matemática tradicional: multiplicação e divisão são analisadas antes de soma e subtração, e todas elas são analisadas antes dos operadores relacionais.

```diff
+std::unique_ptr<Node> Parser::parseAdditive() {
```

```diff
-    while (current().type == TokenType::PLUS || current().type == TokenType::MINUS) {
+
+    while (current().type == TokenType::PLUS ||
+           current().type == TokenType::MINUS) {
```

---

## 7. Arquivo `src/parser.h`

### 7.1. Declaração dos novos métodos do parser

No `parser.h`, os novos métodos foram declarados para separar responsabilidades dentro da análise sintática. `parseIfStmt` trata especificamente o comando `if`; `parseBlock` trata blocos entre chaves; `parseBlockOrStatement` permite aceitar tanto um bloco quanto uma instrução isolada; `parseComparison` trata operadores relacionais; e `parseAdditive` preserva a análise de soma e subtração.

Essa divisão evita concentrar toda a lógica em `parseExpression` e torna a gramática mais organizada.

```diff
+    std::unique_ptr<Node> parseIfStmt();
+    std::unique_ptr<Node> parseBlock();
+    std::unique_ptr<Node> parseBlockOrStatement();
```

```diff
+    std::unique_ptr<Node> parseComparison();
+    std::unique_ptr<Node> parseAdditive();
```

---

## 8. Arquivos de teste

### 8.1. Arquivo `src/tests/02_expressions.cml`

As alterações no arquivo de teste adicionam parênteses nas expressões impressas. Isso torna a sintaxe dos testes compatível com a forma esperada pelo parser para o comando `print`, caso a gramática esteja tratando a impressão como `print(expressao)`.

```diff
-print x + y * 3;
-print (x + y) * 3;
-print x / y;
+print (x + y * 3);
+print (x + y * 3);
+print (x / y);
```

Observação didática: a segunda alteração altera também o sentido matemático do teste original. Antes, havia uma expressão com precedência forçada por parênteses, `(x + y) * 3`. Depois, ela foi trocada por `x + y * 3`, que respeita a precedência tradicional da multiplicação antes da soma. Se o objetivo da aula for testar precedência, é recomendável manter um caso com `(x + y) * 3`.

### 8.2. Arquivo `src/tests/03_strings.cml`

O teste de strings também passa a usar `print(...)`, mantendo o padrão sintático adotado nos demais testes.

```diff
-print "Olá, Alunos!";
+print ("Olá, Alunos!");
```

```diff
-print nota;
+print (nota);
```

---


