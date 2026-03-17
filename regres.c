/*
 * regres.c - Regression analysis for the drawing library
 *
 * Reads a list of identifiers from req.txt and checks their
 * presence in the source files (drawing.h, drawing.c, main.c).
 *
 * Checks performed:
 *   1) presence of identifier (variable or function)
 *   2) number of occurrences
 *   3) for functions: prototyped, bodied (defined), used
 *   4) for variables: type, declared, initialized
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE   1024
#define MAX_IDENT  256
#define MAX_FILES  10
#define MAX_LINES  2000

/* --------------------------------------------------------
 *  Source file storage
 * -------------------------------------------------------- */

typedef struct {
    char filename[256];
    char lines[MAX_LINES][MAX_LINE];
    int  line_count;
} SourceFile;

SourceFile sources[MAX_FILES];
int source_count = 0;

int load_source(const char *filename)
{
    if (source_count >= MAX_FILES) return -1;
    SourceFile *sf = &sources[source_count];
    strncpy(sf->filename, filename, sizeof(sf->filename) - 1);
    sf->line_count = 0;

    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Warning: cannot open %s\n", filename);
        return -1;
    }

    while (sf->line_count < MAX_LINES &&
           fgets(sf->lines[sf->line_count], MAX_LINE, f)) {
        sf->line_count++;
    }
    fclose(f);
    source_count++;
    return 0;
}

/* --------------------------------------------------------
 *  Search helpers
 * -------------------------------------------------------- */

/* Count occurrences of `needle` across all loaded source files */
int count_occurrences(const char *needle)
{
    int total = 0;
    for (int f = 0; f < source_count; f++) {
        for (int i = 0; i < sources[f].line_count; i++) {
            const char *p = sources[f].lines[i];
            while ((p = strstr(p, needle)) != NULL) {
                /* Check word boundary: char before and after must not be alnum/_ */
                int before_ok = (p == sources[f].lines[i]) ||
                                (!isalnum((unsigned char)*(p-1)) && *(p-1) != '_');
                const char *after = p + strlen(needle);
                int after_ok = (*after == '\0') ||
                               (!isalnum((unsigned char)*after) && *after != '_');
                if (before_ok && after_ok) total++;
                p++;
            }
        }
    }
    return total;
}

/* Check if identifier appears as a function prototype (declaration in .h) */
int is_prototyped(const char *name)
{
    for (int f = 0; f < source_count; f++) {
        /* Only check header files */
        if (!strstr(sources[f].filename, ".h")) continue;
        for (int i = 0; i < sources[f].line_count; i++) {
            if (strstr(sources[f].lines[i], name) &&
                strstr(sources[f].lines[i], "(") &&
                strstr(sources[f].lines[i], ";")) {
                return 1;
            }
        }
    }
    return 0;
}

/* Check if identifier appears as a function body (has { on same or next line) */
int is_bodied(const char *name)
{
    for (int f = 0; f < source_count; f++) {
        if (!strstr(sources[f].filename, ".c")) continue;
        for (int i = 0; i < sources[f].line_count; i++) {
            if (strstr(sources[f].lines[i], name) &&
                strstr(sources[f].lines[i], "(")) {
                /* Check this line or next for '{' */
                if (strstr(sources[f].lines[i], "{")) return 1;
                if (i + 1 < sources[f].line_count &&
                    strstr(sources[f].lines[i + 1], "{")) return 1;
            }
        }
    }
    return 0;
}

/* Check if identifier is called (used with '(' but not in its own definition) */
int is_used(const char *name)
{
    int uses = 0;
    for (int f = 0; f < source_count; f++) {
        for (int i = 0; i < sources[f].line_count; i++) {
            const char *line = sources[f].lines[i];
            const char *p = strstr(line, name);
            if (!p) continue;

            /* Skip lines that look like function definitions (return type before name) */
            /* A usage is: name followed by '(' but line doesn't start with a type */
            const char *paren = strstr(p, "(");
            if (paren) {
                /* Check it's not the definition line: definition has ')' then '{' or newline */
                /* Simple heuristic: if line contains ';' after the call, it's usage */
                if (strstr(line, ";")) uses++;
                /* Or if it's inside another function (indented) */
                else if (line[0] == ' ' || line[0] == '\t') uses++;
            }
        }
    }
    return uses;
}

/* Detect type keyword near identifier */
const char *detect_type(const char *name)
{
    static char type_buf[64];
    const char *type_keywords[] = {
        "int", "char", "void", "uint8_t", "uint16_t", "uint32_t",
        "float", "double", "size_t", "FILE", "Canvas", "Color", NULL
    };

    for (int f = 0; f < source_count; f++) {
        for (int i = 0; i < sources[f].line_count; i++) {
            if (!strstr(sources[f].lines[i], name)) continue;
            for (int t = 0; type_keywords[t]; t++) {
                if (strstr(sources[f].lines[i], type_keywords[t])) {
                    strncpy(type_buf, type_keywords[t], sizeof(type_buf) - 1);
                    return type_buf;
                }
            }
        }
    }
    return NULL;
}

/* Check if identifier is initialized (has '=' on the same line) */
int is_initialized(const char *name)
{
    for (int f = 0; f < source_count; f++) {
        for (int i = 0; i < sources[f].line_count; i++) {
            if (strstr(sources[f].lines[i], name) &&
                strstr(sources[f].lines[i], "=") &&
                !strstr(sources[f].lines[i], "==")) {
                return 1;
            }
        }
    }
    return 0;
}

