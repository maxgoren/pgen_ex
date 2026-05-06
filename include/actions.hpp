#ifndef actions_hpp
#define actions_hpp
#include <iostream>
#include <stack>
#include "token.hpp"
#include "ast.hpp"
#include "visitors.hpp"
using namespace std;

using Symbol = string;

void buildBinaryOpTree(stack<AST*>& semStack, stack<Symbol>& opStack) {
    AST* rhs = semStack.top(); semStack.pop();
    AST* lhs  = semStack.top(); semStack.pop();
    Symbol op = opStack.top(); opStack.pop();
    cout<<"Building "<<op<<" node"<<endl;
    AST* node = new Binary(op, lhs, rhs);
    semStack.push(node);
    PrintVisitor* pv = new PrintVisitor();
    cout<<"Push: "; 
    pv->visit(dynamic_cast<Binary*>(node));
}

void buildUnaryOpTree(stack<AST*>& semStack, stack<Symbol>& opStack) {
    AST* operand = semStack.top(); semStack.pop();
    Symbol op = opStack.top(); opStack.pop();

    AST* node = new Unary(op, operand);
    semStack.push(node);
}


void buildWhileStatement(stack<AST*>& semStack) {
    cout<<"Assembling While Statement"<<endl;
    if (semStack.size() >= 2) {
        PrintVisitor* pv = new PrintVisitor();
        semStack.pop();
        AST* body = semStack.top(); semStack.pop();
        Binary* test = dynamic_cast<Binary*>(semStack.top()); semStack.pop();
        cout<<"Body: ";
        pv->print(body);
        cout<<"Test expr: "<<endl;
        pv->print(test);
        WhileStmt* ws = new WhileStmt();
        ws->body = body;
        ws->testExpr = test;
        semStack.push(ws);  
    }
}

void buildElsePart(stack<AST*>& semStack) {
    ElsePart* ep = new ElsePart();
    ep->body = semStack.top(); semStack.pop();
    semStack.push(ep);
}

void buildIfStatement(stack<AST*>& semStack) {
    cout<<"Assembling IF Statement"<<endl;
    if (semStack.size() >= 2) {
        cout<<"Body: ";
        PrintVisitor* pv = new PrintVisitor();
        AST* flpath = nullptr;
        if (dynamic_cast<ElsePart*>(semStack.top()) != nullptr) {
            flpath = semStack.top(); semStack.pop();
        }
        AST* trpath = semStack.top(); semStack.pop();
        AST* test = semStack.top(); semStack.pop();
        pv->print(trpath);
        cout<<"Test expr: "<<endl;
        pv->print(test);
        IfStmt* ws = new IfStmt();
        ws->truePath = trpath;
        ws->falsePath = flpath;
        ws->testExpr = test;
        semStack.push(ws);  
    }
}

void buildReturnStatement(stack<AST*>& semStack) {
    cout<<"Assembling Return Statement"<<endl;
    AST* retval = semStack.top(); semStack.pop();
    RetStmt* rs = new RetStmt();
    rs->expr = retval;
    semStack.push(rs);
}

void buildPrintStatement(stack<AST*>& semStack) {
    cout<<"Assembling Print Statement"<<endl;
    AST* left = semStack.top(); semStack.pop();
    PrintStmt* pStmt = new PrintStmt();
    pStmt->expr = left;
    semStack.push(pStmt);
}

void buildLetStatement(stack<AST*>& semStack) {
    cout<<"Assembling Let Statement."<<endl;
    AST* left = semStack.top(); semStack.pop();
    LetStmt* lStmt = new LetStmt();
    lStmt->expr = left;
    semStack.push(lStmt);
}

void buildSubscriptExpr(stack<AST*>& semStack) {
    AST* indx = semStack.top(); semStack.pop();
    dynamic_cast<Subscript*>(semStack.top())->indx = indx;
}

