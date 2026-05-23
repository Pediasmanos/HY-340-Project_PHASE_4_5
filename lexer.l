%{
/* Lexical Analyzer CSD5486, CSD5370, CSD5425 */
/*Tmima orismwn*/
%}
%{  
    #include "parser.h"  /* kanw include to output tou yacc-bison */
    #include "alpha_token.h"
    #include <stdlib.h>
    #include <string.h>
    int yylex(void);

    const char* keyword_to_string(enum keyword_category k){
        switch(k){
            case IF: return "IF";
            case ELSE: return "ELSE";
            case WHILE: return "WHILE";
            case FOR: return "FOR";
            case FUNCTION: return "FUNCTION";
            case RETURN: return "RETURN";
            case BREAK: return "BREAK";
            case CONTINUE: return "CONTINUE";
            case AND: return "AND";
            case NOT: return "NOT";
            case OR: return "OR";
            case LOCAL: return "LOCAL";
            case TRUE: return "TRUE";
            case FALSE: return "FALSE";
            case NIL: return "NIL";
            default: return "UNKNOWN_KEYWORD";
        }
    }

    const char* operator_to_string(enum operator_category k){
        switch(k){
            case ASSIGN: return "ASSIGN";
            case PLUS: return "PLUS";
            case MINUS: return "MINUS";
            case MULTIPLY: return "MULTIPLY";
            case DIVIDE: return "DIVIDE";
            case MODULO: return "MODULO";
            case EQUAL: return "EQUAL";
            case NOT_EQUAL: return "NOT_EQUAL";
            case PLUS_PLUS: return "PLUS_PLUS";
            case MINUS_MINUS: return "MINUS_MINUS";
            case GREATER_THAN: return "GREATER_THAN";
            case LESS_THAN: return "LESS_THAN";
            case GREATER_EQUAL: return "GREATER_EQUAL";
            case LESS_EQUAL: return "LESS_EQUAL";
            default: return "UNKNOWN_OPERATOR";
        }
    }
    
    const char *punctuation_to_string(enum punctuation_category k) {
        switch(k) {
            case LEFT_BRACE: return "LEFT_BRACE";
            case RIGHT_BRACE: return "RIGHT_BRACE";
            case LEFT_BRACKET: return "LEFT_BRACKET";
            case RIGHT_BRACKET: return "RIGHT_BRACKET";
            case LEFT_PARENTHESIS: return "LEFT_PARENTHESIS";
            case RIGHT_PARENTHESIS: return "RIGHT_PARENTHESIS";
            case SEMICOLON: return "SEMICOLON";
            case COMMA: return "COMMA";
            case COLON: return "COLON";
            case DOUBLE_COLON: return "DOUBLE_COLON";
            case DOT: return "DOT";
            case DOUBLE_DOT: return "DOUBLE_DOT";
            default: return "UNKNOWN_PUNCTUATION";
        }
    }

    const char* comment_to_string(enum comment_category k){
        switch(k){
            case LINE_COMMENT: return "LINE_COMMENT";
            case BLOCK_COMMENT: return "BLOCK_COMMENT";
            case NESTED_COMMENT: return "NESTED_COMMENT";
            default: return "UNKNOWN_COMMENT";
        }
    }

    int token_ctr = 0;
    alpha_token_t * head = NULL;
    alpha_token_t * end = NULL;
    comments_t * comments_head = NULL;
    char *string = NULL;
    int string_line = 0;
    size_t string_size = 0;

    alpha_token_t* create_token(char * token, enum token_category token_type, void * attribute){

        alpha_token_t* new_token = malloc(sizeof(alpha_token_t));
        if(new_token == NULL) perror("token assign error");

        new_token->num_line = yylineno;
        token_ctr++;
        new_token->token_id = token_ctr;

        new_token->token = malloc(strlen(token)+1);
        if(new_token->token == NULL) perror("token string assign error");
        strcpy(new_token->token,token);

        new_token->token_type = token_type;

        switch(token_type){
            case KEYWORD:
                new_token->attribute.kw_val = *((enum keyword_category *)attribute);
                break;
            case OPERATOR:
                new_token->attribute.op_val = *((enum operator_category *)attribute);
                break;
            case INTCONST:
                new_token->attribute.int_val = *((int *)attribute);
                break;
            case REALCONST:
                new_token->attribute.real_val = *((double *)attribute);
                break;
            case STRING:
                new_token->attribute.str_val = malloc(strlen((char *)attribute)+1);
                if(new_token->attribute.str_val == NULL) perror("string constant attribute assign error");
                strcpy(new_token->attribute.str_val, (char *)attribute);
                break;
            case PUNCTUATION:
                new_token->attribute.p_val = *((enum punctuation_category *)attribute);
                break;
            case IDENT:
                new_token->attribute.str_val = malloc(strlen((char *)attribute)+1);
                if(new_token->attribute.str_val == NULL) perror("identifier attribute assign error");
                strcpy(new_token->attribute.str_val, (char *)attribute);
                break;
            case COMMENT:
                new_token->attribute.c_val = *((enum comment_category *)attribute);
                break;
            default:
                break;
        }

        new_token->next = NULL;

        if(head == NULL){
            head = new_token;
            end = new_token;
        }else{
            end->next = new_token;
            end = new_token;
        }

        return new_token;
    }

    int alpha_yylex (void* yylval){
        int ret = yylex();
        *(alpha_token_t **)yylval = head;
        return ret;
    }

    void print_all_tokens(FILE *output, alpha_token_t *tokens_list){
        alpha_token_t *curr_token = tokens_list;
        while(curr_token){
            fprintf(output,"%u: #%u \"%s\" ", curr_token->num_line, curr_token->token_id, curr_token->token);
            switch(curr_token->token_type){
                case STRING:
                    fprintf(output,"STRING \"%s\" <-char*", curr_token->attribute.str_val);
                    break;
                case KEYWORD:
                    fprintf(output,"KEYWORD %s <-enumerated", keyword_to_string(curr_token->attribute.kw_val));
                    break;
                case OPERATOR:
                    fprintf(output,"OPERATOR %s <-enumerated", operator_to_string(curr_token->attribute.op_val));
                    break;
                case PUNCTUATION:
                    fprintf(output,"PUNCTUATION %s <-enumerated", punctuation_to_string(curr_token->attribute.p_val));
                    break;
                case COMMENT:
                    fprintf(output,"COMMENT %s <-enumerated", comment_to_string(curr_token->attribute.c_val));
                    break;
                case IDENT:
                    fprintf(output,"ID \"%s\" <-char*", curr_token->attribute.str_val);
                    break;
                case INTCONST:
                    fprintf(output,"CONST_INT %d <-integer", curr_token->attribute.int_val);
                    break;
                case REALCONST:
                    fprintf(output,"CONST_REAL %lf <-real", curr_token->attribute.real_val);
                    break;
                default:
                    break;
            }
            fprintf(output,"\n");
            curr_token = curr_token->next;
        }
    }

    void free_all_tokens(alpha_token_t *tokens_list){
        alpha_token_t *curr_token = tokens_list;
        while(curr_token){
            alpha_token_t *temp = curr_token;
            curr_token = curr_token->next;
            free(temp->token);
            if(temp->token_type == STRING || temp->token_type == IDENT){
                free(temp->attribute.str_val);
            }
            free(temp);
        }
        while(comments_head != NULL) {
            comments_t *temp = comments_head;
            comments_head = comments_head->next;
            free(temp);
        }
        free(comments_head);
    }

    void free_list() {
        free_all_tokens(head);
    }

%}


