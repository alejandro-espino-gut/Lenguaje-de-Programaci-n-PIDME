#include "ast.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Auxiliares internos */
static ASTNode *alloc_node(NodeType t) {
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (!n) {
        fprintf(stderr, "alloc_node: out of memory\n");
        exit(1);
    }
    n->type = t;
    n->items = NULL;
    n->n_items = 0;
    return n;
}

/* Block */
ASTNode *new_block_node(void) {
    return alloc_node(NODE_BLOCK);
}
void add_stmt_to_block(ASTNode *block, ASTNode *stmt) {
    if (!block || block->type != NODE_BLOCK) return;
    block->items = realloc(block->items, sizeof(ASTNode*) * (block->n_items + 1));
    block->items[block->n_items++] = stmt;
}

/* Declarations */
ASTNode* new_array_decl_node(int type, char *name, int size, ASTNode *init) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_ARRAY_DECL;
    node->data_type = type;
    node->name = name ? strdup(name) : NULL;
    node->int_value = size;
    node->left = init;
    return node;
}

ASTNode* new_array_literal_node(ASTNode *first_elem) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_ARRAY_LITERAL;
    node->left = first_elem;
    return node;
}

ASTNode* append_array_element(ASTNode *array_lit, ASTNode *elem) {
    if (!array_lit) return new_array_literal_node(elem);
    ASTNode *current = array_lit;
    while (current->right != NULL) current = current->right;
    current->right = elem;
    return array_lit;
}

ASTNode* new_elif_node(ASTNode *cond, ASTNode *then_branch, ASTNode *next_elif) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_ELIF;
    node->left = cond;
    node->right = then_branch;
    node->next = next_elif;
    return node;
}

ASTNode* append_elif(ASTNode *elif_chain, ASTNode *new_elif) {
    if (!elif_chain) return new_elif;
    ASTNode *current = elif_chain;
    while (current->next != NULL) current = current->next;
    current->next = new_elif;
    return elif_chain;
}

ASTNode* new_if_elif_node(ASTNode *cond, ASTNode *then_branch, ASTNode *elif_chain) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_IF;
    node->left = cond;
    node->right = then_branch;
    node->extra = elif_chain;
    node->else_branch = NULL;
    return node;
}

ASTNode* new_if_elif_else_node(ASTNode *cond, ASTNode *then_branch, 
                                ASTNode *elif_chain, ASTNode *else_branch) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_IF;
    node->left = cond;
    node->right = then_branch;
    node->extra = elif_chain;
    node->else_branch = else_branch;
    return node;
}

/* Instrucciones especiales */
ASTNode* new_pixel_node(ASTNode *x, ASTNode *y, ASTNode *color) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_PIXEL;
    node->left = x;
    node->right = y;
    node->extra = color;
    return node;
}

ASTNode* new_key_node(ASTNode *key_code, char *dest_var) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_KEY;
    node->left = key_code;
    node->name = dest_var ? strdup(dest_var) : NULL;
    return node;
}

ASTNode* new_input_node(char *var_name) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_INPUT;
    node->name = var_name ? strdup(var_name) : NULL;
    return node;
}

ASTNode* new_print_node(ASTNode *expr) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    memset(node, 0, sizeof(ASTNode));
    node->type = NODE_PRINT;
    node->left = expr;
    return node;
}

/* Var y fun decl */
ASTNode *new_var_decl_node(int type_kind, char *id, ASTNode *init) {
    ASTNode *n = alloc_node(NODE_VAR_DECL);
    n->name = id ? strdup(id) : NULL;
    n->left = init;
    n->i_val = type_kind;
    return n;
}

ASTNode *new_fun_decl_node(int return_type, char *name, ASTNode *params, ASTNode *body) {
    ASTNode *n = alloc_node(NODE_FUN_DECL);
    n->return_type = return_type;
    n->name = name ? strdup(name) : NULL;
    n->left = params;
    n->right = body;
    return n;
}