void buildProcedureDef(stack<AST*>& semStack) {
    cout<<"Assembling Procedure def"<<endl;
    PrintVisitor* pv = new PrintVisitor();
    Identifier*  name = nullptr;
    ArgsList* args = nullptr;
    StmtSequence* body = nullptr;
    stack<AST*> rev;
    while (!semStack.empty() && dynamic_cast<ArgsList*>(semStack.top()) == nullptr) {
        rev.push(semStack.top());
        semStack.pop();
    }
    if (dynamic_cast<StmtSequence*>(rev.top()) != nullptr) {
        body = (StmtSequence*)rev.top(); rev.pop();
        pv->visit(body);
    } else {
        body = new StmtSequence();
    }
    while (!rev.empty()) {
        body->addStmt(rev.top());
        rev.pop();
    }
    if (dynamic_cast<ArgsList*>(semStack.top()) != nullptr) {
        args = dynamic_cast<ArgsList*>(semStack.top());
        pv->visit(args);
        semStack.pop();
    } else {
        cout<<"\n gulp..."<<endl;
    }
    if (dynamic_cast<Identifier*>(semStack.top()) != nullptr) {
        name = (Identifier*)semStack.top(); semStack.pop();
        pv->visit(name);
    } else {
        cout<<"\n\n hmm.. wheres el name?"<<endl;
    }
    if (dynamic_cast<DefStmt*>(semStack.top()) != nullptr) {
        DefStmt* def = (DefStmt*) semStack.top(); semStack.pop();
        if (def->name == nullptr)
            def->name = name;
        if (def->args == nullptr)
            def->args = args;
        if (def->body == nullptr)
            def->body = body;
        semStack.push(def);
    } else {
        cout<<"Well, fuck."<<endl;
    }
}

void buildExprList(stack<AST*>& semStack) {
    if (semStack.empty())
        return;
    cout<<"Constructing expr list"<<endl;
    AST* t = semStack.top(); semStack.pop();
    if (dynamic_cast<ExprList*>(semStack.top()) != nullptr) {
        auto el = dynamic_cast<ExprList*>(semStack.top()); semStack.pop();
        el->arguments.push_back(t);
        cout<<"Added element to expr list."<<endl;
        if (!semStack.empty() && dynamic_cast<FuncExpr*>(semStack.top()) != nullptr) {
            dynamic_cast<FuncExpr*>(semStack.top())->args = el;
        } else {
            semStack.push(el);
        }
    } else if (!semStack.empty() && dynamic_cast<FuncExpr*>(semStack.top()) != nullptr) {
        dynamic_cast<FuncExpr*>(semStack.top())->args->arguments.push_back(t);
    } else if (!semStack.empty() && dynamic_cast<LetStmt*>(t) && dynamic_cast<ArgsList*>(semStack.top())) {
        dynamic_cast<ArgsList*>(semStack.top())->arguments.push_back(dynamic_cast<LetStmt*>(t));
    } else if (!semStack.empty() && dynamic_cast<ExprList*>(t) != nullptr) {
        semStack.push(t);
        cout<<"Re-push pop'd exprlist."<<endl;
    } else {
        ExprList* el = new ExprList();
        el->arguments.push_back(t);
        semStack.push(el);
        cout<<"Erm... uh huhn..."<<endl;
    }
}

bool isStmt(AST* ast) {
    return (isPrintStmt(ast) || isWhileStmt(ast) || isStmtSequence(ast));
}

void buildStatementSequence(stack<AST*>& semStack) {  
    cout<<"Assembling Statement Sequence."<<endl;
    AST* curr = semStack.top(); semStack.pop();
    if (!semStack.empty() && dynamic_cast<StmtSequence*>(semStack.top())) {
        dynamic_cast<StmtSequence*>(semStack.top())->addStmt(curr);
    } else {
        semStack.push(new StmtSequence(curr));
    }
}

void buildListConstructor(stack<AST*>& semStack) {
    ListConstructor* lc = new ListConstructor();
    lc->args = (ExprList*)semStack.top(); semStack.pop();
    semStack.push(lc);
}

