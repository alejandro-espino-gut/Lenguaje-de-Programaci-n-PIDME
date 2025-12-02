%{

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* Root del AST*/
ASTNode *ast_root = NULL;

extern int yylex(void);
extern int yylineno;
void yyerror(const char *s);

%}

%code requires {
typedef struct ASTNode ASTNode;
}

%union {
    int    i_val;
    double f_val;
    char  *s_val;
    ASTNode *node;
}

/* Tokens */
%token VAR INT_KW FLOAT_KW BOOL_KW STRING_KW IF ELIF ELSE WHILE FOR RETURN DEF
%token PIXEL KEY INPUT PRINT
%token <s_val> ID
%token <i_val> INT_LITERAL
%token <f_val> FLOAT_LITERAL
%token <s_val> STRING_LITERAL
%token <i_val> BOOL_LITERAL

%token EQ NEQ LE GE LT GT
%token ASSIGN PLUS MINUS MULT DIV MOD AND OR NOT
%token SEMICOLON COMMA LPAREN RPAREN LBRACE RBRACE LBRACKET RBRACKET DOT

/* Nonterminals */
%type <node> program top_list top_decl stmt stmt_list block var_decl fun_decl params param
%type <node> expr assignment logical_or logical_and equality relational additive multiplicative
%type <node> unary postfix primary arg_list expr_opt
%type <node> matched_stmt unmatched_stmt elif_list
%type <node> array_literal array_elements
%type <i_val> type_spec

/* Precedencias */
%left OR
%left AND
%nonassoc EQ NEQ
%nonassoc LT GT LE GE
%left PLUS MINUS
%left MULT DIV MOD
%right NOT
%right UMINUS
%right ASSIGN

%start program

%%

/* type_spec */
type_spec:
      INT_KW      { $$ = TYPE_INT; }
    | FLOAT_KW    { $$ = TYPE_FLOAT; }
    | BOOL_KW     { $$ = TYPE_BOOL; }
    | STRING_KW   { $$ = TYPE_STRING; }
    ;

/* START */
program:
    top_list                   { $$ = $1; ast_root = $1; }
    ;

top_list:
      /* empty */              { $$ = new_block_node(); }
    | top_list top_decl        { $$ = $1; add_stmt_to_block($1, $2); }
    ;

top_decl:
      var_decl                 { $$ = $1; }
    | fun_decl                 { $$ = $1; }
    | stmt                     { $$ = $1; }
    ;

/* Declaración de variable con soporte para arreglos */
var_decl:
      VAR type_spec ID ASSIGN expr SEMICOLON
                                { $$ = new_var_decl_node($2, $3, $5); }
    | VAR type_spec ID SEMICOLON
                                { $$ = new_var_decl_node($2, $3, NULL); }
    | VAR type_spec ID LBRACKET INT_LITERAL RBRACKET SEMICOLON
                                { $$ = new_array_decl_node($2, $3, $5, NULL); }
    | VAR type_spec ID LBRACKET INT_LITERAL RBRACKET ASSIGN array_literal SEMICOLON
                                { $$ = new_array_decl_node($2, $3, $5, $8); }
    | VAR type_spec ID LBRACKET RBRACKET ASSIGN array_literal SEMICOLON
                                { $$ = new_array_decl_node($2, $3, 0, $7); }
    ;

/* Literal de arreglo: [1, 2, 3] */
array_literal:
      LBRACKET array_elements RBRACKET  { $$ = $2; }
    | LBRACKET RBRACKET                  { $$ = new_array_literal_node(NULL); }
    ;

array_elements:
      expr                               { $$ = new_array_literal_node($1); }
    | array_elements COMMA expr          { $$ = append_array_element($1, $3); }
    ;

/* Definición de función */
fun_decl:
      DEF type_spec ID LPAREN params RPAREN block
                                { $$ = new_fun_decl_node($2, $3, $5, $7); }
    ;

params:
      /* empty */              { $$ = NULL; }
    | param                   { $$ = new_param_list($1, NULL); }
    | params COMMA param      { $$ = append_param($1, $3); }
    ;

param:
      type_spec ID            { $$ = new_param_node($1, $2); }
    ;

/* Block */
block:
      LBRACE stmt_list RBRACE  { $$ = $2 ? $2 : new_block_node(); }
    ;

stmt_list:
      /* empty */              { $$ = new_block_node(); }
    | stmt_list stmt           { $$ = $1; add_stmt_to_block($1, $2); }
    ;

/* Statements con matched/unmatched */
stmt:
      matched_stmt
    | unmatched_stmt
    ;