/* Params auxiliares */
ASTNode *new_param_node(int type_kind, char *id) {
    ASTNode *n = alloc_node(NODE_PARAM);
    n->i_val = type_kind;
    n->name = id ? strdup(id) : NULL;
    return n;
}
ASTNode *new_param_list(ASTNode *first, ASTNode *rest) {
    ASTNode *list = alloc_node(NODE_PARAM);
    list->items = NULL;
    list->n_items = 0;
    if (first) {
        list->items = malloc(sizeof(ASTNode*));
        list->items[0] = first;
        list->n_items = 1;
    }
    if (rest) {
        if (rest->n_items > 0) {
            list->items = realloc(list->items, sizeof(ASTNode*) * (list->n_items + rest->n_items));
            for (int i = 0; i < rest->n_items; ++i)
                list->items[list->n_items++] = rest->items[i];
        } else {
            list->items = realloc(list->items, sizeof(ASTNode*) * (list->n_items + 1));
            list->items[list->n_items++] = rest;
        }
    }
    return list;
}
ASTNode *append_param(ASTNode *list, ASTNode *param) {
    if (!list) return new_param_list(param, NULL);
    list->items = realloc(list->items, sizeof(ASTNode*) * (list->n_items + 1));
    list->items[list->n_items++] = param;
    return list;
}

ASTNode *new_return_node(ASTNode *expr) {
    ASTNode *n = alloc_node(NODE_RETURN);
    n->left = expr;
    return n;
}
ASTNode *new_if_node(ASTNode *cond, ASTNode *t, ASTNode *e) {
    ASTNode *n = alloc_node(NODE_IF);
    n->left = cond;
    n->right = t;
    if (e) {
        n->items = malloc(sizeof(ASTNode*));
        n->items[0] = e;
        n->n_items = 1;
    }
    return n;
}
ASTNode *new_while_node(ASTNode *cond, ASTNode *body) {
    ASTNode *n = alloc_node(NODE_WHILE);
    n->left = cond; n->right = body;
    return n;
}
ASTNode *new_for_node(ASTNode *init, ASTNode *cond, ASTNode *post, ASTNode *body) {
    ASTNode *n = alloc_node(NODE_FOR);
    n->items = NULL; n->n_items = 0;
    n->items = malloc(sizeof(ASTNode*) * 3);
    n->items[0] = init; n->items[1] = cond; n->items[2] = post;
    n->n_items = 3;
    n->right = body;
    return n;
}

ASTNode *new_int_node(int v) {
    ASTNode *n = alloc_node(NODE_INT_LITERAL); n->i_val = v; return n;
}
ASTNode *new_float_node(double v) {
    ASTNode *n = alloc_node(NODE_FLOAT_LITERAL); n->f_val = v; return n;
}
ASTNode *new_string_node(char *s) {
    ASTNode *n = alloc_node(NODE_STRING_LITERAL); n->s_val = s ? strdup(s) : NULL; return n;
}
ASTNode *new_bool_node(int v) {
    ASTNode *n = alloc_node(NODE_BOOL_LITERAL); n->i_val = v; return n;
}
ASTNode *new_id_node(char *name) {
    ASTNode *n = alloc_node(NODE_ID); n->name = strdup(name); return n;
}

/* Ops y assignments */
ASTNode *new_binary_op_node(char *op, ASTNode *left, ASTNode *right) {
    ASTNode *n = alloc_node(NODE_BINARY_OP);
    n->name = op ? strdup(op) : NULL;
    n->left = left;
    n->right = right;
    return n;
}
ASTNode *new_unary_op_node(char *op, ASTNode *expr) {
    ASTNode *n = alloc_node(NODE_UNARY_OP);
    n->name = op ? strdup(op) : NULL;
    n->left = expr;
    return n;
}

ASTNode *new_assign_node(ASTNode *lvalue, ASTNode *expr) {
    ASTNode *n = alloc_node(NODE_ASSIGN);
    n->left = lvalue;
    n->right = expr;
    return n;
}

