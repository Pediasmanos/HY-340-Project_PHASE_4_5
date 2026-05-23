#ifndef ALPHA_TOKEN_H
#define ALPHA_TOKEN_H
#include <stdio.h>

enum token_category{

    KEYWORD,

    OPERATOR,

    //Constants
    INTCONST,
    REALCONST,
    STRING,

    //Punctuation
    PUNCTUATION,

    //Identifiers
    IDENT, 

    //Comments
    COMMENT
};

enum keyword_category{
    IF,
    ELSE,
    WHILE,
    FOR,
    FUNCTION,
    RETURN,
    BREAK,
    CONTINUE,
    AND,
    NOT,
    OR,
    LOCAL,
    TRUE,
    FALSE,
    NIL
};

enum operator_category{
    ASSIGN,
    PLUS,
    MINUS,
    MULTIPLY,
    DIVIDE,
    MODULO,
    EQUAL,
    NOT_EQUAL,
    PLUS_PLUS,
    MINUS_MINUS,
    LESS_THAN,
    GREATER_THAN,
    LESS_EQUAL,
    GREATER_EQUAL
};

enum punctuation_category{
    LEFT_BRACE,
    RIGHT_BRACE,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    LEFT_PARENTHESIS,
    RIGHT_PARENTHESIS,
    SEMICOLON,
    COMMA,
    COLON,
    DOUBLE_COLON,
    DOT,
    DOUBLE_DOT
};

enum comment_category{
    LINE_COMMENT,
    BLOCK_COMMENT,
    NESTED_COMMENT
};

typedef struct alpha_token_t{
    unsigned int num_line;    //p.x 2 
    unsigned int token_id;  //p.x #93
    char * token;    // p.x "if" h "9-14" for comments
    enum token_category token_type;  //p.x KEYWORD, OPERATOR..
    union {
        enum keyword_category kw_val;   //for keywords p.x IF, ELSE..
        enum operator_category op_val;  //for operators p.x PLUS, MINUS..
        enum punctuation_category p_val; //for punctuation p.x LEFT_BRACE, RIGHT_BRACE..
        enum comment_category c_val; //for comments p.x LINE_COMMENT, BLOCK_COMMENT..
        int           int_val;  //for INTCONST p.x 123
        double        real_val; //for REALCONST p.x 3.14
        char         *str_val;  //for STRING and IDENT p.x "geiaa"
    } attribute;

    struct alpha_token_t * next;

}alpha_token_t;

typedef struct block_comments {
    int startln;
    struct block_comments * next;
}comments_t;

alpha_token_t* create_token(char * token,enum token_category token_type, void * attribute);
void print_all_tokens(FILE * output, alpha_token_t *tokens_list);
void free_all_tokens(alpha_token_t *tokens_list);
void free_list();

int alpha_yylex (void* yylval);

#endif