%option noyywrap
%option yylineno
%x BLOCK_COMMENT
%x STRING_STATE


identifier   [a-zA-Z][a-zA-Z0-9_]*
int_const    (0[xX][0-9A-Fa-f]+)|([0-9]+)
real_const   [0-9]+\.[0-9]+([eE][0-9]+)?
commentL     \/\/[^\n]*
space        [\r \t\v]
new_line      \n

%%

\" {
    string = malloc(1);
    string[0] = '\0';
    string_line = yylineno;
    string_size = 1;
    BEGIN(STRING_STATE);
}

<STRING_STATE>\" {
    create_token(string, STRING, string);
    yylval.strVal = strdup(string);   /*yylval assignment gia to string ston yacc-bison*/
    free(string);
    string = NULL;
    string_size = 0;
    BEGIN(INITIAL);
    return parser_STRING;
}

<STRING_STATE>\\n {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, "\n");
}
<STRING_STATE>\\t {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, "\t");
}
<STRING_STATE>\\\\ {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, "\\");
}
<STRING_STATE>\\\" {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, "\"");
}

<STRING_STATE>\\[^nt\\"] {
    fprintf(yyout, "Warning: invalid escape character \\%c in string at line %d\n", yytext[1], string_line);
    if(strlen(string) + 3 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, yytext);
}

<STRING_STATE>\t {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, "\t");
}

<STRING_STATE>\n {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    strcat(string, "\n");
}

