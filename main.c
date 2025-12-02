#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "codegen.h"

extern int yyparse(void);
extern FILE *yyin;
extern ASTNode *ast_root;

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input.ck> [-o output.ci]\n", argv[0]);
        return 1;
    }

    const char *infile = argv[1];
    const char *outfile = "out.ci";

    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            outfile = argv[i + 1];
            i++;
        }
    }

    FILE *in = fopen(infile, "r");
    if (!in) {
        perror("open input");
        return 2;
    }
    yyin = in;

    /* Parsear */
    if (yyparse() != 0) {
        fprintf(stderr, "Parsing failed\n");
        fclose(in);
        return 3;
    }
    fclose(in);

    if (!ast_root) {
        fprintf(stderr, "No AST produced\n");
        return 4;
    }

    /* Imprimir AST */
    fprintf(stderr, "Parsed AST:\n");
    print_ast(ast_root);

    /* Análisis semántico */
    int serr = sem_check(ast_root);
    if (serr) {
        fprintf(stderr, "Semantic checks failed (%d errors)\n", serr);
        return 5;
    }

    /* Generar código intermedio */
    FILE *out = fopen(outfile, "w");
    if (!out) {
        perror("open output");
        return 6;
    }

    if (codegen_generate(ast_root, out) != 0) {
        fprintf(stderr, "Codegen failed\n");
        fclose(out);
        return 7;
    }
    fclose(out);

    fprintf(stderr, "Successfully generated: %s\n", outfile);
    return 0;
}