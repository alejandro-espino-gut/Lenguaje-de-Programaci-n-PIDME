%option noyywrap
%option yylineno

%{

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Intentar incluir tokens generados por Bison (parser.tab.h) */
#if defined(__has_include)
#  if __has_include("parser.tab.h")
#    include "parser.tab.h"
#    define PARSER_HEADER_INCLUDED 1
#  elif __has_include("y.tab.h")
#    include "y.tab.h"
#    define PARSER_HEADER_INCLUDED 1
#  endif
#endif


#ifndef PARSER_HEADER_INCLUDED

#ifndef YYTOKENTYPE
enum yytokentype {
    VAR = 256,
    INT_KW, FLOAT_KW, BOOL_KW, STRING_KW,
    IF, ELIF, ELSE, WHILE, FOR, RETURN, DEF,

    PIXEL, KEY, INPUT, PRINT,

    ID,
    INT_LITERAL,
    FLOAT_LITERAL,
    STRING_LITERAL,
    BOOL_LITERAL,

    EQ, NEQ, LE, GE, LT, GT,
    ASSIGN, PLUS, MINUS, MULT, DIV, MOD,
    AND, OR, NOT,
    SEMICOLON, COMMA,
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET, DOT
};
#endif


typedef struct ASTNode ASTNode;

#ifndef YYSTYPE
typedef union {
    int    i_val;
    double f_val;
    char  *s_val;
    ASTNode *node;
} YYSTYPE;
#endif

extern YYSTYPE yylval;
#endif /* PARSER_HEADER_INCLUDED */
%}

%x ML_COMMENT

/* ---------- DEFINITIONS ---------- */
DIGIT       [0-9]
LETTER      [a-zA-Z_]
ALNUM       [a-zA-Z_0-9]
PRINT       [ -~]
ID          {LETTER}{ALNUM}*
INT_LIT     {DIGIT}+
STRING      \"[^\"]*\"

%%

"//".*              { /* ignorar comentario de linea */ }
"/*"                { BEGIN(ML_COMMENT); }
<ML_COMMENT>"*/"    { BEGIN(INITIAL); }
<ML_COMMENT>[^*\n]+
<ML_COMMENT>"*"
<ML_COMMENT>"\n"

"\n"                { /* yylineno se actualiza automáticamente */ }
[ \t\r\f]+          { /* ignorar espacios */ }

"var"       { return VAR; }
"int"       { return INT_KW; }
"float"     { return FLOAT_KW; }
"bool"      { return BOOL_KW; }
"string"    { return STRING_KW; }
"if"        { return IF; }
"elif"      { return ELIF; }
"else"      { return ELSE; }
"while"     { return WHILE; }
"for"       { return FOR; }
"return"    { return RETURN; }
"def"       { return DEF; }
"pixel"     { return PIXEL; }
"key"       { return KEY; }
"input"     { return INPUT; }
"print"     { return PRINT; }

"true"      { yylval.i_val = 1; return BOOL_LITERAL; }
"false"     { yylval.i_val = 0; return BOOL_LITERAL; }

{DIGIT}+"."{DIGIT}+ { yylval.f_val = atof(yytext); return FLOAT_LITERAL; }
{DIGIT}*"."{DIGIT}+ { yylval.f_val = atof(yytext); return FLOAT_LITERAL; }
{INT_LIT}   { yylval.i_val = atoi(yytext); return INT_LITERAL; }

{STRING}    { yylval.s_val = strdup(yytext); return STRING_LITERAL; }

{ID}        { yylval.s_val = strdup(yytext); return ID; }

"=="        { return EQ; }
"!="        { return NEQ; }
"<="        { return LE; }
">="        { return GE; }
"<"         { return LT; }
">"         { return GT; }

"="         { return ASSIGN; }
"+"         { return PLUS; }
"-"         { return MINUS; }
"*"         { return MULT; }
"/"         { return DIV; }
"%"         { return MOD; }
"&&"        { return AND; }
"||"        { return OR; }
"!"         { return NOT; }

";"         { return SEMICOLON; }
","         { return COMMA; }
"("         { return LPAREN; }
")"         { return RPAREN; }
"{"         { return LBRACE; }
"}"         { return RBRACE; }
"["         { return LBRACKET; }
"]"         { return RBRACKET; }
"."         { return DOT; }

.           { fprintf(stderr, "Linea %d: caracter desconocido: '%c'\n", yylineno, yytext[0]); }

%%


#ifdef TEST_LEXER
int main(int argc, char **argv) {
    printf("Prueba del lexer \n");
    while (yylex() != 0) { }
    printf("Fin. Líneas leídas: %d\n", yylineno);
    return 0;
}
#endif