void actionDispatch(int id, stack<AST*>& semStack, stack<Symbol>& opStack) {
    cout<<"    -[Applying Rule: "<<id<<"]"<<endl;
    switch(id) {
        case 2:
            buildStatementSequence(semStack);
            break;
        case 13:
            buildLetStatement(semStack);
            break;
        case 15:
            buildProcedureDef(semStack);
            break;
        case 18:
            buildWhileStatement(semStack);
            break;
        case 20:
            buildPrintStatement(semStack);
            break;
        case 24: // := build assignment ops    
            buildBinaryOpTree(semStack, opStack);
            break;
        case 27: // ==
        case 28: // !=
            buildBinaryOpTree(semStack, opStack);
            break;
        case 31: // <
        case 32: // >
        case 33: // <=
        case 34: // >=
            buildBinaryOpTree(semStack, opStack);
            break;
        case 37: // +
        case 38: // -
            buildBinaryOpTree(semStack, opStack);
            break;
        case 41: // *
        case 42: // /
        case 43: // %
            buildBinaryOpTree(semStack, opStack);
            break;
        case 45: //unary
        case 46:
            buildUnaryOpTree(semStack, opStack);
            break;
        case 51:
            buildExprList(semStack);
            break;
        case 54:
            buildExprList(semStack);
            break;
        case 58:
            buildExprList(semStack);
            break;
        case 62:
            buildReturnStatement(semStack);
            break;
        case 63:
            buildIfStatement(semStack);
            break;
        case 67:    
            buildListConstructor(semStack);
        break;
        case 69: 
            buildSubscriptExpr(semStack);
        break;
        case 70:
            buildElsePart(semStack);
            break;
        default:
            break;
    }
}

Symbol previousSymbol;

void handleTerminalSymbols(Symbol X, Token& a, stack<AST*>& semStack, stack<Symbol>& opStack) {
    bool success = true;
    if (X == "TK_NUM") {
        semStack.push(new Number(a.getString()));
    } else if (X == "TK_ID") {
        semStack.push(new Identifier(a.getString()));
    } else if (X == "TK_STRING") {
        semStack.push(new StringConstant(a.getString()));
    } else if (X == "TK_DEF") {
        semStack.push(new DefStmt());
    } else if (X == "TK_PLUS" || X == "TK_MINUS" || X == "TK_MUL" || X == "TK_DIV" || X == "TK_MOD" || X == "TK_LT" || X == "TK_GT" || X == "TK_LTE" || X == "TK_GTE" || X == "TK_ASSIGN" || X == "TK_EQU" || X == "TK_NEQ" || X == "TK_NOT") {
        opStack.push(a.getString());
    } else if (X == "TK_LPAREN") {
        if (!semStack.empty() && dynamic_cast<Identifier*>(semStack.top()) != nullptr) {
            Identifier* name = (Identifier*)semStack.top(); semStack.pop();
            if (!semStack.empty()) {
                if (dynamic_cast<DefStmt*>(semStack.top()) == nullptr) {
                    FuncExpr* fe = new FuncExpr();     
                    fe->name = name;
                    semStack.push(fe);
                    semStack.push(new ExprList());
                    cout<<"Setup function call with identifier."<<endl;
                } else if (dynamic_cast<DefStmt*>(semStack.top()) && dynamic_cast<DefStmt*>(semStack.top())->name == nullptr) {
                    semStack.push(name);
                    semStack.push(new ArgsList());
                    cout<<"Added name to function definition."<<endl;
                }
            } else {
                FuncExpr* fe = new FuncExpr();     
                fe->name = name;
                semStack.push(fe);
                semStack.push(new ExprList());
                cout<<"Setup function call instead of function def."<<endl;
            }
        }
    } else if (X == "TK_LSQB") {
        if (previousSymbol == "TK_ID") {
            Identifier* name = (Identifier*)semStack.top(); semStack.pop();
            cout<<"Creating Subscripted access."<<endl;
            semStack.push(new Subscript(name, nullptr));
        } else {
            cout<<"Creating List Constructor expression"<<endl;
            semStack.push(new ExprList());
        }
    } else {
        success = false;
    }
    if (success) {
        cout<<"\t \t \t \tPUSH("<<a.getString()<<")"<<endl;

    }
    previousSymbol = X;
}

#endif