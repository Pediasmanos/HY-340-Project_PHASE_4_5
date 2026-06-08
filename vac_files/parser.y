%code requires{
    #include "symtable.h"
    #include "quad.h"
    #include "scopespace.h"
}

%{
    /*prologos*/
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "alpha_token.h"
    #include "quad.h"
    #include "t_code.h"
    
    
    struct call {
        expr* elist;
        unsigned char method;
        char* name;
    };

    extern int yylineno;
    extern FILE *yyin;
    extern FILE *yyout;
    int yylex(void);
    void yyerror(const char *message);

    extern int maxtemp;
    extern int tempcounter;

    struct parse_error * error_head = NULL;
    struct parse_error * error_tail = NULL;
    expr **reversed_elist = NULL;
    expr **reversed_elist_tail = NULL;
    
    return_label * return_list_head = NULL;
    int return_num = 0;
    int call_count = 0;
    int call_array_size = 50;
    

    int scope_level = 0; // gia na parakolouthei to scope level
    /*int loop_depth = 0; // gia na parakolouthei to loop depth*/
    int func_depth = 0; // -//- to function depth
    int func_scope_start[50] = {0}; // apothikeuei ta scope levels opou arxizei kathe function

    int anonymous_func_count = 0;
    
    int prev_line = 0; /* gia anagnosimotita printing*/
    int stmt_empty_flag = 0;
    int elist_empty_flag = 0;
    int idlist_empty_flag = 0;
%}

/*Dhlwseis yacc*/   

%union{ 
    int intVal;
    double doubleVal;
    char* strVal;
    symbol_table_entry* sym_entry;
    expr* exprVal;
    unsigned unsignedVal;
    struct call * callVal;
    stmt_t * stmtVal;
    for_t *forVal;
}

%token parser_IF parser_ELSE parser_WHILE parser_FOR parser_FUNCTION
%token parser_RETURN parser_BREAK parser_CONTINUE parser_AND parser_NOT
%token parser_OR parser_LOCAL parser_TRUE parser_FALSE parser_NIL

%token parser_ASSIGN parser_PLUS parser_MINUS parser_MULTIPLY parser_DIVIDE
%token parser_MODULO parser_EQUAL parser_NOT_EQUAL parser_PLUS_PLUS parser_MINUS_MINUS
%token parser_LESS_THAN parser_GREATER_THAN parser_LESS_EQUAL parser_GREATER_EQUAL

%token parser_LEFT_BRACE parser_RIGHT_BRACE parser_LEFT_BRACKET parser_RIGHT_BRACKET
%token parser_LEFT_PARENTHESIS parser_RIGHT_PARENTHESIS parser_SEMICOLON parser_COMMA
%token parser_COLON parser_DOUBLE_COLON parser_DOT parser_DOUBLE_DOT

%token <strVal> parser_IDENT
%token <strVal> parser_STRING
%token <intVal> parser_INTCONST
%token <doubleVal> parser_REALCONST


/*Proteraiotites termatikwn*/
%right parser_ASSIGN  // =
%left parser_OR       // or
%left parser_AND      // and
%nonassoc parser_EQUAL parser_NOT_EQUAL // == !=
%nonassoc parser_GREATER_THAN parser_GREATER_EQUAL parser_LESS_THAN parser_LESS_EQUAL // > >= < <=
%left parser_PLUS parser_MINUS // + -
%left parser_MULTIPLY parser_DIVIDE parser_MODULO // * / %
%right parser_NOT parser_PLUS_PLUS parser_MINUS_MINUS parser_UMINUS // not ++ -- (unary -)
%left parser_DOT parser_DOUBLE_DOT // . ..
%left parser_LEFT_BRACKET parser_RIGHT_BRACKET // [ ]
%left parser_LEFT_PARENTHESIS parser_RIGHT_PARENTHESIS // ( )

%type <exprVal> expr
%type <exprVal> term
%type <exprVal> primary
%type <exprVal> assignexpr
%type <exprVal> const
%type <exprVal> lvalue
%type <exprVal> member
%type <exprVal> call
%type <unsignedVal> function_block
%type <sym_entry> funcprefix
%type <sym_entry> funcdef

%type <callVal> callsuffix
%type <callVal> normcall
%type <callVal> methodcall
%type <exprVal> elist_secondary
%type <exprVal> elist
%type <exprVal> objectdef
%type <exprVal> indexed
%type <exprVal> indexedelem
%type <unsignedVal> ifprefix
%type <unsignedVal> elseprefix
%type <unsignedVal> M
%type <unsignedVal> N


%type <unsignedVal> whilestart
%type <unsignedVal> whilecond
%type <stmtVal> stmt
%type <stmtVal> stmts
%type <stmtVal> block
%type <stmtVal> ifstmt
%type <forVal> forprefix


%expect 1  /* epitrepetai to ekremmes else */

%%
/*Perigrafi grammatikis*/
program:
    stmts                                                                       {print_rules("stmts -> program", yylineno, &prev_line, yyout);}
    ;

stmts:
    /* tipota */                                                                {stmt_empty_flag = 1; $$ = NULL; }
    | stmts stmt                                                                {if(stmt_empty_flag) {print_rules("stmt -> stmts", yylineno, &prev_line, yyout); stmt_empty_flag = 0;}else{print_rules("stmts stmt -> stmts", yylineno, &prev_line, yyout);}
        resettemp();
        if($2 != NULL){
            if($1 == NULL){
                $$ = $2;
            }else{
                $$ = malloc(sizeof(stmt_t));
                if($$ == NULL) exit(1);
                $$->breakList = mergelist($1->breakList, $2->breakList);
                $$->contList = mergelist($1->contList, $2->contList);
                free($1);
                $1 = NULL;
                free($2);
                $2 = NULL;
            }
        }   
    }
    ;

