#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>

/* Tipos de dato simples */
typedef enum {
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_BOOL,
    TYPE_STRING,
    TYPE_VOID,
    TYPE_UNKNOWN
} TypeKind;

typedef struct ASTNode ASTNode;

/* Tipos de nodo */
typedef enum {
    NODE_BLOCK,
    NODE_VAR_DECL,
    NODE_FUN_DECL,
    NODE_PARAM,
    NODE_RETURN,
    NODE_IF,
    NODE_WHILE,
    NODE_FOR,
    NODE_EXPR_STMT,

    /* Expressions */
    NODE_INT_LITERAL,
    NODE_FLOAT_LITERAL,
    NODE_STRING_LITERAL,
    NODE_BOOL_LITERAL,
    NODE_ID,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_ASSIGN,
    NODE_INDEX,
    NODE_INDEX_ASSIGN,
    NODE_MEMBER,
    NODE_CALL,

    /* Extensiones */
    NODE_ARRAY_DECL,
    NODE_ARRAY_LITERAL,
    NODE_ELIF,
    NODE_PIXEL,
    NODE_KEY,
    NODE_INPUT,
    NODE_PRINT
} NodeType;

/* Nodo AST (estructura sencilla y flexible). */
struct ASTNode {
    NodeType type;

    /* Valores generales */
    char *name;         /* identificadores, nombre de función, operador*/
    int   i_val;        /* uso general */
    int   int_value;    /* uso específico */
    double f_val;
    char *s_val;

    /* Info de tipo*/
    int data_type;

    /* Tipo de retorno (para funciones) */
    int return_type;

    /* Punteros genéricos para construir árboles */
    ASTNode *left;
    ASTNode *right;

    /* Enlaces extra  */
    ASTNode *next;        /* enlace para listas sencillas (ej. elif chain) */
    ASTNode *extra;       /*  almacenar datos extra (ej. color en PIXEL) */
    ASTNode *else_branch; /* rama else en if/elif/else */

    ASTNode **items;
    int n_items;
};

/* Constructores */
ASTNode *new_block_node(void);
void add_stmt_to_block(ASTNode *block, ASTNode *stmt);

ASTNode *new_var_decl_node(int type_kind, char *id, ASTNode *init);

ASTNode *new_fun_decl_node(int return_type, char *name, ASTNode *params, ASTNode *body);
ASTNode *new_param_node(int type_kind, char *id);
ASTNode *new_param_list(ASTNode *first, ASTNode *rest);
ASTNode *append_param(ASTNode *list, ASTNode *param);

ASTNode *new_return_node(ASTNode *expr);
ASTNode *new_if_node(ASTNode *cond, ASTNode *then_branch, ASTNode *else_branch);
ASTNode *new_while_node(ASTNode *cond, ASTNode *body);
ASTNode *new_for_node(ASTNode *init, ASTNode *cond, ASTNode *post, ASTNode *body);

/* Expressions */
ASTNode *new_int_node(int v);
ASTNode *new_float_node(double v);
ASTNode *new_string_node(char *s);
ASTNode *new_bool_node(int v);
ASTNode *new_id_node(char *name);

ASTNode *new_binary_op_node(char *op, ASTNode *left, ASTNode *right);
ASTNode *new_unary_op_node(char *op, ASTNode *expr);

ASTNode *new_assign_node(ASTNode *lvalue, ASTNode *expr);
ASTNode *new_index_node(ASTNode *base, ASTNode *index);
ASTNode *new_index_assign_node(ASTNode *base, ASTNode *index, ASTNode *value);
ASTNode *new_member_node(ASTNode *base, char *member);
ASTNode *new_call_node(ASTNode *callee, ASTNode *args);

/* Arg list helpers */
ASTNode *new_arg_list(ASTNode *first, ASTNode *rest);
ASTNode *append_arg(ASTNode *list, ASTNode *expr);

/* Utilidades */
void print_ast(ASTNode *node);
void free_ast(ASTNode *node);

/* Funciones específicas */
ASTNode* new_array_decl_node(int type, char *name, int size, ASTNode *init);
ASTNode* new_array_literal_node(ASTNode *first_elem);
ASTNode* append_array_element(ASTNode *array_lit, ASTNode *elem);
ASTNode* new_elif_node(ASTNode *cond, ASTNode *then_branch, ASTNode *next_elif);
ASTNode* append_elif(ASTNode *elif_chain, ASTNode *new_elif);
ASTNode* new_if_elif_node(ASTNode *cond, ASTNode *then_branch, ASTNode *elif_chain);
ASTNode* new_if_elif_else_node(ASTNode *cond, ASTNode *then_branch, 
                                ASTNode *elif_chain, ASTNode *else_branch);

ASTNode* new_pixel_node(ASTNode *x, ASTNode *y, ASTNode *color);
ASTNode* new_key_node(ASTNode *key_code, char *dest_var);
ASTNode* new_input_node(char *var_name);
ASTNode* new_print_node(ASTNode *expr);

#endif 