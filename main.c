#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    SIDE = 3,
    TILES = SIDE * SIDE,
    PERMUTATIONS = 362880,
    REACHABLE_BOARDS = PERMUTATIONS / 2,
    MAX_SOLUTION = 31
};

typedef enum { UP, DOWN, LEFT, RIGHT, MOVE_COUNT } Move;
typedef enum { FOUND, NOT_FOUND, OUT_OF_MEMORY } SearchResult;

typedef struct {
    uint8_t tiles[TILES];
    uint8_t blank;
} Board;

typedef struct {
    Move moves[MAX_SOLUTION];
    int length;
} Solution;

typedef struct {
    Board board;
    int parent;
    Move move;
} Node;

static const uint8_t goal[TILES] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
static const int row_steps[MOVE_COUNT] = {-1, 1, 0, 0};
static const int col_steps[MOVE_COUNT] = {0, 0, -1, 1};
static const char *const move_names[MOVE_COUNT] = {
    "ARRIBA", "ABAJO", "IZQUIERDA", "DERECHA"
};

static bool load_board(const char *path, Board *board)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "No se pudo abrir %s.\n", path);
        return false;
    }

    bool used[TILES] = {false};
    char token[64];
    for (int i = 0; i < TILES; ++i) {
        if (fscanf(file, "%63s", token) != 1) {
            break;
        }
        char *end;
        long value = strtol(token, &end, 10);
        if (end == token || *end != '\0' || value < 0 || value >= TILES || used[value]) {
            break;
        }
        used[value] = true;
        board->tiles[i] = (uint8_t)value;
        if (value == 0) {
            board->blank = (uint8_t)i;
        }
        if (i == TILES - 1 && fscanf(file, "%63s", token) == EOF && !ferror(file)) {
            fclose(file);
            return true;
        }
    }

    fclose(file);
    fprintf(stderr, "Tablero inválido: se necesitan los números del 0 al 8, sin repetir.\n");
    return false;
}

static bool is_solvable(const Board *board)
{
    int inversions = 0;
    for (int i = 0; i < TILES; ++i) {
        if (board->tiles[i] == 0) {
            continue;
        }
        for (int j = i + 1; j < TILES; ++j) {
            if (board->tiles[j] != 0 && board->tiles[i] > board->tiles[j]) {
                ++inversions;
            }
        }
    }
    return inversions % 2 == 0;
}

// El rango de Lehmer asigna una posición distinta a cada permutación.
static unsigned board_rank(const Board *board)
{
    unsigned rank = 0;
    for (int i = 0; i < TILES; ++i) {
        unsigned smaller = 0;
        for (int j = i + 1; j < TILES; ++j) {
            if (board->tiles[j] < board->tiles[i]) {
                ++smaller;
            }
        }
        rank = rank * (unsigned)(TILES - i) + smaller;
    }
    return rank;
}

static bool moved_board(const Board *board, Move move, Board *next)
{
    int row = board->blank / SIDE + row_steps[move];
    int col = board->blank % SIDE + col_steps[move];
    if (row < 0 || row >= SIDE || col < 0 || col >= SIDE) {
        return false;
    }
    *next = *board;
    next->blank = (uint8_t)(row * SIDE + col);
    next->tiles[board->blank] = board->tiles[next->blank];
    next->tiles[next->blank] = 0;
    return true;
}

static bool is_goal(const Board *board)
{
    return memcmp(board->tiles, goal, sizeof goal) == 0;
}

static SearchResult bfs(const Board *start, Solution *solution)
{
    Node *queue = malloc(REACHABLE_BOARDS * sizeof *queue);
    bool *seen = calloc(PERMUTATIONS, sizeof *seen);
    if (queue == NULL || seen == NULL) {
        free(queue);
        free(seen);
        return OUT_OF_MEMORY;
    }

    queue[0] = (Node){ .board = *start, .parent = -1 };
    seen[board_rank(start)] = true;
    int tail = 1;
    SearchResult result = NOT_FOUND;
    for (int head = 0; head < tail; ++head) {
        const Node *node = &queue[head];
        if (is_goal(&node->board)) {
            solution->length = 0;
            for (int index = head; queue[index].parent >= 0; index = queue[index].parent) {
                solution->moves[solution->length++] = queue[index].move;
            }
            for (int i = 0, j = solution->length - 1; i < j; ++i, --j) {
                Move first = solution->moves[i];
                solution->moves[i] = solution->moves[j];
                solution->moves[j] = first;
            }
            result = FOUND;
            break;
        }

        for (Move move = UP; move < MOVE_COUNT; ++move) {
            Board next;
            if (!moved_board(&node->board, move, &next)) {
                continue;
            }
            unsigned rank = board_rank(&next);
            if (!seen[rank]) {
                seen[rank] = true;
                queue[tail++] = (Node){ .board = next, .parent = head, .move = move };
            }
        }
    }

    free(seen);
    free(queue);
    return result;
}