stmt:
    expr parser_SEMICOLON { $1 = bool_check_expr($1); $$ = NULL; resettemp(); }
    | ifstmt                                                                    {print_rules("ifstmt -> stmt", yylineno, &prev_line, yyout); $$ = $1; resettemp();}
    | whilestmt                                                                 {print_rules("whilestmt -> stmt", yylineno, &prev_line, yyout); $$ = NULL; resettemp();}
    | forstmt                                                                   {print_rules("forstmt -> stmt", yylineno, &prev_line, yyout); $$ = NULL; resettemp(); }
    | returnstmt                                                                {print_rules("returnstmt -> stmt", yylineno, &prev_line, yyout); $$ = NULL; resettemp();}
    | parser_BREAK parser_SEMICOLON {print_rules("break -> stmt", yylineno, &prev_line, yyout);       
        if(loopcounter != 0){ 
            $$ = malloc(sizeof(stmt_t));
            if ($$ == NULL) exit(1);
            make_stmt($$);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $$->breakList = newlist(nextquadlabel() - 1);
        } else {
            $$ = NULL;
            yyerror("break used outside of a loop");
        }
        resettemp();
    }
    | parser_CONTINUE parser_SEMICOLON {print_rules("continue -> stmt", yylineno, &prev_line, yyout); 
        if(loopcounter != 0) {
            $$ = malloc(sizeof(stmt_t));
            if ($$ == NULL) exit(1);
            make_stmt($$);  
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $$->contList = newlist(nextquadlabel() - 1);
        } else {
            $$ = NULL;
            yyerror("continue used outside of a loop");
        }
        resettemp();
    }
    | block                                                                     {print_rules("block -> stmt", yylineno, &prev_line, yyout); $$ = $1; resettemp(); }
    | funcdef                                                                   {print_rules("funcdef -> stmt", yylineno, &prev_line, yyout); $$ = NULL; resettemp();}
    | parser_SEMICOLON                                                          {print_rules("; -> stmt", yylineno, &prev_line, yyout); $$ = NULL; resettemp();}
    ;
    
/*
oi operators simperlambanontai, dioti o parser
ekane kathe operator reduce se op, kai meta eixe conflict
*/

