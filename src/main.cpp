#include "lexer.h"
#include "parser.h"
#include "evaluator.h"
#include "ast.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <sstream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <arquivo.cml>\n";
        return 1;
    }

    std::string filename = argv[1];
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Erro ao abrir arquivo: " << filename << "\n";
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();

    try {
        Lexer lexer(buffer.str());
        std::vector<Token> tokens;
        Token t;
        do { t = lexer.nextToken(); tokens.push_back(t); } while (t.type != TokenType::EOF_);
        
        Parser parser(std::move(tokens));
        auto ast = parser.parseProgram();
        
        // PrintAST para debug (opcional, remova em produção)
        // printAST(ast);

        Evaluator evaluator;
        // Como parseProgram retorna o primeiro statement, iteramos se houver mais.
        // Para este exemplo didático, assumimos que o evaluator executa o nó raiz.
        // Em um projeto real, o parser retornaria um nó StatementList.
        evaluator.run(ast);
        
    } catch (const std::exception& e) {
        std::cerr << "ERRO: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