static bool depth_search(const Board *board, int remaining, int depth,
                         uint8_t best_remaining[], Solution *solution)
{
    if (is_goal(board)) {
        solution->length = depth;
        return true;
    }
    unsigned rank = board_rank(board);
    if (remaining == 0 || best_remaining[rank] >= remaining) {
        return false;
    }
    // Solo volvemos a expandir un tablero si queda más profundidad disponible.
    best_remaining[rank] = (uint8_t)remaining;
    for (Move move = UP; move < MOVE_COUNT; ++move) {
        Board next;
        if (moved_board(board, move, &next)) {
            solution->moves[depth] = move;
            if (depth_search(&next, remaining - 1, depth + 1, best_remaining, solution)) {
                return true;
            }
        }
    }
    return false;
}

static SearchResult dfs(const Board *start, Solution *solution)
{
    uint8_t *best_remaining = malloc(PERMUTATIONS * sizeof *best_remaining);
    if (best_remaining == NULL) {
        return OUT_OF_MEMORY;
    }

    SearchResult result = NOT_FOUND;
    for (int limit = 0; limit <= MAX_SOLUTION; ++limit) {
        memset(best_remaining, 0, PERMUTATIONS * sizeof *best_remaining);
        if (depth_search(start, limit, 0, best_remaining, solution)) {
            result = FOUND;
            break;
        }
    }
    free(best_remaining);
    return result;
}

static void print_board(const uint8_t tiles[TILES])
{
    for (int i = 0; i < TILES; i += SIDE) {
        printf("%d %d %d\n", tiles[i], tiles[i + 1], tiles[i + 2]);
    }
}

static void run_search(const Board *start, long option)
{
    Solution solution;
    puts("\nESTADO INICIAL:");
    print_board(start->tiles);
    SearchResult result = option == 1 ? dfs(start, &solution) : bfs(start, &solution);
    if (result == OUT_OF_MEMORY) {
        fputs("No hay memoria suficiente para completar la búsqueda.\n", stderr);
        return;
    }
    if (result == NOT_FOUND) {
        puts("No se encontró una solución.");
        return;
    }
    printf("\nMovimientos: %d\n", solution.length);
    for (int i = 0; i < solution.length; ++i) {
        printf("MOVER %s\n", move_names[solution.moves[i]]);
    }
    puts("\nESTADO FINAL:");
    print_board(goal);
}

int main(int argc, char *argv[])
{
    if (argc > 2) {
        fprintf(stderr, "Uso: %s [ruta-del-tablero]\n", argv[0]);
        return EXIT_FAILURE;
    }
    Board start;
    if (!load_board(argc == 2 ? argv[1] : "puzzle.txt", &start)) {
        return EXIT_FAILURE;
    }
    if (!is_solvable(&start)) {
        puts("El tablero no tiene solución para la meta 0 1 2 / 3 4 5 / 6 7 8.");
        return EXIT_FAILURE;
    }

    char input[64];
    for (;;) {
        printf("\n(1) Búsqueda en profundidad (DFS)\n"
               "(2) Búsqueda en anchura (BFS)\n(3) Salir\nOpción: ");
        fflush(stdout);
        if (fgets(input, sizeof input, stdin) == NULL) {
            break;
        }
        if (strchr(input, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            puts("Opción inválida.");
            continue;
        }
        char *end;
        long option = strtol(input, &end, 10);
        while (isspace((unsigned char)*end)) {
            ++end;
        }
        if (*end != '\0' || option < 1 || option > 3) {
            puts("Opción inválida.");
        } else if (option == 3) {
            break;
        } else {
            run_search(&start, option);
        }
    }
    return EXIT_SUCCESS;
}
