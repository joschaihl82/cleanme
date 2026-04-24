#include <stdio.h>
#include <stdlib.h>

#define HEADER_SIZE 512

// Check if a buffer starts with gzip magic bytes
int is_gzip_header(unsigned char *b) {
    return b[0] == 0x1F && b[1] == 0x8B && b[2] == 0x08;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s input.cvd output_dir\n", argv[0]);
        return 1;
    }

    const char *cvd_path = argv[1];
    const char *out_dir  = argv[2];
    const char *tmp_gz   = "payload.tar.gz";

    FILE *fp = fopen(cvd_path, "rb");
    if (!fp) {
        perror("Unable to open input file");
        return 1;
    }

    // Skip the 512-byte header
    if (fseek(fp, HEADER_SIZE, SEEK_SET) != 0) {
        perror("fseek");
        fclose(fp);
        return 1;
    }

    // Read first bytes after header to detect gzip stream
    unsigned char hdr[3];
    if (fread(hdr, 1, 3, fp) != 3) {
        fprintf(stderr, "Could not read after header\n");
        fclose(fp);
        return 1;
    }

    if (!is_gzip_header(hdr)) {
        fprintf(stderr, "Error: Data after header is NOT a gzip stream.\n");
        fprintf(stderr, "Your file may be a different variant of CVD.\n");
        fclose(fp);
        return 1;
    }

    // Rewind 3 bytes so the full gzip stream is written out
    fseek(fp, -3, SEEK_CUR);

    FILE *out = fopen(tmp_gz, "wb");
    if (!out) {
        perror("Unable to create temporary gzip");
        fclose(fp);
        return 1;
    }

    // Copy remainder of file
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        fwrite(buf, 1, n, out);
    }

    fclose(out);
    fclose(fp);

    printf("Extracted gzip stream to: %s\n", tmp_gz);

    // Extract using tar
    char cmd[512];
    snprintf(cmd, sizeof(cmd),
             "mkdir -p '%s' && tar -xzf '%s' -C '%s'",
             out_dir, tmp_gz, out_dir);

    int r = system(cmd);
    if (r != 0) {
        fprintf(stderr, "tar extraction failed\n");
        return 1;
    }

    printf("Extraction successful into directory: %s\n", out_dir);
    return 0;
}

