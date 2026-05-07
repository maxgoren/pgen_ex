#include <fstream>
#include <iostream>
#include "include/lexer.hpp"
#include "include/parse.hpp"
#include "include/visitors.hpp"
#include "include/codegen.hpp"
#include "include/hellapint.h"
using namespace std;

AST* stringToAST(string input, Lexer lexer, Parser parser) {
    StringBuffer* sb = new StringBuffer();
    sb->init(input);
    vector<Token> tokens = lexer.lex(sb);
    return parser.parse(tokens, "stmt-seq");
}

void interpreter(ParseTable& table, string expr, int nv) {
    Lexer lexer;
    Parser parser(table, terminalSymbols, nonTerminalSymbols);
    parser.setNoiseLevel(nv);
    string inbuff = expr;
    StringBuffer* sb = new StringBuffer();
    PrintVisitor* pv = new PrintVisitor();
    EvalVisitor* ev  = new EvalVisitor();
    CodeGenVisitor* cgv = new CodeGenVisitor();
    do {
        AST* ast = stringToAST(inbuff, lexer, parser);
        pv->print(ast);
        ev->eval(ast);
        cgv->generate(ast);
        cout<<"\n -=> ";
        getline(cin, inbuff);
    } while (inbuff != "quit");
}


int main(int argc, char* argv[]) {
    initParseTable();
    string iterfib = "prev := 0; curr := 1; while (curr < 150) { next := prev + curr; print next; prev := curr; curr := next; next; }";
    string recfib = "def fib(let k) { if (k < 2) { return 1; }; return fib(k-1)+fib(k-2); }; fib(6)";
    int nv = 0;
    if (argc == 2 && argv[1][0] == '-') {
        for (int i = 0; argv[1][i]; i++) {
            if (argv[1][i] == 'v') nv++;
        }
    }
    interpreter(parseTable, recfib, nv);
    return 0;
}