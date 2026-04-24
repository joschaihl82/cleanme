// ciamail.c
#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/evp.h>

#include <readline/readline.h>
#include <readline/history.h>

/* Hardcoded Gmail user as requested */
#define HARDCODE_USER "josh.ricky.junior@gmail.com"

#define SMTP_SERVER "smtp.gmail.com"
#define SMTP_PORT   "465"
#define BUF_SIZE    8192

/* Duplicate readline result and add to history */
static char *readline_dup(const char *prompt) {
    char *line = readline(prompt);
    if (!line) return NULL;
    if (*line) add_history(line);
    return line;
}

/* Base64 encode using OpenSSL EVP_EncodeBlock (no newlines) */
static char *base64_encode(const char *input) {
    if (!input) return NULL;
    size_t in_len = strlen(input);
    size_t out_len = 4 * ((in_len + 2) / 3);
    char *out = (char *)malloc(out_len + 1);
    if (!out) return NULL;
    int written = EVP_EncodeBlock((unsigned char *)out, (const unsigned char *)input, (int)in_len);
    if (written < 0) { free(out); return NULL; }
    out[written] = '\0';
    return out;
}

/* Write a line terminated with CRLF over SSL */
static int ssl_write_line(SSL *ssl, const char *line) {
    if (!ssl || !line) return -1;
    size_t len = strlen(line);
    int n = SSL_write(ssl, line, (int)len);
    if (n <= 0) return -1;
    n = SSL_write(ssl, "\r\n", 2);
    return (n <= 0) ? -1 : 0;
}

/* Read SMTP response into buf (buflen bytes). Attempts to read all available bytes.
   Returns 0 on success, -1 on error. */
static int ssl_read_response(SSL *ssl, char *buf, size_t buflen) {
    if (!ssl || !buf || buflen == 0) return -1;
    size_t pos = 0;
    int n;

    /* Read at least once, then read while SSL_pending indicates more data */
    do {
        n = SSL_read(ssl, buf + pos, (int)(buflen - pos - 1));
        if (n <= 0) break;
        pos += (size_t)n;
        if (pos >= buflen - 1) break;
    } while (SSL_pending(ssl) > 0);

    if (pos == 0) return -1;
    buf[pos] = '\0';
    return 0;
}

/* Connect to host:port using TLS (implicit SSL on connect). Returns 0 on success.
   out_ssl and out_ctx must be freed by caller (SSL_free and SSL_CTX_free). */
static int connect_ssl(const char *host, const char *port, SSL **out_ssl, SSL_CTX **out_ctx, int *out_sock) {
    struct addrinfo hints, *res, *rp;
    int sock = -1;
    SSL_CTX *ctx = NULL;
    SSL *ssl = NULL;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, port, &hints, &res) != 0) {
        perror("getaddrinfo");
        return -1;
    }

    for (rp = res; rp != NULL; rp = rp->ai_next) {
        sock = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == -1) continue;
        if (connect(sock, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(sock);
        sock = -1;
    }
    freeaddrinfo(res);

    if (sock == -1) {
        fprintf(stderr, "Failed to connect to %s:%s\n", host, port);
        return -1;
    }

    /* Initialize OpenSSL (safe to call on older/newer versions) */
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();

    ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        fprintf(stderr, "SSL_CTX_new failed\n");
        close(sock);
        return -1;
    }

    ssl = SSL_new(ctx);
    if (!ssl) {
        fprintf(stderr, "SSL_new failed\n");
        SSL_CTX_free(ctx);
        close(sock);
        return -1;
    }

    /* SNI */
    if (!SSL_set_tlsext_host_name(ssl, host)) {
        /* non-fatal; continue */
    }

    if (!SSL_set_fd(ssl, sock)) {
        fprintf(stderr, "SSL_set_fd failed\n");
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        close(sock);
        return -1;
    }

    if (SSL_connect(ssl) <= 0) {
        fprintf(stderr, "SSL_connect failed\n");
        ERR_print_errors_fp(stderr);
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        close(sock);
        return -1;
    }

    *out_ssl = ssl;
    *out_ctx = ctx;
    *out_sock = sock;
    return 0;
}

/* Check that response begins with the expected 3-digit code */
static int expect_code(const char *resp, const char *code) {
    if (!resp || !code) return -1;
    return (strncmp(resp, code, 3) == 0) ? 0 : -1;
}