ASTNode *new_index_node(ASTNode *base, ASTNode *index) {
    ASTNode *n = alloc_node(NODE_INDEX);
    n->left = base; n->right = index; return n;
}
ASTNode *new_index_assign_node(ASTNode *base, ASTNode *index, ASTNode *value) {
    ASTNode *n = alloc_node(NODE_INDEX_ASSIGN);
    n->left = base; n->right = index;
    n->items = malloc(sizeof(ASTNode*)); n->items[0] = value; n->n_items = 1;
    return n;
}
ASTNode *new_member_node(ASTNode *base, char *member) {
    ASTNode *n = alloc_node(NODE_MEMBER);
    n->left = base; n->name = strdup(member); return n;
}
ASTNode *new_call_node(ASTNode *callee, ASTNode *args) {
    ASTNode *n = alloc_node(NODE_CALL);
    n->left = callee;
    if (args) {
        n->items = args->items;
        n->n_items = args->n_items;
    } else {
        n->items = NULL; n->n_items = 0;
    }
    return n;
}

/* Arg list auxiliares */
ASTNode *new_arg_list(ASTNode *first, ASTNode *rest) {
    ASTNode *list = alloc_node(NODE_CALL);
    list->items = NULL; list->n_items = 0;
    if (first) {
        list->items = malloc(sizeof(ASTNode*));
        list->items[0] = first;
        list->n_items = 1;
    }
    if (rest) {
        if (rest->n_items > 0) {
            list->items = realloc(list->items, sizeof(ASTNode*) * (list->n_items + rest->n_items));
            for (int i = 0; i < rest->n_items; ++i)
                list->items[list->n_items++] = rest->items[i];
        } else {
            list->items = realloc(list->items, sizeof(ASTNode*) * (list->n_items + 1));
            list->items[list->n_items++] = rest;
        }
    }
    return list;
}
ASTNode *append_arg(ASTNode *list, ASTNode *expr) {
    if (!list) return new_arg_list(expr, NULL);
    list->items = realloc(list->items, sizeof(ASTNode*) * (list->n_items + 1));
    list->items[list->n_items++] = expr;
    return list;
}