/* Determine if identifier is a function or variable */
int is_function(const char *name)
{
    for (int f = 0; f < source_count; f++) {
        for (int i = 0; i < sources[f].line_count; i++) {
            if (strstr(sources[f].lines[i], name) &&
                strstr(sources[f].lines[i], "(")) {
                return 1;
            }
        }
    }
    return 0;
}

/* Check if it's an internal (standard library) function */
int is_internal_function(const char *name)
{
    const char *internal[] = {
        "printf", "fprintf", "sprintf", "snprintf",
        "malloc", "calloc", "realloc", "free",
        "fopen", "fclose", "fwrite", "fread", "fputc", "fgets",
        "strlen", "strcmp", "strncpy", "strstr", "memset", "memcpy",
        "abs", "exit", "atoi", "isalnum",
        NULL
    };
    for (int i = 0; internal[i]; i++)
        if (strcmp(name, internal[i]) == 0) return 1;
    return 0;
}

/* Detect which header provides an internal function */
const char *get_header(const char *name)
{
    if (strstr(name, "printf") || strstr(name, "fprintf") ||
        strstr(name, "sprintf") || strcmp(name, "fopen") == 0 ||
        strcmp(name, "fclose") == 0 || strcmp(name, "fwrite") == 0 ||
        strcmp(name, "fread") == 0 || strcmp(name, "fputc") == 0 ||
        strcmp(name, "fgets") == 0)
        return "stdio.h";
    if (strcmp(name, "malloc") == 0 || strcmp(name, "calloc") == 0 ||
        strcmp(name, "realloc") == 0 || strcmp(name, "free") == 0 ||
        strcmp(name, "exit") == 0 || strcmp(name, "atoi") == 0 ||
        strcmp(name, "abs") == 0)
        return "stdlib.h";
    if (strcmp(name, "strlen") == 0 || strcmp(name, "strcmp") == 0 ||
        strcmp(name, "strncpy") == 0 || strcmp(name, "strstr") == 0 ||
        strcmp(name, "memset") == 0 || strcmp(name, "memcpy") == 0)
        return "string.h";
    if (strcmp(name, "isalnum") == 0 || strcmp(name, "isalpha") == 0)
        return "ctype.h";
    return "unknown";
}

/* --------------------------------------------------------
 *  Main regression
 * -------------------------------------------------------- */

int main(int argc, char *argv[])
{
    const char *req_file = "req.txt";
    if (argc > 1) req_file = argv[1];

    printf("=== Regression Analysis ===\n");
    printf("Loading source files...\n\n");

    /* Load all source files to analyze */
    load_source("drawing.h");
    load_source("drawing.c");
    load_source("main.c");

    printf("Loaded %d source files\n\n", source_count);

    /* Read identifiers from req.txt */
    FILE *req = fopen(req_file, "r");
    if (!req) {
        fprintf(stderr, "Error: cannot open %s\n", req_file);
        return 1;
    }

    char ident[MAX_IDENT];
    int ok_count = 0, fail_count = 0;

    while (fgets(ident, MAX_IDENT, req)) {
        /* Remove trailing newline */
        ident[strcspn(ident, "\r\n")] = '\0';
        if (strlen(ident) == 0) continue;

        int count = count_occurrences(ident);

        if (count == 0) {
            printf("[FAILED] %s\n", ident);
            fail_count++;
            continue;
        }

        /* Basic presence */
        printf("[ OK ] %d %s\n", count, ident);
        ok_count++;

        /* Detailed analysis */
        if (is_function(ident)) {
            if (is_internal_function(ident)) {
                printf("[ OK ] %d %s => used internal function: %s\n",
                       count, ident, get_header(ident));
                ok_count++;
            } else {
                /* Check: prototyped */
                if (is_prototyped(ident)) {
                    printf("[ OK ] %s => prototyped\n", ident);
                    ok_count++;
                } else {
                    printf("[FAILED] %s => prototyped\n", ident);
                    fail_count++;
                }

                /* Check: bodied (defined) */
                if (is_bodied(ident)) {
                    printf("[ OK ] %s => bodied\n", ident);
                    ok_count++;
                } else {
                    printf("[FAILED] %s => bodied\n", ident);
                    fail_count++;
                }

                /* Check: used */
                if (is_used(ident) > 0) {
                    printf("[ OK ] %d %s => used\n", is_used(ident), ident);
                    ok_count++;
                } else {
                    printf("[FAILED] %s => used\n", ident);
                    fail_count++;
                }
            }
        } else {
            /* Variable analysis */
            const char *type = detect_type(ident);
            if (type) {
                printf("[ OK ] %s => %s type\n", ident, type);
                ok_count++;
            }

            if (is_initialized(ident)) {
                printf("[ OK ] %s => initialized\n", ident);
                ok_count++;
            } else {
                printf("[FAILED] %s => initialized\n", ident);
                fail_count++;
            }
        }
    }

    fclose(req);

    printf("\n=== Summary ===\n");
    printf("Passed: %d\n", ok_count);
    printf("Failed: %d\n", fail_count);
    printf("Total:  %d\n", ok_count + fail_count);

    return 0;
}