int main(int argc, char *argv[]) {
    char *recipient = NULL, *subject = NULL, *body = NULL;
    char *user = "josh.ricky.junior@gmail.com";
    char *pass = "Bl3fkj42";

    /* Prompt interactively for missing pieces */
    if (!recipient) recipient = readline_dup("Recipient email: ");
    if (!subject)   subject   = readline_dup("Subject: ");
    if (!body)      body      = readline_dup("Body (single line): ");


    /* Hardcode user as requested, but allow override via GMAIL_USER env if present */


    if (!recipient || !subject || !body || !user || !pass) {
        fprintf(stderr, "Input aborted or missing values.\n");
        goto cleanup_inputs;
    }

    SSL *ssl = NULL;
    SSL_CTX *ctx = NULL;
    int sock = -1;
    char buf[BUF_SIZE];

    if (connect_ssl(SMTP_SERVER, SMTP_PORT, &ssl, &ctx, &sock) != 0) {
        goto cleanup_inputs;
    }

    /* Read server greeting (220) */
    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "220") != 0) {
        fprintf(stderr, "Bad greeting: %s\n", buf);
        goto cleanup;
    }

    /* EHLO (server will reply with multi-line 250) */
    if (ssl_write_line(ssl, "EHLO localhost") != 0) goto cleanup;
    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "250") != 0) {
        fprintf(stderr, "EHLO failed: %s\n", buf);
        goto cleanup;
    }

    /* AUTH LOGIN */
    if (ssl_write_line(ssl, "AUTH LOGIN") != 0) goto cleanup;
    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "334") != 0) {
        fprintf(stderr, "AUTH LOGIN not accepted: %s\n", buf);
        goto cleanup;
    }

    char *b64user = base64_encode(user);
    if (!b64user) { fprintf(stderr, "Base64 encode failed\n"); goto cleanup; }
    if (ssl_write_line(ssl, b64user) != 0) { free(b64user); goto cleanup; }
    free(b64user);

    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "334") != 0) {
        fprintf(stderr, "Username prompt failed: %s\n", buf);
        goto cleanup;
    }

    char *b64pass = base64_encode(pass);
    if (!b64pass) { fprintf(stderr, "Base64 encode failed\n"); goto cleanup; }
    if (ssl_write_line(ssl, b64pass) != 0) { free(b64pass); goto cleanup; }
    free(b64pass);

    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "235") != 0) {
        fprintf(stderr, "Authentication failed: %s\n", buf);
        goto cleanup;
    }

    /* MAIL FROM */
    char mail_from[1024];
    snprintf(mail_from, sizeof(mail_from), "MAIL FROM:<%s>", user);
    if (ssl_write_line(ssl, mail_from) != 0) goto cleanup;
    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "250") != 0) {
        fprintf(stderr, "MAIL FROM failed: %s\n", buf);
        goto cleanup;
    }

    /* RCPT TO */
    char rcpt_to[1024];
    snprintf(rcpt_to, sizeof(rcpt_to), "RCPT TO:<%s>", recipient);
    if (ssl_write_line(ssl, rcpt_to) != 0) goto cleanup;
    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || (expect_code(buf, "250") != 0 && expect_code(buf, "251") != 0)) {
        fprintf(stderr, "RCPT TO failed: %s\n", buf);
        goto cleanup;
    }

    /* DATA */
    if (ssl_write_line(ssl, "DATA") != 0) goto cleanup;
    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "354") != 0) {
        fprintf(stderr, "DATA not accepted: %s\n", buf);
        goto cleanup;
    }

    /* Build headers and send message. Note: body is treated as a single line here.
       For multi-line bodies, you should handle CRLFs and dot-stuffing. */
    char header[4096];
    snprintf(header, sizeof(header),
             "To: %s\r\n"
             "From: %s\r\n"
             "Subject: %s\r\n"
             "MIME-Version: 1.0\r\n"
             "Content-Type: text/plain; charset=UTF-8\r\n"
             "\r\n",
             recipient, user, subject);

    if (SSL_write(ssl, header, (int)strlen(header)) <= 0) goto cleanup;

    /* Simple dot-stuffing for a single-line body that starts with '.' */
    if (body[0] == '.') {
        if (SSL_write(ssl, ".", 1) <= 0) goto cleanup;
    }
    if (SSL_write(ssl, body, (int)strlen(body)) <= 0) goto cleanup;
    if (SSL_write(ssl, "\r\n.\r\n", 5) <= 0) goto cleanup;

    if (ssl_read_response(ssl, buf, sizeof(buf)) != 0 || expect_code(buf, "250") != 0) {
        fprintf(stderr, "Message not accepted: %s\n", buf);
        goto cleanup;
    }

    /* QUIT */
    if (ssl_write_line(ssl, "QUIT") == 0) {
        ssl_read_response(ssl, buf, sizeof(buf)); /* usually 221 */
    }

    printf("Email sent successfully.\n");

cleanup:
    if (ssl) {
        SSL_shutdown(ssl);
        SSL_free(ssl);
    }
    if (ctx) SSL_CTX_free(ctx);
    if (sock != -1) close(sock);

    /* OpenSSL cleanup (older versions) */
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    EVP_cleanup();
    CRYPTO_cleanup_all_ex_data();
    ERR_free_strings();
#endif

cleanup_inputs:
    free(recipient);
    free(subject);
    free(body);
    return 0;
}