matched_stmt:
      block                    { $$ = $1; }
    | expr SEMICOLON           { $$ = $1; }
    | WHILE LPAREN expr RPAREN matched_stmt
                                { $$ = new_while_node($3, $5); }
    | FOR LPAREN expr_opt SEMICOLON expr_opt SEMICOLON expr_opt RPAREN matched_stmt
                                { $$ = new_for_node($3, $5, $7, $9); }
    | RETURN expr_opt SEMICOLON { $$ = new_return_node($2); }
    | IF LPAREN expr RPAREN matched_stmt ELSE matched_stmt
                                { $$ = new_if_node($3, $5, $7); }
    | IF LPAREN expr RPAREN matched_stmt elif_list ELSE matched_stmt
                                { $$ = new_if_elif_else_node($3, $5, $6, $8); }
    | PIXEL expr COMMA expr COMMA expr SEMICOLON
                                { $$ = new_pixel_node($2, $4, $6); }
    | KEY expr COMMA ID SEMICOLON
                                { $$ = new_key_node($2, $4); }
    | INPUT ID SEMICOLON        { $$ = new_input_node($2); }
    | PRINT expr SEMICOLON      { $$ = new_print_node($2); }
    ;

unmatched_stmt:
      IF LPAREN expr RPAREN stmt
                                { $$ = new_if_node($3, $5, NULL); }
    | IF LPAREN expr RPAREN matched_stmt ELSE unmatched_stmt
                                { $$ = new_if_node($3, $5, $7); }
    | IF LPAREN expr RPAREN matched_stmt elif_list
                                { $$ = new_if_elif_node($3, $5, $6); }
    | IF LPAREN expr RPAREN matched_stmt elif_list ELSE unmatched_stmt
                                { $$ = new_if_elif_else_node($3, $5, $6, $8); }
    ;

/* Lista de elif - siempre requiere matched_stmt */
elif_list:
      ELIF LPAREN expr RPAREN matched_stmt
                                { $$ = new_elif_node($3, $5, NULL); }
    | elif_list ELIF LPAREN expr RPAREN matched_stmt
                                { $$ = append_elif($1, new_elif_node($4, $6, NULL)); }
    ;

expr_opt:
      /* empty */              { $$ = NULL; }
    | expr                    { $$ = $1; }
    ;

/* EXPRESIONES */
expr:
      assignment               { $$ = $1; }
    ;

assignment:
      logical_or               { $$ = $1; }
    | logical_or ASSIGN assignment
                                { $$ = new_assign_node($1, $3); }
    ;

logical_or:
      logical_or OR logical_and    { $$ = new_binary_op_node("||", $1, $3); }
    | logical_and                  { $$ = $1; }
    ;

logical_and:
      logical_and AND equality     { $$ = new_binary_op_node("&&", $1, $3); }
    | equality                     { $$ = $1; }
    ;

equality:
      equality EQ relational       { $$ = new_binary_op_node("==", $1, $3); }
    | equality NEQ relational      { $$ = new_binary_op_node("!=", $1, $3); }
    | relational                   { $$ = $1; }
    ;

relational:
      relational LT additive       { $$ = new_binary_op_node("<", $1, $3); }
    | relational GT additive       { $$ = new_binary_op_node(">", $1, $3); }
    | relational LE additive       { $$ = new_binary_op_node("<=", $1, $3); }
    | relational GE additive       { $$ = new_binary_op_node(">=", $1, $3); }
    | additive                     { $$ = $1; }
    ;

additive:
      additive PLUS multiplicative { $$ = new_binary_op_node("+", $1, $3); }
    | additive MINUS multiplicative{ $$ = new_binary_op_node("-", $1, $3); }
    | multiplicative               { $$ = $1; }
    ;

multiplicative:
      multiplicative MULT unary    { $$ = new_binary_op_node("*", $1, $3); }
    | multiplicative DIV unary     { $$ = new_binary_op_node("/", $1, $3); }
    | multiplicative MOD unary     { $$ = new_binary_op_node("%", $1, $3); }
    | unary                        { $$ = $1; }
    ;

unary:
      NOT unary               { $$ = new_unary_op_node("!", $2); }
    | MINUS unary %prec UMINUS { $$ = new_unary_op_node("-", $2); }
    | postfix                 { $$ = $1; }
    ;

/* postfix: accesos a arreglos */
postfix:
      primary                 { $$ = $1; }
    | postfix LBRACKET expr RBRACKET
                                { $$ = new_index_node($1, $3); }
    | postfix DOT ID          { $$ = new_member_node($1, $3); }
    | postfix LPAREN arg_list RPAREN
                                { $$ = new_call_node($1, $3); }
    ;

primary:
      INT_LITERAL             { $$ = new_int_node($1); }
    | FLOAT_LITERAL           { $$ = new_float_node($1); }
    | STRING_LITERAL          { $$ = new_string_node($1); }
    | BOOL_LITERAL            { $$ = new_bool_node($1); }
    | ID                      { $$ = new_id_node($1); }
    | LPAREN expr RPAREN      { $$ = $2; }
    | array_literal           { $$ = $1; }
    ;

/* Argument lists */
arg_list:
      /* empty */             { $$ = NULL; }
    | expr                   { $$ = new_arg_list($1, NULL); }
    | arg_list COMMA expr    { $$ = append_arg($1, $3); }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error (línea %d): %s\n", yylineno, s);
}