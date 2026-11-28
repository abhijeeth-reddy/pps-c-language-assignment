/*
 * q2_batch_accept.c
 * PPS Additional Assignment - Question 2
 * Batch acceptance using defect rate, sample size and a safety veto.
 *
 * Acceptance rule (ALL must hold):
 *   sample size        >= 20
 *   defects / sample   <= 0.02
 *   safety-veto flag   == 0
 *
 * Rule order (ordered if-else chain, first failing rule decides):
 *   1. Validate the record      (bad data is rejected before anything else)
 *   2. Safety veto              (overrides every other rule)
 *   3. Minimum sample size      (guarantees sample > 0 before any division)
 *   4. Defect-rate threshold
 *   5. Accept -> ONLY NOW update the accepted counts
 *
 * Zero sample size never reaches a division: it is stopped by rule 3,
 * and the threshold test uses integer arithmetic (50 * defects <= sample),
 * which is exactly defects / sample <= 0.02 with no rounding error.
 *
 * Build: gcc -Wall -Wextra -pedantic -std=c99 q2_batch_accept.c -o q2
 */
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Constants and types                                                 */
/* ------------------------------------------------------------------ */

#define MAX_LINES        4      /* production lines 1..MAX_LINES      */
#define MIN_SAMPLE       20
#define RATE_DENOMINATOR 50     /* 1/50 = 0.02 maximum defect rate    */
#define ARRAY_LEN(a)     ((int)(sizeof (a) / sizeof (a)[0]))

typedef struct {
    const char *lot;
    int line;       /* production line, 1..MAX_LINES */
    int sample;     /* sample size                   */
    int defects;    /* defects found in the sample   */
    int veto;       /* safety-veto flag, 0 or 1      */
} Record;

typedef enum {
    DECISION_ACCEPT,
    DECISION_INVALID,
    DECISION_VETO,
    DECISION_SMALL_SAMPLE,
    DECISION_HIGH_RATE
} Decision;

typedef struct {
    int accepted_per_line[MAX_LINES + 1];   /* index 0 unused */
    int accepted_total;
    int processed;
} Tally;

/* ------------------------------------------------------------------ */
/* Validation                                                          */
/* ------------------------------------------------------------------ */

static int is_valid_record(const Record *r)
{
    if (r->line < 1 || r->line > MAX_LINES)  return 0;
    if (r->sample < 0)                       return 0;
    if (r->defects < 0)                      return 0;
    if (r->defects > r->sample)              return 0;
    if (r->veto != 0 && r->veto != 1)        return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Decision logic (ordered if-else chain)                              */
/* ------------------------------------------------------------------ */

static Decision decide(const Record *r)
{
    if (!is_valid_record(r))
        return DECISION_INVALID;
    else if (r->veto == 1)
        return DECISION_VETO;
    else if (r->sample < MIN_SAMPLE)          /* also catches sample == 0 */
        return DECISION_SMALL_SAMPLE;
    else if (RATE_DENOMINATOR * r->defects > r->sample)
        return DECISION_HIGH_RATE;
    else
        return DECISION_ACCEPT;
}

static const char *decision_text(Decision d)
{
    switch (d) {
    case DECISION_ACCEPT:       return "ACCEPT";
    case DECISION_INVALID:      return "REJECT - invalid record";
    case DECISION_VETO:         return "REJECT - safety veto";
    case DECISION_SMALL_SAMPLE: return "REJECT - sample < 20";
    case DECISION_HIGH_RATE:    return "REJECT - rate > 0.02";
    }
    return "UNKNOWN";
}

/* ------------------------------------------------------------------ */
/* State update                                                        */
/* Invariant: accepted_total == sum of accepted_per_line, and both     */
/* change ONLY when decide() returned DECISION_ACCEPT.                 */
/* ------------------------------------------------------------------ */

static void tally_init(Tally *t)
{
    for (int i = 0; i <= MAX_LINES; i++)
        t->accepted_per_line[i] = 0;
    t->accepted_total = 0;
    t->processed      = 0;
}

static void tally_record(Tally *t, const Record *r, Decision d)
{
    t->processed++;
    if (d != DECISION_ACCEPT)
        return;                       /* rejected: counts stay unchanged */
    t->accepted_per_line[r->line]++;
    t->accepted_total++;
}

/* ------------------------------------------------------------------ */
/* Output                                                              */
/* ------------------------------------------------------------------ */

static void print_rate(const Record *r)
{
    if (is_valid_record(r) && r->sample > 0)    /* safe: never divides by 0 */
        printf("%-7.4f", (double)r->defects / r->sample);
    else
        printf("%-7s", "n/a");
}

static void print_header(void)
{
    printf("%-6s %-4s %-6s %-7s %-4s %-7s %-24s %s\n",
           "Lot", "Line", "Sample", "Defects", "Veto", "Rate", "Decision", "Total");
    printf("%-6s %-4s %-6s %-7s %-4s %-7s %-24s %s\n",
           "---", "----", "------", "-------", "----", "----", "--------", "-----");
}

static void print_row(const Record *r, Decision d, int total)
{
    printf("%-6s %-4d %-6d %-7d %-4d ",
           r->lot, r->line, r->sample, r->defects, r->veto);
    print_rate(r);
    printf(" %-24s %d\n", decision_text(d), total);
}

static void print_summary(const Tally *t)
{
    printf("\nAccepted lots by production line:\n");
    for (int line = 1; line <= MAX_LINES; line++)
        printf("  Line %d : %d\n", line, t->accepted_per_line[line]);
    printf("  Total  : %d accepted out of %d records\n",
           t->accepted_total, t->processed);
}

/* ------------------------------------------------------------------ */
/* Driver                                                              */
/* ------------------------------------------------------------------ */

static void process_all(const Record recs[], int n, Tally *t)
{
    print_header();
    for (int i = 0; i < n; i++) {
        Decision d = decide(&recs[i]);
        tally_record(t, &recs[i], d);
        print_row(&recs[i], d, t->accepted_total);
    }
    print_summary(t);
}

int main(void)
{
    const Record records[] = {
        /* lot    line sample defects veto */
        { "L01",  1,   100,   1,      0 },  /* rate 0.01 -> accept           */
        { "L02",  1,    50,   1,      0 },  /* rate exactly 0.02 (boundary)  */
        { "L03",  2,    50,   2,      0 },  /* rate 0.04 -> just above       */
        { "L04",  2,    20,   0,      0 },  /* sample exactly 20 (boundary)  */
        { "L05",  3,    19,   0,      0 },  /* sample 19 -> just below       */
        { "L06",  3,     0,   0,      0 },  /* zero sample: no division      */
        { "L07",  1,   100,   5,      1 },  /* veto AND high rate together   */
        { "L08",  4,   200,   2,      1 },  /* good rate but vetoed          */
        { "L09",  2,    40,  -3,      0 },  /* invalid: negative defects     */
        { "L10",  4,   300,   6,      0 }   /* rate exactly 0.02 -> accept   */
    };

    Tally tally;
    tally_init(&tally);
    process_all(records, ARRAY_LEN(records), &tally);
    return 0;
}
