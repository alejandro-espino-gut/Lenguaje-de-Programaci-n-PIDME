#include "codegen.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static FILE *output;
static int label_counter = 0;
static int temp_counter = 0;

/* Generar etiqueta única */
static char* new_label(void) {
    char *label = malloc(32);
    if (!label) return NULL;
    snprintf(label, 32, "L%d", label_counter++);
    return label;
}

/* Generar temporal único */
static char* new_temp(void) {
    char *temp = malloc(32);
    if (!temp) return NULL;
    snprintf(temp, 32, "T%d", temp_counter++);
    return temp;
}

/* Forward declarations */
static void codegen_stmt(ASTNode *node);
static char* codegen_expr(ASTNode *node);

/* Declaración de variable */
static void codegen_var_decl(ASTNode *node) {
    if (!node || !node->name) return;
    fprintf(output, "VAR %s\n", node->name);
    if (node->left) {
        char *tmp = codegen_expr(node->left);
        fprintf(output, "ASSIGN %s %s\n", tmp, node->name);
        free(tmp);
    }
}

/* Array decl (simplificado) */
static void codegen_array_decl(ASTNode *node) {
    if (!node || !node->name) return;
    fprintf(output, "// Array: %s[%d]\n", node->name, node->int_value);
    fprintf(output, "VAR %s\n", node->name);
    if (node->left) {
        ASTNode *elem = node->left;
        int index = 0;
        while (elem) {
            char *val = codegen_expr(elem->left);
            fprintf(output, "// %s[%d] = %s\n", node->name, index, val);
            free(val);
            elem = elem->right;
            index++;
        }
    }
}

/* Mapear operadores a instrucciones directas (no incluir LE/GE aquí) */
static const char* map_binop_to_instr(const char *op) {
    if (!op) return NULL;
    if (strcmp(op, "+") == 0) return "ADD";
    if (strcmp(op, "-") == 0) return "SUB";
    if (strcmp(op, "*") == 0) return "MUL";
    if (strcmp(op, "/") == 0) return "DIV";
    if (strcmp(op, "%") == 0) return "MOD";
    if (strcmp(op, "<") == 0) return "LT";
    if (strcmp(op, ">") == 0) return "GT";
    if (strcmp(op, "==") == 0) return "EQ";
    if (strcmp(op, "!=") == 0) return "NEQ";
    if (strcmp(op, "&&") == 0) return "AND";
    if (strcmp(op, "||") == 0) return "OR";
    return NULL;
}

/* Generar operación binaria.
   NOTA: <= y >= se implementan mediante GT/LT + EQ 0 (no se emite LE/GE ni OR).
*/
static char* codegen_binary_op(ASTNode *node) {
    if (!node) return strdup("0");
    char *left = codegen_expr(node->left);
    char *right = codegen_expr(node->right);

    /* Manejo especial para <= y >= -> usar GT/LT + EQ 0 */
    if (node->name && strcmp(node->name, "<=") == 0) {
        /* a <= b  <=> NOT (a > b)  => tmp = GT a b ; res = EQ tmp 0 */
        char *tmp = new_temp();
        fprintf(output, "VAR %s\n", tmp);
        fprintf(output, "GT %s %s %s\n", left, right, tmp);

        char *res = new_temp();
        fprintf(output, "VAR %s\n", res);
        fprintf(output, "EQ %s 0 %s\n", tmp, res);

        free(left); free(right);
        free(tmp);
        return res;
    }
    if (node->name && strcmp(node->name, ">=") == 0) {
        /* a >= b <=> NOT (a < b) => tmp = LT a b ; res = EQ tmp 0 */
        char *tmp = new_temp();
        fprintf(output, "VAR %s\n", tmp);
        fprintf(output, "LT %s %s %s\n", left, right, tmp);

        char *res = new_temp();
        fprintf(output, "VAR %s\n", res);
        fprintf(output, "EQ %s 0 %s\n", tmp, res);

        free(left); free(right);
        free(tmp);
        return res;
    }

    /* Caso general: operadores que se mapean directamente */
    const char *instr = map_binop_to_instr(node->name ? node->name : "");
    if (instr) {
        char *res = new_temp();
        fprintf(output, "VAR %s\n", res);
        fprintf(output, "%s %s %s %s\n", instr, left, right, res);
        free(left); free(right);
        return res;
    }

    /* Fallback: copiar izquierda */
    char *res = new_temp();
    fprintf(output, "VAR %s\n", res);
    fprintf(output, "ASSIGN %s %s\n", left, res);
    free(left); free(right);
    return res;
}