<STRING_STATE><<EOF>> {
    //print_all_tokens(yyout, head);
    fprintf(yyout, "\n\nError: unterminated string started at line %d\n", string_line);
    free(string);
    string = NULL;
    string_size = 0;
    free_all_tokens(head);
    print_errors(error_head, yyout);
    free_errors(error_head);
    print_symtable(yyout);
    exit(1);
}

<STRING_STATE>. {
    if(strlen(string) + 2 > string_size){
        string_size *= 2;
        string = realloc(string, string_size);
    }
    string[strlen(string) + 1] = '\0';
    string[strlen(string)] = yytext[0];
}


{commentL} { enum comment_category tmp= LINE_COMMENT; create_token("", COMMENT, &tmp); }

"/*" {
    comments_t *com = malloc(sizeof(comments_t));
    com->startln = yylineno;
    com->next = comments_head;
    comments_head = com;
    BEGIN(BLOCK_COMMENT);
}

<BLOCK_COMMENT>"/*" {
    comments_t *com = malloc(sizeof(comments_t));
    com->startln = yylineno;
    com->next = comments_head;
    comments_head = com;
}

<BLOCK_COMMENT>"*/" {
    int needed = snprintf(NULL, 0, "%d - %d", comments_head->startln, yylineno);
    char *comment_text = malloc(needed + 1);
    if(comment_text == NULL){
        perror("malloc comment error");
    }
    sprintf(comment_text, "%d - %d", comments_head->startln, yylineno);
    enum comment_category tmp_attribute;
    if(comments_head->next == NULL){
        tmp_attribute = BLOCK_COMMENT;
    }else{
        tmp_attribute = NESTED_COMMENT;
    }
    create_token(comment_text, COMMENT, &tmp_attribute);
    free(comment_text);
    comments_t *tmp = comments_head;
    comments_head = comments_head->next;
    free(tmp);
    if (comments_head == NULL) {
        BEGIN(INITIAL);
    }
}

<BLOCK_COMMENT><<EOF>> {
    if(comments_head != NULL) {
        //print_all_tokens(yyout, head);
        while(comments_head != NULL){
            comments_t *tmp = comments_head;
            fprintf(yyout, "\n\nError: unclosed block comment starting at line %d\n", comments_head->startln);
            comments_head = comments_head->next;
            free(tmp);
        }
    }
    free_all_tokens(head);
    print_errors(error_head, yyout);
    free_errors(error_head);
    print_symtable(yyout);
    exit(1);
}

<BLOCK_COMMENT>(.|\n) {
    /* Stay in block comment, do nothing */
}

"if" { enum keyword_category tmp = IF; create_token(yytext, KEYWORD,&tmp); return parser_IF;}
"else" { enum keyword_category tmp = ELSE; create_token(yytext,KEYWORD, &tmp); return parser_ELSE;}
"while" { enum keyword_category tmp = WHILE; create_token(yytext,KEYWORD, &tmp); return parser_WHILE;}
"for" { enum keyword_category tmp = FOR; create_token(yytext,KEYWORD, &tmp); return parser_FOR;}
"function" { enum keyword_category tmp = FUNCTION; create_token(yytext,KEYWORD, &tmp); return parser_FUNCTION;}
"return" { enum keyword_category tmp = RETURN; create_token(yytext,KEYWORD, &tmp); return parser_RETURN;}
"break" {enum keyword_category tmp = BREAK; create_token(yytext,KEYWORD, &tmp); return parser_BREAK;}
"continue" { enum keyword_category tmp = CONTINUE; create_token(yytext,KEYWORD, &tmp); return parser_CONTINUE;}
"and" { enum keyword_category tmp = AND; create_token(yytext,KEYWORD, &tmp); return parser_AND;}
"or" { enum keyword_category tmp = OR; create_token(yytext,KEYWORD, &tmp); return parser_OR;}
"not" { enum keyword_category tmp = NOT; create_token(yytext,KEYWORD, &tmp); return parser_NOT;}
"local" { enum keyword_category tmp = LOCAL; create_token(yytext,KEYWORD, &tmp); return parser_LOCAL;}
"true" { enum keyword_category tmp = TRUE; create_token(yytext,KEYWORD, &tmp); return parser_TRUE;}
"false" { enum keyword_category tmp = FALSE; create_token(yytext,KEYWORD, &tmp); return parser_FALSE;}
"nil" { enum keyword_category tmp = NIL; create_token(yytext,KEYWORD, &tmp); return parser_NIL;}

