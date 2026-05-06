#ifndef visitors_hpp
#define visitors_hpp
#include "ast.hpp"
#include "object.hpp"
#include <iostream>
#include <stack>
#include <map>
#include <cmath>
#include <unordered_map>
using namespace std;


class ReturnStmtException : public std::exception {
    virtual const char* what() const throw() {
        return "return stmt";
    }
};


struct EvalVisitor : Visitor {
    stack<Object> sv;
    unordered_map<string, Object> valTable;
    stack<unordered_map<string, Object>> envStack;
    map<string, DefStmt*> procedures;
    void visit(Number* n) {
        sv.push(Object(stod(n->value)));
    }  
    void visit(Identifier* n) {
        sv.push(valTable[n->name]);
    }
    void visit(Binary* bexpr) {
        if (bexpr->op == ":=") {
            Object rhs;
            if (dynamic_cast<ExprList*>(bexpr->right) != nullptr) {
                bexpr->right->accept(this);
                rhs.type = LIST;
                rhs.listval = new deque<Object>();
                for (int i = 0; i < ((ExprList*)bexpr->right)->arguments.size(); i++) {
                    rhs.listval->push_front(sv.top());
                    sv.pop();
                }
            } else {
                bexpr->right->accept(this);
                rhs = sv.top(); sv.pop(); 
            }
            valTable[((Identifier*)bexpr->left)->name] = rhs;
            sv.push(rhs);
            return;
        }
        bexpr->left->accept(this);
        bexpr->right->accept(this);
        Object robj = sv.top(); sv.pop();
        Object lobj = sv.top(); sv.pop();
        double rhs = robj.numval;
        double lhs = lobj.numval;
        switch (bexpr->op[0]) {
            case '+': sv.push(lhs + rhs); break;
            case '-': sv.push(lhs - rhs); break;
            case '/': sv.push(lhs / rhs); break;
            case '*': sv.push(lhs * rhs); break;
            case '%': sv.push(std::fmod(lhs, rhs)); break;
            case '<': {
                if (bexpr->op[1] == '=') sv.push(lhs <= rhs); 
                else sv.push(lhs < rhs); 
            } break;
            case '>': {
                if (bexpr->op[1] == '=') sv.push(lhs >= rhs); 
                else sv.push(lhs > rhs); 
            } break;
            case '=': sv.push(lhs == rhs); break;
            case '!': sv.push(lhs != rhs); break;
            default: break;
        }
        cout<<"{ "<<lhs<<" "<<bexpr->op<<" "<<rhs<<" := "<<"["<<sv.top().toString()<<"] }"<<endl;
    }
    void visit(Unary* uexpr) {
        uexpr->left->accept(this);
        switch (uexpr->op[0]) {
            case '-': sv.top().numval = -sv.top().numval; break;
            case '!': sv.top().boolval = !sv.top().boolval; break;
        }
    }
    void visit(PrintStmt* ps) {
        ps->expr->accept(this);
        cout<<sv.top().toString()<<endl;
        sv.pop();
    }
    void visit(WhileStmt* ws) {
        ws->testExpr->accept(this);
        while (sv.top().boolval) {
            ws->body->accept(this);
            ws->testExpr->accept(this);
        } 
        sv.pop();
    }
    void visit(LetStmt* ls) {
        ls->expr->accept(this);
    }
    void visit(IfStmt* is) {
        is->testExpr->accept(this); 
        bool result = sv.top().boolval; sv.pop();
        if (result) { 
            is->truePath->accept(this);
        } else {
            if (is->falsePath != nullptr)
                is->falsePath->accept(this);
        }
    }
    void visit(ElsePart* ep) {
        ep->body->accept(this);
    }
    void visit(RetStmt* rs) {
        rs->expr->accept(this);
        throw ReturnStmtException();
    }
    void visit(StmtSequence* ss) {
            if (ss->stmt != nullptr) {
                ss->stmt->accept(this);
            }
            if (ss->next != nullptr) {
                ss->next->accept(this);
            }
    }
    void visit(ExprStmt* es) { es->expr->accept(this); }
    void visit(DefStmt* ds) {
        string id = (ds->name == nullptr) ? "":ds->name->name;
        if (id != "") {
            cout<<"Storing procedure as "<<id<<endl;
            procedures[id] = ds;
        } else {
            cout<<"Cant store a procedure without a name, chief."<<endl;
        }
    }
    bool isSpecialForm(string name) {
        return name == "length" || name == "empty" || name == "push";
    }
    void visit(FuncExpr* expr) {
        string name = "";
        if (expr->name != nullptr) {
            name = expr->name->name;
        } else {
            cout<<"Missing a name, bailing out."<<endl;
            return;
        }
        cout<<"Getting procedure: "<<name<<endl;
        if (isSpecialForm(name)) {
            expr->args->accept(this);
            if (name == "length") {
                Object v = sv.top(); sv.pop();
                sv.push((double)v.listval->size());
            }
            return;
        }
        DefStmt* ds = procedures[name];
        if (ds != nullptr) {
            unordered_map<string,Object> args;
            auto names = ds->args->arguments.begin();
            auto values = expr->args->arguments.begin();
            while (names != ds->args->arguments.end() && values != expr->args->arguments.end()) {
                string name = dynamic_cast<Identifier*>((*names)->expr)->name;
                (*values)->accept(this);
                args[name] = sv.top(); sv.pop();
                names++;
                values++;
            }
            envStack.push(valTable);
            valTable = args; 
            try {
                ds->body->accept(this);
            } catch (ReturnStmtException rse) {

            }   
            valTable = envStack.top(); envStack.pop();
        } else {
            cout<<"Bumbaclot pon "<<expr->name->name<<endl;
        }
    }
    void eval(AST* ast) {
        if (ast != nullptr && dynamic_cast<StmtSequence*>(ast) != nullptr) {
            visit(dynamic_cast<StmtSequence*>(ast));
        } else if (ast != nullptr && dynamic_cast<ExprStmt*>(ast) != nullptr) {
            visit(dynamic_cast<ExprStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<WhileStmt*>(ast) != nullptr) {
            visit(dynamic_cast<WhileStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<LetStmt*>(ast) != nullptr) {
            visit(dynamic_cast<LetStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<PrintStmt*>(ast) != nullptr) {
            visit(dynamic_cast<PrintStmt*>(ast));
        } else if (dynamic_cast<DefStmt*>(ast) != nullptr) {
            visit(dynamic_cast<DefStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<RetStmt*>(ast) != nullptr) {
            visit(dynamic_cast<RetStmt*>(ast));
        }
    }
    void visit(ArgsList* ast) {
        for (auto t : ast->arguments) {
            t->accept(this);
        }
    }
    void visit(ExprList* ast) {
        for (auto t : ast->arguments) {
            t->accept(this);
        }
    }
    void visit(Subscript* ss) {
        ss->obj->accept(this);
        ss->indx->accept(this);
        Object idx = sv.top(); sv.pop();
        Object list = sv.top(); sv.pop();
        sv.push(list.listval->at(idx.numval));
    }
    void visit(ListConstructor* lc) {
        lc->args->accept(this);
        deque<Object>* nl = new deque<Object>();
        for (int i = 0; i < lc->args->arguments.size(); i++) {
            nl->push_front(sv.top());
            sv.pop();
        }
        sv.push(nl);
    }
    void visit(StringConstant* cs) {
        sv.push(new string(cs->info));
    }
};

struct PrintVisitor : Visitor {
    int depth;
    void enter() {
        depth++;
    }
    void leave() {
        depth--;
    }
    void print(string msg) {
        for (int i = 0; i < depth; i++) cout<<" ";
        cout<<msg<<endl;
    }
    PrintVisitor() {
        depth = 0;
    }
    void print(AST* ast) {
        if (ast == nullptr) 
            return;
        if (dynamic_cast<StmtSequence*>(ast) != nullptr) {
            visit(dynamic_cast<StmtSequence*>(ast));
        } else if (ast != nullptr && dynamic_cast<ExprStmt*>(ast) != nullptr) {
            visit(dynamic_cast<ExprStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<WhileStmt*>(ast) != nullptr) {
            visit(dynamic_cast<WhileStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<LetStmt*>(ast) != nullptr) {
            visit(dynamic_cast<LetStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<PrintStmt*>(ast) != nullptr) {
            visit(dynamic_cast<PrintStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<DefStmt*>(ast) != nullptr) {
            visit(dynamic_cast<DefStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<IfStmt*>(ast) != nullptr) {
            visit(dynamic_cast<IfStmt*>(ast));
        } else if (ast != nullptr && dynamic_cast<RetStmt*>(ast) != nullptr) {
            visit(dynamic_cast<RetStmt*>(ast));
        }
    }
    void visit(Subscript* ss) {
        enter();
        print("Subscript");
        ss->obj->accept(this);
        ss->indx->accept(this);
        leave();
    }
    void visit(RetStmt* rs) {
        enter();
        print("Return Statement");
        rs->expr->accept(this);
        leave();
    }
    void visit(Number* n) { enter(); print("Num: " + n->value); leave(); }
    void visit(Identifier* n) { enter(); print("ID: " + n->name); leave();   }
    void visit(ExprStmt* es) { es->expr->accept(this); }
    void visit(Binary* bexpr) {
        enter();
        print("(Op: " + bexpr->op);
        if (bexpr->left != nullptr)
            bexpr->left->accept(this);
        if (bexpr->right != nullptr)
            bexpr->right->accept(this);
        print(")");
        leave();
    }
    void visit(Unary* uexpr) {
        enter();
        print("Op: " + uexpr->op);
        uexpr->left->accept(this);
        leave();
    }
    void visit(PrintStmt* ps) {
        enter();
        print("PrintStmt: ");
        ps->expr->accept(this);
        leave();
    }
    void visit(WhileStmt* ws) {
        enter();
        print("While Stmnt: ");
        if (ws->testExpr != nullptr) {
            print("  Predicate: ");
            ws->testExpr->accept(this);
        } else {
            cout<<"Error: Missing predicate."<<endl;
        }
        if (ws->body != nullptr) {
            print("  Body: ");
            ws->body->accept(this);
        }
        leave();
    }
    void visit(IfStmt* is) {
        enter();
        print("if stmt ");
        print("  Predicate: ");
        is->testExpr->accept(this);
        print("  True path: ");
        is->truePath->accept(this);
        if (is->falsePath != nullptr) {
            is->falsePath->accept(this);
        }
        leave();
    }
    void visit(ElsePart* ep) {
        ep->body->accept(this);
    }
    void visit(LetStmt* ls) {
        enter();
        print("Let stmt");
        ls->expr->accept(this);
        leave();
    }
    void visit(StmtSequence* ss) {
        if (ss->stmt != nullptr) {
            ss->stmt->accept(this);
        }
        if (ss->next != nullptr) {
            ss->next->accept(this);
        }
    }
    void visit(StringConstant* cs) {
        enter();
        print("String");
        print(cs->info);
        leave();
    }
    void visit(DefStmt* ds) {
        enter();
        print("Procedure Def: ");
        if (ds->name != nullptr) {
            print("name");
            ds->name->accept(this);
        }
        if (ds->args != nullptr) {
            print("Arguments: ");
            ds->args->accept(this);
        }
        if (ds->body != nullptr) {
            print("Body: ");
            ds->body->accept(this);
        }
        leave();
    }
    void visit(FuncExpr* fe) {
        enter();
        print("Function call");
        fe->name->accept(this);
        if (fe->args != nullptr) {
            print("Arguments");
            fe->args->accept(this);
        }
        leave();
    }
    void visit(ArgsList* ast) {
        for (auto t : ast->arguments) {
            t->accept(this);
        }
    }
    void visit(ExprList* ast) {
        for (auto t : ast->arguments) {
            t->accept(this);
        }
    }
    void visit(ListConstructor* lc) {
        print("[");
        lc->args->accept(this);
        print("]");
    }
};

#endif