/* Unario: -x -> SUB 0 x dest ; !x -> EQ x 0 dest */
static char* codegen_unary_op(ASTNode *node) {
    if (!node) return strdup("0");
    char *operand = codegen_expr(node->left);
    char *res = new_temp();
    const char *op = node->name ? node->name : "";

    fprintf(output, "VAR %s\n", res);
    if (strcmp(op, "-") == 0) {
        fprintf(output, "SUB 0 %s %s\n", operand, res);
    } else if (strcmp(op, "!") == 0) {
        fprintf(output, "EQ %s 0 %s\n", operand, res);
    } else {
        fprintf(output, "ASSIGN %s %s\n", operand, res);
    }
    free(operand);
    return res;
}

/* Asignación */
static char* codegen_assign(ASTNode *node) {
    if (!node) return strdup("0");
    char *lhs = codegen_expr(node->left);
    char *rhs = codegen_expr(node->right);
    fprintf(output, "ASSIGN %s %s\n", rhs, lhs);
    free(rhs);
    return lhs;
}

/* CALL */
static char* codegen_call(ASTNode *node) {
    if (!node) return strdup("0");
    char *callee_repr = NULL;
    char *tmp_callee = NULL;
    if (node->left) {
        if (node->left->type == NODE_ID) callee_repr = strdup(node->left->name);
        else tmp_callee = codegen_expr(node->left);
    }
    int nargs = node->n_items;
    char **args = NULL;
    if (nargs > 0) {
        args = malloc(sizeof(char*) * nargs);
        for (int i = 0; i < nargs; ++i) args[i] = codegen_expr(node->items[i]);
    }
    char *ret = new_temp();
    fprintf(output, "VAR %s\n", ret);
    fprintf(output, "CALL ");
    if (callee_repr) fprintf(output, "%s", callee_repr);
    else if (tmp_callee) fprintf(output, "%s", tmp_callee);
    else fprintf(output, "<anon>");
    for (int i = 0; i < nargs; ++i) fprintf(output, " %s", args[i]);
    fprintf(output, " %s\n", ret);
    if (callee_repr) free(callee_repr);
    if (tmp_callee) free(tmp_callee);
    for (int i = 0; i < nargs; ++i) free(args[i]);
    free(args);
    return ret;
}

/* Evaluar expresión */
static char* codegen_expr(ASTNode *node) {
    if (!node) return strdup("0");
    switch (node->type) {
        case NODE_INT_LITERAL: {
            char *tmp = malloc(32);
            snprintf(tmp, 32, "%d", node->i_val);
            return tmp;
        }
        case NODE_FLOAT_LITERAL: {
            char *tmp = malloc(64);
            snprintf(tmp, 64, "%g", node->f_val);
            return tmp;
        }
        case NODE_BOOL_LITERAL:
            return strdup(node->i_val ? "1" : "0");
        case NODE_STRING_LITERAL:
            return strdup(node->s_val ? node->s_val : "\"\"");
        case NODE_ID:
            return strdup(node->name ? node->name : "<id>");
        case NODE_BINARY_OP:
            return codegen_binary_op(node);
        case NODE_UNARY_OP:
            return codegen_unary_op(node);
        case NODE_ASSIGN:
            return codegen_assign(node);
        case NODE_MEMBER: {
            char *obj = codegen_expr(node->left);
            char *dest = new_temp();
            fprintf(output, "VAR %s\n", dest);
            fprintf(output, "MEMBER %s %s %s\n", obj, node->name ? node->name : "<m>", dest);
            free(obj);
            return dest;
        }
        case NODE_INDEX: {
            char *arr = codegen_expr(node->left);
            char *idx = codegen_expr(node->right);
            char *dest = new_temp();
            fprintf(output, "VAR %s\n", dest);
            fprintf(output, "INDEX %s %s %s\n", arr, idx, dest);
            free(arr); free(idx);
            return dest;
        }
        case NODE_CALL:
            return codegen_call(node);
        default:
            return strdup("0");
    }
}

