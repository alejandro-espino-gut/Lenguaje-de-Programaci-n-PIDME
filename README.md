# Proyecto final: Compilador para lenguaje de programación

* Espino Gutiérrez Alejandro

## Descripción

En éste proyecto se implementó un compilador con sus o etapas (análisis léxico, análisis sintáctico, análisis semántico y generación de código intermedio) para un lenguaje nuevo llamado `pidme`.

Éste lenguaje de programación es imperativo, y su sintaxis está basada en la de C, con algunos elementos de otros lenguajes y otros elementos completamente nuevos. 

Para generar el lexer y el parser se usaron flex y bison respectivamente.

**NOTA:** En este repositorio se incluyen un archivo `mandelbrot.pidme`, que es un ejemplo de código en pidme para dibujar el fractal de Mandelbrot y `pascal.pidme`, el cual es el programa requerido para la entrega del proyecto, el cual dibuja el fractal de pascal.

## Estructura del proyecto
El proyecto del compilador consiste en los siguientes archivos:

* `lexer.l` es el archivo para flex, que define las expresiones regulares y los tokens necesarios.

* `parser.y` archivo para bison, que define la gramática del lenguaje

* `ast.h` define las funciones y enums que se usarán en `ast.c`

* `ast.c` es el código que sirve para crear el árbol de sintaxis abstracta del programa

* `codegen.h` define funciones usadas en `codegen.c`

* `codegen.c` es el programa que genera el código intermedio usado en el simulador 

* `main.c` programa que ayuda a usar todos los archivos anteriores para el usuario

## Sintaxis general

Declaración y asignación de variables:
```
var int contador;
contador = 5;
```

Arreglos:
```
var int numeros[10];
numeros[0] = 100;
```

if, elif, else:
```
if (contador > 5) {
    print "Si es";
}
elif (contador == 3) {
    print "contador es 3";
}
else {
    print "no es ninguna";
}
```

Ciclos:
```
var int i = 0;
while (i < 10) {
    print i;
    i = i + 1;
}
```

```
for (int i = 0; i < 10; i = i + 1) {
    print i;
}
```

Funciones:
```
def int suma(int a, int b){
    return a+b;
}
var int resultado = suma(10,20);
```

Imprimir:
```
print "hola";
```

Input:
```
var int valor;
input valor;
```

Gráficos:
```
pixel 10, 20, 1; //pinta en (10, 20) con color 1
```

```
var int tecla;
key 65, tecla; // verifica la tecla 65 y la guarda en la variable
```

Los operadores son:

```
() 

!, - 

*, /, %

+, -

<, >, <=, >=

==, !=

&&

||
```

## Compilación y ejecución

Para la compilación y ejecución del proyecto se hace lo siguiente:

Compilación:
```
bison -d parser.y
flex lexer.l 
gcc -o compiler parser.tab.c lex.yy.c ast.c codegen.c main.c
```

Ejecución (Sea "programa" el nombre del archivo a compilar):
```
./compiler programa.pidme -o programa.mcli
```