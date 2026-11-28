/*
 * q3_matrix_rank.c
 * PPS Additional Assignment - Question 3
 * Line-by-shift defect matrix with aligned batch codes, and lot ranking.
 *
 * Representation
 *   count[line][shift]  : defect count (-1 = quarantined)
 *   code [line][shift]  : batch code of the same cell (parallel array)
 *   At most 8 lines and 8 shifts.
 *
 * Ranking
 *   Valid cells are collected into an index list. We sort the INDEX list,
 *   never a detached copy of the counts, so every count stays tied to its
 *   own batch code, line and shift.
 *
 *   Order: fewer defects first; equal counts -> batch code (alphabetical);
 *   equal code too (duplicate key) -> line, then shift. This makes the
 *   result fully deterministic.
 *
 * Build: gcc -Wall -Wextra -pedantic -std=c99 q3_matrix_rank.c -o q3
 */
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Constants and types                                                 */
/* ------------------------------------------------------------------ */

#define MAX_LINES    8
#define MAX_SHIFTS   8
#define MAX_CELLS    (MAX_LINES * MAX_SHIFTS)
#define CODE_LEN     8
#define QUARANTINED  (-1)

typedef struct {
    int  lines;
    int  shifts;
    int  count[MAX_LINES][MAX_SHIFTS];
    char code [MAX_LINES][MAX_SHIFTS][CODE_LEN];
} DefectMatrix;

typedef struct {        /* position of one valid cell in the matrix */
    int line;
    int shift;
} CellRef;

/* ------------------------------------------------------------------ */
/* Matrix access                                                       */
/* ------------------------------------------------------------------ */

static int cell_count(const DefectMatrix *m, CellRef c)
{
    return m->count[c.line][c.shift];
}

static const char *cell_code(const DefectMatrix *m, CellRef c)
{
    return m->code[c.line][c.shift];
}

static int is_valid_count(int count)
{
    return count >= 0;
}

/* ------------------------------------------------------------------ */
/* Collect the valid subset (may be empty)                             */
/* ------------------------------------------------------------------ */

static int collect_valid(const DefectMatrix *m, CellRef out[])
{
    int n = 0;
    for (int l = 0; l < m->lines; l++)
        for (int s = 0; s < m->shifts; s++)
            if (is_valid_count(m->count[l][s])) {
                out[n].line  = l;
                out[n].shift = s;
                n++;
            }
    return n;
}

/* ------------------------------------------------------------------ */
/* Comparison rule and sort                                            */
/* ------------------------------------------------------------------ */

/* < 0 if a ranks before b, > 0 if after, 0 only for the same cell. */
static int compare_cells(const DefectMatrix *m, CellRef a, CellRef b)
{
    int diff = cell_count(m, a) - cell_count(m, b);
    if (diff != 0) return diff;

    int byCode = strcmp(cell_code(m, a), cell_code(m, b));
    if (byCode != 0) return byCode;

    if (a.line != b.line) return a.line - b.line;
    return a.shift - b.shift;
}

/* Insertion sort on the index list: simple, stable, fine for <= 64 cells. */
static void sort_cells(const DefectMatrix *m, CellRef list[], int n)
{
    for (int i = 1; i < n; i++) {
        CellRef key = list[i];
        int j = i - 1;
        while (j >= 0 && compare_cells(m, list[j], key) > 0) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }
}

/* ------------------------------------------------------------------ */
/* Duplicate-key detection                                             */
/* ------------------------------------------------------------------ */

static void report_duplicates(const DefectMatrix *m, const CellRef list[], int n)
{
    int any = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (strcmp(cell_code(m, list[i]), cell_code(m, list[j])) == 0) {
                printf("  Warning: duplicate batch code %s at L%d-S%d and L%d-S%d\n",
                       cell_code(m, list[i]),
                       list[i].line + 1, list[i].shift + 1,
                       list[j].line + 1, list[j].shift + 1);
                any = 1;
            }
    if (any)
        printf("\n");
}

/* ------------------------------------------------------------------ */
/* Output                                                              */
/* ------------------------------------------------------------------ */

static void print_matrix(const DefectMatrix *m)
{
    printf("  %-6s", "");
    for (int s = 0; s < m->shifts; s++)
        printf("Shift %-8d", s + 1);
    printf("\n");

    for (int l = 0; l < m->lines; l++) {
        printf("  Line %d", l + 1);
        for (int s = 0; s < m->shifts; s++) {
            char cell[24];
            if (m->count[l][s] == QUARANTINED)
                snprintf(cell, sizeof cell, "%s:Q", m->code[l][s]);
            else
                snprintf(cell, sizeof cell, "%s:%d", m->code[l][s], m->count[l][s]);
            printf(" %-13s", cell);
        }
        printf("\n");
    }
    printf("  (Q = quarantined, excluded from ranking)\n\n");
}

static void print_ranking(const DefectMatrix *m, const CellRef list[], int n)
{
    if (n == 0) {
        printf("  Result: NO SOLUTION - no valid lots to rank\n\n");
        return;
    }
    printf("  %-5s %-7s %-5s %-6s %s\n", "Rank", "Code", "Line", "Shift", "Defects");
    printf("  %-5s %-7s %-5s %-6s %s\n", "----", "----", "----", "-----", "-------");
    for (int i = 0; i < n; i++)
        printf("  %-5d %-7s %-5d %-6d %d\n", i + 1, cell_code(m, list[i]),
               list[i].line + 1, list[i].shift + 1, cell_count(m, list[i]));
    printf("\n");
}

static void rank_and_report(const char *title, const DefectMatrix *m)
{
    CellRef list[MAX_CELLS];

    printf("=== %s ===\n", title);
    print_matrix(m);

    int n = collect_valid(m, list);
    report_duplicates(m, list, n);
    sort_cells(m, list, n);
    print_ranking(m, list, n);
}

/* ------------------------------------------------------------------ */
/* Driver                                                              */
/* ------------------------------------------------------------------ */

int main(void)
{
    /* Data set 1: tie on count, duplicate key, one quarantined cell */
    const DefectMatrix plant = {
        3, 2,
        { {  4,  2 },
          {  2, -1 },
          {  0,  4 } },
        { { "B07", "B05" },
          { "B03", "B09" },
          { "B11", "B07" } }       /* B07 appears twice (duplicate key) */
    };

    /* Data set 2: every cell quarantined -> empty valid subset */
    const DefectMatrix all_quarantined = {
        2, 2,
        { { -1, -1 },
          { -1, -1 } },
        { { "C01", "C02" },
          { "C03", "C04" } }
    };

    rank_and_report("Data set 1: plant matrix", &plant);
    rank_and_report("Data set 2: all quarantined", &all_quarantined);
    return 0;
}
