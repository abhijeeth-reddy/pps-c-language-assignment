/*
 * q4_serials.c
 * PPS Additional Assignment - Question 4
 * Compare stamped serial strings, reject unexpected characters and build
 * a bounded inspection code.
 *
 * Policies
 *   - Whole-line reading with fgets into a 32-byte buffer (incl. '\0').
 *   - A line longer than 31 characters is rejected and the rest of it is
 *     discarded, so it cannot spill into the next read.
 *   - Empty line: reported and skipped (never treated as a serial).
 *   - Allowed characters: 'A'-'Z', '0'-'9' and '-'. A space or any other
 *     character rejects the whole serial (no silent trimming).
 *   - Serials are TEXT: leading zeros are significant, so "00A123" and
 *     "A123" are different components. Identity = exact strcmp equality,
 *     never a prefix test.
 *   - Inspection code = "INSP-" + serial, built with snprintf and checked
 *     for truncation against the 32-byte buffer.
 *
 * Input: lines from the file named on the command line, or stdin.
 *
 * Build: gcc -Wall -Wextra -pedantic -std=c99 q4_serials.c -o q4
 * Run  : ./q4 q4_input.txt
 */
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Constants and types                                                 */
/* ------------------------------------------------------------------ */

#define BUF_SIZE     32         /* serial and inspection buffers, incl. '\0' */
#define INSP_PREFIX  "INSP-"
#define ARRAY_LEN(a) ((int)(sizeof (a) / sizeof (a)[0]))

typedef enum {
    LINE_OK,
    LINE_EMPTY,
    LINE_TOO_LONG,
    LINE_BAD_CHAR,
    LINE_EOF
} LineStatus;

/* Finished components already registered (the reference list). */
static const char *const REGISTRY[] = {
    "00A123",
    "A123",
    "SN-0042",
    "SN-00420"
};

/* ------------------------------------------------------------------ */
/* Input module                                                        */
/* ------------------------------------------------------------------ */

static void discard_rest_of_line(FILE *in)
{
    int ch;
    while ((ch = fgetc(in)) != '\n' && ch != EOF)
        ;
}

/* Reads one whole line into buf (size BUF_SIZE). Strips '\n' and a
 * Windows '\r'. Never overflows; reports over-long lines. */
static LineStatus read_line(FILE *in, char buf[BUF_SIZE])
{
    if (fgets(buf, BUF_SIZE, in) == NULL)
        return LINE_EOF;

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
    } else if (!feof(in)) {
        int next = fgetc(in);           /* exactly 31 chars + '\n' still fits */
        if (next != '\n' && next != EOF) {
            discard_rest_of_line(in);   /* line did not fit in the buffer */
            return LINE_TOO_LONG;
        }
    }
    if (len > 0 && buf[len - 1] == '\r')
        buf[--len] = '\0';

    return (len == 0) ? LINE_EMPTY : LINE_OK;
}

/* ------------------------------------------------------------------ */
/* Validation module                                                   */
/* ------------------------------------------------------------------ */

static int is_allowed_char(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-';
}

/* Returns the index of the first bad character, or -1 if all are fine. */
static int find_bad_char(const char *s)
{
    for (int i = 0; s[i] != '\0'; i++)
        if (!is_allowed_char(s[i]))
            return i;
    return -1;
}

/* ------------------------------------------------------------------ */
/* Comparison module: exact equality only                              */
/* ------------------------------------------------------------------ */

static int serials_equal(const char *a, const char *b)
{
    return strcmp(a, b) == 0;
}

static int find_in_registry(const char *serial)
{
    for (int i = 0; i < ARRAY_LEN(REGISTRY); i++)
        if (serials_equal(serial, REGISTRY[i]))
            return i;
    return -1;
}

/* ------------------------------------------------------------------ */
/* Inspection code (bounded concatenation)                             */
/* ------------------------------------------------------------------ */

/* Returns 1 on success, 0 if the result would not fit in BUF_SIZE. */
static int make_inspection_code(const char *serial, char out[BUF_SIZE])
{
    int needed = snprintf(out, BUF_SIZE, "%s%s", INSP_PREFIX, serial);
    return needed >= 0 && needed < BUF_SIZE;
}

/* ------------------------------------------------------------------ */
/* Processing one line                                                 */
/* ------------------------------------------------------------------ */

static void show_visible(const char *s)
{
    putchar('"');
    for (; *s; s++)
        putchar(*s == ' ' ? '_' : *s);      /* make spaces visible */
    putchar('"');
}

static void process_serial(int lineNo, const char *serial)
{
    printf("Line %2d: ", lineNo);
    show_visible(serial);

    int bad = find_bad_char(serial);
    if (bad >= 0) {
        printf("  -> REJECT: unexpected character at position %d (code %d)\n",
               bad + 1, (unsigned char)serial[bad]);
        return;
    }

    int idx = find_in_registry(serial);
    if (idx >= 0)
        printf("  -> MATCH registry[%d]", idx);
    else
        printf("  -> not registered");

    char insp[BUF_SIZE];
    if (make_inspection_code(serial, insp))
        printf(", inspection code %s\n", insp);
    else
        printf(", REJECT: inspection code would exceed %d bytes\n", BUF_SIZE);
}

static void process_stream(FILE *in)
{
    char buf[BUF_SIZE];
    int lineNo = 0;
    LineStatus st;

    while ((st = read_line(in, buf)) != LINE_EOF) {
        lineNo++;
        switch (st) {
        case LINE_EMPTY:
            printf("Line %2d: (empty line) -> SKIPPED by policy\n", lineNo);
            break;
        case LINE_TOO_LONG:
            printf("Line %2d: (longer than %d chars) -> REJECT\n",
                   lineNo, BUF_SIZE - 1);
            break;
        case LINE_OK:
            process_serial(lineNo, buf);
            break;
        default:
            break;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Driver                                                              */
/* ------------------------------------------------------------------ */

int main(int argc, char *argv[])
{
    FILE *in = stdin;

    if (argc > 1) {
        in = fopen(argv[1], "r");
        if (in == NULL) {
            fprintf(stderr, "Error: cannot open %s\n", argv[1]);
            return 1;
        }
    }

    printf("Registered components:");
    for (int i = 0; i < ARRAY_LEN(REGISTRY); i++)
        printf(" %s", REGISTRY[i]);
    printf("\n(spaces in input are shown as _)\n\n");

    process_stream(in);

    if (in != stdin)
        fclose(in);
    return 0;
}
