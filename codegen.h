#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "ast.h"

/* Genera código intermedio a partir del AST */
int codegen_generate(ASTNode *root, FILE *out);

int sem_check(ASTNode *root);

#endif