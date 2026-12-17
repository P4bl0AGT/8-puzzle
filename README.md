# 8-puzzle

Solucionador de consola en C para un tablero de 3 × 3. Lee una permutación de los números del 0 al 8 y muestra los movimientos del espacio vacío hasta alcanzar la meta. El `0` representa la casilla vacía.

## Compilar y ejecutar

Con GCC o Clang y GNU Make, desde la raíz del repositorio.

```bash
make
./main
```

En Windows con MinGW, ejecuta `mingw32-make` y luego `.\main.exe` en PowerShell. El tablero predeterminado se lee de `puzzle.txt`. También puedes ejecutar `./main otro-tablero.txt` o `.\main.exe otro-tablero.txt` en Windows.

El archivo debe contener exactamente nueve números distintos entre 0 y 8, separados por espacios o saltos de línea. Por ejemplo, este tablero se resuelve en 12 movimientos.

```text
0 2 8
1 3 4
6 5 7
```

## Algoritmos

| Opción | Búsqueda | Cómo funciona |
| --- | --- | --- |
| 1 | Profundidad (DFS) | Aumenta el límite de profundidad hasta encontrar la solución. En cada iteración, vuelve a expandir un tablero solo si llega con más profundidad disponible. |
| 2 | Anchura (BFS) | Explora cada tablero alcanzable una vez. Conserva los estados padres para reconstruir el camino de longitud mínima. |
| 3 | Salir | Cierra el programa. |

Los movimientos indican hacia dónde se mueve el `0`. La meta es `0 1 2 / 3 4 5 / 6 7 8`. Antes de empezar, el programa usa la paridad de inversiones para detectar tableros sin solución.

Probado con GCC 13.2.0, incluidos tableros resueltos, casos de 31 movimientos y entradas inválidas.