static void indent(int n) {
    for (int i = 0; i < n; ++i) putchar(' ');
}
static void print_node(ASTNode *n, int depth) {
    if (!n) { indent(depth); printf("<null>\n"); return; }
    indent(depth);
    switch (n->type) {
        case NODE_BLOCK:
            printf("Block (%d stmts)\n", n->n_items);
            for (int i=0;i<n->n_items;i++) print_node(n->items[i], depth+2);
            break;
        case NODE_VAR_DECL:
            printf("VarDecl: type=%d name=%s\n", n->i_val, n->name ? n->name : "(anon)");
            if (n->left) print_node(n->left, depth+2);
            break;
        case NODE_FUN_DECL:
            printf("FunDecl: %s (ret=%d)\n", n->name ? n->name : "(anon)", n->return_type);
            if (n->left) { indent(depth+2); printf("Params (%d):\n", n->left->n_items); for (int i=0;i<n->left->n_items;i++) print_node(n->left->items[i], depth+4); }
            if (n->right) print_node(n->right, depth+2);
            break;
        case NODE_PARAM:
            printf("Param: type=%d name=%s\n", n->i_val, n->name);
            break;
        case NODE_RETURN:
            printf("Return:\n"); print_node(n->left, depth+2); break;
        case NODE_IF:
            printf("If:\n"); indent(depth+2); printf("Cond:\n"); print_node(n->left, depth+4);
            indent(depth+2); printf("Then:\n"); print_node(n->right, depth+4);
            if (n->n_items) { indent(depth+2); printf("Else:\n"); print_node(n->items[0], depth+4); }
            if (n->extra) { indent(depth+2); printf("Elif chain:\n"); ASTNode *c=n->extra; while(c){ print_node(c, depth+4); c = c->next; } }
            break;
        case NODE_WHILE:
            printf("While:\n"); indent(depth+2); printf("Cond:\n"); print_node(n->left, depth+4); indent(depth+2); printf("Body:\n"); print_node(n->right, depth+4); break;
        case NODE_FOR:
            printf("For:\n"); indent(depth+2); printf("Init:\n"); print_node(n->items[0], depth+4); indent(depth+2); printf("Cond:\n"); print_node(n->items[1], depth+4); indent(depth+2); printf("Post:\n"); print_node(n->items[2], depth+4); indent(depth+2); printf("Body:\n"); print_node(n->right, depth+4); break;
        case NODE_INT_LITERAL: printf("Int: %d\n", n->i_val); break;
        case NODE_FLOAT_LITERAL: printf("Float: %f\n", n->f_val); break;
        case NODE_STRING_LITERAL: printf("String: %s\n", n->s_val ? n->s_val : "(null)"); break;
        case NODE_BOOL_LITERAL: printf("Bool: %d\n", n->i_val); break;
        case NODE_ID: printf("Id: %s\n", n->name); break;
        case NODE_BINARY_OP: printf("BinaryOp: %s\n", n->name); print_node(n->left, depth+2); print_node(n->right, depth+2); break;
        case NODE_UNARY_OP: printf("UnaryOp: %s\n", n->name); print_node(n->left, depth+2); break;
        case NODE_ASSIGN: printf("Assign:\n"); print_node(n->left, depth+2); print_node(n->right, depth+2); break;
        case NODE_INDEX: printf("Index:\n"); print_node(n->left, depth+2); print_node(n->right, depth+2); break;
        case NODE_INDEX_ASSIGN: printf("IndexAssign:\n"); print_node(n->left, depth+2); print_node(n->right, depth+2); print_node(n->items[0], depth+2); break;
        case NODE_MEMBER: printf("Member: .%s\n", n->name); print_node(n->left, depth+2); break;
        case NODE_CALL:
            printf("Call:\n");
            indent(depth+2); printf("Callee:\n"); print_node(n->left, depth+4);
            indent(depth+2); printf("Args (%d):\n", n->n_items);
            for (int i=0;i<n->n_items;i++) print_node(n->items[i], depth+4);
            break;
        case NODE_ARRAY_DECL: printf("ArrayDecl: type=%d name=%s size=%d\n", n->data_type, n->name?n->name:"(anon)", n->int_value); if (n->left) print_node(n->left, depth+2); break;
        case NODE_ARRAY_LITERAL: printf("ArrayLiteral:\n"); if (n->left) print_node(n->left, depth+2); break;
        case NODE_ELIF: printf("Elif:\n"); indent(depth+2); printf("Cond:\n"); print_node(n->left, depth+4); indent(depth+2); printf("Then:\n"); print_node(n->right, depth+4); if (n->next) { indent(depth+2); printf("Next Elif:\n"); print_node(n->next, depth+4); } break;
        case NODE_PIXEL: printf("Pixel:\n"); print_node(n->left, depth+2); print_node(n->right, depth+2); if (n->extra) print_node(n->extra, depth+2); break;
        case NODE_KEY: printf("Key: dest=%s\n", n->name?n->name:"(none)"); if (n->left) print_node(n->left, depth+2); break;
        case NODE_INPUT: printf("Input: var=%s\n", n->name?n->name:"(none)"); break;
        case NODE_PRINT: printf("Print:\n"); print_node(n->left, depth+2); break;
        default: printf("Unknown node type %d\n", n->type); break;
    }
}

void print_ast(ASTNode *node) {
    print_node(node, 0);
}

void free_ast(ASTNode *n) {
    if (!n) return;
    if (n->name) free(n->name);
    if (n->s_val) free(n->s_val);
    if (n->left) free_ast(n->left);
    if (n->right) free_ast(n->right);
    if (n->next) free_ast(n->next);
    if (n->extra) free_ast(n->extra);
    if (n->else_branch) free_ast(n->else_branch);
    if (n->items) {
        for (int i=0;i<n->n_items;i++) free_ast(n->items[i]);
        free(n->items);
    }
    free(n);
}