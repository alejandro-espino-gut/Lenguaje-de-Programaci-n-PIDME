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

/* 
   SEMÁNTICA
   Implementa comprobaciones básicas:
    * variables declaradas antes de uso
    * no redeclaraciones en el mismo scope
    * tipos básicos compatibles en asignaciones y operaciones
    * arrays indexados solo si son arrays
    * pixel/key args tipos enteros
   Regresa número de errores (0 si no hay)
*/

/* Símbolo simple */
typedef struct Symbol {
    char *name;
    int type;       
    int is_array;   
    int array_size; 
    struct Symbol *next;
} Symbol;

/* Scope como lista ligada de símbolos y puntero a parent */
typedef struct Scope {
    Symbol *symbols;
    struct Scope *parent;
} Scope;

/* contador de errores y scope actual */
static int sem_errors = 0;
static Scope *current_scope = NULL;

/* Crear scope */
static Scope* scope_push(void) {
    Scope *s = malloc(sizeof(Scope));
    s->symbols = NULL;
    s->parent = current_scope;
    current_scope = s;
    return s;
}
static void scope_pop(void) {
    if (!current_scope) return;
    Scope *p = current_scope->parent;
    Symbol *sym = current_scope->symbols;
    while (sym) {
        Symbol *n = sym->next;
        if (sym->name) free(sym->name);
        free(sym);
        sym = n;
    }
    free(current_scope);
    current_scope = p;
}

/* Buscar scopes  de Symbol actual y padre */
static Symbol* sym_lookup(const char *name) {
    Scope *s = current_scope;
    while (s) {
        Symbol *sym = s->symbols;
        while (sym) {
            if (strcmp(sym->name, name) == 0) return sym;
            sym = sym->next;
        }
        s = s->parent;
    }
    return NULL;
}

/* Añadir Symbol a scope actual */
static int sym_add(const char *name, int type, int is_array, int array_size) {
    if (!current_scope) scope_push();
    Symbol *sym = current_scope->symbols;
    while (sym) {
        if (strcmp(sym->name, name) == 0) {
            return -1; /* duplicado en mismo scope */
        }
        sym = sym->next;
    }
    Symbol *n = malloc(sizeof(Symbol));
    n->name = strdup(name);
    n->type = type;
    n->is_array = is_array;
    n->array_size = array_size;
    n->next = current_scope->symbols;
    current_scope->symbols = n;
    return 0;
}

/* auxiliares para tipos */
#define TYPE_INT      0
#define TYPE_FLOAT    1
#define TYPE_BOOL     2
#define TYPE_STRING   3
#define TYPE_VOID     4
#define TYPE_UNKNOWN  5