"==" { enum operator_category tmp = EQUAL; create_token(yytext, OPERATOR, &tmp); return parser_EQUAL;}
"++" { enum operator_category tmp = PLUS_PLUS; create_token(yytext, OPERATOR, &tmp); return parser_PLUS_PLUS;} 
"--" { enum operator_category tmp = MINUS_MINUS; create_token(yytext, OPERATOR, &tmp); return parser_MINUS_MINUS;}
"!=" { enum operator_category tmp = NOT_EQUAL; create_token(yytext, OPERATOR, &tmp); return parser_NOT_EQUAL;}
">=" { enum operator_category tmp = GREATER_EQUAL; create_token(yytext, OPERATOR, &tmp); return parser_GREATER_EQUAL;}
"<=" { enum operator_category tmp = LESS_EQUAL; create_token(yytext, OPERATOR, &tmp); return parser_LESS_EQUAL;}
"=" { enum operator_category tmp = ASSIGN; create_token(yytext, OPERATOR, &tmp); return parser_ASSIGN;}
"+" { enum operator_category tmp = PLUS; create_token(yytext, OPERATOR, &tmp); return parser_PLUS;}
"-" { enum operator_category tmp = MINUS; create_token(yytext, OPERATOR, &tmp); return parser_MINUS;}
"*" { enum operator_category tmp = MULTIPLY; create_token(yytext, OPERATOR, &tmp); return parser_MULTIPLY;}
"/" { enum operator_category tmp = DIVIDE; create_token(yytext, OPERATOR, &tmp); return parser_DIVIDE;}
"%" { enum operator_category tmp = MODULO; create_token(yytext, OPERATOR, &tmp); return parser_MODULO;}
">" { enum operator_category tmp = GREATER_THAN; create_token(yytext, OPERATOR, &tmp); return parser_GREATER_THAN;}
"<" { enum operator_category tmp = LESS_THAN; create_token(yytext, OPERATOR, &tmp); return parser_LESS_THAN;}

{int_const} {yylval.intVal = (int)strtol(yytext,NULL,0); int tmp = yylval.intVal; create_token(yytext, INTCONST, &tmp); return parser_INTCONST;}
{real_const} {yylval.doubleVal = atof(yytext); double tmp = yylval.doubleVal; create_token(yytext, REALCONST, &tmp); return parser_REALCONST;}

"::" { enum punctuation_category tmp = DOUBLE_COLON; create_token(yytext, PUNCTUATION, &tmp); return parser_DOUBLE_COLON;}
".." { enum punctuation_category tmp = DOUBLE_DOT; create_token(yytext, PUNCTUATION, &tmp); return parser_DOUBLE_DOT;}
"{" { enum punctuation_category tmp = LEFT_BRACE; create_token(yytext, PUNCTUATION, &tmp); return parser_LEFT_BRACE;}
"}" { enum punctuation_category tmp = RIGHT_BRACE; create_token(yytext, PUNCTUATION, &tmp); return parser_RIGHT_BRACE;}
"[" { enum punctuation_category tmp = LEFT_BRACKET; create_token(yytext, PUNCTUATION, &tmp); return parser_LEFT_BRACKET;}
"]" { enum punctuation_category tmp = RIGHT_BRACKET; create_token(yytext, PUNCTUATION, &tmp); return parser_RIGHT_BRACKET;}
"(" { enum punctuation_category tmp = LEFT_PARENTHESIS; create_token(yytext, PUNCTUATION, &tmp); return parser_LEFT_PARENTHESIS;}
")" { enum punctuation_category tmp = RIGHT_PARENTHESIS; create_token(yytext, PUNCTUATION, &tmp); return parser_RIGHT_PARENTHESIS;}
";" { enum punctuation_category tmp = SEMICOLON; create_token(yytext, PUNCTUATION, &tmp); return parser_SEMICOLON;}
"," { enum punctuation_category tmp = COMMA; create_token(yytext, PUNCTUATION, &tmp); return parser_COMMA;}
"." { enum punctuation_category tmp = DOT; create_token(yytext, PUNCTUATION, &tmp); return parser_DOT;}
":" { enum punctuation_category tmp = COLON; create_token(yytext, PUNCTUATION, &tmp); return parser_COLON;}

{identifier} {yylval.strVal = strdup(yytext); create_token(yytext, IDENT, yytext); return parser_IDENT;}
{space} {}
{new_line} {}

. {
    fprintf(yyout, "undefined input \"%s\" in line %d\n", yytext, yylineno);
}

%%

/*User code section */

/*int main(int argc, char **argv){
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
    }
    alpha_token_t *tokens_list = NULL;
    fprintf(yyout, "\n-------------------   Lexical Analysis   --------------------\n\n");
    alpha_yylex(&tokens_list);
    print_all_tokens(yyout, tokens_list);
    free_all_tokens(tokens_list);
    return 0;
}*/