/* IF: manejo especial para >=/<= en condición (usa LT/GT + IF), else caso general */
static void codegen_if(ASTNode *node) {
    if (!node) return;

    ASTNode *condNode = node->left;

    if (condNode && condNode->type == NODE_BINARY_OP && condNode->name) {
        const char *op = condNode->name;

        if (strcmp(op, ">=") == 0) {
            /* a >= b  <=> NOT (a < b) */
            char *a = codegen_expr(condNode->left);
            char *b = codegen_expr(condNode->right);
            char *tmp = new_temp();
            fprintf(output, "VAR %s\n", tmp);
            fprintf(output, "LT %s %s %s\n", a, b, tmp);

            char *label_else = new_label();
            char *label_end  = new_label();

            fprintf(output, "IF %s GOTO %s\n", tmp, label_else);
            codegen_stmt(node->right);
            fprintf(output, "GOTO %s\n", label_end);
            fprintf(output, "LABEL %s\n", label_else);
            if (node->else_branch) codegen_stmt(node->else_branch);
            else if (node->n_items > 0) codegen_stmt(node->items[0]);
            fprintf(output, "LABEL %s\n", label_end);

            free(a); free(b); free(tmp); free(label_else); free(label_end);
            return;
        }

        if (strcmp(op, "<=") == 0) {
            /* a <= b  <=> NOT (a > b) */
            char *a = codegen_expr(condNode->left);
            char *b = codegen_expr(condNode->right);
            char *tmp = new_temp();
            fprintf(output, "VAR %s\n", tmp);
            fprintf(output, "GT %s %s %s\n", a, b, tmp);

            char *label_else = new_label();
            char *label_end  = new_label();

            fprintf(output, "IF %s GOTO %s\n", tmp, label_else);
            codegen_stmt(node->right);
            fprintf(output, "GOTO %s\n", label_end);
            fprintf(output, "LABEL %s\n", label_else);
            if (node->else_branch) codegen_stmt(node->else_branch);
            else if (node->n_items > 0) codegen_stmt(node->items[0]);
            fprintf(output, "LABEL %s\n", label_end);

            free(a); free(b); free(tmp); free(label_else); free(label_end);
            return;
        }
    }

    /* Caso general */
    char *cond = codegen_expr(node->left);
    char *label_true = new_label();
    char *label_end  = new_label();

    fprintf(output, "IF %s GOTO %s\n", cond, label_true);
    if (node->else_branch) codegen_stmt(node->else_branch);
    else if (node->n_items > 0) codegen_stmt(node->items[0]);
    fprintf(output, "GOTO %s\n", label_end);
    fprintf(output, "LABEL %s\n", label_true);
    codegen_stmt(node->right);
    fprintf(output, "LABEL %s\n", label_end);

    free(cond); free(label_true); free(label_end);
}

/* WHILE (pre-test) */
static void codegen_while(ASTNode *node) {
    if (!node) return;
    char *label_start = new_label();
    char *label_body  = new_label();
    char *label_end   = new_label();

    fprintf(output, "LABEL %s\n", label_start);
    char *cond = codegen_expr(node->left);
    fprintf(output, "IF %s GOTO %s\n", cond, label_body);
    fprintf(output, "GOTO %s\n", label_end);
    fprintf(output, "LABEL %s\n", label_body);
    codegen_stmt(node->right);
    fprintf(output, "GOTO %s\n", label_start);
    fprintf(output, "LABEL %s\n", label_end);

    free(cond); free(label_start); free(label_body); free(label_end);
}