/* Inferir tipo de expresión*/
static int infer_expr_type(ASTNode *node) {
    if (!node) return TYPE_UNKNOWN;
    switch (node->type) {
        case NODE_INT_LITERAL: return TYPE_INT;
        case NODE_FLOAT_LITERAL: return TYPE_FLOAT;
        case NODE_BOOL_LITERAL: return TYPE_BOOL;
        case NODE_STRING_LITERAL: return TYPE_STRING;
        case NODE_ID: {
            Symbol *s = sym_lookup(node->name);
            if (!s) {
                fprintf(stderr, "Error semántico: uso de variable sin declarar '%s'\n", node->name);
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            return s->type;
        }
        case NODE_BINARY_OP: {
            const char *op = node->name ? node->name : "";
            int lt = infer_expr_type(node->left);
            int rt = infer_expr_type(node->right);
            /* aritmetica */
            if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 ||
                strcmp(op, "*") == 0 || strcmp(op, "/") == 0 || strcmp(op, "%") == 0) {
                if (lt == TYPE_FLOAT || rt == TYPE_FLOAT) return TYPE_FLOAT;
                if (lt == TYPE_INT && rt == TYPE_INT) return TYPE_INT;
                /* permitir mezclar int con float */
                if ((lt == TYPE_INT && rt == TYPE_FLOAT) || (lt == TYPE_FLOAT && rt == TYPE_INT)) return TYPE_FLOAT;
                fprintf(stderr, "Error semántico: tipos inválidos de operando '%s'\n", op);
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            /* relacional */
            if (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 ||
                strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
                /* comparaciones */
                if ((lt == TYPE_INT || lt == TYPE_FLOAT) && (rt == TYPE_INT || rt == TYPE_FLOAT)) return TYPE_BOOL;
                fprintf(stderr, "Error semántico: operador relacional '%s' requiere operandos numéricos\n", op);
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            /* Eq */
            if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
                if (lt == TYPE_UNKNOWN || rt == TYPE_UNKNOWN) return TYPE_UNKNOWN;
                if (lt == rt) return TYPE_BOOL;
                if ((lt == TYPE_INT && rt == TYPE_FLOAT) || (lt == TYPE_FLOAT && rt == TYPE_INT)) return TYPE_BOOL;
                fprintf(stderr, "Error semántico: igualdad entre tipos incompatibles\n");
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            /* Lógica */
            if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
                if (lt == TYPE_BOOL && rt == TYPE_BOOL) return TYPE_BOOL;
                fprintf(stderr, "Error semántico: operador lógico '%s' requiere operandos booleanos\n", op);
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            return TYPE_UNKNOWN;
        }
        case NODE_UNARY_OP: {
            const char *op = node->name ? node->name : "";
            int t = infer_expr_type(node->left);
            if (strcmp(op, "-") == 0) {
                if (t == TYPE_INT || t == TYPE_FLOAT) return t;
                fprintf(stderr, "Error semántico: unario '-' requiere operando numérico\n");
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            if (strcmp(op, "!") == 0) {
                if (t == TYPE_BOOL) return TYPE_BOOL;
                fprintf(stderr, "Error semántico: unario '!' requiere operando booleano\n");
                sem_errors++;
                return TYPE_UNKNOWN;
            }
            return TYPE_UNKNOWN;
        }
        case NODE_ASSIGN: {
            if (node->left->type == NODE_ID) {
                Symbol *s = sym_lookup(node->left->name);
                if (!s) {
                    fprintf(stderr, "Error semántico: asignación a variable sin declarar '%s'\n", node->left->name);
                    sem_errors++;
                    return TYPE_UNKNOWN;
                }
                int rt = infer_expr_type(node->right);
                if (s->type == TYPE_FLOAT && rt == TYPE_INT) return TYPE_FLOAT;
                if (s->type == rt) return s->type;
                fprintf(stderr, "Error semántico: no se puede asignar tipo %d a variable '%s' de tipo %d\n", rt, node->left->name, s->type);
                sem_errors++;
                return TYPE_UNKNOWN;
            } else if (node->left->type == NODE_INDEX) {
                /* base debe ser array */
                ASTNode *base = node->left->left;
                if (base->type != NODE_ID) {
                    fprintf(stderr, "Error semántico: base debe ser array\n");
                    sem_errors++;
                    return TYPE_UNKNOWN;
                }
                Symbol *s = sym_lookup(base->name);
                if (!s) {
                    fprintf(stderr, "Error semántico: indexación de variable sin declarar '%s'\n", base->name);
                    sem_errors++;
                    return TYPE_UNKNOWN;
                }
                if (!s->is_array) {
                    fprintf(stderr, "Error semántico: variable '%s' no es un array\n", base->name);
                    sem_errors++;
                    return TYPE_UNKNOWN;
                }
                int idx_type = infer_expr_type(node->left->right);
                if (idx_type != TYPE_INT) {
                    fprintf(stderr, "Error semántico: índice de array debe ser un int\n");
                    sem_errors++;
                }
                int rt = infer_expr_type(node->right);
                if (s->type == TYPE_FLOAT && rt == TYPE_INT) return TYPE_FLOAT;
                if (s->type == rt) return s->type;
                fprintf(stderr, "Error semántico: no se puede asignar tipo %d a array '%s' elemento de tipo %d\n", rt, base->name, s->type);
                sem_errors++;
                return TYPE_UNKNOWN;
            } else {
                fprintf(stderr, "Error semántico: no asignable\n");
                sem_errors++;
                return TYPE_UNKNOWN;
            }
        }
        case NODE_MEMBER:
            return TYPE_UNKNOWN;
        case NODE_INDEX: {
            /* base debe ser array */
            if (node->left->type == NODE_ID) {
                Symbol *s = sym_lookup(node->left->name);
                if (!s) {
                    fprintf(stderr, "Error semántico: indexación de variable sin declarar '%s'\n", node->left->name);
                    sem_errors++;
                    return TYPE_UNKNOWN;
                }
                if (!s->is_array) {
                    fprintf(stderr, "Error semántico: variable '%s' no es array\n", node->left->name);
                    sem_errors++;
                    return TYPE_UNKNOWN;
                }
                int idx_type = infer_expr_type(node->right);
                if (idx_type != TYPE_INT) {
                    fprintf(stderr, "Error semántico: índice de array debe ser int\n");
                    sem_errors++;
                }
                return s->type;
            }
            fprintf(stderr, "Error semántico\n");
            sem_errors++;
            return TYPE_UNKNOWN;
        }
        case NODE_CALL: {
            for (int i = 0; i < node->n_items; ++i) infer_expr_type(node->items[i]);
            return TYPE_UNKNOWN;
        }
        default:
            return TYPE_UNKNOWN;
    }
}

/* check semántico para stmt */
static void sem_check_stmt(ASTNode *node);

static void sem_check_block(ASTNode *node) {
    if (!node) return;
    /* crear nueva scope para block */
    scope_push();
    for (int i = 0; i < node->n_items; ++i) {
        sem_check_stmt(node->items[i]);
    }
    scope_pop();
}

static void sem_check_stmt(ASTNode *node) {
    if (!node) return;
    switch (node->type) {
        case NODE_BLOCK:
            sem_check_block(node);
            break;
        case NODE_VAR_DECL: {
            int declared_type = node->i_val;
            if (!node->name) {
                fprintf(stderr, "Error semántico: a declaración de variable le falta un nombre\n");
                sem_errors++;
                return;
            }
            if (sym_add(node->name, declared_type, 0, 0) != 0) {
                fprintf(stderr, "Error semántico: redeclaración de variable '%s'\n", node->name);
                sem_errors++;
            }
            if (node->left) {
                int it = infer_expr_type(node->left);
                /*  int->float  permitido*/
                if (!(declared_type == it || (declared_type == TYPE_FLOAT && it == TYPE_INT))) {
                    fprintf(stderr, "Error semántico: tipo (%d) incompatible con variable '%s' de tipo (%d)\n", it, node->name, declared_type);
                    sem_errors++;
                }
            }
            break;
        }
        case NODE_ARRAY_DECL: {
            if (!node->name) {
                fprintf(stderr, "Error semántico: a declaración de array le falta nombre\n");
                sem_errors++;
                return;
            }
            int elem_type = node->data_type;
            int size = node->int_value;
            if (size <= 0) {
                fprintf(stderr, "Error semántico: array '%s' tiene tamaño no positivo %d\n", node->name, size);
                sem_errors++;
            }
            if (sym_add(node->name, elem_type, 1, size) != 0) {
                fprintf(stderr, "Error semántico: redeclaración de array '%s'\n", node->name);
                sem_errors++;
            }
            break;
        }
        case NODE_IF: {
            int t = infer_expr_type(node->left);
            if (!(t == TYPE_BOOL || t == TYPE_INT)) {
                fprintf(stderr, "Error semántico: condición de if debe ser booleano o int\n");
                sem_errors++;
            }
            sem_check_stmt(node->right);
            if (node->else_branch) sem_check_stmt(node->else_branch);
            if (node->extra) {
                /* cadena de elifs se almacena en extra */
                ASTNode *c = node->extra;
                while (c) {
                    sem_check_stmt(c);
                    c = c->next;
                }
            }
            break;
        }
        case NODE_WHILE: {
            int t = infer_expr_type(node->left);
            if (!(t == TYPE_BOOL || t == TYPE_INT)) {
                fprintf(stderr, "Error semántico: condición de while debe ser booleano o int\n");
                sem_errors++;
            }
            sem_check_stmt(node->right);
            break;
        }
        case NODE_FOR: {
            if (node->n_items >= 1 && node->items[0]) sem_check_stmt(node->items[0]);
            if (node->n_items >= 2 && node->items[1]) {
                int ct = infer_expr_type(node->items[1]);
                if (!(ct == TYPE_BOOL || ct == TYPE_INT)) {
                    fprintf(stderr, "Error semántico: condición de for debe ser booleano o int\n");
                    sem_errors++;
                }
            }
            sem_check_stmt(node->right);
            break;
        }
        case NODE_RETURN:
            if (node->left) infer_expr_type(node->left);
            break;
        case NODE_PRINT:
            if (node->left) infer_expr_type(node->left);
            break;
        case NODE_INPUT:
            /* var input debe estar declarada */
            if (node->name) {
                Symbol *s = sym_lookup(node->name);
                if (!s) {
                    fprintf(stderr, "Error semántico: input target '%s' no declarado\n", node->name);
                    sem_errors++;
                }
            } else {
                fprintf(stderr, "Error semántico: a input le falta el nombre del target\n");
                sem_errors++;
            }
            break;
        case NODE_PIXEL: {
            /* en pixel x,y,color deben ser ints */
            int tx = infer_expr_type(node->left);
            int ty = infer_expr_type(node->right);
            int tc = node->extra ? infer_expr_type(node->extra) : TYPE_INT;
            if (tx != TYPE_INT) { fprintf(stderr, "Error semántico: pixel x debe ser int\n"); sem_errors++; }
            if (ty != TYPE_INT) { fprintf(stderr, "Error semántico: pixel y debe ser int\n"); sem_errors++; }
            if (tc != TYPE_INT) { fprintf(stderr, "Error semántico: pixel color debe ser int\n"); sem_errors++; }
            break;
        }
        case NODE_KEY: {
            int tc = infer_expr_type(node->left);
            if (!(tc == TYPE_INT)) {
                fprintf(stderr, "Error semántico: key code debe ser int\n"); sem_errors++;
            }
            if (!node->name) {
                fprintf(stderr, "Error semántico: falta target de key\n"); sem_errors++;
            } else {
                Symbol *s = sym_lookup(node->name);
                if (!s) {
                    /* si no declarado, crear como int */
                    sym_add(node->name, TYPE_INT, 0, 0);
                } else {
                    if (s->type != TYPE_INT) {
                        fprintf(stderr, "Error semántico: target de key '%s' debe ser int\n", node->name);
                        sem_errors++;
                    }
                }
            }
            break;
        }
        case NODE_ASSIGN:
            infer_expr_type(node); 
            break;
        case NODE_BINARY_OP:
        case NODE_UNARY_OP:
        case NODE_CALL:
            infer_expr_type(node);
            break;
        default:
            if (node->left) sem_check_stmt(node->left);
            if (node->right) sem_check_stmt(node->right);
            break;
    }
}

/* Punto de entrada para chequeo semántico */
int sem_check(ASTNode *root) {
    sem_errors = 0;
    /* iniciar scope global */
    current_scope = NULL;
    scope_push();

    /* recorrer ast */
    if (!root) {
        scope_pop();
        return 0;
    }

    /* si root es block, procesas sus statements; si no como un stmt */
    if (root->type == NODE_BLOCK) {
        for (int i = 0; i < root->n_items; ++i) {
            sem_check_stmt(root->items[i]);
        }
    } else {
        sem_check_stmt(root);
    }

    scope_pop();
    return sem_errors;
}