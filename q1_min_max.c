/*
 * q1_min_max.c
 * PPS Additional Assignment - Question 1
 * Minimum and maximum defect counts across batches
 *
 * Rules
 *   count >= 0  : valid measurement (zero is a real, valid count)
 *   count == -1 : quarantined batch -> excluded
 *   count <  -1 : invalid measurement -> excluded
 *
 * Design
 *   - min/max are seeded from the FIRST VALID batch, never a fixed value.
 *   - A 'found' flag signals the no-solution outcome.
 *   - Every batch tied for the minimum or maximum is reported.
 *
 * Build: gcc -Wall -Wextra -std=c99 q1_min_max.c -o q1
 */
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Constants and types                                                 */
/* ------------------------------------------------------------------ */

#define CODE_LEN     8
#define QUARANTINED  (-1)
#define ARRAY_LEN(a) ((int)(sizeof (a) / sizeof (a)[0]))

typedef enum {
    STATUS_VALID,
    STATUS_QUARANTINED,
    STATUS_INVALID
} BatchStatus;

typedef struct {
    char code[CODE_LEN];
    int  count;
} Batch;

typedef struct {
    int found;   /* 0 = no valid batch; 1 = min and max are meaningful */
    int min;
    int max;
} Extremes;

/* ------------------------------------------------------------------ */
/* Validation module                                                   */
/* ------------------------------------------------------------------ */

static BatchStatus classify(int count)
{
    if (count == QUARANTINED) return STATUS_QUARANTINED;
    if (count < 0)            return STATUS_INVALID;
    return STATUS_VALID;
}

static int is_valid(const Batch *b)
{
    return classify(b->count) == STATUS_VALID;
}

static const char *status_text(BatchStatus s)
{
    switch (s) {
    case STATUS_VALID:       return "valid";
    case STATUS_QUARANTINED: return "quarantined - excluded";
    case STATUS_INVALID:     return "invalid - excluded";
    }
    return "unknown";
}

/* ------------------------------------------------------------------ */
/* Core algorithm                                                      */
/* ------------------------------------------------------------------ */

/* Validate first, then compute (Order B). */
static Extremes find_extremes(const Batch b[], int n)
{
    Extremes e = { 0, 0, 0 };

    for (int i = 0; i < n; i++) {
        if (!is_valid(&b[i]))
            continue;

        if (!e.found) {
            e.min   = b[i].count;
            e.max   = b[i].count;
            e.found = 1;
        } else {
            if (b[i].count < e.min) e.min = b[i].count;
            if (b[i].count > e.max) e.max = b[i].count;
        }
    }
    return e;
}

/* ------------------------------------------------------------------ */
/* Output module                                                       */
/* ------------------------------------------------------------------ */

static void print_table(const Batch b[], int n)
{
    printf("  %-8s %-6s %s\n", "Batch", "Count", "Status");
    printf("  %-8s %-6s %s\n", "-----", "-----", "------");
    for (int i = 0; i < n; i++)
        printf("  %-8s %-6d %s\n",
               b[i].code, b[i].count, status_text(classify(b[i].count)));
}

static void print_ties(const char *label, int value, const Batch b[], int n)
{
    printf("  %-8s: %d  (batches:", label, value);
    for (int i = 0; i < n; i++)
        if (is_valid(&b[i]) && b[i].count == value)
            printf(" %s", b[i].code);
    printf(")\n");
}

static void report(const char *title, const Batch b[], int n)
{
    printf("=== %s ===\n", title);
    print_table(b, n);
    printf("\n");

    Extremes e = find_extremes(b, n);
    if (!e.found) {
        printf("  Result  : NO SOLUTION - no valid batch to compare\n\n");
        return;
    }
    print_ties("Minimum", e.min, b, n);
    print_ties("Maximum", e.max, b, n);
    printf("\n");
}

/* ------------------------------------------------------------------ */
/* Driver                                                              */
/* ------------------------------------------------------------------ */

int main(void)
{
    const Batch mixed[] = {
        { "B101",  4 }, { "B102", -1 }, { "B103", 0 },
        { "B104",  9 }, { "B105",  0 }, { "B106", -7 }, { "B107", 9 }
    };
    const Batch none_valid[] = {
        { "B201", -1 }, { "B202", -1 }, { "B203", -3 }
    };
    const Batch single[] = {
        { "B301", 5 }   /* shows why min = 0 at the start is wrong */
    };

    report("Data set 1: mixed batches", mixed,      ARRAY_LEN(mixed));
    report("Data set 2: nothing valid", none_valid, ARRAY_LEN(none_valid));
    report("Data set 3: single batch",  single,     ARRAY_LEN(single));
    return 0;
}