/* FOR (items[0]=init, items[1]=cond, items[2]=post) */
static void codegen_for(ASTNode *node) {
    if (!node) return;
    char *label_start = new_label();
    char *label_end = new_label();

    if (node->n_items >= 1 && node->items[0]) codegen_stmt(node->items[0]);
    fprintf(output, "LABEL %s\n", label_start);
    if (node->n_items >= 2 && node->items[1]) {
        char *cond = codegen_expr(node->items[1]);
        fprintf(output, "IF %s GOTO %s\n", cond, label_end);
        free(cond);
    }
    codegen_stmt(node->right);
    if (node->n_items >= 3 && node->items[2]) codegen_expr(node->items[2]);
    fprintf(output, "GOTO %s\n", label_start);
    fprintf(output, "LABEL %s\n", label_end);

    free(label_start); free(label_end);
}

/* PIXEL / KEY / INPUT / PRINT */
static void codegen_pixel(ASTNode *node) {
    if (!node) return;
    char *x = codegen_expr(node->left);
    char *y = codegen_expr(node->right);
    char *col = node->extra ? codegen_expr(node->extra) : strdup("0");
    fprintf(output, "PIXEL %s %s %s\n", x, y, col);
    free(x); free(y); free(col);
}
static void codegen_key(ASTNode *node) {
    if (!node) return;
    char *k = codegen_expr(node->left);
    fprintf(output, "KEY %s %s\n", k, node->name ? node->name : "<dest>");
    free(k);
}
static void codegen_input(ASTNode *node) {
    if (!node) return;
    fprintf(output, "INPUT %s\n", node->name ? node->name : "<var>");
}
static void codegen_print(ASTNode *node) {
    if (!node) return;
    char *expr = codegen_expr(node->left);
    fprintf(output, "PRINT %s\n", expr);
    free(expr);
}

/* codegen_stmt */
static void codegen_stmt(ASTNode *node) {
    if (!node) return;
    switch (node->type) {
        case NODE_VAR_DECL: codegen_var_decl(node); break;
        case NODE_ARRAY_DECL: codegen_array_decl(node); break;
        case NODE_IF: codegen_if(node); break;
        case NODE_WHILE: codegen_while(node); break;
        case NODE_FOR: codegen_for(node); break;
        case NODE_PIXEL: codegen_pixel(node); break;
        case NODE_KEY: codegen_key(node); break;
        case NODE_INPUT: codegen_input(node); break;
        case NODE_PRINT: codegen_print(node); break;
        case NODE_BLOCK:
            for (int i = 0; i < node->n_items; ++i) codegen_stmt(node->items[i]);
            break;
        case NODE_RETURN:
            if (node->left) {
                char *r = codegen_expr(node->left);
                fprintf(output, "RETURN %s\n", r);
                free(r);
            } else fprintf(output, "RETURN\n");
            break;
        default:
            if (node->type == NODE_BINARY_OP || node->type == NODE_UNARY_OP ||
                node->type == NODE_ASSIGN || node->type == NODE_CALL ||
                node->type == NODE_MEMBER || node->type == NODE_INDEX ||
                node->type == NODE_ID || node->type == NODE_INT_LITERAL ||
                node->type == NODE_FLOAT_LITERAL || node->type == NODE_STRING_LITERAL) {
                char *tmp = codegen_expr(node);
                free(tmp);
            }
            break;
    }
}

/* Entrada */
int codegen_generate(ASTNode *root, FILE *out) {
    if (!root || !out) return -1;
    output = out;
    label_counter = 0;
    temp_counter = 0;
    fprintf(output, "// Generated intermediate code\n\n");
    codegen_stmt(root);
    return 0;
}

/* Semántica básica (stub) */
int sem_check(ASTNode *root) {
    (void)root;
    return 0;
}