expr:
    assignexpr                                                                  {print_rules("assignexpr -> expr", yylineno, &prev_line, yyout); }
    | expr parser_PLUS expr                                                     {print_rules("expr + expr -> expr", yylineno, &prev_line, yyout);
        if (isArithExpr($1) && isArithExpr($3)) {
            /*
            if ($1->type == constnum_e && $3->type == constnum_e) {
                $$ = newexpr_constnum($1->numConst + $3->numConst);   
            } else {
                $$ = newexpr(arithexpr_e);
            }*/
            $$ = newexpr(arithexpr_e);
            $$->sym = newtemp();
            emit(Q_ADD, $1, $3, $$, 0, yylineno);
        } else {
            yyerror("arithmetic operator (+) applied to non-arithmetic expression");
        }
    }
    | expr parser_MINUS expr                                                    {print_rules("expr - expr -> expr", yylineno, &prev_line, yyout);
        if (isArithExpr($1) && isArithExpr($3)) {
            /*
            if ($1->type == constnum_e && $3->type == constnum_e) {
                $$ = newexpr_constnum($1->numConst - $3->numConst);   
            } else {
                $$ = newexpr(arithexpr_e);
            }*/
            $$ = newexpr(arithexpr_e);
            $$->sym = newtemp();
            emit(Q_SUB, $1, $3, $$, 0, yylineno);
        } else {
            yyerror("arithmetic operator (-) applied to non-arithmetic expression");
        }
    }
    | expr parser_MULTIPLY expr                                                 {print_rules("expr * expr -> expr", yylineno, &prev_line, yyout);
        if (isArithExpr($1) && isArithExpr($3)) {
            /*
            if ($1->type == constnum_e && $3->type == constnum_e) {
                $$ = newexpr_constnum($1->numConst * $3->numConst);   
            } else {
                $$ = newexpr(arithexpr_e);
            }*/
            $$ = newexpr(arithexpr_e);
            $$->sym = newtemp();
            emit(Q_MUL, $1, $3, $$, 0, yylineno);
        } else {
            yyerror("arithmetic operator (*) applied to non-arithmetic expression");
        }
    }
    | expr parser_DIVIDE expr                                                   {print_rules("expr / expr -> expr", yylineno, &prev_line, yyout); 
        if (isArithExpr($1) && isArithExpr($3)) {
            /*
            if ($1->type == constnum_e && $3->type == constnum_e) {
                if ($3->numConst == 0) {
                    yyerror("division by 0");
                    $$ = newexpr(constnum_e);
                } else {
                    $$ = newexpr_constnum($1->numConst / $3->numConst);   
                }
            } else {
                $$ = newexpr(arithexpr_e);
            }*/
            if ($3->type == constnum_e && $3->numConst == 0) {
                yyerror("division by 0");
            }
            $$ = newexpr(arithexpr_e);
            $$->sym = newtemp();
            emit(Q_DIV, $1, $3, $$, 0, yylineno);
        } else {
            yyerror("arithmetic operator (/) applied to non-arithmetic expression");
        }
    }
    | expr parser_MODULO expr                                                   {print_rules("expr % expr -> expr", yylineno, &prev_line, yyout);
        if (isArithExpr($1) && isArithExpr($3)) {
            /*
            if ($1->type == constnum_e && $3->type == constnum_e) {
                if ($3->numConst == 0) {
                    yyerror("modulo by 0");
                    $$ = newexpr(constnum_e);
                } else {
                    $$ = newexpr_constnum((int)$1->numConst % (int)$3->numConst);
                }
            } else {
                $$ = newexpr(arithexpr_e);
            }*/
            if ($3->type == constnum_e && $3->numConst == 0) {
                yyerror("mod by 0");
            }
            $$ = newexpr(arithexpr_e);
            $$->sym = newtemp();
            emit(Q_MOD, $1, $3, $$, 0, yylineno);
        } else {
            yyerror("arithmetic operator (%) applied to non-arithmetic expression");
        }
    }
    | expr parser_GREATER_THAN expr                                             {print_rules("expr > expr -> expr", yylineno, &prev_line, yyout); 
        int error = 0;
        if ($1 != NULL && $1->sym != NULL && ($1->sym->type == LIBRARYFUNC || $1->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (>)");
            error = 1;
        }
        if (error == 0 && $3 != NULL && $3->sym != NULL && ($3->sym->type == LIBRARYFUNC || $3->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (>)");
            error = 1;
        }
        if (error == 0 && (!isArithExpr($1) || !isArithExpr($3))) {
            yyerror("invalid use of comparison operator (>)");
            error = 1;
        }
        if(error == 0){
            $$ = newexpr(boolexpr_e);
            emit(Q_IF_GREATER, $1, $3, NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $$->truelist = newlist(nextquadlabel() - 2);
            $$->falselist = newlist(nextquadlabel() - 1);
        }
    }
    | expr parser_GREATER_EQUAL expr                                            {print_rules("expr >= expr -> expr", yylineno, &prev_line, yyout);
        int error = 0;
        if ($1 != NULL && $1->sym != NULL && ($1->sym->type == LIBRARYFUNC || $1->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (>=)");
            error = 1;
        }
        if (error == 0 && $3 != NULL && $3->sym != NULL && ($3->sym->type == LIBRARYFUNC || $3->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (>=)");
            error = 1;
        }
        if (error == 0 && (!isArithExpr($1) || !isArithExpr($3))) {
            yyerror("invalid use of comparison operator (>=)");
            error = 1;
        }
        if(error == 0){
            $$ = newexpr(boolexpr_e);
            emit(Q_IF_GREATEREQ, $1, $3, NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $$->truelist = newlist(nextquadlabel() - 2);
            $$->falselist = newlist(nextquadlabel() - 1);
        }
    }
    | expr parser_LESS_THAN expr                                                {print_rules("expr < expr -> expr", yylineno, &prev_line, yyout);
        int error = 0;
        if ($1 != NULL && $1->sym != NULL && ($1->sym->type == LIBRARYFUNC || $1->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (<)");
            error = 1;
        }
        if (error == 0 && $3 != NULL && $3->sym != NULL && ($3->sym->type == LIBRARYFUNC || $3->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (<)");
            error = 1;
        }
        if (error == 0 && (!isArithExpr($1) || !isArithExpr($3))) {
            yyerror("invalid use of comparison operator (<)");
            error = 1;
        }
        if(error == 0){
            $$ = newexpr(boolexpr_e);
            emit(Q_IF_LESS, $1 , $3, NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $$->truelist = newlist(nextquadlabel() - 2);
            $$->falselist = newlist(nextquadlabel() - 1);
        }
    }
    | expr parser_LESS_EQUAL expr                                                   {print_rules("expr <= expr -> expr", yylineno, &prev_line, yyout);
        int error = 0;
        if ($1 != NULL && $1->sym != NULL && ($1->sym->type == LIBRARYFUNC || $1->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (<=)");
            error = 1;
        }
        if (error == 0 && $3 != NULL && $3->sym != NULL && ($3->sym->type == LIBRARYFUNC || $3->sym->type == USERFUNC)) {
            yyerror("invalid use of comparison operator (<=)");
            error = 1;
        }
        if (error == 0 && (!isArithExpr($1) || !isArithExpr($3))) {
            yyerror("invalid use of comparison operator (<=)");
            error = 1;
        }
        if(error == 0){
            $$ = newexpr(boolexpr_e);
            emit(Q_IF_LESSEQ, $1, $3, NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $$->truelist = newlist(nextquadlabel() - 2);
            $$->falselist = newlist(nextquadlabel() - 1);
        }
    }
    | expr parser_EQUAL{$1 = bool_check_expr($1);} expr                                                    {print_rules("expr == expr -> expr", yylineno, &prev_line, yyout);
        $$ = newexpr(boolexpr_e);
        $4 = bool_check_expr($4);
        emit(Q_IF_EQ, $1, $4, NULL, 0, yylineno);
        emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
        $$->truelist = newlist(nextquadlabel() - 2);
        $$->falselist = newlist(nextquadlabel() - 1);
    }
    | expr parser_NOT_EQUAL {$1 = bool_check_expr($1);} expr                                                {print_rules("expr != expr -> expr", yylineno, &prev_line, yyout);
        $$ = newexpr(boolexpr_e);
        $4 = bool_check_expr($4);
        emit(Q_IF_NOTEQ, $1, $4, NULL, 0, yylineno);
        emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
        $$->truelist = newlist(nextquadlabel() - 2);
        $$->falselist = newlist(nextquadlabel() - 1);
    }
    | expr parser_AND {
        if ($1->truelist == EMPTYLIST && $1->falselist == EMPTYLIST) {
            emit(Q_IF_EQ, $1, newexpr_constbool(1), NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $1->truelist = newlist(nextquadlabel() - 2);
            $1->falselist = newlist(nextquadlabel() - 1);  
        }
    } M expr                                                  {print_rules("expr && expr -> expr", yylineno, &prev_line, yyout);
        $$ = newexpr(boolexpr_e);
        if ($5->truelist == EMPTYLIST && $5->falselist == EMPTYLIST) {
            emit(Q_IF_EQ, $5, newexpr_constbool(1), NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $5->truelist = newlist(nextquadlabel() - 2);
            $5->falselist = newlist(nextquadlabel() - 1);              
        }
        patchlist($1->truelist, $4);
        $$->truelist = $5->truelist;
        $$->falselist = mergelist($1->falselist, $5->falselist);
    }
    | expr parser_OR {
        if ($1->truelist == EMPTYLIST && $1->falselist == EMPTYLIST) {
            emit(Q_IF_EQ, $1, newexpr_constbool(1), NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $1->truelist = newlist(nextquadlabel() - 2);
            $1->falselist = newlist(nextquadlabel() - 1);  
        }
    } M expr                                                       {print_rules("expr || expr -> expr", yylineno, &prev_line, yyout);
        $$ = newexpr(boolexpr_e);
        if ($5->truelist == EMPTYLIST && $5->falselist == EMPTYLIST) {
            emit(Q_IF_EQ, $5, newexpr_constbool(1), NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $5->truelist = newlist(nextquadlabel() - 2);
            $5->falselist = newlist(nextquadlabel() - 1);              
        }
        patchlist($1->falselist, $4);
        $$->truelist = mergelist($1->truelist, $5->truelist);
        $$->falselist = $5->falselist;
    }
    | term          {print_rules("term -> expr", yylineno, &prev_line, yyout); }
    ;

M:
    /* tipota */    {$$ = nextquadlabel();}
    ;

term:
    parser_LEFT_PARENTHESIS expr parser_RIGHT_PARENTHESIS                       {print_rules("(expr) -> term", yylineno, &prev_line, yyout);
        $$ = $2;
    }
    | parser_MINUS expr %prec parser_UMINUS                                     {print_rules("-expr -> term", yylineno, &prev_line, yyout); 
        if(isArithExpr($2)){
            $$ = newexpr(arithexpr_e);
            $$->sym = istempexpr($2) ? $2->sym : newtemp();   
            //emit(Q_UMINUS, $2, NULL, $$, 0, yylineno);
            expr *tmp = newexpr_constnum(-1);
            emit(Q_MUL, $2, tmp, $$ , 0, yylineno);
        }else{
            yyerror("arithmetic operator (unary -) applied to non-arithmetic expression");
        }
    } 
    | parser_NOT expr                                                           {print_rules("!expr -> term", yylineno, &prev_line, yyout); 
        $$ = newexpr(boolexpr_e);
        if ($2->truelist == EMPTYLIST && $2->falselist == EMPTYLIST) {
            emit(Q_IF_EQ, $2, newexpr_constbool(1), NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            $2->truelist = newlist(nextquadlabel() - 2);
            $2->falselist = newlist(nextquadlabel() - 1);           
        }
        $$->truelist = $2->falselist;
        $$->falselist = $2->truelist;
    }
    | parser_PLUS_PLUS lvalue {
        print_rules("++lvalue -> term", yylineno, &prev_line, yyout);
        if ($2 != NULL && $2->sym != NULL && $2->sym->type == LIBRARYFUNC) {
            yyerror("library function used as l-value");
        } else if ($2 != NULL && $2->sym != NULL && $2->sym->type == USERFUNC) {
            yyerror("user function used as l-value");
        }

        if(isArithExpr($2)){
            if($2->type == tableitem_e){
                $$ = emit_iftableitem($2);
                emit(Q_ADD, $$, newexpr_constnum(1), $$, 0, yylineno);
                emit(Q_TABLESETELEM, $2->index, $$, $2, 0, yylineno);
            } else {
                emit(Q_ADD, $2, newexpr_constnum(1), $2, 0, yylineno);
                $$ = newexpr(arithexpr_e);
                $$->sym = newtemp();
                emit(Q_ASSIGN, $2, NULL, $$, 0, yylineno);
            }
        }else {
            yyerror("arithmetic operator (++) applied to non-arithmetic expression");
        }
    }
    | lvalue parser_PLUS_PLUS {
        print_rules("lvalue++ -> term", yylineno, &prev_line, yyout);                              
        if($1 != NULL && $1->sym != NULL && $1->sym->type == LIBRARYFUNC){
            yyerror("library function used as l-value");
        }else if($1 != NULL && $1->sym != NULL && $1->sym->type == USERFUNC){
            yyerror("user function used as l-value");
        }

        if (isArithExpr($1)) {
            $$ = newexpr(var_e);
            $$->sym = newtemp();
            if($1->type == tableitem_e){
                expr * val = emit_iftableitem($1);
                emit(Q_ASSIGN, val, NULL, $$, 0, yylineno);
                emit(Q_ADD, val, newexpr_constnum(1), val, 0, yylineno);
                emit(Q_TABLESETELEM, $1->index, val, $1, 0, yylineno);
            } else {
                emit(Q_ASSIGN, $1, NULL, $$, 0, yylineno);
                emit(Q_ADD, $1, newexpr_constnum(1), $1, 0, yylineno);
            }
        } else {
            yyerror("arithmetic operator (++) applied to non-arithmetic expression");
        }
    }
    | parser_MINUS_MINUS lvalue {
        print_rules("--lvalue -> term", yylineno, &prev_line, yyout);
        if ($2 != NULL && $2->sym != NULL && $2->sym->type == LIBRARYFUNC) {
            yyerror("library function used as l-value");
        } else if ($2 != NULL && $2->sym != NULL && $2->sym->type == USERFUNC) {
            yyerror("user function used as l-value");
        }

        if(isArithExpr($2)){
            if($2->type == tableitem_e){
                $$ = emit_iftableitem($2);
                emit(Q_SUB, $$, newexpr_constnum(1), $$, 0, yylineno);
                emit(Q_TABLESETELEM, $2->index, $$, $2, 0, yylineno);
            } else {
                emit(Q_SUB, $2, newexpr_constnum(1), $2, 0 , yylineno);
                $$ = newexpr(arithexpr_e);
                $$->sym = newtemp();
                emit(Q_ASSIGN, $2, NULL, $$, 0, yylineno);
            }
        }else {
            yyerror("arithmetic operator (--) applied to non-arithmetic expression");
        }
    }
    | lvalue parser_MINUS_MINUS {
        print_rules("lvalue-- -> term", yylineno, &prev_line, yyout);
        if($1 != NULL && $1->sym != NULL && $1->sym->type == LIBRARYFUNC){
            yyerror("library function used as l-value");
        }else if($1 != NULL && $1->sym != NULL && $1->sym->type == USERFUNC){
            yyerror("user function used as l-value");
        }

        if(isArithExpr($1)){
            $$ = newexpr(var_e);
            $$->sym = newtemp();
            if($1->type == tableitem_e){
                expr * val = emit_iftableitem($1);
                emit(Q_ASSIGN, val, NULL, $$, 0, yylineno);
                emit(Q_SUB, val, newexpr_constnum(1), val, 0, yylineno);
                emit(Q_TABLESETELEM, $1->index, val, $1, 0, yylineno);
            } else {
                emit(Q_ASSIGN, $1, NULL, $$, 0, yylineno);
                emit(Q_SUB, $1, newexpr_constnum(1), $1, 0, yylineno);
            }
        }else{
            yyerror("arithmetic operator (--) applied to non-arithmetic expression");
        }
    }
    | primary                                                                   {print_rules("primary -> term", yylineno, &prev_line, yyout); $$ = $1;}
    ;

assignexpr:
    lvalue parser_ASSIGN expr {
        print_rules("lvalue = expr -> assignexpr", yylineno, &prev_line, yyout);
        if($1 != NULL && $1->sym != NULL && $1->sym->type == LIBRARYFUNC){
            yyerror("library function used as l-value");
        }else if($1 != NULL && $1->sym != NULL && $1->sym->type == USERFUNC){
            yyerror("user function used as l-value");
        }
        $3 = bool_check_expr($3);
        if($1->type == tableitem_e){
            emit(Q_TABLESETELEM, $1->index, $3, $1, 0, yylineno);
            $$ = emit_iftableitem($1);
            $$->type = assignexpr_e;
        } else {
            emit(Q_ASSIGN, $3, NULL, $1, 0, yylineno);
            $$ = newexpr(assignexpr_e);
            $$->sym = newtemp();
            emit(Q_ASSIGN, $1, NULL, $$, 0, yylineno);
        }
    }
    ;

primary:
    lvalue                                                                      {print_rules("lvalue -> primary", yylineno, &prev_line, yyout); $$ = emit_iftableitem($1); }
    | call                                                                      {print_rules("call -> primary", yylineno, &prev_line, yyout); }
    | objectdef                                                                 {print_rules("objectdef -> primary", yylineno, &prev_line, yyout); }
    | parser_LEFT_PARENTHESIS funcdef parser_RIGHT_PARENTHESIS                  {print_rules("(funcdef) -> primary", yylineno, &prev_line, yyout); 
        $$ = newexpr(programfunc_e);
        $$->sym = $2;
    }
    | const                                                                     {print_rules("const -> primary", yylineno, &prev_line, yyout); }
    ;

lvalue:
    parser_IDENT{
        print_rules("IDENT -> lvalue", yylineno, &prev_line, yyout);
        symbol_table_entry *e = NULL;
        int tmp_scope = scope_level;
        int found_not_accessible = 0;
        while(tmp_scope >= 0) {
            e = list_lookup($1, tmp_scope);
            if(e !=NULL){
                if(e->type == LIBRARYFUNC ||e->type == USERFUNC){
                    break;
                }
                if(e->scope == 0) break;

                if(e->type == LOCALVAR || e->type == FORMALARG) {
                    if(func_depth == 0){
                        break;
                    }

                    if(e->scope >= func_scope_start[func_depth]){ /* p.x function slatas_vex(scope 2){ { scope 3 } } */
                        break;
                    }
                    yyerror("var not accessible in this scope");
                    found_not_accessible = 1; 
                    e = NULL;
                }
            }
            if(e != NULL){
                break;
            }
            tmp_scope--;
        }
        if(e == NULL &&  !found_not_accessible){
            if(scope_level == 0){
                e = symtable_insert($1,GLOBALVAR, yylineno, scope_level);
            }else{
                e = symtable_insert($1, LOCALVAR, yylineno, scope_level);
            }
            e->space = currscopespace();
            e->offset = currscopeoffset();
            inccurrscopeoffset();
        }
        free($1);
        $$ = lvalue_expr(e);
    }
    | parser_LOCAL parser_IDENT{
        print_rules("local IDENT -> lvalue", yylineno, &prev_line, yyout);
        symbol_table_entry *e = list_lookup($2, scope_level);
        if (e == NULL) {
            symbol_table_entry *tmp = list_lookup($2, 0);
            if(tmp != NULL && tmp->type == LIBRARYFUNC){
                yyerror("library function with this name already exists");
            }else {
                if(scope_level == 0){
                    e = symtable_insert($2,GLOBALVAR, yylineno, scope_level);
                }else{
                    e = symtable_insert($2,LOCALVAR, yylineno, scope_level);
                }
                e->space = currscopespace();
                e->offset = currscopeoffset();
                inccurrscopeoffset();
            }
        }
        free($2);
        $$ = lvalue_expr(e);
    }
    | parser_DOUBLE_COLON parser_IDENT {
        print_rules("::IDENT -> lvalue", yylineno, &prev_line, yyout);
        symbol_table_entry *e = list_lookup($2, 0);
        if (e == NULL) {
            yyerror("global id not found");
        }
        free($2);
        $$ = lvalue_expr(e);
    }
    | member {print_rules("member -> lvalue", yylineno, &prev_line, yyout); $$ = $1;}
    ;

member: 
    lvalue parser_DOT parser_IDENT                                              {print_rules("lvalue . IDENT -> member", yylineno, &prev_line, yyout);$$ = member_item($1, $3); free($3);}
    | lvalue parser_LEFT_BRACKET expr parser_RIGHT_BRACKET                      {print_rules("lvalue [ expr ] -> member", yylineno, &prev_line, yyout);
        $3 = bool_check_expr($3);
        $1 = emit_iftableitem($1);
        $$ = newexpr(tableitem_e);
        $$->sym = $1->sym;
        $$->index = $3;
    }
    | call parser_DOT parser_IDENT                                              {print_rules("call . IDENT -> member", yylineno, &prev_line, yyout);
        $$ = member_item($1, $3);
        free($3);
    }
    | call parser_LEFT_BRACKET expr parser_RIGHT_BRACKET                        {print_rules("call [ expr ] -> member", yylineno, &prev_line, yyout);
        $3 = bool_check_expr($3);
        $1 = emit_iftableitem($1);
        $$ = newexpr(tableitem_e);
        $$->sym = $1->sym;
        $$->index = $3;
    }
    ;

call: 
    call {call_count++; check_for_resize(&reversed_elist, &reversed_elist_tail , call_count, &call_array_size);} parser_LEFT_PARENTHESIS elist parser_RIGHT_PARENTHESIS                 {print_rules("call (elist) -> call", yylineno, &prev_line, yyout); 
        $$ = make_call($1, $4); 
        reversed_elist[call_count] = NULL; 
        reversed_elist_tail[call_count] = NULL;
        call_count--;
    }
    | lvalue {call_count++; check_for_resize(&reversed_elist, &reversed_elist_tail , call_count, &call_array_size);} callsuffix                                                         {print_rules("lvalue callsuffix -> call", yylineno, &prev_line, yyout); 
        $1 = emit_iftableitem($1);
        if($3->method) {
            expr *tmp = $3->elist;
            while (tmp != NULL && tmp->next != NULL) {
                tmp = tmp->next;
            }
            $1->next = NULL;
            if (tmp == NULL) {
                $3->elist = $1;
            } else {
                tmp->next = $1;
            }
            $1 = emit_iftableitem(member_item($1, $3->name));
        }
        $$ = make_call($1, $3->elist);
        reversed_elist[call_count] = NULL;
        reversed_elist_tail[call_count] = NULL;
        call_count--;
    }
    | parser_LEFT_PARENTHESIS funcdef parser_RIGHT_PARENTHESIS {
            call_count++; 
            check_for_resize(&reversed_elist, &reversed_elist_tail , call_count, &call_array_size);
        } 
        parser_LEFT_PARENTHESIS  elist parser_RIGHT_PARENTHESIS   {print_rules("(funcdef) (elist) -> call", yylineno, &prev_line, yyout); 
        expr *func = newexpr(programfunc_e);
        func->sym = $2;
        $$ = make_call(func, $6);
        reversed_elist[call_count] = NULL;
        reversed_elist_tail[call_count] = NULL;
        call_count--;
    }
    ;

callsuffix: 
    normcall                                                                    {print_rules("normcall -> callsuffix", yylineno, &prev_line, yyout); 
        $$ = $1;
    }
    | methodcall                                                                {print_rules("methodcall -> callsuffix", yylineno, &prev_line, yyout);
        $$ = $1;
    }
    ;

normcall: 
    parser_LEFT_PARENTHESIS elist parser_RIGHT_PARENTHESIS                      {print_rules("(elist) -> normcall", yylineno, &prev_line, yyout); 
        $$ = malloc(sizeof(struct call));
        if($$ == NULL){
            exit(1);
        }
        $$->elist = $2;
        $$->method = 0;
        $$->name = NULL;
    }
    ;

methodcall:
    parser_DOUBLE_DOT parser_IDENT parser_LEFT_PARENTHESIS elist parser_RIGHT_PARENTHESIS   {print_rules("..IDENT (elist) -> methodcall", yylineno, &prev_line, yyout);
        $$ = malloc(sizeof(struct call));
        if ($$ == NULL) {
            exit(1);
        }
        $$->elist = $4;
        $$->method = 1;
        $$->name = strdup($2);
        free($2);
    }
    ; 

elist:
    /* tipota */{ elist_empty_flag = 1; $$ = NULL; }
    | elist_secondary { $$ = $1; }
    ;

elist_secondary:
    expr                                                                        {print_rules("expr -> elist", yylineno, &prev_line, yyout); 
        $1 = bool_check_expr($1);
        reversed_elist[call_count] = add_to_reversed_list(reversed_elist[call_count], &reversed_elist_tail[call_count], $1); 
        $$ = reversed_elist[call_count]; 
    }
    | elist_secondary parser_COMMA expr                                         {if(elist_empty_flag) {print_rules("expr -> elist", yylineno, &prev_line, yyout); elist_empty_flag = 0;}else{print_rules("elist expr -> elist", yylineno, &prev_line, yyout);} 
        $3 = bool_check_expr($3);
        reversed_elist[call_count] = add_to_reversed_list(reversed_elist[call_count], &reversed_elist_tail[call_count], $3); 
        $$ = reversed_elist[call_count];
    }
    ;

objectdef:
    parser_LEFT_BRACKET {call_count++; check_for_resize(&reversed_elist, &reversed_elist_tail , call_count, &call_array_size);} elist parser_RIGHT_BRACKET                              {print_rules("[elist] -> objectdef", yylineno, &prev_line, yyout); 
        expr *t = newexpr(newtable_e);
        //t->sym = newtemp();
        //char *name = newtempname();
        int tempname_length = snprintf(NULL, 0, "_t%d", maxtemp);
        char* name = malloc(tempname_length + 1);
        if(name == NULL){
            fprintf(stderr, "malloc failed\n");
            exit(1);
        }
        sprintf(name, "_t%d", maxtemp);
        tempcounter++;
        maxtemp++;
        symbol_table_entry* symbol = symtable_insert(name, LOCALVAR, yylineno, scope_level);  // ola ta temp local vars
        symbol->space = currscopespace();
        symbol->offset = currscopeoffset();
        inccurrscopeoffset();
        free(name);
        t->sym = symbol;
        emit(Q_TABLECREATE, NULL, NULL, t, 0, yylineno);
        expr *tmp = reversed_elist_tail[call_count];
        for(int i = 0; tmp; tmp = tmp->prev){
            emit(Q_TABLESETELEM, newexpr_constnum(i++), tmp, t, 0, yylineno);
        }
        $$ = t;
        reversed_elist[call_count] = NULL;
        reversed_elist_tail[call_count] = NULL;
        call_count--;
    }
    | parser_LEFT_BRACKET indexed parser_RIGHT_BRACKET                          {print_rules("[indexed] -> objectdef", yylineno, &prev_line, yyout); 
        expr *t = newexpr(newtable_e);
        //t->sym = newtemp();
        //char *name = newtempname();
        int tempname_length = snprintf(NULL, 0, "_t%d", maxtemp);
        char* name = malloc(tempname_length + 1);
        if(name == NULL){
            fprintf(stderr, "malloc failed\n");
            exit(1);
        }
        sprintf(name, "_t%d", maxtemp);
        tempcounter++;
        maxtemp++;
        symbol_table_entry* symbol = symtable_insert(name, LOCALVAR, yylineno, scope_level);  // ola ta temp local vars
        symbol->space = currscopespace();
        symbol->offset = currscopeoffset();
        inccurrscopeoffset();
        free(name);
        t->sym = symbol;
        emit(Q_TABLECREATE, NULL, NULL, t, 0, yylineno);
        
        expr * i= $2;
        while(i){
            expr *newindex = malloc(sizeof(expr));
            memcpy(newindex, i->index, sizeof(expr));
            expr *newvalue = malloc(sizeof(expr));
            memcpy(newvalue, i->value, sizeof(expr));
            emit(Q_TABLESETELEM,  newindex, newvalue, t, 0, yylineno);
            expr *temp = i;
            i = i->next;
            free(temp);
        }

        $$ = t;
    }
    ;

indexed:
    indexedelem                                                                 {print_rules("indexedelem -> indexed", yylineno, &prev_line, yyout); $$ = $1; }
    | indexed parser_COMMA indexedelem                                          {print_rules("indexed , indexedelem -> indexed", yylineno, &prev_line, yyout); 
        expr * tmp = $1;
        if(tmp == NULL) {
            $$ = $3;
        }else{
            while(tmp->next != NULL){
                tmp = tmp->next;
            }
            tmp->next = $3;
            $$ = $1;
        }
    }
    ;

indexedelem: 
    parser_LEFT_BRACE expr parser_COLON expr parser_RIGHT_BRACE                 {print_rules("{expr : expr} -> indexedelem", yylineno, &prev_line, yyout); 
        $2 = bool_check_expr($2);
        $4 = bool_check_expr($4);        
        $$ = newexpr(tableitem_e);
        if ($$ == NULL) exit(1);
        $$->index = $2;
        $$->value = $4;
        $$->next = NULL;
    }
    ;

block:
    parser_LEFT_BRACE {scope_level++;} stmts parser_RIGHT_BRACE                 {print_rules("{stmts} -> block", yylineno, &prev_line, yyout); hide(scope_level); scope_level--;
        $$ = $3;
    }
    ;

function_block:
    parser_LEFT_BRACE {
        if(func_depth >= 49){
            exit(1);     /* mallon thelei allagi, mporoume pali dynamic realloc*/
        }else{
            func_depth++;
            func_scope_start[func_depth] = scope_level;
            }
    } stmts parser_RIGHT_BRACE {if(func_depth > 0) func_depth--; $$ = currscopeoffset(); exitscopespace();}
    ;

funcprefix:
    parser_FUNCTION { 
        int name_length = snprintf(NULL, 0, "$%d", anonymous_func_count);
        char* name = malloc(name_length+1);
        if(name == NULL){
            exit(1);
        }
        sprintf(name, "$%d", anonymous_func_count);
        $$ = symtable_insert(name, USERFUNC, yylineno, scope_level);
        emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
        $$->funcendLabel = nextquadlabel() - 1;
        $$->iaddress = nextquadlabel();
        emit(Q_FUNCSTART, NULL, NULL , lvalue_expr($$), 0, yylineno);
        push_stack(currscopeoffset());
        enterscopespace();
        resetformalargsoffset();

        free(name);
        anonymous_func_count++;
        }
    
    
    | parser_FUNCTION parser_IDENT {
            symbol_table_entry * entry = hash_lookup($2);
            if(entry != NULL && entry->type == LIBRARYFUNC) {
                yyerror("library function with this name already exists");
                print_errors(error_head, stderr);
                exit(1);
            } else {
                entry = list_lookup($2, scope_level);
                if(entry != NULL && entry->type == USERFUNC){
                    yyerror("function name already declared in this scope");
                    print_errors(error_head, stderr);
                    exit(1); 
                }else if(entry != NULL){
                    yyerror("var redefined as function");
                    print_errors(error_head, stderr);
                    exit(1);
                }else{
                    $$ = symtable_insert($2, USERFUNC, yylineno, scope_level);
                    emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
                    $$->funcendLabel = nextquadlabel() - 1;
                    $$->iaddress = nextquadlabel();
                    emit(Q_FUNCSTART, NULL, NULL , lvalue_expr($$), 0, yylineno);
                    push_stack(currscopeoffset());
                    enterscopespace();
                    resetformalargsoffset();
                }
            }
            free($2);
        }
    ;

funcdef:
    funcprefix parser_LEFT_PARENTHESIS {scope_level++;} idlist parser_RIGHT_PARENTHESIS {
        return_num++;
        enterscopespace(); 
        resetfunctionlocalsoffset();
        push_loopcounter();
    } function_block { print_rules("funcprefix (idlist) block -> funcdef", yylineno, &prev_line, yyout); hide(scope_level); scope_level--;  
        exitscopespace();
        $1->totalLocals = $7;
        unsigned offset = pop_stack();
        restorecurrscopeoffset(offset); 
        $$ = $1;
        emit(Q_FUNCEND, NULL, NULL, lvalue_expr($1), 0, yylineno);
        patchlabel($1->funcendLabel, nextquadlabel());
        pop_loopcounter();
        while((return_list_head != NULL) && return_list_head->return_num == return_num){
            patchlabel(return_list_head->label,nextquadlabel()-1 );
            pop_return_list();
        }
        return_num--;
    }
    ;

const:
    parser_INTCONST                                                             {print_rules("INTCONST -> const", yylineno, &prev_line, yyout); $$ = newexpr_constnum($1);}
    | parser_REALCONST                                                          {print_rules("REALCONST -> const", yylineno, &prev_line, yyout);  $$ = newexpr_constnum($1);}
    | parser_STRING                                                             {print_rules("STRING -> const", yylineno, &prev_line, yyout); $$ = newexpr_conststring($1); free($1);}
    | parser_NIL                                                                {print_rules("NIL -> const", yylineno, &prev_line, yyout); $$ = newexpr_nil();}
    | parser_TRUE                                                               {print_rules("TRUE -> const", yylineno, &prev_line, yyout); $$ = newexpr_constbool(1);}
    | parser_FALSE                                                              {print_rules("FALSE -> const", yylineno, &prev_line, yyout); $$ = newexpr_constbool(0);}
    ;
    
idlist:
    /* tipota */ {idlist_empty_flag = 1; }
    | idlist_secondary
    ;

idlist_secondary:                                                        
    parser_IDENT {
        print_rules("IDENT -> idlist", yylineno, &prev_line, yyout);
        symbol_table_entry *entry = list_lookup($1, scope_level);
        if(entry != NULL){
            yyerror("Formal argument name already declared in this scope");
        }else{
            entry = list_lookup($1, 0);
            if(entry != NULL && entry->type == LIBRARYFUNC){
                yyerror("Formal argument shadows a library function");
            }else{
                symbol_table_entry *e = symtable_insert($1, FORMALARG, yylineno, scope_level);
                e->space = currscopespace();
                e->offset = currscopeoffset();
                inccurrscopeoffset();
            }
        }
        free($1);
    }
    | idlist_secondary parser_COMMA parser_IDENT {
        if(idlist_empty_flag) {print_rules("IDENT -> idlist", yylineno, &prev_line, yyout); idlist_empty_flag = 0;}else{print_rules("idlist , IDENT -> idlist", yylineno, &prev_line, yyout);}
        symbol_table_entry *entry = list_lookup($3, scope_level);
        if(entry != NULL){
            yyerror("Formal argument name already declared in this scope");
        }else{
            entry = list_lookup($3, 0);
            if(entry != NULL && entry->type == LIBRARYFUNC){
                yyerror("Formal argument shadows a library function");
            }else{
                symbol_table_entry *e = symtable_insert($3, FORMALARG, yylineno, scope_level);
                e->space = currscopespace();
                e->offset = currscopeoffset();
                inccurrscopeoffset();
            }
        }
        free($3);
    }
    ;

ifstmt: 
    ifprefix stmt {
        print_rules("if (expr) stmt -> ifstmt", yylineno, &prev_line, yyout);
        $$ = $2;
        patchlabel($1, nextquadlabel());
    }
    | ifprefix stmt elseprefix stmt {
        print_rules("if (expr) stmt else stmt -> ifstmt", yylineno, &prev_line, yyout);
        if ($2 != NULL || $4 != NULL) {
            if($2 != NULL && $4 != NULL) {
                $$ = malloc(sizeof(stmt_t));
                if ($$ == NULL) exit(1);
                $$->breakList = mergelist($2->breakList, $4->breakList);
                $$->contList = mergelist($2->contList, $4->contList);
                free($2);
                $2 = NULL;
                free($4);
                $4 = NULL;
            } else if ($2 == NULL && $4 != NULL) {
                $$ = $4;
            } else if ($2 != NULL && $4 == NULL) {
                $$ = $2;
            }
        } else {
            $$ = NULL;
        }
        patchlabel($1, $3 + 1);
        patchlabel($3, nextquadlabel());
    }
    ;


ifprefix:
    parser_IF parser_LEFT_PARENTHESIS expr parser_RIGHT_PARENTHESIS{
        $3 = bool_check_expr($3);
        emit(Q_IF_EQ, $3, newexpr_constbool(1), NULL, nextquadlabel() + 2, yylineno);
        $$ = nextquadlabel();
        emit(Q_JUMP , NULL , NULL, NULL , 0 ,  yylineno);
    }
    ;

elseprefix: 
    parser_ELSE {
        $$ = nextquadlabel();
        emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
    }
    ;

whilestmt:
    whilestart whilecond stmt{
        --loopcounter;
        print_rules("while (expr) stmt -> whilestmt", yylineno, &prev_line, yyout);
        emit(Q_JUMP, NULL, NULL, NULL, $1, yylineno);
        patchlabel($2, nextquadlabel());
        if ($3 != NULL) {
            patchlist($3->breakList, nextquadlabel());
            patchlist($3->contList, $1);
        }
    }
    ;

whilestart:
    parser_WHILE { $$ = nextquadlabel(); }
    ;

whilecond:
    parser_LEFT_PARENTHESIS expr parser_RIGHT_PARENTHESIS{
        ++loopcounter;
        $2 = bool_check_expr($2); 
        emit(Q_IF_EQ, $2, newexpr_constbool(1), NULL, nextquadlabel() + 2, yylineno);
        $$ = nextquadlabel();
        emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
    }
    ;

N:
    /* tipota */  {$$ = nextquadlabel(); emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);}
    ;

forstmt:
    forprefix N {call_count++; check_for_resize(&reversed_elist, &reversed_elist_tail , call_count, &call_array_size);} elist parser_RIGHT_PARENTHESIS {++loopcounter; reversed_elist[call_count] = NULL; reversed_elist_tail[call_count] = NULL; call_count--; } N stmt N {--loopcounter;            print_rules("for (elist; expr; elist) stmt -> forstmt", yylineno, &prev_line, yyout); 
        patchlabel($1->enter, $7 + 1);
        patchlabel($2, nextquadlabel());
        patchlabel($7, $1->test);
        patchlabel($9, $2 + 1);
        if ($8 != NULL) {
            patchlist($8->breakList, nextquadlabel());
            patchlist($8->contList, $2 + 1);
        }
    }
    ;

forprefix:
    parser_FOR parser_LEFT_PARENTHESIS {call_count++; check_for_resize(&reversed_elist, &reversed_elist_tail , call_count, &call_array_size);} elist {reversed_elist[call_count] = NULL; reversed_elist_tail[call_count] = NULL; call_count--;} parser_SEMICOLON M expr parser_SEMICOLON {
        $$ = malloc(sizeof(for_t));
        if($$ == NULL) exit(1);
        $8 = bool_check_expr($8);
        $$->test = $7;
        $$->enter = nextquadlabel();
        emit(Q_IF_EQ, $8, newexpr_constbool(1), NULL, 0, yylineno);
    }
    ;

returnstmt:
    parser_RETURN parser_SEMICOLON { 
        if(func_depth != 0) {                           
            print_rules("return; -> returnstmt", yylineno, &prev_line, yyout);            
            emit(Q_RETURN, NULL, NULL, NULL, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            push_return_list(nextquadlabel()-1,return_num);
        } else {
            yyerror("return used outside of a function");  
        }
    
    }
    | parser_RETURN expr parser_SEMICOLON { 
        if(func_depth != 0) {
            print_rules("return expr; -> returnstmt", yylineno, &prev_line, yyout); 
            $2 = bool_check_expr($2);
            emit(Q_RETURN, NULL, NULL, $2, 0, yylineno);
            emit(Q_JUMP, NULL, NULL, NULL, 0, yylineno);
            push_return_list(nextquadlabel()-1,return_num);
        }else{
            yyerror("return used outside of a function");
        }  
    }
    ;

%%
/*epilogos*/   

void yyerror(const char *message) {
    //fprintf(stderr, "Error at line %d: %s\n", yylineno, message);
    struct parse_error *newerror = malloc(sizeof(struct parse_error));
    if(newerror == NULL){
        exit(1);
    }
    newerror->message = malloc(strlen(message) + 1);
    if (newerror->message == NULL) {
        free(newerror);
        exit(1);
    }
    strcpy(newerror->message, message);
    newerror->linenum = yylineno;
    newerror->next = NULL;
    if (error_head == NULL) {
        error_head = newerror;
        error_tail = newerror;
    } else {
        error_tail->next = newerror;
        error_tail = newerror;
    }
}

int main(int argc, char **argv){
    /*
    if(argc == 2 || argc == 3){
        if(!(yyin = fopen(argv[1], "r"))){
            fprintf(stderr, "Cannot read file: %s\n", argv[1]);
            return 1;
        }
        if(argc == 3){
            if(!(yyout = fopen(argv[2], "w"))){
                fprintf(stderr, "Cannot write to file: %s\n", argv[2]);
                return 1;
            }
        } else {
            yyout = stdout;
        }
    }else {
        yyin = stdin;
    }*/
    if (argc < 2) {
        fprintf(stderr, "Please run vac with an input file\n");
        return 1;
    }
    if (argc > 2){
        fprintf(stderr, "Please run vac with only 1 input file\n");
        return 1;
    }
    if(!(yyin = fopen(argv[1], "r"))){
        fprintf(stderr, "Cannot read file: %s\n", argv[1]);
        return 1;
    }
    if (!(yyout = fopen("vaclogs.txt", "w"))) {
        fprintf(stderr, "Cannot open log file\n");
        fclose(yyin);
        exit(1);
    }

    reversed_elist = malloc(call_array_size * sizeof(expr *));
    reversed_elist_tail = malloc(call_array_size * sizeof(expr *));

    int i=0;
    while(i < call_array_size){
        reversed_elist[i] = NULL;
        reversed_elist_tail[i] = NULL;
        i++;
    }
    symtable_initialization();
    push_loopcounter();
    yyparse();
    pop_loopcounter();
    if (error_head != NULL) {
        print_errors(error_head, stderr);
        free_errors(error_head);
        free_list();
        return 1;
    }
    print_symtable(yyout);
    /*
    FILE *f = fopen("quads.txt", "w");
    if (f == NULL) {
        fprintf(stderr, "fopen failed\n");
        exit(1);
    }
    */
    print_quads(yyout);
    generate_tcode();
    print_instructions(yyout);
    write_binary_file();
    free_list();
    free(reversed_elist);
    free(reversed_elist_tail);
    fclose(yyin);
    fclose(yyout);
    return 0;
}