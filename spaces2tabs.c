// sp4totab.c
// Convert groups of 4 spaces into tabs. Longer runs become floor(n/4) tabs plus (n%4) spaces.
// Usage:
//   sp4totab input.txt output.txt
//   sp4totab            (reads stdin, writes stdout)

#include <stdio.h>
#include <stdlib.h>

static void convert_stream(FILE* in, FILE* out) {
    int ch;
    int space_count = 0;

    while ((ch = fgetc(in)) != EOF) {
        if (ch == ' ') {
            space_count++;
            // When we reach 4 spaces, emit a tab and reset counter
            if (space_count == 4) {
                fputc('\t', out);
                space_count = 0;
            }
        } else {
            // Flush any pending spaces (less than 4) as spaces
            while (space_count > 0) {
                fputc(' ', out);
                space_count--;
            }
            // Write the non-space character
            fputc(ch, out);
        }
    }
    // End of file: flush remaining spaces
    while (space_count > 0) {
        fputc(' ', out);
        space_count--;
    }
}

int main(int argc, char** argv) {
    FILE* in = NULL;
    FILE* out = NULL;

    if (argc == 1) {
        in = stdin;
        out = stdout;
    } else if (argc == 3) {
        in = fopen(argv[1], "rb");
        if (!in) {
            fprintf(stderr, "Error: cannot open input file '%s'\n", argv[1]);
            return 1;
        }
        out = fopen(argv[2], "wb");
        if (!out) {
            fprintf(stderr, "Error: cannot open output file '%s'\n", argv[2]);
            fclose(in);
            return 1;
        }
    } else {
        fprintf(stderr, "Usage: %s [input.txt output.txt]\n", argv[0]);
        fprintf(stderr, "If no arguments are given, reads from stdin and writes to stdout.\n");
        return 1;
    }

    convert_stream(in, out);

    if (in != stdin) fclose(in);
    if (out != stdout) fclose(out);
    return 0;
}

