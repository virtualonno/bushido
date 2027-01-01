/* Standalone PlayStation build helper for bushidoblade (strict ISO C99, zero external deps). */
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void die(const char *msg) {
    fprintf(stderr, "error: %s\n", msg);
    exit(1);
}

static void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static void *xrealloc(void *ptr, size_t n) {
    void *p = realloc(ptr, n ? n : 1);
    if (!p) die("out of memory");
    return p;
}

static inline uint16_t rd_u16le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t rd_u32le(const uint8_t *p) {
    return (uint32_t)p[0]
        | ((uint32_t)p[1] << 8)
        | ((uint32_t)p[2] << 16)
        | ((uint32_t)p[3] << 24);
}

static inline uint16_t rd_u16be(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static inline uint32_t rd_u32be(const uint8_t *p) {
    return ((uint32_t)p[0] << 24)
        | ((uint32_t)p[1] << 16)
        | ((uint32_t)p[2] << 8)
        | (uint32_t)p[3];
}

static inline void wr_u16le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
}

static inline void wr_u32le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xffu);
    p[1] = (uint8_t)((v >> 8) & 0xffu);
    p[2] = (uint8_t)((v >> 16) & 0xffu);
    p[3] = (uint8_t)((v >> 24) & 0xffu);
}

static inline void wr_u32be(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xffu);
    p[1] = (uint8_t)((v >> 16) & 0xffu);
    p[2] = (uint8_t)((v >> 8) & 0xffu);
    p[3] = (uint8_t)(v & 0xffu);
}

static uint8_t *read_file_all(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s for reading\n", path);
        exit(1);
    }
    size_t cap = 4096, len = 0;
    uint8_t *buf = (uint8_t *)xmalloc(cap + 1);
    for (;;) {
        if (len == cap) {
            cap *= 2;
            buf = (uint8_t *)xrealloc(buf, cap + 1);
        }
        size_t got = fread(buf + len, 1, cap - len, f);
        len += got;
        if (got == 0) {
            if (ferror(f)) {
                fclose(f);
                free(buf);
                fprintf(stderr, "error: read failed on %s\n", path);
                exit(1);
            }
            break;
        }
    }
    fclose(f);
    buf[len] = 0;
    *out_len = len;
    return buf;
}

static void write_file_all(const char *path, const void *data, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s for writing\n", path);
        exit(1);
    }
    if (len > 0 && fwrite(data, 1, len, f) != len) {
        fclose(f);
        fprintf(stderr, "error: write failed on %s\n", path);
        exit(1);
    }
    if (fclose(f) != 0) {
        fprintf(stderr, "error: close failed on %s\n", path);
        exit(1);
    }
}

static uint64_t parse_u64(const char *s) {
    if (!s) die("empty integer argument");
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) die("empty integer argument");
    char *end = NULL;
    int base = 10;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) base = 16;
    unsigned long long v = strtoull(s, &end, base);
    if (!end) die("invalid integer");
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
    if (*end != '\0') {
        fprintf(stderr, "error: invalid integer: %s\n", s);
        exit(1);
    }
    return (uint64_t)v;
}

/* FIPS 180-4 SHA-256 */
typedef struct {
    uint32_t h[8];
    uint64_t bits;
    uint8_t buf[64];
    size_t len;
} Sha256Ctx;

static const uint32_t SHA256_K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static inline uint32_t rotr32(uint32_t x, unsigned n) {
    return (x >> n) | (x << (32u - n));
}

static void sha256_init(Sha256Ctx *c) {
    c->h[0] = 0x6a09e667u; c->h[1] = 0xbb67ae85u;
    c->h[2] = 0x3c6ef372u; c->h[3] = 0xa54ff53au;
    c->h[4] = 0x510e527fu; c->h[5] = 0x9b05688cu;
    c->h[6] = 0x1f83d9abu; c->h[7] = 0x5be0cd19u;
    c->bits = 0;
    c->len = 0;
}

static void sha256_block(Sha256Ctx *c, const uint8_t b[64]) {
    uint32_t w[64];
    int i;
    for (i = 0; i < 16; i++) w[i] = rd_u32be(b + i * 4);
    for (i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = c->h[0], bb = c->h[1], cc = c->h[2], d = c->h[3];
    uint32_t e = c->h[4], f = c->h[5], g = c->h[6], h = c->h[7];
    for (i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + SHA256_K[i] + w[i];
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & bb) ^ (a & cc) ^ (bb & cc);
        uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = cc; cc = bb; bb = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += bb; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}

static void sha256_update(Sha256Ctx *c, const uint8_t *data, size_t len) {
    c->bits += (uint64_t)len * 8u;
    while (len > 0) {
        size_t take = 64 - c->len;
        if (take > len) take = len;
        memcpy(c->buf + c->len, data, take);
        c->len += take;
        data += take;
        len -= take;
        if (c->len == 64) {
            sha256_block(c, c->buf);
            c->len = 0;
        }
    }
}

static void sha256_final_hex(Sha256Ctx *c, char out[65]) {
    static const char HEX[17] = "0123456789abcdef";
    uint64_t bits = c->bits;
    uint8_t pad = 0x80u;
    sha256_update(c, &pad, 1);
    uint8_t zero = 0;
    while (c->len != 56) sha256_update(c, &zero, 1);
    uint8_t len_be[8];
    wr_u32be(len_be, (uint32_t)(bits >> 32));
    wr_u32be(len_be + 4, (uint32_t)(bits & 0xffffffffu));
    sha256_update(c, len_be, 8);
    for (int i = 0; i < 8; i++) {
        uint32_t v = c->h[i];
        for (int j = 7; j >= 0; j--) {
            out[i * 8 + (7 - j)] = HEX[(v >> (j * 4)) & 0xfu];
        }
    }
    out[64] = '\0';
}

static void sha256_bytes(const uint8_t *data, size_t len, char out[65]) {
    Sha256Ctx c;
    sha256_init(&c);
    sha256_update(&c, data, len);
    sha256_final_hex(&c, out);
}

static void sha256_file(const char *path, char out[65]) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "error: cannot open %s for sha256\n", path);
        exit(1);
    }
    Sha256Ctx c;
    sha256_init(&c);
    uint8_t buf[16384];
    for (;;) {
        size_t got = fread(buf, 1, sizeof(buf), f);
        if (got > 0) sha256_update(&c, buf, got);
        if (got < sizeof(buf)) {
            if (ferror(f)) {
                fclose(f);
                fprintf(stderr, "error: read failed on %s\n", path);
                exit(1);
            }
            break;
        }
    }
    fclose(f);
    sha256_final_hex(&c, out);
}

static int hex_eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static void format_elem(char *dst, size_t cap, uint32_t v, int w, int is_signed, int lang, int upper_hex) {
    if (lang == 2) {
        if (w == 1) snprintf(dst, cap, "$%02X", v & 0xffu);
        else if (w == 2) snprintf(dst, cap, "$%04X", v & 0xffffu);
        else snprintf(dst, cap, "$%08X", v);
        return;
    }
    if (is_signed) {
        if (w == 1) {
            int32_t sv = (v >= 128u) ? (int32_t)v - 256 : (int32_t)v;
            snprintf(dst, cap, "%ld", (long)sv);
        } else if (w == 2) {
            int32_t sv = (v >= 32768u) ? (int32_t)v - 65536 : (int32_t)v;
            snprintf(dst, cap, "%ld", (long)sv);
        } else if (v == 0x80000000u) {
            snprintf(dst, cap, "%s", lang == 0 ? "(-2147483647 - 1)" : "-2147483648");
        } else {
            int32_t sv = (int32_t)v;
            snprintf(dst, cap, "%ld", (long)sv);
        }
        return;
    }
    if (w == 1) snprintf(dst, cap, upper_hex ? "0x%02X" : "0x%02x", v & 0xffu);
    else if (w == 2) snprintf(dst, cap, upper_hex ? "0x%04X" : "0x%04x", v & 0xffffu);
    else snprintf(dst, cap, upper_hex ? "0x%08X" : "0x%08x", v);
}

/* Emit a raw binary buffer as a C or assembly initializer include file.
 * style: "gnu"     (lowercase hex, 16 cols, trailing commas, signed i8/i16/i32) or
 *        "compact" (uppercase hex, width-scaled cols 16/8/4, separator commas only). */
static void emit_data_array(const uint8_t *buf, size_t n, const char *layout, const char *style, const char *out_path) {
    char base[256];
    size_t rows = 0;
    const char *rp = strstr(layout, ", rows of ");
    if (rp) {
        size_t blen = (size_t)(rp - layout);
        if (blen >= sizeof(base)) blen = sizeof(base) - 1;
        memcpy(base, layout, blen);
        base[blen] = '\0';
        rows = (size_t)parse_u64(rp + 10);
    } else {
        snprintf(base, sizeof(base), "%s", layout);
    }

    int compact = (style && strcmp(style, "compact") == 0);
    int lang = 0; /* 0=c, 1=gnu-asm, 2=dollar-asm */
    const char *p = base;
    if (strncmp(p, "asm_dollar ", 11) == 0) {
        lang = 2;
        p += 11;
    } else if (strncmp(p, "asm ", 4) == 0) {
        lang = 1;
        p += 4;
    } else if (strncmp(p, "c ", 2) == 0) {
        lang = 0;
        p += 2;
    } else if (strncmp(p, "u8", 2) == 0 || strncmp(p, "i8", 2) == 0 || strncmp(p, "s8", 2) == 0
            || strncmp(p, "u16", 3) == 0 || strncmp(p, "i16", 3) == 0 || strncmp(p, "s16", 3) == 0
            || strncmp(p, "u32", 3) == 0 || strncmp(p, "i32", 3) == 0 || strncmp(p, "s32", 3) == 0) {
        lang = 0;
    } else {
        lang = 1;
    }

    int w = 1, is_signed = 0, big_endian = (strstr(base, "big-endian") != NULL);
    if (strstr(p, "u16") || strstr(p, "i16") || strstr(p, "s16")) w = 2;
    else if (strstr(p, "u32") || strstr(p, "i32") || strstr(p, "s32")) w = 4;
    if (!compact && (strstr(p, "i8") || strstr(p, "i16") || strstr(p, "i32"))) is_signed = 1;

    size_t cnt = n / (size_t)w;
    size_t cols = compact ? (w == 1 ? 16u : (w == 2 ? 8u : 4u)) : 16u;
    FILE *out = fopen(out_path, "wb");
    if (!out) {
        fprintf(stderr, "error: cannot open %s for writing\n", out_path);
        exit(1);
    }

    char tok[32];
    if (lang == 0 && rows > 0) {
        for (size_t r = 0; r < cnt; r += rows) {
            fputs("    { ", out);
            for (size_t j = 0; j < rows && r + j < cnt; j++) {
                size_t off = (r + j) * (size_t)w;
                uint32_t v = (w == 1) ? buf[off]
                    : (w == 2) ? (big_endian ? rd_u16be(buf + off) : rd_u16le(buf + off))
                    : (big_endian ? rd_u32be(buf + off) : rd_u32le(buf + off));
                format_elem(tok, sizeof(tok), v, w, is_signed, lang, compact);
                fprintf(out, "%s%s", j ? ", " : "", tok);
            }
            if (compact) fprintf(out, " }%s\n", (r + rows < cnt) ? "," : "");
            else fputs(" },\n", out);
        }
    } else if (lang == 0) {
        for (size_t i = 0; i < cnt; i += cols) {
            fputs("    ", out);
            for (size_t j = 0; j < cols && i + j < cnt; j++) {
                size_t off = (i + j) * (size_t)w;
                uint32_t v = (w == 1) ? buf[off]
                    : (w == 2) ? (big_endian ? rd_u16be(buf + off) : rd_u16le(buf + off))
                    : (big_endian ? rd_u32be(buf + off) : rd_u32le(buf + off));
                format_elem(tok, sizeof(tok), v, w, is_signed, lang, compact);
                if (compact) fprintf(out, "%s%s", j ? ", " : "", tok);
                else fprintf(out, "%s%s,", j ? " " : "", tok);
            }
            if (compact) fprintf(out, "%s\n", (i + cols < cnt) ? "," : "");
            else fputc('\n', out);
        }
    } else {
        const char *dir = (lang == 2)
            ? (w == 1 ? "db" : (w == 2 ? "dh" : "dw"))
            : (w == 1 ? ".byte" : (w == 2 ? ".half" : ".word"));
        for (size_t i = 0; i < cnt; i += cols) {
            fprintf(out, "\t%s\t", dir);
            for (size_t j = 0; j < cols && i + j < cnt; j++) {
                size_t off = (i + j) * (size_t)w;
                uint32_t v = (w == 1) ? buf[off]
                    : (w == 2) ? (big_endian ? rd_u16be(buf + off) : rd_u16le(buf + off))
                    : (big_endian ? rd_u32be(buf + off) : rd_u32le(buf + off));
                format_elem(tok, sizeof(tok), v, w, is_signed, lang, compact);
                fprintf(out, "%s%s", j ? ", " : "", tok);
            }
            fputc('\n', out);
        }
    }
    if (fclose(out) != 0) die("close output failed");
}

static int build_tool_common_dispatch(int argc, char **argv) {
    if (argc < 2) return -1;
    if (strcmp(argv[1], "sha256") == 0) {
        if (argc != 3) die("usage: build_tool sha256 <file>");
        char hex[65];
        sha256_file(argv[2], hex);
        printf("%s\n", hex);
        return 0;
    }
    if (strcmp(argv[1], "verify-sha256") == 0) {
        if (argc != 4) die("usage: build_tool verify-sha256 <expected> <file>");
        char hex[65];
        sha256_file(argv[3], hex);
        if (!hex_eq_ci(hex, argv[2])) {
            fprintf(stderr, "error: %s sha256 %s != %s\n", argv[3], hex, argv[2]);
            return 1;
        }
        return 0;
    }
    if (strcmp(argv[1], "slice") == 0) {
        if (argc != 6 && argc != 7) {
            die("usage: build_tool slice <in> <offset> <length> <out> [expected_sha256]");
        }
        size_t in_len = 0;
        uint8_t *in_buf = read_file_all(argv[2], &in_len);
        uint64_t off = parse_u64(argv[3]);
        uint64_t sz = parse_u64(argv[4]);
        if (off > (uint64_t)in_len || sz > (uint64_t)in_len - off) {
            free(in_buf);
            fprintf(stderr, "error: slice [%llu..+%llu] out of bounds (%zu)\n",
                (unsigned long long)off, (unsigned long long)sz, in_len);
            return 1;
        }
        if (argc == 7) {
            char hex[65];
            sha256_bytes(in_buf + (size_t)off, (size_t)sz, hex);
            if (!hex_eq_ci(hex, argv[6])) {
                free(in_buf);
                fprintf(stderr, "error: slice sha256 %s != %s\n", hex, argv[6]);
                return 1;
            }
        }
        write_file_all(argv[5], in_buf + (size_t)off, (size_t)sz);
        free(in_buf);
        return 0;
    }
    if (strcmp(argv[1], "emit-array") == 0) {
        if (argc != 5 && argc != 6) {
            die("usage: build_tool emit-array <raw> <out> <layout> [gnu|compact]");
        }
        size_t len = 0;
        uint8_t *buf = read_file_all(argv[2], &len);
        emit_data_array(buf, len, argv[4], argc == 6 ? argv[5] : "gnu", argv[3]);
        free(buf);
        return 0;
    }
    return -1;
}

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#elif _WIN32_WINNT < 0x0600
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#ifdef _WIN32
typedef CRITICAL_SECTION BtMutex;
typedef CONDITION_VARIABLE BtCond;
static void bt_mutex_init(BtMutex *m) { InitializeCriticalSection(m); }
static void bt_mutex_lock(BtMutex *m) { EnterCriticalSection(m); }
static void bt_mutex_unlock(BtMutex *m) { LeaveCriticalSection(m); }
static void bt_mutex_destroy(BtMutex *m) { DeleteCriticalSection(m); }
static void bt_cond_init(BtCond *c) { InitializeConditionVariable(c); }
static void bt_cond_wait(BtCond *c, BtMutex *m) { SleepConditionVariableCS(c, m, INFINITE); }
static void bt_cond_broadcast(BtCond *c) { WakeAllConditionVariable(c); }
static void bt_cond_destroy(BtCond *c) { (void)c; }
#else
typedef pthread_mutex_t BtMutex;
typedef pthread_cond_t BtCond;
static void bt_mutex_init(BtMutex *m) { pthread_mutex_init(m, NULL); }
static void bt_mutex_lock(BtMutex *m) { pthread_mutex_lock(m); }
static void bt_mutex_unlock(BtMutex *m) { pthread_mutex_unlock(m); }
static void bt_mutex_destroy(BtMutex *m) { pthread_mutex_destroy(m); }
static void bt_cond_init(BtCond *c) { pthread_cond_init(c, NULL); }
static void bt_cond_wait(BtCond *c, BtMutex *m) { pthread_cond_wait(c, m); }
static void bt_cond_broadcast(BtCond *c) { pthread_cond_broadcast(c); }
static void bt_cond_destroy(BtCond *c) { pthread_cond_destroy(c); }
#endif

static int bt_detect_jobs(void) {
    const char *env = getenv("JOBS");
    int n = 0;
    if (env && *env) {
        n = atoi(env);
        if (n > 0) return n > 64 ? 64 : n;
    }
#ifdef _WIN32
    {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        n = (int)si.dwNumberOfProcessors;
    }
#else
    {
        long v = sysconf(_SC_NPROCESSORS_ONLN);
        if (v > 0) n = (int)v;
    }
#endif
    if (n < 1) n = 4;
    if (n > 64) n = 64;
    return n;
}

typedef int (*BtPoolFn)(size_t idx, void *ctx);

typedef struct {
    BtMutex lock;
    size_t next;
    size_t count;
    int failed;
    BtPoolFn fn;
    void *ctx;
} BtPool;

#ifdef _WIN32
static DWORD WINAPI bt_pool_worker(LPVOID arg) {
    BtPool *p = (BtPool *)arg;
    for (;;) {
        size_t idx;
        bt_mutex_lock(&p->lock);
        if (p->failed || p->next >= p->count) {
            bt_mutex_unlock(&p->lock);
            break;
        }
        idx = p->next++;
        bt_mutex_unlock(&p->lock);
        if (p->fn(idx, p->ctx) != 0) {
            bt_mutex_lock(&p->lock);
            p->failed = 1;
            bt_mutex_unlock(&p->lock);
            break;
        }
    }
    return 0;
}
#else
static void *bt_pool_worker(void *arg) {
    BtPool *p = (BtPool *)arg;
    for (;;) {
        size_t idx;
        bt_mutex_lock(&p->lock);
        if (p->failed || p->next >= p->count) {
            bt_mutex_unlock(&p->lock);
            break;
        }
        idx = p->next++;
        bt_mutex_unlock(&p->lock);
        if (p->fn(idx, p->ctx) != 0) {
            bt_mutex_lock(&p->lock);
            p->failed = 1;
            bt_mutex_unlock(&p->lock);
            break;
        }
    }
    return NULL;
}
#endif

static int bt_run_pool(int jobs, size_t count, BtPoolFn fn, void *ctx) {
    if (count == 0) return 0;
    if (jobs <= 1 || count == 1) {
        for (size_t i = 0; i < count; i++) {
            if (fn(i, ctx) != 0) return 1;
        }
        return 0;
    }
    size_t nth = (size_t)jobs;
    if (nth > count) nth = count;
    if (nth > 64u) nth = 64u;
    BtPool pool;
    bt_mutex_init(&pool.lock);
    pool.next = 0;
    pool.count = count;
    pool.failed = 0;
    pool.fn = fn;
    pool.ctx = ctx;
#ifdef _WIN32
    HANDLE hs[64];
    size_t started = 0;
    for (size_t i = 0; i < nth; i++) {
        hs[i] = CreateThread(NULL, 0, bt_pool_worker, &pool, 0, NULL);
        if (!hs[i]) {
            bt_mutex_lock(&pool.lock);
            pool.failed = 1;
            bt_mutex_unlock(&pool.lock);
            break;
        }
        started++;
    }
    if (started > 0) {
        WaitForMultipleObjects((DWORD)started, hs, TRUE, INFINITE);
        for (size_t i = 0; i < started; i++) CloseHandle(hs[i]);
    }
#else
    pthread_t ts[64];
    size_t started = 0;
    for (size_t i = 0; i < nth; i++) {
        if (pthread_create(&ts[i], NULL, bt_pool_worker, &pool) != 0) {
            bt_mutex_lock(&pool.lock);
            pool.failed = 1;
            bt_mutex_unlock(&pool.lock);
            break;
        }
        started++;
    }
    for (size_t i = 0; i < started; i++) pthread_join(ts[i], NULL);
#endif
    bt_mutex_destroy(&pool.lock);
    return pool.failed ? 1 : 0;
}

static void bt_to_native_path(const char *in, char *out, size_t cap) {
    size_t n = strlen(in);
    if (n + 1u > cap) die("path too long");
    for (size_t i = 0; i <= n; i++) {
#ifdef _WIN32
        out[i] = (in[i] == '/') ? '\\' : in[i];
#else
        out[i] = in[i];
#endif
    }
}

static int bt_file_exists(const char *path) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
#endif
}

static int bt_dir_exists(const char *path) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

static uint64_t bt_file_size(const char *path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &d)) return 0;
    return ((uint64_t)d.nFileSizeHigh << 32) | (uint64_t)d.nFileSizeLow;
#else
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return (uint64_t)st.st_size;
#endif
}

static int bt_mkdir_p(const char *path) {
    char buf[4096];
    size_t n = strlen(path);
    if (n == 0 || n + 1u >= sizeof(buf)) return 0;
    memcpy(buf, path, n + 1u);
    while (n > 1u && (buf[n - 1u] == '/' || buf[n - 1u] == '\\')) {
        if (n == 3u && buf[1] == ':') break;
        buf[--n] = '\0';
    }
    for (size_t i = 1; i <= n; i++) {
        if (buf[i] == '/' || buf[i] == '\\' || buf[i] == '\0') {
            if (i == 2u && buf[1] == ':') continue;
            char saved = buf[i];
            buf[i] = '\0';
            if (buf[0] != '\0' && !bt_dir_exists(buf)) {
#ifdef _WIN32
                if (!CreateDirectoryA(buf, NULL)) {
                    DWORD e = GetLastError();
                    if (e != ERROR_ALREADY_EXISTS && !bt_dir_exists(buf)) return 0;
                }
#else
                if (mkdir(buf, 0755) != 0 && errno != EEXIST && !bt_dir_exists(buf)) return 0;
#endif
            }
            buf[i] = saved;
        }
    }
    return 1;
}

static void bt_rm_rf(const char *path) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(path);
    if (a == INVALID_FILE_ATTRIBUTES) return;
    if ((a & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        if (a & FILE_ATTRIBUTE_READONLY) SetFileAttributesA(path, a & ~FILE_ATTRIBUTE_READONLY);
        DeleteFileA(path);
        return;
    }
    char pat[4096];
    snprintf(pat, sizeof(pat), "%s\\*", path);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
            char sub[4096];
            snprintf(sub, sizeof(sub), "%s\\%s", path, fd.cFileName);
            bt_rm_rf(sub);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryA(path);
#else
    struct stat st;
    if (lstat(path, &st) != 0) return;
    if (!S_ISDIR(st.st_mode)) {
        unlink(path);
        return;
    }
    DIR *d = opendir(path);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
            char sub[4096];
            snprintf(sub, sizeof(sub), "%s/%s", path, e->d_name);
            bt_rm_rf(sub);
        }
        closedir(d);
    }
    rmdir(path);
#endif
}

static int bt_copy_file(const char *src, const char *dst) {
#ifdef _WIN32
    return CopyFileA(src, dst, FALSE) != 0;
#else
    FILE *fi = fopen(src, "rb");
    if (!fi) return 0;
    FILE *fo = fopen(dst, "wb");
    if (!fo) { fclose(fi); return 0; }
    uint8_t buf[65536];
    int ok = 1;
    for (;;) {
        size_t g = fread(buf, 1u, sizeof(buf), fi);
        if (g > 0u && fwrite(buf, 1u, g, fo) != g) { ok = 0; break; }
        if (g < sizeof(buf)) {
            if (ferror(fi)) ok = 0;
            break;
        }
    }
    fclose(fi);
    if (fclose(fo) != 0) ok = 0;
    return ok;
#endif
}

static int bt_link_or_copy(const char *src, const char *dst) {
#ifdef _WIN32
    DeleteFileA(dst);
    if (CreateHardLinkA(dst, src, NULL)) return 1;
    return CopyFileA(src, dst, FALSE) != 0;
#else
    unlink(dst);
    if (link(src, dst) == 0) return 1;
    return bt_copy_file(src, dst);
#endif
}

static int bt_rename_replace(const char *src, const char *dst) {
#ifdef _WIN32
    return MoveFileExA(src, dst, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(src, dst) == 0;
#endif
}

static int bt_name_eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int bt_find_file_walk(
    const char *dir,
    const char *const *names,
    size_t nnames,
    const char *want_sha,
    char *out_path,
    size_t out_cap,
    char *wrong,
    size_t wrong_cap
) {
#ifdef _WIN32
    char pat[4096];
    snprintf(pat, sizeof(pat), "%s\\*", dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
        char sub[4096];
        snprintf(sub, sizeof(sub), "%s/%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (bt_find_file_walk(sub, names, nnames, want_sha, out_path, out_cap, wrong, wrong_cap)) {
                FindClose(h);
                return 1;
            }
        } else {
            int hit = 0;
            for (size_t i = 0; i < nnames; i++) {
                if (bt_name_eq_ci(fd.cFileName, names[i])) { hit = 1; break; }
            }
            if (hit) {
                char got[65];
                sha256_file(sub, got);
                if (hex_eq_ci(got, want_sha)) {
                    snprintf(out_path, out_cap, "%s", sub);
                    FindClose(h);
                    return 1;
                }
                if (wrong && wrong_cap > 0u) {
                    size_t cur = strlen(wrong);
                    if (cur + 128u < wrong_cap) {
                        snprintf(wrong + cur, wrong_cap - cur, " %.256s(%.64s)", sub, got);
                    }
                }
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return 0;
#else
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char sub[4096];
        snprintf(sub, sizeof(sub), "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(sub, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            if (bt_find_file_walk(sub, names, nnames, want_sha, out_path, out_cap, wrong, wrong_cap)) {
                closedir(d);
                return 1;
            }
        } else if (S_ISREG(st.st_mode)) {
            int hit = 0;
            for (size_t i = 0; i < nnames; i++) {
                if (bt_name_eq_ci(e->d_name, names[i])) { hit = 1; break; }
            }
            if (hit) {
                char got[65];
                sha256_file(sub, got);
                if (hex_eq_ci(got, want_sha)) {
                    snprintf(out_path, out_cap, "%s", sub);
                    closedir(d);
                    return 1;
                }
                if (wrong && wrong_cap > 0u) {
                    size_t cur = strlen(wrong);
                    if (cur + 128u < wrong_cap) {
                        snprintf(wrong + cur, wrong_cap - cur, " %.256s(%.64s)", sub, got);
                    }
                }
            }
        }
    }
    closedir(d);
    return 0;
#endif
}

#ifdef _WIN32
static BtMutex g_bt_spawn_lock;
static int g_bt_spawn_lock_ready = 0;
static char **g_bt_base_env = NULL;
static size_t g_bt_base_env_len = 0u;
static size_t g_bt_base_env_bytes = 0u;

static int bt_env_key_eq_ci(const char *entry, const char *key) {
    size_t klen = strlen(key);
    for (size_t i = 0; i < klen; i++) {
        if (tolower((unsigned char)entry[i]) != tolower((unsigned char)key[i])) return 0;
    }
    return entry[klen] == '=';
}

static int bt_win_env_cmp_str(const char *sa, const char *sb) {
    while (*sa && *sb) {
        int ca = (*sa == '=') ? 0 : toupper((unsigned char)*sa);
        int cb = (*sb == '=') ? 0 : toupper((unsigned char)*sb);
        if (ca != cb) return ca - cb;
        if (*sa == '=' && *sb == '=') break;
        sa++;
        sb++;
    }
    return strcmp(sa, sb);
}

static int bt_win_env_cmp(const void *a, const void *b) {
    return bt_win_env_cmp_str(*(const char *const *)a, *(const char *const *)b);
}

static void bt_spawn_init(void) {
    if (g_bt_spawn_lock_ready) return;
    bt_mutex_init(&g_bt_spawn_lock);
    g_bt_spawn_lock_ready = 1;
    LPCH raw = GetEnvironmentStringsA();
    if (!raw) return;
    size_t n = 0u, cap = 64u, total = 0u;
    char **items = (char **)xmalloc(cap * sizeof(char *));
    const char *p = raw;
    while (*p) {
        size_t elen = strlen(p);
        int drop = bt_env_key_eq_ci(p, "C_INCLUDE_PATH")
            || bt_env_key_eq_ci(p, "CPLUS_INCLUDE_PATH")
            || bt_env_key_eq_ci(p, "GCC_EXEC_PREFIX")
            || bt_env_key_eq_ci(p, "COMPILER_PATH")
            || bt_env_key_eq_ci(p, "SN_PATH")
            || bt_env_key_eq_ci(p, "PSYQ_PATH");
        if (!drop) {
            if (n == cap) {
                cap *= 2u;
                items = (char **)xrealloc(items, cap * sizeof(char *));
            }
            char *copy = (char *)xmalloc(elen + 1u);
            memcpy(copy, p, elen + 1u);
            items[n++] = copy;
            total += elen + 1u;
        }
        p += elen + 1u;
    }
    FreeEnvironmentStringsA(raw);
    if (n > 1u) qsort(items, n, sizeof(char *), bt_win_env_cmp);
    g_bt_base_env = items;
    g_bt_base_env_len = n;
    g_bt_base_env_bytes = total;
}

static void bt_win_append_quoted(char **buf, size_t *len, size_t *cap, const char *arg) {
    int need_q = (*arg == '\0');
    for (const char *p = arg; *p; p++) {
        if (*p == ' ' || *p == '\t' || *p == '"' || *p == '\n') { need_q = 1; break; }
    }
    size_t extra = strlen(arg) * 2u + 8u;
    if (*len + extra >= *cap) {
        *cap = (*cap ? *cap * 2u : 512u) + extra;
        *buf = (char *)xrealloc(*buf, *cap);
    }
    if (*len > 0u) (*buf)[(*len)++] = ' ';
    if (!need_q) {
        size_t alen = strlen(arg);
        memcpy(*buf + *len, arg, alen);
        *len += alen;
        (*buf)[*len] = '\0';
        return;
    }
    (*buf)[(*len)++] = '"';
    size_t bs = 0;
    for (const char *p = arg; *p; p++) {
        if (*p == '\\') {
            bs++;
        } else if (*p == '"') {
            for (size_t k = 0; k < bs * 2u + 1u; k++) (*buf)[(*len)++] = '\\';
            (*buf)[(*len)++] = '"';
            bs = 0;
        } else {
            for (size_t k = 0; k < bs; k++) (*buf)[(*len)++] = '\\';
            (*buf)[(*len)++] = *p;
            bs = 0;
        }
    }
    for (size_t k = 0; k < bs * 2u; k++) (*buf)[(*len)++] = '\\';
    (*buf)[(*len)++] = '"';
    (*buf)[*len] = '\0';
}

static char *bt_win_build_env(const char *tmpdir) {
    if (!g_bt_spawn_lock_ready) bt_spawn_init();
    if (!g_bt_base_env) return NULL;
    char extras[3][4200];
    size_t n_ext = 0u, ext_bytes = 0u;
    if (tmpdir) {
        static const char *const ks[3] = { "TEMP", "TMP", "TMPDIR" };
        for (int i = 0; i < 3; i++) {
            int klen = snprintf(extras[n_ext], sizeof(extras[n_ext]), "%s=%s", ks[i], tmpdir);
            if (klen > 0) {
                ext_bytes += (size_t)klen + 1u;
                n_ext++;
            }
        }
    }
    char *out = (char *)xmalloc(g_bt_base_env_bytes + ext_bytes + 2u);
    size_t pos = 0u, bi = 0u, ei = 0u;
    while (bi < g_bt_base_env_len || ei < n_ext) {
        if (bi < g_bt_base_env_len && tmpdir
            && (bt_env_key_eq_ci(g_bt_base_env[bi], "TEMP")
                || bt_env_key_eq_ci(g_bt_base_env[bi], "TMP")
                || bt_env_key_eq_ci(g_bt_base_env[bi], "TMPDIR"))) {
            bi++;
            continue;
        }
        const char *pick;
        if (ei >= n_ext) {
            pick = g_bt_base_env[bi++];
        } else if (bi >= g_bt_base_env_len) {
            pick = extras[ei++];
        } else if (bt_win_env_cmp_str(g_bt_base_env[bi], extras[ei]) <= 0) {
            pick = g_bt_base_env[bi++];
        } else {
            pick = extras[ei++];
        }
        size_t l = strlen(pick) + 1u;
        memcpy(out + pos, pick, l);
        pos += l;
    }
    out[pos] = '\0';
    return out;
}

static int bt_spawn(
    const char *const *argv,
    const char *cwd,
    const char *tmpdir,
    const char *stdout_path,
    const char *stderr_path
) {
    char *cmdline = NULL;
    size_t clen = 0u, ccap = 0u;
    for (size_t i = 0; argv[i]; i++) bt_win_append_quoted(&cmdline, &clen, &ccap, argv[i]);
    char *envblk = bt_win_build_env(tmpdir);
    char ncwd_buf[4096];
    const char *ncwd = NULL;
    if (cwd && *cwd) {
        bt_to_native_path(cwd, ncwd_buf, sizeof(ncwd_buf));
        ncwd = ncwd_buf;
    }
    SECURITY_ATTRIBUTES sa;
    memset(&sa, 0, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    STARTUPINFOEXA siex;
    PROCESS_INFORMATION pi;
    memset(&siex, 0, sizeof(siex));
    memset(&pi, 0, sizeof(pi));
    siex.StartupInfo.cb = sizeof(siex);
    int use_std = (stdout_path != NULL || stderr_path != NULL);
    HANDLE h_out = INVALID_HANDLE_VALUE;
    HANDLE h_err = INVALID_HANDLE_VALUE;
    HANDLE h_in = INVALID_HANDLE_VALUE;
    int close_err = 0;
    BOOL ok = FALSE;

    if (use_std) {
        siex.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
        h_in = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (stdout_path) {
            const char *op = (*stdout_path) ? stdout_path : "NUL";
            h_out = CreateFileA(op, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        } else {
            h_out = GetStdHandle(STD_OUTPUT_HANDLE);
        }
        if (stderr_path) {
            if (stdout_path && *stdout_path && strcmp(stdout_path, stderr_path) == 0 && h_out != INVALID_HANDLE_VALUE) {
                if (DuplicateHandle(GetCurrentProcess(), h_out, GetCurrentProcess(), &h_err, 0, TRUE, DUPLICATE_SAME_ACCESS)) {
                    close_err = 1;
                } else {
                    h_err = h_out;
                }
            } else {
                const char *ep = (*stderr_path) ? stderr_path : "NUL";
                h_err = CreateFileA(ep, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                close_err = (h_err != INVALID_HANDLE_VALUE);
            }
        } else {
            h_err = GetStdHandle(STD_ERROR_HANDLE);
        }
        siex.StartupInfo.hStdInput = h_in;
        siex.StartupInfo.hStdOutput = h_out;
        siex.StartupInfo.hStdError = h_err;

        HANDLE hlist[3];
        DWORD nh = 0u;
        if (h_in != INVALID_HANDLE_VALUE && h_in != NULL) hlist[nh++] = h_in;
        if (h_out != INVALID_HANDLE_VALUE && h_out != NULL && (nh == 0u || hlist[0] != h_out)) hlist[nh++] = h_out;
        if (h_err != INVALID_HANDLE_VALUE && h_err != NULL) {
            int dup = 0;
            for (DWORD k = 0; k < nh; k++) if (hlist[k] == h_err) { dup = 1; break; }
            if (!dup) hlist[nh++] = h_err;
        }
        SIZE_T attr_sz = 0u;
        InitializeProcThreadAttributeList(NULL, 1u, 0u, &attr_sz);
        LPPROC_THREAD_ATTRIBUTE_LIST alist = attr_sz ? (LPPROC_THREAD_ATTRIBUTE_LIST)xmalloc(attr_sz) : NULL;
        if (alist && nh > 0u
            && InitializeProcThreadAttributeList(alist, 1u, 0u, &attr_sz)
            && UpdateProcThreadAttribute(
                alist, 0u, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                hlist, (SIZE_T)nh * sizeof(HANDLE), NULL, NULL)) {
            siex.lpAttributeList = alist;
            ok = CreateProcessA(
                NULL, cmdline, NULL, NULL, TRUE,
                EXTENDED_STARTUPINFO_PRESENT, envblk, ncwd, &siex.StartupInfo, &pi);
            DeleteProcThreadAttributeList(alist);
            free(alist);
        } else {
            if (alist) free(alist);
            siex.StartupInfo.cb = sizeof(STARTUPINFOA);
            bt_mutex_lock(&g_bt_spawn_lock);
            ok = CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, 0u, envblk, ncwd, &siex.StartupInfo, &pi);
            bt_mutex_unlock(&g_bt_spawn_lock);
        }
    } else {
        siex.StartupInfo.cb = sizeof(STARTUPINFOA);
        ok = CreateProcessA(NULL, cmdline, NULL, NULL, FALSE, 0u, envblk, ncwd, &siex.StartupInfo, &pi);
    }
    if (h_in != INVALID_HANDLE_VALUE) CloseHandle(h_in);
    if (close_err && h_err != INVALID_HANDLE_VALUE) CloseHandle(h_err);
    if (stdout_path && h_out != INVALID_HANDLE_VALUE) CloseHandle(h_out);

    free(envblk);
    free(cmdline);
    if (!ok) return 127;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)code;
}
#else
static void bt_spawn_init(void) {}

static int bt_spawn(
    const char *const *argv,
    const char *cwd,
    const char *tmpdir,
    const char *stdout_path,
    const char *stderr_path
) {
    pid_t pid = fork();
    if (pid < 0) return 127;
    if (pid == 0) {
        if (cwd && chdir(cwd) != 0) _exit(127);
        unsetenv("C_INCLUDE_PATH");
        unsetenv("CPLUS_INCLUDE_PATH");
        unsetenv("GCC_EXEC_PREFIX");
        unsetenv("COMPILER_PATH");
        unsetenv("SN_PATH");
        unsetenv("PSYQ_PATH");
        if (tmpdir) {
            setenv("TMP", tmpdir, 1);
            setenv("TEMP", tmpdir, 1);
            setenv("TMPDIR", tmpdir, 1);
        }
        if (stdout_path) {
            const char *op = (*stdout_path) ? stdout_path : "/dev/null";
            int fd = open(op, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) { dup2(fd, STDOUT_FILENO); if (fd > 2) close(fd); }
        }
        if (stderr_path) {
            if (stdout_path && *stdout_path && strcmp(stdout_path, stderr_path) == 0) {
                dup2(STDOUT_FILENO, STDERR_FILENO);
            } else {
                const char *ep = (*stderr_path) ? stderr_path : "/dev/null";
                int fd = open(ep, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (fd >= 0) { dup2(fd, STDERR_FILENO); if (fd > 2) close(fd); }
            }
        }
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) return 1;
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return 1;
}
#endif

static void need_argc(int argc, int want, const char *usage) {
    if (argc != want) {
        fprintf(stderr, "error: usage: build_tool %s\n", usage);
        exit(2);
    }
}

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} ByteBuf;

static void bb_append(ByteBuf *b, const void *src, size_t n) {
    if (n == 0) return;
    if (b->len + n > b->cap) {
        size_t ncap = b->cap ? b->cap : 256u;
        while (ncap < b->len + n) ncap *= 2u;
        b->data = (uint8_t *)xrealloc(b->data, ncap);
        b->cap = ncap;
    }
    memcpy(b->data + b->len, src, n);
    b->len += n;
}

static void bb_push(ByteBuf *b, uint8_t ch) {
    bb_append(b, &ch, 1u);
}

static char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1u;
    char *p = (char *)xmalloc(n);
    memcpy(p, s, n);
    return p;
}

static int eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static int read_line_dyn(FILE *f, char **buf, size_t *cap) {
    size_t len = 0;
    int ch;
    if (!*buf || *cap == 0) {
        *cap = 1024u;
        *buf = (char *)xmalloc(*cap);
    }
    while ((ch = fgetc(f)) != EOF) {
        if (ch == '\n') break;
        if (len + 2u > *cap) {
            *cap *= 2u;
            *buf = (char *)xrealloc(*buf, *cap);
        }
        (*buf)[len++] = (char)ch;
    }
    if (ch == EOF && len == 0) return 0;
    while (len > 0 && (*buf)[len - 1u] == '\r') len--;
    (*buf)[len] = '\0';
    return 1;
}

static size_t split_tabs(char *line, char **cols, size_t max_cols) {
    size_t n = 0;
    char *p = line;
    if (max_cols == 0) return 0;
    for (;;) {
        cols[n++] = p;
        char *t = strchr(p, '\t');
        if (!t || n == max_cols) break;
        *t = '\0';
        p = t + 1;
    }
    return n;
}

static uint64_t parse_hex_u64(const char *s) {
    uint64_t v = 0;
    size_t digits = 0;
    if (!s) die("empty hex value");
    while (*s == ' ' || *s == '\t') s++;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
    while (*s && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') {
        unsigned d = 0u;
        if (*s >= '0' && *s <= '9') d = (unsigned)(*s - '0');
        else if (*s >= 'a' && *s <= 'f') d = (unsigned)(*s - 'a' + 10);
        else if (*s >= 'A' && *s <= 'F') d = (unsigned)(*s - 'A' + 10);
        else die("invalid hex integer");
        v = (v << 4) | (uint64_t)d;
        digits++;
        s++;
    }
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (digits == 0 || *s != '\0') die("invalid hex integer");
    return v;
}

static uint64_t parse_dec_u64(const char *s) {
    uint64_t v = 0;
    size_t digits = 0;
    if (!s) die("empty decimal value");
    while (*s == ' ' || *s == '\t') s++;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (uint64_t)(*s - '0');
        digits++;
        s++;
    }
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (digits == 0 || *s != '\0') die("invalid decimal integer");
    return v;
}

static void range_ok(size_t n, size_t p, size_t len) {
    if (p > n || len > n - p) die("binary range out of bounds");
}

static uint16_t u16_at(const uint8_t *b, size_t n, size_t p) {
    range_ok(n, p, 2u);
    return rd_u16le(b + p);
}

static uint32_t u32_at(const uint8_t *b, size_t n, size_t p) {
    range_ok(n, p, 4u);
    return rd_u32le(b + p);
}

static void put_u32(FILE *f, uint32_t v) {
    uint8_t b[4];
    wr_u32le(b, v);
    if (fwrite(b, 1u, 4u, f) != 4u) die("write failed");
}

static void put_name(FILE *f, const char *s) {
    size_t i, n = strlen(s);
    for (i = 0; i < 8u; i++) {
        int ch = i < n ? toupper((unsigned char)s[i]) : ' ';
        if (fputc(ch, f) == EOF) die("write failed");
    }
}

static uint64_t uninit_align(uint64_t sz) {
    if (sz <= 1u) return 1u;
    if (sz <= 2u) return 2u;
    if (sz <= 4u) return 4u;
    return 8u;
}

static uint64_t align_up(uint64_t v, uint64_t a) {
    return ((v + a - 1u) / a) * a;
}

/* ---- SN LNK v2 object inspection ---- */

static size_t ps_string(const uint8_t *b, size_t n, size_t p, char *out, size_t cap) {
    size_t len, i;
    range_ok(n, p, 1u);
    len = b[p++];
    range_ok(n, p, len);
    if (len + 1u > cap) die("SN string too long");
    for (i = 0; i < len; i++) out[i] = (char)b[p + i];
    out[len] = '\0';
    return p + len;
}

static size_t skip_expr_c(const uint8_t *b, size_t n, size_t p, unsigned depth) {
    uint8_t op;
    if (depth >= 256u) die("SN expression nesting too deep");
    range_ok(n, p, 1u);
    op = b[p++];
    if (op == 0u) {
        range_ok(n, p, 4u);
        return p + 4u;
    }
    if (op <= 24u) {
        range_ok(n, p, 2u);
        return p + 2u;
    }
    p = skip_expr_c(b, n, p, depth + 1u);
    return skip_expr_c(b, n, p, depth + 1u);
}

static int placeholder_word(uint32_t w) {
    return (w & 0xfc00003fu) == 0x3fu;
}

typedef struct {
    char kind[8];
    char name[256];
    uint16_t sec_id;
    uint32_t size;
} SnExp;

typedef struct {
    uint16_t id;
    char name[256];
    uint32_t size;
} SnSec;

typedef struct {
    char name[256];
} SnRef;

static int inspect_sn_scan(const char *path, FILE *out) {
    size_t n = 0, p = 4u, i, j;
    uint8_t *b = read_file_all(path, &n);
    SnExp *ex = NULL;
    SnSec *secs = NULL;
    SnRef *refs = NULL;
    size_t ne = 0, ce = 0, ns = 0, cs = 0, nr = 0, cr = 0;
    size_t cur = (size_t)-1;
    int ph = 0;

    if (n < 4u || b[0] != 'L' || b[1] != 'N' || b[2] != 'K' || b[3] != 2u) {
        die("not SN LNK v2");
    }
    while (p < n) {
        uint8_t tag = b[p++];
        uint16_t id;
        char name[256];
        if (tag == 0u) break;
        if (tag == 2u) {
            uint16_t len = u16_at(b, n, p);
            p += 2u;
            range_ok(n, p, len);
            if (cur < ns) {
                if (strcmp(secs[cur].name, ".text") == 0) {
                    uint32_t base = secs[cur].size;
                    for (i = 0; i + 4u <= (size_t)len; i++) {
                        if (((base + (uint32_t)i) & 3u) == 0u
                            && placeholder_word(rd_u32le(b + p + i))) {
                            ph = 1;
                        }
                    }
                }
                secs[cur].size += (uint32_t)len;
            }
            p += len;
        } else if (tag == 4u) {
            range_ok(n, p, 6u);
            p += 6u;
        } else if (tag == 6u) {
            id = u16_at(b, n, p);
            p += 2u;
            cur = (size_t)-1;
            for (j = 0; j < ns; j++) {
                if (secs[j].id == id) {
                    cur = j;
                    break;
                }
            }
        } else if (tag == 8u) {
            uint32_t z = u32_at(b, n, p);
            p += 4u;
            if (cur < ns) secs[cur].size += z;
        } else if (tag == 10u) {
            range_ok(n, p, 3u);
            p += 3u;
            p = skip_expr_c(b, n, p, 0u);
        } else if (tag == 12u) {
            range_ok(n, p, 8u);
            id = u16_at(b, n, p + 2u);
            p += 8u;
            p = ps_string(b, n, p, name, sizeof(name));
            if (ne == ce) {
                ce = ce ? ce * 2u : 32u;
                ex = (SnExp *)xrealloc(ex, ce * sizeof(*ex));
            }
            strcpy(ex[ne].kind, "XDEF");
            strcpy(ex[ne].name, name);
            ex[ne].sec_id = id;
            ex[ne].size = 0u;
            ne++;
        } else if (tag == 14u) {
            range_ok(n, p, 2u);
            p += 2u;
            if (nr == cr) {
                cr = cr ? cr * 2u : 32u;
                refs = (SnRef *)xrealloc(refs, cr * sizeof(*refs));
            }
            p = ps_string(b, n, p, refs[nr].name, sizeof(refs[nr].name));
            nr++;
        } else if (tag == 16u) {
            range_ok(n, p, 5u);
            id = u16_at(b, n, p);
            p += 5u;
            if (ns == cs) {
                cs = cs ? cs * 2u : 16u;
                secs = (SnSec *)xrealloc(secs, cs * sizeof(*secs));
            }
            secs[ns].id = id;
            p = ps_string(b, n, p, secs[ns].name, sizeof(secs[ns].name));
            secs[ns].size = 0u;
            ns++;
        } else if (tag == 18u || tag == 40u) {
            range_ok(n, p, 6u);
            p += 6u;
            p = ps_string(b, n, p, name, sizeof(name));
        } else if (tag == 20u) {
            range_ok(n, p, 3u);
            p += 3u;
            p = ps_string(b, n, p, name, sizeof(name));
        } else if (tag == 22u || tag == 24u || tag == 26u || tag == 42u) {
            p = skip_expr_c(b, n, p, 0u);
            range_ok(n, p, 2u);
            p += 2u;
        } else if (tag == 28u) {
            range_ok(n, p, 2u);
            p += 2u;
            p = ps_string(b, n, p, name, sizeof(name));
        } else if (tag == 30u) {
            range_ok(n, p, 6u);
            p += 6u;
        } else if (tag == 32u) {
            range_ok(n, p, 4u);
            p += 4u;
        } else if (tag == 34u) {
            /* IncLine: 0 bytes */
        } else if (tag == 36u || tag == 46u) {
            range_ok(n, p, 1u);
            p += 1u;
        } else if (tag == 38u || tag == 50u || tag == 60u) {
            range_ok(n, p, 2u);
            p += 2u;
        } else if (tag == 44u || tag == 52u) {
            range_ok(n, p, 3u);
            p += 3u;
        } else if (tag == 48u) {
            uint32_t sz;
            range_ok(n, p, 8u);
            id = u16_at(b, n, p + 2u);
            sz = u32_at(b, n, p + 4u);
            p += 8u;
            p = ps_string(b, n, p, name, sizeof(name));
            if (ne == ce) {
                ce = ce ? ce * 2u : 32u;
                ex = (SnExp *)xrealloc(ex, ce * sizeof(*ex));
            }
            strcpy(ex[ne].kind, "XBSS");
            strcpy(ex[ne].name, name);
            ex[ne].sec_id = id;
            ex[ne].size = sz;
            ne++;
        } else if (tag == 54u) {
            range_ok(n, p, 4u);
            p += 4u;
        } else if (tag == 56u) {
            range_ok(n, p, 6u);
            p += 6u;
        } else if (tag == 58u) {
            range_ok(n, p, 8u);
            p += 8u;
        } else if (tag == 62u || tag == 64u || tag == 66u || tag == 72u) {
            p = skip_expr_c(b, n, p, 0u);
            range_ok(n, p, 4u);
            p += 4u;
        } else if (tag == 68u) {
            range_ok(n, p, 11u);
            p += 11u;
        } else if (tag == 70u || tag == 76u || tag == 78u || tag == 80u) {
            range_ok(n, p, 10u);
            p += 10u;
        } else if (tag == 74u) {
            range_ok(n, p, 28u);
            p += 28u;
            p = ps_string(b, n, p, name, sizeof(name));
        } else if (tag == 82u) {
            range_ok(n, p, 14u);
            p += 14u;
            p = ps_string(b, n, p, name, sizeof(name));
        } else if (tag == 84u) {
            uint16_t count;
            range_ok(n, p, 16u);
            count = u16_at(b, n, p + 14u);
            p += 16u;
            range_ok(n, p, (size_t)count * 4u);
            p += (size_t)count * 4u;
            p = ps_string(b, n, p, name, sizeof(name));
            p = ps_string(b, n, p, name, sizeof(name));
        } else {
            die("unknown SN LNK v2 record");
        }
    }

    if (out) {
        for (i = 0; i < ne; i++) {
            const char *sname = "";
            for (j = 0; j < ns; j++) {
                if (secs[j].id == ex[i].sec_id) {
                    sname = secs[j].name;
                    break;
                }
            }
            fprintf(out, "EXP\t%s\t%s\n", ex[i].kind, ex[i].name);
            if (strcmp(ex[i].kind, "XDEF") == 0) {
                fprintf(out, "DEF\t%s\t%s\n", sname, ex[i].name);
            } else {
                fprintf(out, "COM\t%s\t%u\t%s\n", sname, (unsigned)ex[i].size, ex[i].name);
            }
        }
        for (i = 0; i < nr; i++) fprintf(out, "REF\t%s\n", refs[i].name);
        for (i = 0; i < ns; i++) fprintf(out, "SEC\t%s\t%u\n", secs[i].name, (unsigned)secs[i].size);
        if (ph) fputs("PLACEHOLDER\n", out);
    }

    free(b);
    free(ex);
    free(secs);
    free(refs);
    return ph;
}

static void inspect_sn(const char *path) {
    (void)inspect_sn_scan(path, stdout);
}

/* ---- SN LIB v1 packing and patching ---- */

static void append_lib_export(ByteBuf *exp, const char *name, int marked_common) {
    size_t nl = strlen(name);
    if (marked_common) {
        if (nl > 254u) die("LIB export name too long");
        bb_push(exp, (uint8_t)(nl + 1u));
        bb_push(exp, 0u);
    } else {
        if (nl > 255u) die("LIB export name too long");
        bb_push(exp, (uint8_t)nl);
    }
    bb_append(exp, name, nl);
}

static void pack_entry(
    FILE *out,
    const char *stem,
    const char *mode,
    const char *obj_path,
    const char *meta_path,
    const char *override,
    int skip_if_no_xdef
) {
    ByteBuf exp = { NULL, 0u, 0u };
    int marked = (strcmp(mode, "marked") == 0);
    int has_override = (override && override[0] != '\0' && strcmp(override, "-") != 0);

    if (has_override) {
        const char *tab = strchr(override, '\t');
        int is_common;
        if (!tab || tab[1] == '\0') die("invalid LIB export override");
        is_common = ((size_t)(tab - override) == 1u && override[0] == 'C');
        append_lib_export(&exp, tab + 1, is_common);
    } else {
        FILE *m = fopen(meta_path, "rb");
        char *line = NULL;
        size_t cap = 0;
        int has_xdef = 0;
        if (!m) die("cannot open object metadata");
        while (read_line_dyn(m, &line, &cap)) {
            char *t;
            const char *kind;
            const char *nm;
            if (strncmp(line, "EXP\t", 4u) != 0) continue;
            t = strchr(line + 4u, '\t');
            if (!t || t[1] == '\0') continue;
            *t = '\0';
            kind = line + 4u;
            nm = t + 1;
            if (strcmp(kind, "XDEF") == 0) has_xdef = 1;
            append_lib_export(&exp, nm, marked && strcmp(kind, "XBSS") == 0);
        }
        free(line);
        fclose(m);
        if (skip_if_no_xdef && !has_xdef) {
            free(exp.data);
            return;
        }
    }

    bb_push(&exp, 0u);
    {
        size_t n = 0;
        uint8_t *bytes = read_file_all(obj_path, &n);
        uint32_t hl = (uint32_t)(20u + exp.len);
        uint32_t ent = (uint32_t)(20u + exp.len + n);
        put_name(out, stem);
        put_u32(out, 0u);
        put_u32(out, hl);
        put_u32(out, ent);
        if (fwrite(exp.data, 1u, exp.len, out) != exp.len) die("archive export write failed");
        if (n > 0 && fwrite(bytes, 1u, n, out) != n) die("archive object write failed");
        free(bytes);
    }
    free(exp.data);
}

static void pack_lib(const char *out_path, const char *mode, const char *spec_path) {
    FILE *out = fopen(out_path, "wb");
    FILE *spec = fopen(spec_path, "rb");
    char *line = NULL;
    size_t cap = 0;
    if (!out) die("cannot open archive output");
    if (!spec) {
        fclose(out);
        die("cannot open archive spec");
    }
    if (fwrite("LIB\001", 1u, 4u, out) != 4u) die("archive header write failed");
    while (read_line_dyn(spec, &line, &cap)) {
        char *cols[4];
        size_t nc;
        if (line[0] == '\0') continue;
        nc = split_tabs(line, cols, 4u);
        if (nc < 3u || cols[0][0] == '\0') continue;
        pack_entry(out, cols[0], mode, cols[1], cols[2], nc >= 4u ? cols[3] : "", 1);
    }
    free(line);
    fclose(spec);
    if (fclose(out) != 0) die("close archive failed");
}

typedef struct {
    char *name;
    char *obj;
    char *meta;
} PatchMapEntry;

static void patch_lib(const char *kit_path, const char *out_path, const char *mode, const char *pmap_path) {
    size_t n = 0, p = 4u, i;
    uint8_t *b = read_file_all(kit_path, &n);
    FILE *out = fopen(out_path, "wb");
    FILE *map = fopen(pmap_path, "rb");
    PatchMapEntry *entries = NULL;
    size_t ne = 0, ce = 0;
    char *line = NULL;
    size_t cap = 0;

    if (!out || !map || n < 4u || memcmp(b, "LIB\001", 4u) != 0) die("not SN LIB v1");
    while (read_line_dyn(map, &line, &cap)) {
        char *cols[3];
        if (line[0] == '\0') continue;
        if (split_tabs(line, cols, 3u) < 3u) continue;
        if (ne == ce) {
            ce = ce ? ce * 2u : 16u;
            entries = (PatchMapEntry *)xrealloc(entries, ce * sizeof(*entries));
        }
        entries[ne].name = xstrdup(cols[0]);
        entries[ne].obj = xstrdup(cols[1]);
        entries[ne].meta = xstrdup(cols[2]);
        ne++;
    }
    free(line);
    fclose(map);

    if (fwrite(b, 1u, 4u, out) != 4u) die("archive header write failed");
    while (p < n) {
        char name[9];
        size_t nlen = 8u;
        uint32_t ent;
        const PatchMapEntry *hit = NULL;
        range_ok(n, p, 20u);
        memcpy(name, b + p, 8u);
        while (nlen > 0 && name[nlen - 1u] == ' ') nlen--;
        name[nlen] = '\0';
        ent = u32_at(b, n, p + 16u);
        if (ent < 20u || ent > n - p) die("invalid LIB v1 entry length");
        for (i = 0; i < ne; i++) {
            if (eq_ci(entries[i].name, name)) {
                hit = &entries[i];
                break;
            }
        }
        if (hit) {
            pack_entry(out, name, mode, hit->obj, hit->meta, "", 0);
        } else {
            if (fwrite(b + p, 1u, (size_t)ent, out) != (size_t)ent) die("archive copy failed");
        }
        p += (size_t)ent;
    }

    for (i = 0; i < ne; i++) {
        free(entries[i].name);
        free(entries[i].obj);
        free(entries[i].meta);
    }
    free(entries);
    free(b);
    if (fclose(out) != 0) die("close patched archive failed");
}

/* ---- CPE -> PS-X EXE / raw ---- */

typedef struct {
    uint32_t addr;
    uint32_t len;
    size_t off;
} CpeLoad;

static void cpe_exe(const char *in_path, const char *out_path, const char *marker, const char *fmt) {
    size_t n = 0, p = 4u, i, count = 0, cap = 0;
    uint8_t *b = read_file_all(in_path, &n);
    CpeLoad *loads = NULL;
    uint32_t low = 0xffffffffu, pc = 0xffffffffu;
    uint64_t high = 0u;
    int is_raw = (strcmp(fmt, "raw") == 0);
    size_t body;
    uint8_t *img;
    FILE *o;

    if (!is_raw && strcmp(fmt, "psx-exe") != 0) die("unknown cpe-to-exe format");
    if (n < 4u || memcmp(b, "CPE\001", 4u) != 0) die("invalid CPE");
    while (p < n) {
        uint8_t t = b[p++];
        if (t == 0u) break;
        if (t == 1u) {
            uint32_t a = u32_at(b, n, p);
            uint32_t z = u32_at(b, n, p + 4u);
            p += 8u;
            range_ok(n, p, (size_t)z);
            if (z > 0u) {
                uint64_t end = (uint64_t)a + (uint64_t)z;
                if (end > 0x100000000ULL) die("CPE load wraps 32-bit address space");
                if (count == cap) {
                    cap = cap ? cap * 2u : 32u;
                    loads = (CpeLoad *)xrealloc(loads, cap * sizeof(*loads));
                }
                loads[count].addr = a;
                loads[count].len = z;
                loads[count].off = p;
                count++;
                if (a < low) low = a;
                if (end > high) high = end;
            }
            p += (size_t)z;
        } else if (t == 2u) {
            range_ok(n, p, 4u);
            p += 4u;
        } else if (t == 3u) {
            uint16_t reg = u16_at(b, n, p);
            uint32_t val = u32_at(b, n, p + 2u);
            p += 6u;
            if (reg == 144u) pc = val;
        } else if (t == 4u || t == 7u) {
            range_ok(n, p, 4u);
            p += 4u;
        } else if (t == 5u) {
            range_ok(n, p, 3u);
            p += 3u;
        } else if (t == 6u) {
            range_ok(n, p, 5u);
            p += 5u;
        } else if (t == 8u) {
            range_ok(n, p, 1u);
            p += 1u;
        } else {
            die("unknown CPE record");
        }
    }

    if (count == 0u) {
        if (!is_raw) die("CPE has no loadable segments");
        low = 0u;
        high = 0u;
    }
    {
        uint64_t span = high - (uint64_t)low;
        uint64_t sz64 = is_raw ? span : (((span + 2047u) / 2048u) * 2048u);
        if (sz64 > 16u * 1024u * 1024u) die("CPE output exceeds 16 MiB");
        body = (size_t)sz64;
    }

    o = fopen(out_path, "wb");
    if (!o) die("cannot open CPE output");
    if (!is_raw) {
        uint8_t h[2048];
        size_t mlen = strlen(marker);
        if (mlen >= 1972u) die("region marker too long");
        memset(h, 0, sizeof(h));
        memcpy(h, "PS-X EXE", 8u);
        wr_u32le(h + 16u, pc);
        wr_u32le(h + 24u, low);
        wr_u32le(h + 28u, (uint32_t)body);
        wr_u32le(h + 48u, 0x801ffff0u);
        if (mlen > 0u) memcpy(h + 76u, marker, mlen);
        if (fwrite(h, 1u, 2048u, o) != 2048u) die("PS-X EXE header write failed");
    }

    img = (uint8_t *)calloc(body ? body : 1u, 1u);
    if (!img) die("out of memory");
    for (i = 0; i < count; i++) {
        memcpy(img + (size_t)(loads[i].addr - low), b + loads[i].off, (size_t)loads[i].len);
    }
    if (body > 0u && fwrite(img, 1u, body, o) != body) die("PS-X EXE body write failed");
    if (fclose(o) != 0) die("close PS-X EXE failed");

    free(img);
    free(loads);
    free(b);
}

/* ---- MIPS ECOFF -> PS-X EXE / eco2exe / raw ---- */

static uint16_t eco_u16(const uint8_t *b, size_t p, int big) {
    return big ? rd_u16be(b + p) : rd_u16le(b + p);
}

static uint32_t eco_u32(const uint8_t *b, size_t p, int big) {
    return big ? rd_u32be(b + p) : rd_u32le(b + p);
}

typedef struct {
    uint32_t start;
    uint32_t size;
    uint32_t off;
} EcoLoaded;

static int cmp_eco_loaded(const void *a, const void *b) {
    const EcoLoaded *sa = (const EcoLoaded *)a;
    const EcoLoaded *sb = (const EcoLoaded *)b;
    if (sa->start < sb->start) return -1;
    if (sa->start > sb->start) return 1;
    return 0;
}

static void ecoff_exe(const char *in_path, const char *out_path, const char *marker, const char *fmt) {
    size_t n = 0, i, p, limit;
    uint8_t *b = read_file_all(in_path, &n);
    int big, is_raw, is_eco2exe;
    uint16_t magic, count, opt, flags;
    uint32_t entry, base, gp, daddr = 0u;
    uint64_t high = 0u, body64;
    EcoLoaded *secs = NULL;
    size_t nsecs = 0u;
    uint8_t *img;
    FILE *o;

    is_raw = (strcmp(fmt, "raw") == 0);
    is_eco2exe = (strcmp(fmt, "eco2exe") == 0);
    if (!is_raw && !is_eco2exe && strcmp(fmt, "psx-exe") != 0) {
        die("unknown ecoff-to-exe format");
    }
    if (n < 76u) die("invalid ECOFF");
    big = (b[0] == 1u);
    magic = eco_u16(b, 0u, big);
    count = eco_u16(b, 2u, big);
    opt = eco_u16(b, 16u, big);
    flags = eco_u16(b, 18u, big);
    limit = 76u + 40u * (size_t)count;
    if ((magic != 354u && magic != 358u && magic != 322u)
        || opt != 56u
        || (flags & 2u) == 0u
        || limit > n) {
        die("invalid ECOFF header");
    }

    entry = eco_u32(b, 36u, big);
    base = eco_u32(b, 40u, big);
    gp = eco_u32(b, 72u, big);
    secs = (EcoLoaded *)xmalloc((count ? (size_t)count : 1u) * sizeof(*secs));

    for (i = 0; i < (size_t)count; i++) {
        uint32_t addr, size, off, f;
        char secname[9];
        size_t k, slen = 0u;
        p = 76u + i * 40u;
        addr = eco_u32(b, p + 12u, big);
        size = eco_u32(b, p + 16u, big);
        off = eco_u32(b, p + 20u, big);
        f = eco_u32(b, p + 36u, big);
        if (size == 0u || (f & 0x80u) != 0u || (f & 0x400u) != 0u) continue;
        if (addr < base
            || (uint64_t)addr + (uint64_t)size > 0x100000000ULL
            || (size_t)off < limit
            || (uint64_t)off + (uint64_t)size > (uint64_t)n) {
            die("invalid ECOFF section");
        }
        for (k = 0; k < 8u && b[p + k] != 0u; k++) secname[slen++] = (char)b[p + k];
        while (slen > 0u && secname[slen - 1u] >= '0' && secname[slen - 1u] <= '9') slen--;
        secname[slen] = '\0';
        if (strcmp(secname, ".data") == 0
            || strcmp(secname, ".lit8") == 0
            || strcmp(secname, ".lit4") == 0
            || strcmp(secname, ".sdata") == 0) {
            if (daddr == 0u || addr < daddr) daddr = addr;
        }
        {
            uint32_t start = addr - base;
            uint64_t end = (uint64_t)start + (uint64_t)size;
            if (end > high) high = end;
            secs[nsecs].start = start;
            secs[nsecs].size = size;
            secs[nsecs].off = off;
            nsecs++;
        }
    }

    if (nsecs > 1u) {
        qsort(secs, nsecs, sizeof(*secs), cmp_eco_loaded);
        for (i = 1u; i < nsecs; i++) {
            if ((uint64_t)secs[i - 1u].start + (uint64_t)secs[i - 1u].size > (uint64_t)secs[i].start) {
                die("overlapping ECOFF sections");
            }
        }
    }

    body64 = is_raw ? high : (((high + 2047u) / 2048u) * 2048u);
    if (body64 > 16u * 1024u * 1024u || (uint64_t)base + body64 > 0x100000000ULL) {
        die("ECOFF image size out of range");
    }

    o = fopen(out_path, "wb");
    if (!o) die("cannot open ECOFF output");
    if (!is_raw) {
        uint8_t h[2048];
        size_t mlen = strlen(marker);
        if (mlen >= 1972u) die("region marker too long");
        memset(h, 0, sizeof(h));
        memcpy(h, "PS-X EXE", 8u);
        if (is_eco2exe) {
            uint32_t doff = 0u, dsize = 0u;
            if (daddr > 0u && (uint64_t)base + high >= (uint64_t)daddr) {
                doff = 2048u + (daddr - base);
                dsize = (uint32_t)((uint64_t)base + high - (uint64_t)daddr);
            } else {
                daddr = 0u;
            }
            wr_u32le(h + 8u, 2048u);
            wr_u32le(h + 12u, doff);
            wr_u32le(h + 16u, entry);
            wr_u32le(h + 20u, 0u);
            wr_u32le(h + 24u, base);
            wr_u32le(h + 28u, (uint32_t)body64);
            wr_u32le(h + 32u, daddr);
            wr_u32le(h + 36u, dsize);
        } else {
            wr_u32le(h + 16u, entry);
            wr_u32le(h + 20u, gp);
            wr_u32le(h + 24u, base);
            wr_u32le(h + 28u, (uint32_t)body64);
        }
        if (mlen > 0u) memcpy(h + 76u, marker, mlen);
        if (fwrite(h, 1u, 2048u, o) != 2048u) die("PS-X EXE header write failed");
    }

    img = (uint8_t *)calloc(body64 ? (size_t)body64 : 1u, 1u);
    if (!img) die("out of memory");
    for (i = 0; i < nsecs; i++) {
        memcpy(img + secs[i].start, b + secs[i].off, secs[i].size);
    }
    if (body64 > 0u && fwrite(img, 1u, (size_t)body64, o) != (size_t)body64) {
        die("PS-X EXE body write failed");
    }
    if (fclose(o) != 0) die("close ECOFF output failed");

    free(img);
    free(secs);
    free(b);
}

/* ---- GNU multi-group Unix ar staging ---- */

static int eco_member(const uint8_t *b, size_t n) {
    return n >= 2u
        && ((b[0] == 1u && (b[1] == 0x60u || b[1] == 0x62u || b[1] == 0x63u || b[1] == 0x66u))
            || (b[1] == 1u && (b[0] == 0x60u || b[0] == 0x62u || b[0] == 0x63u || b[0] == 0x66u)));
}

static void stage_archive(const char *src_path, const char *dst_path, const char *group) {
    size_t n = 0, p = 8u;
    unsigned idx = 0u;
    uint8_t *b = read_file_all(src_path, &n);
    FILE *o = fopen(dst_path, "wb");

    if (!o || n < 8u || memcmp(b, "!<arch>\n", 8u) != 0) die("invalid ar archive");
    if (fwrite("!<arch>\n", 1u, 8u, o) != 8u) die("ar header write failed");

    while (p + 60u <= n) {
        char zbuf[11];
        uint64_t z;
        size_t data = p + 60u, pad, rec_len;
        int special;

        memcpy(zbuf, b + p + 48u, 10u);
        zbuf[10] = '\0';
        z = parse_dec_u64(zbuf);
        range_ok(n, data, (size_t)z);
        pad = ((z & 1u) != 0u && data + (size_t)z < n) ? 1u : 0u;
        rec_len = 60u + (size_t)z + pad;

        special = (b[p] == '/' && (b[p + 1u] == ' ' || b[p + 1u] == '/'))
            || (b[p] == '_' && b[p + 1u] == '_' && b[p + 2u] == '_');
        if (!special && eco_member(b + data, (size_t)z)) {
            char nm[32];
            int slash = (memchr(b + p, '/', 16u) != NULL);
            size_t nlen, k;
            if (b[p] == '#' && b[p + 1u] == '1' && b[p + 2u] == '/') {
                die("unsupported BSD extended ar member name");
            }
            snprintf(nm, sizeof(nm), "g%s_u%u.o%s", group, idx++, slash ? "/" : "");
            nlen = strlen(nm);
            if (nlen > 16u) die("staged ar member name exceeds 16 bytes");
            memcpy(b + p, nm, nlen);
            for (k = nlen; k < 16u; k++) b[p + k] = ' ';
        }
        if (fwrite(b + p, 1u, rec_len, o) != rec_len) die("ar member write failed");
        p = data + (size_t)z + pad;
    }
    if (p != n) die("invalid ar alignment");
    if (fclose(o) != 0) die("close staged ar failed");
    free(b);
}

/* ---- Stated retail library section assembly emitter ---- */

typedef struct {
    char *name;
    uint64_t offset;
} StatedExport;

static int has_export_at(const StatedExport *exps, size_t nexp, uint64_t off) {
    size_t i;
    for (i = 0; i < nexp; i++) {
        if (exps[i].offset == off) return 1;
    }
    return 0;
}

static void emit_exports_at(FILE *out, const StatedExport *exps, size_t nexp, uint64_t off) {
    size_t i;
    for (i = 0; i < nexp; i++) {
        if (exps[i].offset == off) {
            fprintf(out, "\t.globl %s\r\n%s:\r\n", exps[i].name, exps[i].name);
        }
    }
}

static void emit_stated(
    const char *prog,
    const char *lib,
    const char *mod,
    const char *exe_path,
    const char *table_path,
    const char *out_path,
    const char *fmt,
    const char *load_hex
) {
    size_t n = 0;
    int is_raw = (strcmp(fmt, "raw") == 0);
    size_t hdr = is_raw ? 0u : 2048u;
    uint8_t *image = read_file_all(exe_path, &n);
    uint64_t load = is_raw ? parse_u64(load_hex) : (uint64_t)u32_at(image, n, 24u);
    FILE *in = fopen(table_path, "rb");
    FILE *out = fopen(out_path, "wb");
    char *line = NULL;
    size_t cap = 0;

    if (!in || !out) die("cannot open stated input");
    while (read_line_dyn(in, &line, &cap)) {
        char *cols[10];
        size_t nc;
        const char *sec, *addr_s, *size_s, *sha, *exps_s, *imps_s;
        uint64_t addr, size;
        StatedExport *exps = NULL;
        size_t nexp = 0u, cexp = 0u, ei;

        if (line[0] == '\0' || line[0] == '#') continue;
        nc = split_tabs(line, cols, 10u);
        if (nc < 9u || strcmp(cols[0], "program") == 0) continue;
        if (strcmp(cols[0], prog) != 0 || strcmp(cols[1], lib) != 0 || strcmp(cols[2], mod) != 0) {
            continue;
        }
        sec = cols[3];
        addr_s = cols[4];
        size_s = cols[5];
        sha = cols[6];
        exps_s = cols[7];
        imps_s = cols[8];

        addr = parse_hex_u64(addr_s);
        size = parse_dec_u64(size_s);
        fprintf(out, "\t.section %s\r\n", sec);

        if (exps_s[0] != '\0' && strcmp(exps_s, "-") != 0) {
            char *copy = xstrdup(exps_s);
            char *p = copy;
            while (p && *p) {
                char *comma = strchr(p, ',');
                char *plus;
                if (comma) *comma = '\0';
                plus = strrchr(p, '+');
                if (plus && plus != p) {
                    *plus = '\0';
                    if (nexp == cexp) {
                        cexp = cexp ? cexp * 2u : 16u;
                        exps = (StatedExport *)xrealloc(exps, cexp * sizeof(*exps));
                    }
                    exps[nexp].name = xstrdup(p);
                    exps[nexp].offset = parse_dec_u64(plus + 1);
                    nexp++;
                }
                p = comma ? comma + 1 : NULL;
            }
            free(copy);
        }

        if (sha[0] != '\0' && strcmp(sha, "-") != 0) {
            uint64_t off64;
            size_t off, i;
            char got[65];
            if (addr < load) die("stated section below load address");
            off64 = (uint64_t)hdr + (addr - load);
            if (off64 > (uint64_t)n || size > (uint64_t)n - off64) {
                die("stated section out of bounds");
            }
            off = (size_t)off64;
            sha256_bytes(image + off, (size_t)size, got);
            if (!hex_eq_ci(got, sha)) die("stated section sha256 mismatch");
            i = 0u;
            while (i < (size_t)size) {
                size_t cnt = 0u;
                emit_exports_at(out, exps, nexp, (uint64_t)i);
                fputs("\t.byte ", out);
                while (i < (size_t)size && cnt < 16u) {
                    if (cnt > 0u && has_export_at(exps, nexp, (uint64_t)i)) break;
                    fprintf(out, "%s0x%02X", cnt > 0u ? "," : "", (unsigned)image[off + i]);
                    i++;
                    cnt++;
                }
                fputs("\r\n", out);
            }
        } else {
            uint64_t at = 0u;
            while (at < size) {
                uint64_t nxt = size;
                emit_exports_at(out, exps, nexp, at);
                for (ei = 0; ei < nexp; ei++) {
                    if (exps[ei].offset > at && exps[ei].offset < nxt) {
                        nxt = exps[ei].offset;
                    }
                }
                fprintf(out, "\t.space %llu\r\n", (unsigned long long)(nxt - at));
                at = nxt;
            }
        }

        if (imps_s[0] != '\0' && strcmp(imps_s, "-") != 0) {
            char *copy = xstrdup(imps_s);
            char *p = copy;
            while (p && *p) {
                char *comma = strchr(p, ',');
                if (comma) *comma = '\0';
                if (p[0] != '\0') fprintf(out, "\t.extern %s,4\r\n", p);
                p = comma ? comma + 1 : NULL;
            }
            free(copy);
        }

        for (ei = 0; ei < nexp; ei++) free(exps[ei].name);
        free(exps);
    }

    free(line);
    fclose(in);
    if (fclose(out) != 0) die("close stated assembly failed");
    free(image);
}

/* ---- Hash-indexed symbol table for commons ordering ---- */

typedef struct {
    char *name;
    int is_def;
    int is_ref;
    int is_com;
    int com_sbss;
    int listed_sbss;
    uint64_t com_sz;
    int has_own;
    uint64_t own_idx;
    uint64_t own_sz;
} SymEntry;

typedef struct {
    SymEntry *items;
    size_t len;
    size_t cap;
    size_t *slots;
    size_t slot_cap;
} SymMap;

static uint64_t fnv1a_str(const char *s) {
    uint64_t h = 1469598103934665603ULL;
    while (*s) {
        h ^= (uint64_t)(unsigned char)*s++;
        h *= 1099511628211ULL;
    }
    return h;
}

static void symmap_rehash(SymMap *m, size_t ncap) {
    size_t i;
    free(m->slots);
    m->slots = (size_t *)xmalloc(ncap * sizeof(size_t));
    m->slot_cap = ncap;
    for (i = 0; i < ncap; i++) m->slots[i] = (size_t)-1;
    for (i = 0; i < m->len; i++) {
        size_t mask = ncap - 1u;
        size_t h = (size_t)fnv1a_str(m->items[i].name) & mask;
        while (m->slots[h] != (size_t)-1) h = (h + 1u) & mask;
        m->slots[h] = i;
    }
}

static SymEntry *symmap_find(const SymMap *m, const char *name) {
    size_t mask, h;
    if (m->slot_cap == 0u) return NULL;
    mask = m->slot_cap - 1u;
    h = (size_t)fnv1a_str(name) & mask;
    while (m->slots[h] != (size_t)-1) {
        SymEntry *e = &m->items[m->slots[h]];
        if (strcmp(e->name, name) == 0) return e;
        h = (h + 1u) & mask;
    }
    return NULL;
}

static SymEntry *symmap_intern(SymMap *m, const char *name) {
    SymEntry *e = symmap_find(m, name);
    size_t idx, mask, h;
    if (e) return e;
    if (m->slot_cap == 0u || (m->len + 1u) * 10u >= m->slot_cap * 6u) {
        symmap_rehash(m, m->slot_cap ? m->slot_cap * 2u : 256u);
    }
    if (m->len == m->cap) {
        m->cap = m->cap ? m->cap * 2u : 128u;
        m->items = (SymEntry *)xrealloc(m->items, m->cap * sizeof(SymEntry));
    }
    idx = m->len++;
    memset(&m->items[idx], 0, sizeof(SymEntry));
    m->items[idx].name = xstrdup(name);
    mask = m->slot_cap - 1u;
    h = (size_t)fnv1a_str(name) & mask;
    while (m->slots[h] != (size_t)-1) h = (h + 1u) & mask;
    m->slots[h] = idx;
    return &m->items[idx];
}

static void symmap_free(SymMap *m) {
    size_t i;
    for (i = 0; i < m->len; i++) free(m->items[i].name);
    free(m->items);
    free(m->slots);
}

/* ---- emit-order-sbss-bss ---- */

typedef struct {
    char *name;
    uint64_t addr;
    uint64_t size;
} OrderSym;

static void emit_order_sec(
    FILE *out,
    const char *sec,
    uint64_t cap_chunk,
    const OrderSym *list,
    size_t cnt,
    int bw,
    const SymMap *syms,
    const uint64_t *inc_sbss,
    size_t nsb,
    int *emitted_hdr
) {
    size_t k;
    uint64_t at;
    if (cnt == 0u) return;
    fprintf(out, "\t.section %s\r\n", sec);
    if (!*emitted_hdr) {
        fputs("\t.globl __commons_order\r\n__commons_order:\r\n", out);
        *emitted_hdr = 1;
    }
    if (bw == 0 && strcmp(sec, ".sbss") == 0) {
        uint64_t oa = 4u, ra = 4u;
        for (k = 0; k < syms->len; k++) {
            const SymEntry *e = &syms->items[k];
            uint64_t a;
            if (!e->is_com || e->is_def || !e->com_sbss) continue;
            a = uninit_align(e->com_sz);
            if (a > oa) oa = a;
            if (!e->listed_sbss && a > ra) ra = a;
        }
        if (oa > ra) {
            uint64_t po = 0u, pa = 0u, wanted, actual;
            for (k = 0; k < nsb; k++) {
                po = align_up(po, oa) + inc_sbss[k];
                pa = align_up(pa, ra) + inc_sbss[k];
            }
            wanted = align_up(po, oa);
            actual = align_up(pa, ra);
            if (wanted > actual) {
                fprintf(out, "\t.space %llu\r\n", (unsigned long long)(wanted - actual));
            }
        }
    }
    at = (list[0].addr / 4u) * 4u;
    for (k = 0; k < cnt; k++) {
        uint64_t addr = list[k].addr;
        uint64_t end = addr + list[k].size;
        const SymEntry *e = symmap_find(syms, list[k].name);
        int present = (e != NULL && (e->is_com || e->is_ref) && !e->is_def);
        while (at < end) {
            uint64_t stop = (at < addr) ? addr : end;
            uint64_t rest = stop - at;
            uint64_t al, chunk;
            if (rest > cap_chunk) rest = cap_chunk;
            al = uninit_align(rest);
            if ((at % al) == 0u) {
                chunk = rest;
            } else {
                uint64_t fits = 1u, lb = 1u, tmp = at;
                while (fits * 2u <= rest) fits *= 2u;
                while (lb < 8u && (tmp & 1u) == 0u) {
                    lb *= 2u;
                    tmp >>= 1;
                }
                chunk = (lb < fits) ? lb : fits;
            }
            if (present && at == addr) {
                fprintf(out, "\t.globl %s\r\n%s:\r\n", list[k].name, list[k].name);
            }
            fprintf(out, "\t.space %llu\r\n", (unsigned long long)chunk);
            at += chunk;
        }
    }
}

static void emit_order_sbss_bss(
    const char *prog,
    const char *all_meta_path,
    const char *inc_meta_path,
    const char *commons_path,
    const char *bw_str,
    const char *out_path
) {
    SymMap syms;
    uint64_t *inc_sbss = NULL;
    size_t nsb = 0u, csb = 0u;
    OrderSym *s_list = NULL, *b_list = NULL;
    size_t s_n = 0u, s_c = 0u, b_n = 0u, b_c = 0u, i;
    int bw = (int)parse_dec_u64(bw_str);
    char *line = NULL;
    size_t cap = 0u;
    FILE *f, *out;
    size_t prog_col = (size_t)-1;
    int emitted_hdr = 0;

    memset(&syms, 0, sizeof(syms));

    f = fopen(all_meta_path, "rb");
    if (!f) die("cannot open all.meta");
    while (read_line_dyn(f, &line, &cap)) {
        char *cols[5];
        size_t nc = split_tabs(line, cols, 5u);
        if (nc >= 3u && strcmp(cols[0], "DEF") == 0) {
            symmap_intern(&syms, cols[2])->is_def = 1;
        } else if (nc >= 2u && strcmp(cols[0], "REF") == 0) {
            symmap_intern(&syms, cols[1])->is_ref = 1;
        } else if (nc >= 4u && strcmp(cols[0], "COM") == 0) {
            uint64_t sz = parse_dec_u64(cols[2]);
            SymEntry *e = symmap_intern(&syms, cols[3]);
            if (!e->is_com || sz > e->com_sz) e->com_sz = sz;
            e->is_com = 1;
            if (strcmp(cols[1], ".sbss") == 0) e->com_sbss = 1;
        }
    }
    fclose(f);

    f = fopen(inc_meta_path, "rb");
    if (!f) die("cannot open inc.meta");
    while (read_line_dyn(f, &line, &cap)) {
        char *cols[5];
        size_t nc = split_tabs(line, cols, 5u);
        if (nc >= 4u && strcmp(cols[1], "SEC") == 0 && strcmp(cols[2], ".sbss") == 0) {
            if (nsb == csb) {
                csb = csb ? csb * 2u : 64u;
                inc_sbss = (uint64_t *)xrealloc(inc_sbss, csb * sizeof(uint64_t));
            }
            inc_sbss[nsb++] = parse_dec_u64(cols[3]);
        }
    }
    fclose(f);

    f = fopen(commons_path, "rb");
    if (!f) die("cannot open commons order table");
    while (read_line_dyn(f, &line, &cap)) {
        char *cols[512];
        size_t nc;
        const char *sec, *nm, *cell;
        char *plus;
        uint64_t addr, sz;
        if (line[0] == '\0' || line[0] == '#') continue;
        nc = split_tabs(line, cols, 512u);
        if (nc < 3u) continue;
        if (strcmp(cols[0], "section") == 0 && strcmp(cols[1], "name") == 0) {
            prog_col = (size_t)-1;
            for (i = 2u; i < nc; i++) {
                if (strcmp(cols[i], prog) == 0) {
                    prog_col = i;
                    break;
                }
            }
            continue;
        }
        if (prog_col == (size_t)-1 || prog_col >= nc) continue;
        cell = cols[prog_col];
        if (cell[0] == '\0' || strcmp(cell, "-") == 0) continue;
        sec = cols[0];
        nm = cols[1];
        if (bw == 0 && strcmp(sec, ".sbss") != 0) continue;
        plus = strchr(cols[prog_col], '+');
        if (!plus) die("malformed commons order cell");
        *plus = '\0';
        addr = parse_hex_u64(cols[prog_col]);
        sz = parse_dec_u64(plus + 1);
        if (strcmp(sec, ".sbss") == 0) {
            if (s_n == s_c) {
                s_c = s_c ? s_c * 2u : 64u;
                s_list = (OrderSym *)xrealloc(s_list, s_c * sizeof(*s_list));
            }
            s_list[s_n].name = xstrdup(nm);
            s_list[s_n].addr = addr;
            s_list[s_n].size = sz;
            s_n++;
            symmap_intern(&syms, nm)->listed_sbss = 1;
        } else if (strcmp(sec, ".bss") == 0) {
            if (b_n == b_c) {
                b_c = b_c ? b_c * 2u : 64u;
                b_list = (OrderSym *)xrealloc(b_list, b_c * sizeof(*b_list));
            }
            b_list[b_n].name = xstrdup(nm);
            b_list[b_n].addr = addr;
            b_list[b_n].size = sz;
            b_n++;
        }
    }
    fclose(f);

    out = fopen(out_path, "wb");
    if (!out) die("cannot write order assembly");
    emit_order_sec(out, ".sbss", 8u, s_list, s_n, bw, &syms, inc_sbss, nsb, &emitted_hdr);
    if (bw == 1) {
        emit_order_sec(out, ".bss", 0xffffffffULL, b_list, b_n, bw, &syms, inc_sbss, nsb, &emitted_hdr);
    }
    if (fclose(out) != 0) die("close order assembly failed");

    for (i = 0; i < s_n; i++) free(s_list[i].name);
    for (i = 0; i < b_n; i++) free(b_list[i].name);
    free(s_list);
    free(b_list);
    free(inc_sbss);
    free(line);
    symmap_free(&syms);
}

/* ---- emit-per-object-bss ---- */

typedef struct {
    uint64_t addr;
    char *name;
    uint64_t size;
    size_t seq;
} ObjBssItem;

typedef struct {
    uint64_t obj_idx;
    ObjBssItem *items;
    size_t len;
    size_t cap;
} ObjBssBucket;

static int cmp_obj_bucket(const void *a, const void *b) {
    const ObjBssBucket *ba = (const ObjBssBucket *)a;
    const ObjBssBucket *bb = (const ObjBssBucket *)b;
    if (ba->obj_idx < bb->obj_idx) return -1;
    if (ba->obj_idx > bb->obj_idx) return 1;
    return 0;
}

static int cmp_obj_bss_item(const void *a, const void *b) {
    const ObjBssItem *ia = (const ObjBssItem *)a;
    const ObjBssItem *ib = (const ObjBssItem *)b;
    if (ia->addr < ib->addr) return -1;
    if (ia->addr > ib->addr) return 1;
    if (ia->seq < ib->seq) return -1;
    if (ia->seq > ib->seq) return 1;
    return 0;
}

static void emit_per_object_bss(
    const char *prog,
    const char *inc_meta_path,
    const char *commons_path,
    const char *outdir
) {
    SymMap syms;
    ObjBssBucket *buckets = NULL;
    size_t nb = 0u, cb = 0u, i, j;
    size_t prog_col = (size_t)-1;
    size_t seq = 0u;
    char *line = NULL;
    size_t cap = 0u;
    FILE *f;

    memset(&syms, 0, sizeof(syms));

    f = fopen(inc_meta_path, "rb");
    if (!f) die("cannot open inc.meta");
    while (read_line_dyn(f, &line, &cap)) {
        char *cols[6];
        size_t nc = split_tabs(line, cols, 6u);
        uint64_t idx;
        if (nc < 4u) continue;
        idx = parse_dec_u64(cols[0]);
        if (strcmp(cols[1], "DEF") == 0) {
            symmap_intern(&syms, cols[3])->is_def = 1;
        } else if (nc >= 5u && strcmp(cols[1], "COM") == 0 && strcmp(cols[2], ".bss") == 0) {
            uint64_t sz = parse_dec_u64(cols[3]);
            SymEntry *e = symmap_intern(&syms, cols[4]);
            if (!e->has_own || sz > e->own_sz) {
                e->has_own = 1;
                e->own_idx = idx;
                e->own_sz = sz;
            }
        }
    }
    fclose(f);

    f = fopen(commons_path, "rb");
    if (!f) die("cannot open commons order table");
    while (read_line_dyn(f, &line, &cap)) {
        char *cols[512];
        size_t nc;
        const char *nm;
        const SymEntry *e;
        char *plus;
        uint64_t addr;
        ObjBssBucket *bk = NULL;

        if (line[0] == '\0' || line[0] == '#') continue;
        nc = split_tabs(line, cols, 512u);
        if (nc < 3u) continue;
        if (strcmp(cols[0], "section") == 0 && strcmp(cols[1], "name") == 0) {
            prog_col = (size_t)-1;
            for (i = 2u; i < nc; i++) {
                if (strcmp(cols[i], prog) == 0) {
                    prog_col = i;
                    break;
                }
            }
            continue;
        }
        if (prog_col == (size_t)-1 || prog_col >= nc) continue;
        if (strcmp(cols[0], ".bss") != 0 || cols[prog_col][0] == '\0' || strcmp(cols[prog_col], "-") == 0) {
            continue;
        }
        nm = cols[1];
        e = symmap_find(&syms, nm);
        if (!e || e->is_def || !e->has_own) continue;
        plus = strchr(cols[prog_col], '+');
        if (!plus) die("malformed commons order cell");
        *plus = '\0';
        addr = parse_hex_u64(cols[prog_col]);

        for (i = 0; i < nb; i++) {
            if (buckets[i].obj_idx == e->own_idx) {
                bk = &buckets[i];
                break;
            }
        }
        if (!bk) {
            if (nb == cb) {
                cb = cb ? cb * 2u : 32u;
                buckets = (ObjBssBucket *)xrealloc(buckets, cb * sizeof(*buckets));
            }
            bk = &buckets[nb++];
            memset(bk, 0, sizeof(*bk));
            bk->obj_idx = e->own_idx;
        }
        if (bk->len == bk->cap) {
            bk->cap = bk->cap ? bk->cap * 2u : 8u;
            bk->items = (ObjBssItem *)xrealloc(bk->items, bk->cap * sizeof(*bk->items));
        }
        bk->items[bk->len].addr = addr;
        bk->items[bk->len].name = xstrdup(nm);
        bk->items[bk->len].size = e->own_sz;
        bk->items[bk->len].seq = seq++;
        bk->len++;
    }
    fclose(f);

    if (nb > 1u) qsort(buckets, nb, sizeof(*buckets), cmp_obj_bucket);
    for (i = 0; i < nb; i++) {
        ObjBssBucket *bk = &buckets[i];
        if (bk->len >= 2u) {
            size_t path_cap = strlen(outdir) + 48u;
            char *path = (char *)xmalloc(path_cap);
            FILE *out;
            uint64_t cur = 0u;
            qsort(bk->items, bk->len, sizeof(*bk->items), cmp_obj_bss_item);
            snprintf(path, path_cap, "%s/ob%llu.s", outdir, (unsigned long long)bk->obj_idx);
            out = fopen(path, "wb");
            if (!out) die("cannot write per-object bss assembly");
            fputs("\t.section .bss\r\n", out);
            for (j = 0; j < bk->len; j++) {
                uint64_t sz = bk->items[j].size;
                uint64_t al = uninit_align(sz);
                uint64_t nxt = align_up(cur, al);
                if (nxt > cur) {
                    fprintf(out, "\t.space %llu\r\n", (unsigned long long)(nxt - cur));
                    cur = nxt;
                }
                fprintf(
                    out,
                    "\t.globl %s\r\n%s:\r\n\t.space %llu\r\n",
                    bk->items[j].name,
                    bk->items[j].name,
                    (unsigned long long)sz
                );
                cur += sz;
            }
            if (fclose(out) != 0) die("close per-object bss assembly failed");
            printf("%llu\n", (unsigned long long)bk->obj_idx);
            free(path);
        }
        for (j = 0; j < bk->len; j++) free(bk->items[j].name);
        free(bk->items);
    }
    free(buckets);
    free(line);
    symmap_free(&syms);
}

/* ---- PS1 asset formatting & direct retail extraction ---- */

static void normalize_ps1_layout(const char *layout, char *out, size_t cap) {
    if (strncmp(layout, "asm_psx ", 8u) == 0) {
        if (11u + strlen(layout + 8u) >= cap) die("asset layout too long");
        snprintf(out, cap, "asm_dollar %s", layout + 8u);
    } else {
        if (strlen(layout) >= cap) die("asset layout too long");
        snprintf(out, cap, "%s", layout);
    }
}

static void asset(const char *raw_path, const char *out_path, const char *layout) {
    size_t n = 0;
    uint8_t *b = read_file_all(raw_path, &n);
    char l[512];
    normalize_ps1_layout(layout, l, sizeof(l));
    emit_data_array(b, n, l, "compact", out_path);
    free(b);
}

static void extract_ps1_asset(
    const char *exe_path,
    const char *fmt,
    const char *load_hex,
    const char *addr_hex,
    const char *size_str,
    const char *expected_sha,
    const char *layout,
    const char *out_path
) {
    size_t n = 0;
    int is_raw = (strcmp(fmt, "raw") == 0);
    size_t hdr = is_raw ? 0u : 2048u;
    uint8_t *b = read_file_all(exe_path, &n);
    uint64_t taddr = is_raw ? parse_u64(load_hex) : (uint64_t)u32_at(b, n, 24u);
    uint64_t addr = parse_hex_u64(addr_hex);
    uint64_t sz = parse_dec_u64(size_str);
    uint64_t off64;
    char got[65];
    char l[512];

    if (addr < taddr) die("asset address below load address");
    off64 = (uint64_t)hdr + (addr - taddr);
    if (off64 > (uint64_t)n || sz > (uint64_t)n - off64) die("asset slice out of bounds");
    sha256_bytes(b + (size_t)off64, (size_t)sz, got);
    if (!hex_eq_ci(got, expected_sha)) {
        fprintf(stderr, "error: asset %s sha256 %s != %s\n", out_path, got, expected_sha);
        free(b);
        exit(1);
    }
    normalize_ps1_layout(layout, l, sizeof(l));
    emit_data_array(b + (size_t)off64, (size_t)sz, l, "compact", out_path);
    free(b);
}

static void read_u32(const char *file, const char *off) {
    size_t n = 0;
    uint8_t *b = read_file_all(file, &n);
    size_t p = (size_t)parse_u64(off);
    printf("%u\n", (unsigned)u32_at(b, n, p));
    free(b);
}

/* ---- Native multi-threaded PS1 verification build executor (ps1-build) ---- */

typedef struct {
    char **items;
    size_t len;
    size_t cap;
} PbStrVec;

static void pb_sv_push(PbStrVec *v, const char *s) {
    if (v->len == v->cap) {
        v->cap = v->cap ? v->cap * 2u : 16u;
        v->items = (char **)xrealloc(v->items, v->cap * sizeof(char *));
    }
    v->items[v->len++] = xstrdup(s);
}

static void pb_sv_free(PbStrVec *v) {
    for (size_t i = 0; i < v->len; i++) free(v->items[i]);
    free(v->items);
    v->items = NULL;
    v->len = v->cap = 0u;
}

static void pb_sv_push_ws(PbStrVec *v, const char *s) {
    const char *p = s;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (!*p) break;
        const char *st = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
        size_t n = (size_t)(p - st);
        char *tok = (char *)xmalloc(n + 1u);
        memcpy(tok, st, n);
        tok[n] = '\0';
        if (v->len == v->cap) {
            v->cap = v->cap ? v->cap * 2u : 16u;
            v->items = (char **)xrealloc(v->items, v->cap * sizeof(char *));
        }
        v->items[v->len++] = tok;
    }
}

static int pb_glob_match(const char *pat, const char *str) {
    while (*pat) {
        if (*pat == '*') {
            while (*pat == '*') pat++;
            if (!*pat) return 1;
            while (*str) {
                if (pb_glob_match(pat, str)) return 1;
                str++;
            }
            return 0;
        }
        if (!*str) return 0;
        if (*pat == '?') {
            pat++;
            str++;
        } else if (*pat == '[') {
            const char *q = pat + 1;
            int neg = 0, ok = 0;
            if (*q == '!' || *q == '^') { neg = 1; q++; }
            while (*q && *q != ']') {
                if (q[1] == '-' && q[2] && q[2] != ']') {
                    if ((unsigned char)*str >= (unsigned char)q[0]
                        && (unsigned char)*str <= (unsigned char)q[2]) ok = 1;
                    q += 3;
                } else {
                    if (*str == *q) ok = 1;
                    q++;
                }
            }
            if (*q != ']') return 0;
            if (neg) ok = !ok;
            if (!ok) return 0;
            pat = q + 1;
            str++;
        } else {
            if (*pat != *str) return 0;
            pat++;
            str++;
        }
    }
    return *str == '\0';
}

static void pb_dirname(const char *path, char *out, size_t cap) {
    const char *s1 = strrchr(path, '/');
    const char *s2 = strrchr(path, '\\');
    const char *sl = s1 > s2 ? s1 : s2;
    if (!sl) {
        snprintf(out, cap, ".");
        return;
    }
    size_t n = (size_t)(sl - path);
    if (n == 0u) {
        snprintf(out, cap, "/");
        return;
    }
    if (n + 1u > cap) die("dirname path too long");
    memcpy(out, path, n);
    out[n] = '\0';
}

static const char *pb_basename(const char *path) {
    const char *s1 = strrchr(path, '/');
    const char *s2 = strrchr(path, '\\');
    const char *sl = s1 > s2 ? s1 : s2;
    return sl ? sl + 1 : path;
}

static int pb_is_word_ch(int ch) {
    return isalnum((unsigned char)ch) || ch == '_';
}

static int pb_starts_ci(const char *s, const char *kw) {
    while (*kw) {
        if (tolower((unsigned char)*s) != tolower((unsigned char)*kw)) return 0;
        s++;
        kw++;
    }
    return !pb_is_word_ch((unsigned char)*s);
}

static int pb_asm_needs_cpp(const char *text) {
    static const char *const kws[] = {
        "include", "define", "undef", "if", "ifdef", "ifndef", "elif", "else", "endif"
    };
    const char *p = text;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#') {
            p++;
            while (*p == ' ' || *p == '\t') p++;
            for (size_t i = 0; i < sizeof(kws) / sizeof(kws[0]); i++) {
                size_t kl = strlen(kws[i]);
                if (strncmp(p, kws[i], kl) == 0 && !pb_is_word_ch((unsigned char)p[kl])) return 1;
            }
        }
        while (*p && *p != '\n') p++;
        if (*p == '\n') p++;
    }
    return 0;
}

static int pb_asm_has_globl(const char *text) {
    const char *p = text;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '.' && pb_starts_ci(p + 1, "globl")) return 1;
        while (*p && *p != '\n') p++;
        if (*p == '\n') p++;
    }
    return 0;
}

static int pb_asm_has_raw_include(const char *text) {
    const char *p = text;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#') {
            p++;
            while (*p == ' ' || *p == '\t') p++;
        }
        if (pb_starts_ci(p, "include")) return 1;
        while (*p && *p != '\n') p++;
        if (*p == '\n') p++;
    }
    return 0;
}

static int pb_asm_has_inc_or_incbin(const char *text) {
    const char *p = text;
    int boundary = 1;
    while (*p) {
        if (boundary) {
            const char *q = (*p == '.') ? p + 1 : p;
            if (pb_starts_ci(q, "include") || pb_starts_ci(q, "incbin")) return 1;
        }
        boundary = (*p == ' ' || *p == '\t' || *p == ':' || *p == '\n' || *p == '\r');
        p++;
    }
    return 0;
}

static void pb_extract_cflags_info(const char *cflags, char *gflag, size_t gcap, int *has_o0) {
    gflag[0] = '\0';
    *has_o0 = 0;
    const char *p = cflags;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        const char *st = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        size_t n = (size_t)(p - st);
        if (n == 3u && memcmp(st, "-O0", 3u) == 0) *has_o0 = 1;
        if (n >= 3u && st[0] == '-' && st[1] == 'G') {
            int digits = 1;
            for (size_t i = 2u; i < n; i++) {
                if (!isdigit((unsigned char)st[i])) { digits = 0; break; }
            }
            if (digits && n + 1u <= gcap) {
                memcpy(gflag, st, n);
                gflag[n] = '\0';
            }
        }
    }
}

typedef struct {
    char *id;
    char *file;
    char *sha256;
    char *kit_var;
    int is_dos; /* 0 = win32, 1 = dos, 2 = host (native override) */
    char *kit_dir;
    char *override_path;
    char resolved[4096];
} PbTool;

static const char *pb_tool_mode_name(int mode) {
    if (mode == 1) return "dos";
    if (mode == 2) return "host";
    return "win32";
}

static int pb_ends_with_exe_ci(const char *path) {
    size_t n = strlen(path);
    if (n < 4u) return 0;
    const char *e = path + n - 4u;
    return e[0] == '.'
        && (e[1] == 'e' || e[1] == 'E')
        && (e[2] == 'x' || e[2] == 'X')
        && (e[3] == 'e' || e[3] == 'E');
}

typedef struct {
    char *scope;
    char *pattern;
    char *cc_ref;
    char *cc_os;
    char *cflags;
    char *as_ref;
    char *as_os;
    int div_checks;
    int src_prefix;
} PbRecipe;

typedef struct {
    char *scope;
    char *lib_name;
    char *kit_file;
    char *kit_sha;
    char *release;
} PbLibRow;

typedef struct {
    char *file;
    char *sha;
    char cached_path[4096];
} PbVerifiedLib;

typedef struct {
    char *src_path;
    char *src_rel;
    char *hinc;
    char *hinc_rel;
    char *defines;
    int is_asm;
    char *cc1_path;
    int cc1_dos;
    char *cflags;
    char *as_path;
    int as_dos;
    int div_checks;
    int src_prefix;
    char l1_key[65];
    char obj_path[4096];
} PbUnitTask;

typedef struct {
    char *prog;
    char *exe_name;
    char *cmd_file;
    char *objs_in;
    char *hdrs_in;
    char *defines;
    char *want_sha;
    char *marker;
    char *bname;
    char *link_id;
    char *out_subdir;
    char *lib_defines;
    char *fmt;
    PbStrVec pre_lines;
    PbStrVec regs_lines;
    size_t *unit_idxs;
    size_t n_units;
    size_t *lib_idxs;
    size_t n_libs;
    char result_line[512];
} PbProg;

typedef struct {
    char key[65];
    int failed;
} PbFlight;

typedef struct {
    char root[4096];
    char nroot[4096];
    char config_dir[1024];
    char build_dir[4096];
    char report_dir[4096];
    char build_mode[64];
    char tool_sha[65];
    char primary_kit[4096];
    char include_kit[4096];
    char lib_dir[4096];
    char sdk_inc[4096];
    char sdk_lib[4096];
    char h_gen[4096];
    char h_sdk[4096];
    char run_cache[4096];
    char win32_runner[1024];
    char dos_runner_bin[4096];
    char dos_runner_args[1024];
    char dos_runner[4096];
    char cpp_id[64];
    char asmpsx_id[64];
    char dmpsx_id[64];
    char link_id[64];
    int jobs;
    int scoped_libs;
    int has_unit_recipes;
    int needs_dos;
    size_t report_total;
    PbStrVec kit_roots;
    PbStrVec wants;
    PbStrVec report_stems;
    PbTool *tools;
    size_t n_tools;
    size_t cap_tools;
    const PbTool *t_cpp;
    const PbTool *t_asmpsx;
    const PbTool *t_dmpsx;
    const PbTool *t_link;
    PbRecipe *recipes;
    size_t n_recipes;
    size_t cap_recipes;
    PbLibRow *lib_rows;
    size_t n_lib_rows;
    size_t cap_lib_rows;
    PbVerifiedLib *vlibs;
    size_t n_vlibs;
    size_t cap_vlibs;
    PbUnitTask *units;
    size_t n_units;
    size_t cap_units;
    PbProg *progs;
    size_t n_progs;
    size_t cap_progs;
    BtMutex dos_lock;
    BtMutex cache_lock;
    BtCond cache_cond;
    BtMutex io_lock;
    PbFlight *flights;
    size_t n_flights;
    size_t cap_flights;
} PbCtx;

static const PbTool *pb_find_tool_by_id(const PbCtx *ctx, const char *id) {
    if (!id || !*id || strcmp(id, "-") == 0) return NULL;
    for (size_t i = 0; i < ctx->n_tools; i++) {
        if (strcmp(ctx->tools[i].id, id) == 0) return &ctx->tools[i];
    }
    return NULL;
}

static void pb_dump_file_stderr(const char *path, BtMutex *io_lock) {
    if (!bt_file_exists(path)) return;
    size_t n = 0;
    uint8_t *b = read_file_all(path, &n);
    if (n > 0u) {
        bt_mutex_lock(io_lock);
        fwrite(b, 1u, n, stderr);
        if (b[n - 1u] != '\n') fputc('\n', stderr);
        fflush(stderr);
        bt_mutex_unlock(io_lock);
    }
    free(b);
}

static int pb_run_tool(
    PbCtx *ctx,
    int is_dos,
    const char *tool_path,
    const char *const *extra_args,
    size_t n_extra,
    const char *cwd,
    const char *tmpdir,
    const char *stdout_path,
    const char *stderr_path
) {
    PbStrVec av = { NULL, 0u, 0u };
    char nat_tool[4096];
    bt_to_native_path(tool_path, nat_tool, sizeof(nat_tool));
    if (is_dos == 1) {
        if (ctx->dos_runner_bin[0]) {
            pb_sv_push(&av, ctx->dos_runner_bin);
            if (ctx->dos_runner_args[0]) pb_sv_push_ws(&av, ctx->dos_runner_args);
            pb_sv_push(&av, nat_tool);
        } else if (ctx->dos_runner[0]) {
            pb_sv_push_ws(&av, ctx->dos_runner);
            pb_sv_push(&av, nat_tool);
        } else {
            bt_mutex_lock(&ctx->io_lock);
            fprintf(stderr, "error: DOS tool requires DOS_RUNNER or DOS_RUNNER_BIN\n");
            bt_mutex_unlock(&ctx->io_lock);
            pb_sv_free(&av);
            return 1;
        }
    } else if (is_dos == 2 && !pb_ends_with_exe_ci(tool_path)) {
        pb_sv_push(&av, nat_tool);
    } else {
        if (ctx->win32_runner[0]) {
            pb_sv_push_ws(&av, ctx->win32_runner);
            pb_sv_push(&av, tool_path);
        } else {
#ifdef _WIN32
            pb_sv_push(&av, nat_tool);
#else
            bt_mutex_lock(&ctx->io_lock);
            fprintf(stderr, "error: Win32 tool requires WIN32_RUNNER on this host\n");
            bt_mutex_unlock(&ctx->io_lock);
            pb_sv_free(&av);
            return 1;
#endif
        }
    }
    for (size_t i = 0; i < n_extra; i++) pb_sv_push(&av, extra_args[i]);
    if (av.len == av.cap) {
        av.cap = av.cap ? av.cap * 2u : 16u;
        av.items = (char **)xrealloc(av.items, av.cap * sizeof(char *));
    }
    av.items[av.len] = NULL;

    if (is_dos == 1) bt_mutex_lock(&ctx->dos_lock);
    int rc = bt_spawn((const char *const *)av.items, cwd, tmpdir, stdout_path, stderr_path);
    if (is_dos == 1) bt_mutex_unlock(&ctx->dos_lock);
    pb_sv_free(&av);
    return rc;
}

static const PbRecipe *pb_lookup_recipe(
    const PbCtx *ctx,
    const char *scope,
    const char *key,
    int allow_glob
) {
    for (size_t i = 0; i < ctx->n_recipes; i++) {
        const PbRecipe *r = &ctx->recipes[i];
        if (strcmp(r->scope, scope) != 0) continue;
        if (allow_glob && (strchr(r->pattern, '*') || strchr(r->pattern, '?') || strchr(r->pattern, '['))) {
            if (pb_glob_match(r->pattern, key)) return r;
        } else if (strcmp(r->pattern, key) == 0) {
            return r;
        }
    }
    return NULL;
}

static const PbRecipe *pb_select_recipe(const PbCtx *ctx, const char *prog, const char *unit_rel) {
    const PbRecipe *r = NULL;
    if (ctx->has_unit_recipes && unit_rel) r = pb_lookup_recipe(ctx, "unit", unit_rel, 1);
    if (!r) r = pb_lookup_recipe(ctx, "program", prog, 0);
    if (!r) r = pb_lookup_recipe(ctx, "default", "*", 0);
    return r;
}

static void pb_resolve_recipe_tool(
    const PbCtx *ctx,
    const char *ref,
    const char *os_ref,
    const char **out_path,
    int *out_dos
) {
    *out_path = "";
    *out_dos = 0;
    if (!ref || !*ref || strcmp(ref, "-") == 0) return;
    if (strncmp(ref, "TOOL:", 5u) == 0) {
        const PbTool *t = pb_find_tool_by_id(ctx, ref + 5u);
        if (t) {
            *out_path = t->resolved;
            *out_dos = t->is_dos;
        }
    }
    if (os_ref && strncmp(os_ref, "TOOLOS:", 7u) == 0) {
        const PbTool *t = pb_find_tool_by_id(ctx, os_ref + 7u);
        if (t) *out_dos = t->is_dos;
    }
}

static int pb_is_transient_cpp_crash(int rc) {
    uint32_t u = (uint32_t)rc;
    return u == 0xC0000005u || u == 0xC0000374u || u == 0xC0000409u;
}

static int pb_run_cpp_with_retry(
    PbCtx *ctx,
    const char *const *args,
    size_t n_args,
    const char *cwd,
    const char *tmpdir,
    const char *err_path
) {
    int rc = 1;
    for (int attempt = 0; attempt < 3; attempt++) {
        rc = pb_run_tool(ctx, ctx->t_cpp->is_dos, ctx->t_cpp->resolved, args, n_args, cwd, tmpdir, err_path, err_path);
        if (rc == 0 || !pb_is_transient_cpp_crash(rc)) break;
    }
    return rc;
}

static size_t pb_intern_unit(
    PbCtx *ctx,
    const char *src_path,
    const char *src_rel,
    const char *hinc,
    const char *hinc_rel,
    const char *defines,
    int is_asm,
    const PbRecipe *rec
) {
    const char *cc1 = "";
    const char *as = "";
    int cc1_dos = 0, as_dos = 0;
    pb_resolve_recipe_tool(ctx, rec->cc_ref, rec->cc_os, &cc1, &cc1_dos);
    pb_resolve_recipe_tool(ctx, rec->as_ref, rec->as_os, &as, &as_dos);

    Sha256Ctx sc;
    sha256_init(&sc);
    const char *parts[] = {
        is_asm ? "s" : "c", src_path, hinc, defines, cc1, cc1_dos ? "1" : "0",
        rec->cflags, as, as_dos ? "1" : "0", rec->div_checks ? "1" : "0",
        rec->src_prefix ? "1" : "0", ctx->t_asmpsx ? ctx->t_asmpsx->resolved : "",
        ctx->t_dmpsx ? ctx->t_dmpsx->resolved : ""
    };
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        sha256_update(&sc, (const uint8_t *)parts[i], strlen(parts[i]) + 1u);
    }
    char key[65];
    sha256_final_hex(&sc, key);
    for (size_t i = 0; i < ctx->n_units; i++) {
        if (strcmp(ctx->units[i].l1_key, key) == 0) return i;
    }
    if (ctx->n_units == ctx->cap_units) {
        ctx->cap_units = ctx->cap_units ? ctx->cap_units * 2u : 256u;
        ctx->units = (PbUnitTask *)xrealloc(ctx->units, ctx->cap_units * sizeof(PbUnitTask));
    }
    size_t idx = ctx->n_units++;
    PbUnitTask *u = &ctx->units[idx];
    memset(u, 0, sizeof(*u));
    u->src_path = xstrdup(src_path);
    u->src_rel = xstrdup(src_rel);
    u->hinc = xstrdup(hinc);
    u->hinc_rel = xstrdup(hinc_rel);
    u->defines = xstrdup(defines);
    u->is_asm = is_asm;
    u->cc1_path = xstrdup(cc1);
    u->cc1_dos = cc1_dos;
    u->cflags = xstrdup(rec->cflags);
    u->as_path = xstrdup(as);
    u->as_dos = as_dos;
    u->div_checks = rec->div_checks;
    u->src_prefix = rec->src_prefix;
    memcpy(u->l1_key, key, 65u);
    return idx;
}

static size_t pb_intern_verified_lib(PbCtx *ctx, const char *file, const char *sha) {
    for (size_t i = 0; i < ctx->n_vlibs; i++) {
        if (eq_ci(ctx->vlibs[i].file, file) && hex_eq_ci(ctx->vlibs[i].sha, sha)) return i;
    }
    if (ctx->n_vlibs == ctx->cap_vlibs) {
        ctx->cap_vlibs = ctx->cap_vlibs ? ctx->cap_vlibs * 2u : 32u;
        ctx->vlibs = (PbVerifiedLib *)xrealloc(ctx->vlibs, ctx->cap_vlibs * sizeof(PbVerifiedLib));
    }
    size_t idx = ctx->n_vlibs++;
    PbVerifiedLib *v = &ctx->vlibs[idx];
    memset(v, 0, sizeof(*v));
    v->file = xstrdup(file);
    v->sha = xstrdup(sha);
    return idx;
}

static int pb_flight_acquire(PbCtx *ctx, const char *pkey, const char *cache_obj) {
    bt_mutex_lock(&ctx->cache_lock);
    for (;;) {
        if (bt_file_exists(cache_obj)) {
            bt_mutex_unlock(&ctx->cache_lock);
            return 0; /* already cached */
        }
        int found = 0;
        for (size_t i = 0; i < ctx->n_flights; i++) {
            if (strcmp(ctx->flights[i].key, pkey) == 0) { found = 1; break; }
        }
        if (!found) {
            if (ctx->n_flights == ctx->cap_flights) {
                ctx->cap_flights = ctx->cap_flights ? ctx->cap_flights * 2u : 64u;
                ctx->flights = (PbFlight *)xrealloc(ctx->flights, ctx->cap_flights * sizeof(PbFlight));
            }
            memcpy(ctx->flights[ctx->n_flights].key, pkey, 65u);
            ctx->flights[ctx->n_flights].failed = 0;
            ctx->n_flights++;
            bt_mutex_unlock(&ctx->cache_lock);
            return 1; /* caller owns compile */
        }
        bt_cond_wait(&ctx->cache_cond, &ctx->cache_lock);
    }
}

static void pb_flight_release(PbCtx *ctx, const char *pkey) {
    bt_mutex_lock(&ctx->cache_lock);
    for (size_t i = 0; i < ctx->n_flights; i++) {
        if (strcmp(ctx->flights[i].key, pkey) == 0) {
            ctx->flights[i] = ctx->flights[ctx->n_flights - 1u];
            ctx->n_flights--;
            break;
        }
    }
    bt_cond_broadcast(&ctx->cache_cond);
    bt_mutex_unlock(&ctx->cache_lock);
}

static int pb_compile_unit_worker(size_t idx, void *vctx) {
    PbCtx *ctx = (PbCtx *)vctx;
    PbUnitTask *u = &ctx->units[idx];
    char wdir[4096], nwdir[4096], sdir[4096], nsdir[4096], nhinc[4096];
    char rel_sdir[1024], rel_hinc[1024];
    char err_path[4096], gflag[32];
    int has_o0 = 0;

    snprintf(wdir, sizeof(wdir), "%.3900s/work/u_%zu", ctx->build_dir, idx);
    bt_rm_rf(wdir);
    if (!bt_mkdir_p(wdir)) {
        bt_mutex_lock(&ctx->io_lock);
        fprintf(stderr, "error: mkdir failed: %s\n", wdir);
        bt_mutex_unlock(&ctx->io_lock);
        return 1;
    }
    bt_to_native_path(wdir, nwdir, sizeof(nwdir));
    pb_dirname(u->src_path, sdir, sizeof(sdir));
    bt_to_native_path(sdir, nsdir, sizeof(nsdir));
    bt_to_native_path(u->hinc, nhinc, sizeof(nhinc));
    pb_dirname(u->src_rel, rel_sdir, sizeof(rel_sdir));
    snprintf(rel_hinc, sizeof(rel_hinc), "%s", u->hinc_rel);
    {
        size_t rl = strlen(rel_hinc);
        while (rl > 1u && (rel_hinc[rl - 1u] == '/' || rel_hinc[rl - 1u] == '\\')) rel_hinc[--rl] = '\0';
    }
    snprintf(err_path, sizeof(err_path), "%.3900s/tool.err", wdir);
    pb_extract_cflags_info(u->cflags, gflag, sizeof(gflag), &has_o0);

    char inc_s[1100], inc_h[1100], inc_g[4120], inc_k[4120];
    snprintf(inc_s, sizeof(inc_s), "-I%.1020s/", rel_sdir);
    snprintf(inc_h, sizeof(inc_h), "-I%.1020s/", rel_hinc);
    snprintf(inc_g, sizeof(inc_g), "-I%.4090s/", ctx->h_gen);
    snprintf(inc_k, sizeof(inc_k), "-I%.4090s/", ctx->h_sdk);

    if (!u->is_asm) {
        char in_i[4096], nin_i[4096];
        snprintf(in_i, sizeof(in_i), "%.3900s/in.i", wdir);
        bt_to_native_path(in_i, nin_i, sizeof(nin_i));
        PbStrVec args = { NULL, 0u, 0u };
        pb_sv_push(&args, "-undef");
        pb_sv_push(&args, "-lang-c");
        pb_sv_push(&args, "-D__GNUC__=2");
        pb_sv_push(&args, "-Dmips");
        pb_sv_push(&args, "-D__mips__");
        pb_sv_push(&args, "-D__mips");
        pb_sv_push(&args, "-Dpsx");
        pb_sv_push(&args, "-D__psx__");
        pb_sv_push(&args, "-D__psx");
        pb_sv_push(&args, "-D_PSYQ");
        pb_sv_push(&args, "-D__EXTENSIONS__");
        pb_sv_push(&args, "-D_MIPSEL");
        pb_sv_push(&args, "-D__CHAR_UNSIGNED__");
        pb_sv_push(&args, "-D_LANGUAGE_C");
        pb_sv_push(&args, "-DLANGUAGE_C");
        if (!has_o0) pb_sv_push(&args, "-D__OPTIMIZE__");
        if (u->defines[0] && strcmp(u->defines, "-") != 0) {
            PbStrVec defs = { NULL, 0u, 0u };
            pb_sv_push_ws(&defs, u->defines);
            for (size_t i = 0; i < defs.len; i++) {
                char darg[512];
                snprintf(darg, sizeof(darg), "-D%.500s", defs.items[i]);
                pb_sv_push(&args, darg);
            }
            pb_sv_free(&defs);
        }
        pb_sv_push(&args, inc_s);
        pb_sv_push(&args, inc_h);
        pb_sv_push(&args, inc_g);
        pb_sv_push(&args, inc_k);
        pb_sv_push(&args, u->src_rel);
        pb_sv_push(&args, nin_i);
        int rc = pb_run_cpp_with_retry(ctx, (const char *const *)args.items, args.len, ctx->nroot, nwdir, err_path);
        pb_sv_free(&args);
        if (rc != 0) {
            bt_mutex_lock(&ctx->io_lock);
            fprintf(stderr, "error: cpp failed (rc=%d) on %s\n", rc, u->src_path);
            bt_mutex_unlock(&ctx->io_lock);
            pb_dump_file_stderr(err_path, &ctx->io_lock);
            bt_rm_rf(wdir);
            return 1;
        }

        char isha[65], pkey[65], cache_obj[4096];
        sha256_file(in_i, isha);
        Sha256Ctx sc;
        sha256_init(&sc);
        const char *kparts[] = {
            "c", "v2", ctx->tool_sha, isha, u->cc1_path, pb_tool_mode_name(u->cc1_dos),
            u->cflags, u->as_path, pb_tool_mode_name(u->as_dos), u->div_checks ? "yes" : "no",
            u->src_prefix ? "yes" : "no", ctx->t_dmpsx ? ctx->t_dmpsx->resolved : "",
            ctx->t_dmpsx ? pb_tool_mode_name(ctx->t_dmpsx->is_dos) : ""
        };
        for (size_t i = 0; i < sizeof(kparts) / sizeof(kparts[0]); i++) {
            sha256_update(&sc, (const uint8_t *)kparts[i], strlen(kparts[i]) + 1u);
        }
        sha256_final_hex(&sc, pkey);
        snprintf(cache_obj, sizeof(cache_obj), "%.3900s/objcache/p_%s.obj", ctx->build_dir, pkey);

        if (pb_flight_acquire(ctx, pkey, cache_obj)) {
            int ok = 1;
            PbStrVec ca = { NULL, 0u, 0u };
            pb_sv_push(&ca, "-quiet");
            if (u->cflags[0] && strcmp(u->cflags, "-") != 0) pb_sv_push_ws(&ca, u->cflags);
            pb_sv_push(&ca, "in.i");
            pb_sv_push(&ca, "-o");
            pb_sv_push(&ca, "in.s");
            int crc = pb_run_tool(ctx, u->cc1_dos, u->cc1_path, (const char *const *)ca.items, ca.len, wdir, nwdir, err_path, err_path);
            if (crc != 0) {
                bt_mutex_lock(&ctx->io_lock);
                fprintf(stderr, "error: cc1 failed (rc=%d) on %s\n", crc, u->src_path);
                bt_mutex_unlock(&ctx->io_lock);
                pb_dump_file_stderr(err_path, &ctx->io_lock);
                ok = 0;
            }
            pb_sv_free(&ca);

            if (ok) {
                PbStrVec aa = { NULL, 0u, 0u };
                pb_sv_push(&aa, "-q");
                if (u->src_prefix) pb_sv_push(&aa, "-P");
                if (gflag[0]) pb_sv_push(&aa, gflag);
                if (!u->div_checks) pb_sv_push(&aa, "-0");
                pb_sv_push(&aa, "in.s");
                pb_sv_push(&aa, "-o");
                pb_sv_push(&aa, "out.obj");
                int arc = pb_run_tool(ctx, u->as_dos, u->as_path, (const char *const *)aa.items, aa.len, wdir, nwdir, err_path, err_path);
                if (arc != 0) {
                    bt_mutex_lock(&ctx->io_lock);
                    fprintf(stderr, "error: as failed (rc=%d) on %s\n", arc, u->src_path);
                    bt_mutex_unlock(&ctx->io_lock);
                    pb_dump_file_stderr(err_path, &ctx->io_lock);
                    ok = 0;
                }
                pb_sv_free(&aa);
            }

            char out_obj[4096];
            snprintf(out_obj, sizeof(out_obj), "%.3900s/out.obj", wdir);
            if (ok && ctx->t_dmpsx && inspect_sn_scan(out_obj, NULL)) {
                const char *da[2] = { "out.obj", "-b" };
                int drc = pb_run_tool(ctx, ctx->t_dmpsx->is_dos, ctx->t_dmpsx->resolved, da, 2u, wdir, nwdir, err_path, err_path);
                if (drc != 0) {
                    bt_mutex_lock(&ctx->io_lock);
                    fprintf(stderr, "error: dmpsx failed (rc=%d) on %s\n", drc, u->src_path);
                    bt_mutex_unlock(&ctx->io_lock);
                    pb_dump_file_stderr(err_path, &ctx->io_lock);
                    ok = 0;
                }
            }

            if (ok) {
                char tmp_obj[4096];
                snprintf(tmp_obj, sizeof(tmp_obj), "%.3900s.tmp.%zu", cache_obj, idx);
                if (!bt_copy_file(out_obj, tmp_obj) || !bt_rename_replace(tmp_obj, cache_obj)) {
                    bt_mutex_lock(&ctx->io_lock);
                    fprintf(stderr, "error: cache store failed for %s -> %s\n", out_obj, cache_obj);
                    bt_mutex_unlock(&ctx->io_lock);
                    bt_rm_rf(tmp_obj);
                    ok = 0;
                }
            }
            pb_flight_release(ctx, pkey);
            if (!ok) {
                bt_rm_rf(wdir);
                return 1;
            }
        }
        snprintf(u->obj_path, sizeof(u->obj_path), "%s", cache_obj);
        bt_rm_rf(wdir);
        return 0;
    }

    /* Assembly unit (.s) */
    char raw_s[4096], pp_s[4096];
    snprintf(raw_s, sizeof(raw_s), "%.3900s/raw.s", wdir);
    snprintf(pp_s, sizeof(pp_s), "%.3900s/pp.s", wdir);
    if (!bt_copy_file(u->src_path, raw_s)) {
        bt_mutex_lock(&ctx->io_lock);
        fprintf(stderr, "error: copy failed: %s\n", u->src_path);
        bt_mutex_unlock(&ctx->io_lock);
        bt_rm_rf(wdir);
        return 1;
    }
    size_t raw_len = 0;
    uint8_t *raw_buf = read_file_all(raw_s, &raw_len);
    const char *in_name = "raw.s";
    uint8_t *in_buf = raw_buf;
    size_t in_len = raw_len;
    uint8_t *pp_buf = NULL;

    if (pb_asm_needs_cpp((const char *)raw_buf)) {
        PbStrVec args = { NULL, 0u, 0u };
        pb_sv_push(&args, "-undef");
        pb_sv_push(&args, "-lang-asm");
        pb_sv_push(&args, "-traditional");
        pb_sv_push(&args, "-P");
        pb_sv_push(&args, "-D__GNUC__=2");
        pb_sv_push(&args, "-Dmips");
        pb_sv_push(&args, "-D__mips__");
        pb_sv_push(&args, "-D__mips");
        pb_sv_push(&args, "-Dpsx");
        pb_sv_push(&args, "-D__psx__");
        pb_sv_push(&args, "-D__psx");
        pb_sv_push(&args, "-D_PSYQ");
        pb_sv_push(&args, "-D__EXTENSIONS__");
        pb_sv_push(&args, "-D_MIPSEL");
        pb_sv_push(&args, "-D__CHAR_UNSIGNED__");
        pb_sv_push(&args, "-D_LANGUAGE_ASSEMBLY");
        pb_sv_push(&args, "-DLANGUAGE_ASSEMBLY");
        if (!has_o0) pb_sv_push(&args, "-D__OPTIMIZE__");
        if (u->defines[0] && strcmp(u->defines, "-") != 0) {
            PbStrVec defs = { NULL, 0u, 0u };
            pb_sv_push_ws(&defs, u->defines);
            for (size_t i = 0; i < defs.len; i++) {
                char darg[512];
                snprintf(darg, sizeof(darg), "-D%.500s", defs.items[i]);
                pb_sv_push(&args, darg);
            }
            pb_sv_free(&defs);
        }
        char npp_s[4096];
        bt_to_native_path(pp_s, npp_s, sizeof(npp_s));
        pb_sv_push(&args, inc_s);
        pb_sv_push(&args, inc_h);
        pb_sv_push(&args, inc_g);
        pb_sv_push(&args, inc_k);
        pb_sv_push(&args, u->src_rel);
        pb_sv_push(&args, npp_s);
        int rc = pb_run_cpp_with_retry(ctx, (const char *const *)args.items, args.len, ctx->nroot, nwdir, err_path);
        pb_sv_free(&args);
        if (rc != 0) {
            bt_mutex_lock(&ctx->io_lock);
            fprintf(stderr, "error: asm cpp failed (rc=%d) on %s\n", rc, u->src_path);
            bt_mutex_unlock(&ctx->io_lock);
            pb_dump_file_stderr(err_path, &ctx->io_lock);
            free(raw_buf);
            bt_rm_rf(wdir);
            return 1;
        }
        pp_buf = read_file_all(pp_s, &in_len);
        in_buf = pp_buf;
        in_name = "pp.s";
    }

    int use_asmpsx = (ctx->t_asmpsx != NULL && !pb_asm_has_globl((const char *)in_buf));
    int raw_inc = (use_asmpsx && pb_asm_has_raw_include((const char *)raw_buf));
    int has_inc = pb_asm_has_inc_or_incbin((const char *)in_buf);
    char eflag[2048];
    eflag[0] = '\0';
    if (use_asmpsx && u->defines[0] && strcmp(u->defines, "-") != 0) {
        PbStrVec defs = { NULL, 0u, 0u };
        pb_sv_push_ws(&defs, u->defines);
        for (size_t i = 0; i < defs.len; i++) {
            size_t cur = strlen(eflag);
            if (strchr(defs.items[i], '=')) {
                snprintf(eflag + cur, sizeof(eflag) - cur, "%s/e %s", cur ? " " : "", defs.items[i]);
            } else {
                snprintf(eflag + cur, sizeof(eflag) - cur, "%s/e %s=1", cur ? " " : "", defs.items[i]);
            }
        }
        pb_sv_free(&defs);
    }

    char isha[65], pkey[65], cache_obj[4096];
    sha256_bytes(in_buf, in_len, isha);
    free(pp_buf);
    free(raw_buf);

    Sha256Ctx sc;
    sha256_init(&sc);
    const char *kparts[] = {
        "s", "v2", ctx->tool_sha, isha, u->as_path, u->as_dos ? "dos" : "win32",
        gflag, u->div_checks ? "yes" : "no", u->src_prefix ? "yes" : "no",
        use_asmpsx ? "1" : "0", eflag, raw_inc ? "1" : "0",
        (raw_inc || has_inc) ? nsdir : "", (raw_inc || has_inc) ? nhinc : "",
        (raw_inc || has_inc) ? u->defines : "",
        ctx->t_asmpsx ? ctx->t_asmpsx->resolved : "",
        ctx->t_dmpsx ? ctx->t_dmpsx->resolved : "",
        ctx->t_dmpsx ? (ctx->t_dmpsx->is_dos ? "dos" : "win32") : ""
    };
    for (size_t i = 0; i < sizeof(kparts) / sizeof(kparts[0]); i++) {
        sha256_update(&sc, (const uint8_t *)kparts[i], strlen(kparts[i]) + 1u);
    }
    sha256_final_hex(&sc, pkey);
    if (has_inc) {
        snprintf(cache_obj, sizeof(cache_obj), "%.3900s/p_%s.obj", ctx->run_cache, pkey);
    } else {
        snprintf(cache_obj, sizeof(cache_obj), "%.3900s/objcache/p_%s.obj", ctx->build_dir, pkey);
    }

    if (pb_flight_acquire(ctx, pkey, cache_obj)) {
        int ok = 1;
        char out_obj[4096];
        snprintf(out_obj, sizeof(out_obj), "%.3900s/out.obj", wdir);
        if (!use_asmpsx) {
            PbStrVec aa = { NULL, 0u, 0u };
            pb_sv_push(&aa, "-q");
            if (u->src_prefix) pb_sv_push(&aa, "-P");
            if (gflag[0]) pb_sv_push(&aa, gflag);
            if (!u->div_checks) pb_sv_push(&aa, "-0");
            pb_sv_push(&aa, in_name);
            pb_sv_push(&aa, "-o");
            pb_sv_push(&aa, "out.obj");
            int arc = pb_run_tool(ctx, u->as_dos, u->as_path, (const char *const *)aa.items, aa.len, wdir, nwdir, err_path, err_path);
            if (arc != 0) {
                bt_mutex_lock(&ctx->io_lock);
                fprintf(stderr, "error: as failed (rc=%d) on %s\n", arc, u->src_path);
                bt_mutex_unlock(&ctx->io_lock);
                pb_dump_file_stderr(err_path, &ctx->io_lock);
                ok = 0;
            }
            pb_sv_free(&aa);
            if (ok && ctx->t_dmpsx && inspect_sn_scan(out_obj, NULL)) {
                const char *da[2] = { "out.obj", "-b" };
                int drc = pb_run_tool(ctx, ctx->t_dmpsx->is_dos, ctx->t_dmpsx->resolved, da, 2u, wdir, nwdir, err_path, err_path);
                if (drc != 0) {
                    bt_mutex_lock(&ctx->io_lock);
                    fprintf(stderr, "error: dmpsx failed (rc=%d) on %s\n", drc, u->src_path);
                    bt_mutex_unlock(&ctx->io_lock);
                    pb_dump_file_stderr(err_path, &ctx->io_lock);
                    ok = 0;
                }
            }
        } else {
            char rsp_path[4096];
            snprintf(rsp_path, sizeof(rsp_path), "%.3900s/asmpsx.rsp", wdir);
            FILE *rf = fopen(rsp_path, "wb");
            if (!rf) {
                ok = 0;
            } else {
                fprintf(rf, "/l /q %s /j %s /j %s /j %s /j %s %s,out.obj\r\n", eflag, nsdir, nhinc, ctx->h_gen, ctx->h_sdk, in_name);
                if (fclose(rf) != 0) ok = 0;
            }
            if (ok) {
                const char *ma[1] = { "@asmpsx.rsp" };
                int mrc = pb_run_tool(ctx, ctx->t_asmpsx->is_dos, ctx->t_asmpsx->resolved, ma, 1u, wdir, nwdir, err_path, err_path);
                if (mrc != 0) {
                    bt_mutex_lock(&ctx->io_lock);
                    fprintf(stderr, "error: asmpsx failed (rc=%d) on %s\n", mrc, u->src_path);
                    bt_mutex_unlock(&ctx->io_lock);
                    pb_dump_file_stderr(err_path, &ctx->io_lock);
                    ok = 0;
                }
            }
            if (ok && ctx->t_dmpsx && raw_inc && inspect_sn_scan(out_obj, NULL)) {
                const char *da[2] = { "out.obj", "-b" };
                int drc = pb_run_tool(ctx, ctx->t_dmpsx->is_dos, ctx->t_dmpsx->resolved, da, 2u, wdir, nwdir, err_path, err_path);
                if (drc != 0) {
                    bt_mutex_lock(&ctx->io_lock);
                    fprintf(stderr, "error: dmpsx failed (rc=%d) on %s\n", drc, u->src_path);
                    bt_mutex_unlock(&ctx->io_lock);
                    pb_dump_file_stderr(err_path, &ctx->io_lock);
                    ok = 0;
                }
            }
        }
        if (ok) {
            char tmp_obj[4096];
            snprintf(tmp_obj, sizeof(tmp_obj), "%.3900s.tmp.%zu", cache_obj, idx);
            if (!bt_copy_file(out_obj, tmp_obj) || !bt_rename_replace(tmp_obj, cache_obj)) {
                bt_mutex_lock(&ctx->io_lock);
                fprintf(stderr, "error: cache store failed for %s -> %s\n", out_obj, cache_obj);
                bt_mutex_unlock(&ctx->io_lock);
                bt_rm_rf(tmp_obj);
                ok = 0;
            }
        }
        pb_flight_release(ctx, pkey);
        if (!ok) {
            bt_rm_rf(wdir);
            return 1;
        }
    }
    snprintf(u->obj_path, sizeof(u->obj_path), "%s", cache_obj);
    bt_rm_rf(wdir);
    return 0;
}

static int pb_link_program_worker(size_t idx, void *vctx) {
    PbCtx *ctx = (PbCtx *)vctx;
    PbProg *pr = &ctx->progs[idx];
    char ldir[4096], nldir[4096], lnk_path[4096], log_path[4096], cpe_path[4096], out_dir[4096], out_path[4096];

    snprintf(ldir, sizeof(ldir), "%.3900s/link_%.128s", ctx->build_dir, pr->prog);
    bt_rm_rf(ldir);
    if (!bt_mkdir_p(ldir)) return 1;
    bt_to_native_path(ldir, nldir, sizeof(nldir));

    for (size_t i = 0; i < pr->n_units; i++) {
        char dst[4096];
        snprintf(dst, sizeof(dst), "%.3900s/o%zu.obj", ldir, i);
        if (!bt_link_or_copy(ctx->units[pr->unit_idxs[i]].obj_path, dst)) {
            bt_mutex_lock(&ctx->io_lock);
            fprintf(stderr, "error: %s: failed staging object %zu\n", pr->prog, i);
            bt_mutex_unlock(&ctx->io_lock);
            return 1;
        }
    }
    for (size_t i = 0; i < pr->n_libs; i++) {
        char dst[4096];
        snprintf(dst, sizeof(dst), "%.3900s/l%zu.lib", ldir, i);
        if (!bt_link_or_copy(ctx->vlibs[pr->lib_idxs[i]].cached_path, dst)) {
            bt_mutex_lock(&ctx->io_lock);
            fprintf(stderr, "error: %s: failed staging library %zu\n", pr->prog, i);
            bt_mutex_unlock(&ctx->io_lock);
            return 1;
        }
    }

    snprintf(lnk_path, sizeof(lnk_path), "%.3900s/link.lnk", ldir);
    FILE *lf = fopen(lnk_path, "wb");
    if (!lf) return 1;
    for (size_t i = 0; i < pr->pre_lines.len; i++) fprintf(lf, "%s\r\n", pr->pre_lines.items[i]);
    for (size_t i = 0; i < pr->n_units; i++) fprintf(lf, "\tinclude\t\"o%zu.obj\"\r\n", i);
    for (size_t i = 0; i < pr->n_libs; i++) fprintf(lf, "\tinclib\t\"l%zu.lib\"\r\n", i);
    for (size_t i = 0; i < pr->regs_lines.len; i++) fprintf(lf, "%s\r\n", pr->regs_lines.items[i]);
    if (fclose(lf) != 0) return 1;

    const PbTool *linker = ctx->t_link;
    if (pr->link_id[0] && strcmp(pr->link_id, "-") != 0) {
        const PbTool *ov = pb_find_tool_by_id(ctx, pr->link_id);
        if (ov) linker = ov;
    }
    snprintf(log_path, sizeof(log_path), "%.3900s/psylink.log", ldir);
    const char *la[5] = { "/c", "/m", "/n", "1024", "@link.lnk,out.cpe,out.sym,out.map" };
    if (pb_run_tool(ctx, linker->is_dos, linker->resolved, la, 5u, ldir, nldir, log_path, log_path) != 0) {
        pb_dump_file_stderr(log_path, &ctx->io_lock);
        return 1;
    }

    if (pr->out_subdir[0]) {
        snprintf(out_dir, sizeof(out_dir), "%.3800s/out/%.128s", ctx->build_dir, pr->out_subdir);
        snprintf(out_path, sizeof(out_path), "%.3950s/%.128s", out_dir, pr->exe_name);
    } else {
        snprintf(out_dir, sizeof(out_dir), "%.3900s/out", ctx->build_dir);
        snprintf(out_path, sizeof(out_path), "%.3950s/%.128s", out_dir, pr->exe_name);
    }
    bt_mutex_lock(&ctx->io_lock);
    int d_ok = bt_mkdir_p(out_dir);
    bt_mutex_unlock(&ctx->io_lock);
    if (!d_ok) return 1;

    snprintf(cpe_path, sizeof(cpe_path), "%.3900s/out.cpe", ldir);
    cpe_exe(cpe_path, out_path, pr->marker, pr->fmt);

    char got[65];
    sha256_file(out_path, got);
    if (!hex_eq_ci(got, pr->want_sha)) {
        bt_mutex_lock(&ctx->io_lock);
        fprintf(stderr, "error: %s (%s) sha256 mismatch: got %s, expected %s\n",
            pr->prog, pr->exe_name, got, pr->want_sha);
        bt_mutex_unlock(&ctx->io_lock);
        return 1;
    }
    uint64_t exesz = bt_file_size(out_path);
    snprintf(
        pr->result_line,
        sizeof(pr->result_line),
        "Building %s (%s)...\n  %s (%s): %s OK (%zu units + 0 library units; %zu kit libraries; 0 stated, 0/%llu bytes)\n",
        pr->prog, pr->exe_name, pr->prog, pr->exe_name, got,
        pr->n_units, pr->n_libs, (unsigned long long)exesz
    );
    return 0;
}

static int pb_find_sdk_subdir(
    const PbCtx *ctx,
    const char *first,
    const char *second,
    const char *const *subs,
    size_t nsubs,
    char *out,
    size_t out_cap
) {
    PbStrVec roots = { NULL, 0u, 0u };
    if (first && *first) pb_sv_push(&roots, first);
    if (second && *second) pb_sv_push(&roots, second);
    for (size_t i = 0; i < ctx->kit_roots.len; i++) pb_sv_push(&roots, ctx->kit_roots.items[i]);
    int ok = 0;
    for (size_t i = 0; i < roots.len && !ok; i++) {
        if (!bt_dir_exists(roots.items[i])) continue;
        for (size_t j = 0; j < nsubs; j++) {
            char cand[4096];
            snprintf(cand, sizeof(cand), "%s/%s", roots.items[i], subs[j]);
            if (bt_dir_exists(cand)) {
                snprintf(out, out_cap, "%s", cand);
                ok = 1;
                break;
            }
        }
    }
    pb_sv_free(&roots);
    return ok;
}

static int pb_want_matches(const PbCtx *ctx, const char *prog, const char *exe, const char *bname) {
    if (ctx->wants.len == 0u) return 1;
    for (size_t i = 0; i < ctx->wants.len; i++) {
        const char *w = ctx->wants.items[i];
        if (strcmp(w, prog) == 0 || strcmp(w, exe) == 0) return 1;
        if (bname && *bname && strcmp(bname, "-") != 0 && strcmp(w, bname) == 0) return 1;
    }
    return 0;
}

static int pb_parse_quoted_directive(const char *line, const char *kw, char *out, size_t cap) {
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == ';') return 0;
    size_t kl = strlen(kw);
    if (strncmp(p, kw, kl) != 0 || (p[kl] != ' ' && p[kl] != '\t')) return 0;
    p += kl;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"') return 0;
    p++;
    const char *q = strchr(p, '"');
    if (!q) return 0;
    size_t n = (size_t)(q - p);
    if (n + 1u > cap) die("directive path too long");
    memcpy(out, p, n);
    out[n] = '\0';
    return 1;
}

static int pb_starts_kw(const char *line, const char *kw) {
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    size_t kl = strlen(kw);
    return strncmp(p, kw, kl) == 0 && (p[kl] == ' ' || p[kl] == '\t');
}

static void pb_cat(char *dst, size_t cap, const char *const *parts, size_t n) {
    size_t pos = 0u;
    for (size_t i = 0; i < n; i++) {
        size_t l = strlen(parts[i]);
        if (pos + l >= cap) die("path too long");
        memcpy(dst + pos, parts[i], l);
        pos += l;
    }
    dst[pos] = '\0';
}

static void pb_join2(char *dst, size_t cap, const char *a, const char *b) {
    const char *p[3] = { a, "/", b };
    pb_cat(dst, cap, p, 3u);
}

static void pb_join3(char *dst, size_t cap, const char *a, const char *b, const char *c) {
    const char *p[5] = { a, "/", b, "/", c };
    pb_cat(dst, cap, p, 5u);
}

static int pb_ps1_build(const char *plan_path) {
    PbCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    bt_spawn_init();
    bt_mutex_init(&ctx.dos_lock);
    bt_mutex_init(&ctx.cache_lock);
    bt_cond_init(&ctx.cache_cond);
    bt_mutex_init(&ctx.io_lock);

    FILE *pf = fopen(plan_path, "rb");
    if (!pf) {
        fprintf(stderr, "error: cannot open build plan %s\n", plan_path);
        return 1;
    }
    char *line = NULL;
    size_t lcap = 0u;
    while (read_line_dyn(pf, &line, &lcap)) {
        if (!line[0] || line[0] == '#') continue;
        char *cols[16];
        size_t nc = split_tabs(line, cols, 16u);
        if (nc < 2u) continue;
        const char *k = cols[0];
        if (strcmp(k, "root") == 0) snprintf(ctx.root, sizeof(ctx.root), "%s", cols[1]);
        else if (strcmp(k, "config_dir") == 0) snprintf(ctx.config_dir, sizeof(ctx.config_dir), "%s", cols[1]);
        else if (strcmp(k, "build_dir") == 0) snprintf(ctx.build_dir, sizeof(ctx.build_dir), "%s", cols[1]);
        else if (strcmp(k, "report_dir") == 0) snprintf(ctx.report_dir, sizeof(ctx.report_dir), "%s", cols[1]);
        else if (strcmp(k, "build_mode") == 0) snprintf(ctx.build_mode, sizeof(ctx.build_mode), "%s", cols[1]);
        else if (strcmp(k, "tool_sha") == 0) snprintf(ctx.tool_sha, sizeof(ctx.tool_sha), "%s", cols[1]);
        else if (strcmp(k, "jobs") == 0) ctx.jobs = atoi(cols[1]);
        else if (strcmp(k, "primary_kit") == 0) snprintf(ctx.primary_kit, sizeof(ctx.primary_kit), "%s", cols[1]);
        else if (strcmp(k, "include_kit") == 0) snprintf(ctx.include_kit, sizeof(ctx.include_kit), "%s", cols[1]);
        else if (strcmp(k, "lib_dir") == 0) snprintf(ctx.lib_dir, sizeof(ctx.lib_dir), "%s", cols[1]);
        else if (strcmp(k, "scoped_libs") == 0) ctx.scoped_libs = atoi(cols[1]);
        else if (strcmp(k, "has_unit_recipes") == 0) ctx.has_unit_recipes = atoi(cols[1]);
        else if (strcmp(k, "needs_dos") == 0) ctx.needs_dos = atoi(cols[1]);
        else if (strcmp(k, "cpp_id") == 0) snprintf(ctx.cpp_id, sizeof(ctx.cpp_id), "%s", cols[1]);
        else if (strcmp(k, "asmpsx_id") == 0) snprintf(ctx.asmpsx_id, sizeof(ctx.asmpsx_id), "%s", cols[1]);
        else if (strcmp(k, "dmpsx_id") == 0) snprintf(ctx.dmpsx_id, sizeof(ctx.dmpsx_id), "%s", cols[1]);
        else if (strcmp(k, "link_id") == 0) snprintf(ctx.link_id, sizeof(ctx.link_id), "%s", cols[1]);
        else if (strcmp(k, "win32_runner") == 0) snprintf(ctx.win32_runner, sizeof(ctx.win32_runner), "%s", cols[1]);
        else if (strcmp(k, "dos_runner_bin") == 0) snprintf(ctx.dos_runner_bin, sizeof(ctx.dos_runner_bin), "%s", cols[1]);
        else if (strcmp(k, "dos_runner_args") == 0) snprintf(ctx.dos_runner_args, sizeof(ctx.dos_runner_args), "%s", cols[1]);
        else if (strcmp(k, "dos_runner") == 0) snprintf(ctx.dos_runner, sizeof(ctx.dos_runner), "%s", cols[1]);
        else if (strcmp(k, "report_total") == 0) ctx.report_total = (size_t)parse_dec_u64(cols[1]);
        else if (strcmp(k, "report_stem") == 0 && cols[1][0]) pb_sv_push(&ctx.report_stems, cols[1]);
        else if (strcmp(k, "kit_root") == 0 && cols[1][0]) pb_sv_push(&ctx.kit_roots, cols[1]);
        else if (strcmp(k, "want") == 0 && cols[1][0]) pb_sv_push(&ctx.wants, cols[1]);
        else if (strcmp(k, "tool") == 0 && nc >= 7u) {
            if (ctx.n_tools == ctx.cap_tools) {
                ctx.cap_tools = ctx.cap_tools ? ctx.cap_tools * 2u : 16u;
                ctx.tools = (PbTool *)xrealloc(ctx.tools, ctx.cap_tools * sizeof(PbTool));
            }
            PbTool *t = &ctx.tools[ctx.n_tools++];
            memset(t, 0, sizeof(*t));
            t->id = xstrdup(cols[1]);
            t->file = xstrdup(cols[2]);
            t->sha256 = xstrdup(cols[3]);
            t->kit_var = xstrdup(cols[4]);
            t->is_dos = atoi(cols[5]);
            t->kit_dir = xstrdup(cols[6]);
            t->override_path = (nc >= 8u && cols[7][0]) ? xstrdup(cols[7]) : xstrdup("");
        }
    }
    fclose(pf);

    if (ctx.jobs <= 0) ctx.jobs = bt_detect_jobs();
    if (ctx.jobs > 64) ctx.jobs = 64;
    if (ctx.needs_dos && !ctx.dos_runner_bin[0] && !ctx.dos_runner[0]) {
        fprintf(stderr, "error: DOS period tools require DOS_RUNNER or DOS_RUNNER_BIN\n");
        return 1;
    }

    char sub[4096];
    bt_to_native_path(ctx.root, ctx.nroot, sizeof(ctx.nroot));
    pb_join2(sub, sizeof(sub), ctx.build_dir, "gen"); bt_mkdir_p(sub);
    bt_to_native_path(sub, ctx.h_gen, sizeof(ctx.h_gen));
    pb_join2(sub, sizeof(sub), ctx.build_dir, "work"); bt_mkdir_p(sub);
    pb_join2(sub, sizeof(sub), ctx.build_dir, "out"); bt_mkdir_p(sub);
    pb_join2(sub, sizeof(sub), ctx.build_dir, "objcache"); bt_mkdir_p(sub);
    pb_join2(sub, sizeof(sub), ctx.build_dir, "kitlibs"); bt_mkdir_p(sub);
    pb_join2(ctx.run_cache, sizeof(ctx.run_cache), ctx.build_dir, "tmp/run_native");
    bt_rm_rf(ctx.run_cache);
    bt_mkdir_p(ctx.run_cache);

    /* Phase 1: Locate and verify pinned period tools + SDK headers */
    int tool_err = 0;
    for (size_t i = 0; i < ctx.n_tools; i++) {
        PbTool *t = &ctx.tools[i];
        if (t->override_path[0]) {
            if (!bt_file_exists(t->override_path)) {
                fprintf(stderr, "error: native override for %s not found: %s\n", t->file, t->override_path);
                tool_err = 1;
            } else {
                snprintf(t->resolved, sizeof(t->resolved), "%s", t->override_path);
                t->is_dos = 2;
            }
            continue;
        }
        PbStrVec roots = { NULL, 0u, 0u };
        if (t->kit_dir[0]) pb_sv_push(&roots, t->kit_dir);
        for (size_t j = 0; j < ctx.kit_roots.len; j++) pb_sv_push(&roots, ctx.kit_roots.items[j]);
        const char *names[1] = { t->file };
        char wrong[2048];
        wrong[0] = '\0';
        int found = 0;
        for (size_t j = 0; j < roots.len && !found; j++) {
            if (!bt_dir_exists(roots.items[j])) continue;
            found = bt_find_file_walk(roots.items[j], names, 1u, t->sha256, t->resolved, sizeof(t->resolved), wrong, sizeof(wrong));
        }
        pb_sv_free(&roots);
        if (!found) {
            if (wrong[0]) {
                fprintf(stderr, "error: %s expected sha256 %s (set %s), found:%s\n", t->file, t->sha256, t->kit_var, wrong);
            } else {
                fprintf(stderr, "error: %s (sha256 %s) not found (set %s, PSYQ_ROOTS_LINES or PSYQ_ROOTS)\n", t->file, t->sha256, t->kit_var);
            }
            tool_err = 1;
        }
    }
    if (tool_err) {
        fprintf(stderr, "error: one or more required period tools are missing or mismatched\n");
        return 1;
    }
    ctx.t_cpp = pb_find_tool_by_id(&ctx, ctx.cpp_id);
    ctx.t_asmpsx = pb_find_tool_by_id(&ctx, ctx.asmpsx_id);
    ctx.t_dmpsx = pb_find_tool_by_id(&ctx, ctx.dmpsx_id);
    ctx.t_link = pb_find_tool_by_id(&ctx, ctx.link_id);
    if (!ctx.t_cpp || !ctx.t_link) {
        fprintf(stderr, "error: missing required cpp or linker tool pin\n");
        return 1;
    }

    static const char *const inc_subs[4] = { "PSX/INCLUDE", "psx/include", "INCLUDE", "include" };
    if (!pb_find_sdk_subdir(&ctx, ctx.include_kit, ctx.primary_kit, inc_subs, 4u, ctx.sdk_inc, sizeof(ctx.sdk_inc))) {
        fprintf(stderr, "error: PSX/INCLUDE not found\n");
        return 1;
    }
    bt_to_native_path(ctx.sdk_inc, ctx.h_sdk, sizeof(ctx.h_sdk));

    char hdr_tsv[4096];
    pb_join3(hdr_tsv, sizeof(hdr_tsv), ctx.root, ctx.config_dir, "headers.sha256");
    FILE *hf = fopen(hdr_tsv, "rb");
    if (!hf) { fprintf(stderr, "error: cannot open %s\n", hdr_tsv); return 1; }
    int hdr_err = 0;
    while (read_line_dyn(hf, &line, &lcap)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == '#') continue;
        char *sha = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        if (!*p) continue;
        *p++ = '\0';
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) continue;
        char hpath[4096];
        pb_join2(hpath, sizeof(hpath), ctx.sdk_inc, p);
        if (!bt_file_exists(hpath)) {
            char low[1024];
            size_t pl = strlen(p);
            if (pl + 1u < sizeof(low)) {
                for (size_t i = 0; i <= pl; i++) low[i] = (char)tolower((unsigned char)p[i]);
                pb_join2(hpath, sizeof(hpath), ctx.sdk_inc, low);
            }
        }
        if (!bt_file_exists(hpath)) {
            fprintf(stderr, "error: missing SDK header %s in %s\n", p, ctx.sdk_inc);
            hdr_err = 1;
            continue;
        }
        char got[65];
        sha256_file(hpath, got);
        if (!hex_eq_ci(got, sha)) {
            fprintf(stderr, "error: SDK header %s sha256 %s != %s\n", p, got, sha);
            hdr_err = 1;
        }
    }
    fclose(hf);
    if (hdr_err) return 1;
    puts("Verified tools and SDK headers.");
    fflush(stdout);

    if (!ctx.scoped_libs) {
        static const char *const lib_subs[4] = { "PSX/LIB", "psx/lib", "LIB", "lib" };
        if (!pb_find_sdk_subdir(&ctx, ctx.primary_kit, NULL, lib_subs, 4u, ctx.sdk_lib, sizeof(ctx.sdk_lib))) {
            fprintf(stderr, "error: PSX/LIB not found\n");
            return 1;
        }
    }

    /* Phase 2: Parse recipes.tsv, libraries.tsv, programs.tsv, and .LNK command files */
    char rec_tsv[4096];
    pb_join3(rec_tsv, sizeof(rec_tsv), ctx.root, ctx.config_dir, "link/recipes.tsv");
    FILE *rf = fopen(rec_tsv, "rb");
    if (!rf) { fprintf(stderr, "error: cannot open %s\n", rec_tsv); return 1; }
    while (read_line_dyn(rf, &line, &lcap)) {
        if (!line[0] || line[0] == '#') continue;
        char *cols[16];
        size_t nc = split_tabs(line, cols, 16u);
        if (nc < 9u || strcmp(cols[0], "scope") == 0) continue;
        if (ctx.n_recipes == ctx.cap_recipes) {
            ctx.cap_recipes = ctx.cap_recipes ? ctx.cap_recipes * 2u : 16u;
            ctx.recipes = (PbRecipe *)xrealloc(ctx.recipes, ctx.cap_recipes * sizeof(PbRecipe));
        }
        PbRecipe *r = &ctx.recipes[ctx.n_recipes++];
        r->scope = xstrdup(cols[0]);
        r->pattern = xstrdup(cols[1]);
        r->cc_ref = xstrdup(cols[2]);
        r->cc_os = xstrdup(cols[3]);
        r->cflags = xstrdup(cols[4]);
        r->as_ref = xstrdup(cols[5]);
        r->as_os = xstrdup(cols[6]);
        r->div_checks = (strcmp(cols[7], "no") != 0);
        r->src_prefix = (strcmp(cols[8], "yes") == 0);
    }
    fclose(rf);

    char lib_tsv[4096];
    pb_join3(lib_tsv, sizeof(lib_tsv), ctx.root, ctx.config_dir, "libraries.tsv");
    FILE *lf = fopen(lib_tsv, "rb");
    if (!lf) { fprintf(stderr, "error: cannot open %s\n", lib_tsv); return 1; }
    while (read_line_dyn(lf, &line, &lcap)) {
        if (!line[0] || line[0] == '#') continue;
        char *cols[12];
        size_t nc = split_tabs(line, cols, 12u);
        if (ctx.scoped_libs) {
            if (nc < 8u || strcmp(cols[0], "build") == 0) continue;
            if (ctx.n_lib_rows == ctx.cap_lib_rows) {
                ctx.cap_lib_rows = ctx.cap_lib_rows ? ctx.cap_lib_rows * 2u : 32u;
                ctx.lib_rows = (PbLibRow *)xrealloc(ctx.lib_rows, ctx.cap_lib_rows * sizeof(PbLibRow));
            }
            PbLibRow *lr = &ctx.lib_rows[ctx.n_lib_rows++];
            lr->scope = xstrdup(cols[0]);
            lr->lib_name = xstrdup(cols[1]);
            lr->kit_file = xstrdup(cols[3]);
            lr->kit_sha = xstrdup(cols[4]);
            lr->release = xstrdup(cols[7]);
        } else {
            if (nc < 7u || strcmp(cols[0], "library") == 0) continue;
            if (ctx.n_lib_rows == ctx.cap_lib_rows) {
                ctx.cap_lib_rows = ctx.cap_lib_rows ? ctx.cap_lib_rows * 2u : 32u;
                ctx.lib_rows = (PbLibRow *)xrealloc(ctx.lib_rows, ctx.cap_lib_rows * sizeof(PbLibRow));
            }
            PbLibRow *lr = &ctx.lib_rows[ctx.n_lib_rows++];
            lr->scope = xstrdup("-");
            lr->lib_name = xstrdup(cols[0]);
            lr->kit_file = xstrdup(cols[2]);
            lr->kit_sha = xstrdup(cols[3]);
            lr->release = xstrdup(cols[6]);
        }
    }
    fclose(lf);

    char prog_tsv[4096];
    pb_join3(prog_tsv, sizeof(prog_tsv), ctx.root, ctx.config_dir, "link/programs.tsv");
    FILE *prf = fopen(prog_tsv, "rb");
    if (!prf) { fprintf(stderr, "error: cannot open %s\n", prog_tsv); return 1; }
    while (read_line_dyn(prf, &line, &lcap)) {
        if (!line[0] || line[0] == '#') continue;
        char *cols[20];
        size_t nc = split_tabs(line, cols, 20u);
        if (nc < 16u || strcmp(cols[0], "program") == 0) continue;
        if (!pb_want_matches(&ctx, cols[0], cols[1], cols[9])) continue;

        if (ctx.n_progs == ctx.cap_progs) {
            ctx.cap_progs = ctx.cap_progs ? ctx.cap_progs * 2u : 64u;
            ctx.progs = (PbProg *)xrealloc(ctx.progs, ctx.cap_progs * sizeof(PbProg));
        }
        PbProg *pr = &ctx.progs[ctx.n_progs++];
        memset(pr, 0, sizeof(*pr));
        pr->prog = xstrdup(cols[0]);
        pr->exe_name = xstrdup(cols[1]);
        pr->cmd_file = xstrdup(cols[3]);
        pr->objs_in = xstrdup(cols[4]);
        pr->hdrs_in = xstrdup(cols[5]);
        pr->defines = xstrdup(cols[6]);
        pr->want_sha = xstrdup(cols[7]);
        pr->marker = xstrdup(strcmp(cols[8], "-") == 0 ? "" : cols[8]);
        pr->bname = xstrdup(cols[9]);
        pr->link_id = xstrdup(cols[10]);
        pr->out_subdir = xstrdup(strcmp(cols[13], "-") == 0 ? "" : cols[13]);
        pr->lib_defines = xstrdup(cols[14]);
        pr->fmt = xstrdup(cols[15]);

        char cmd_path[4096], hinc[4096];
        pb_join2(cmd_path, sizeof(cmd_path), ctx.root, pr->cmd_file);
        pb_join2(hinc, sizeof(hinc), ctx.root, pr->hdrs_in);
        FILE *cf = fopen(cmd_path, "rb");
        if (!cf) { fprintf(stderr, "error: cannot open %s\n", cmd_path); return 1; }
        size_t ucap = 0u, libcap = 0u;
        char *cline = NULL;
        size_t ccap = 0u;
        while (read_line_dyn(cf, &cline, &ccap)) {
            char *t = cline;
            while (*t == ' ' || *t == '\t') t++;
            if (!*t || *t == ';') continue;
            char arg[1024];
            if (pb_parse_quoted_directive(cline, "include", arg, sizeof(arg))) {
                size_t al = strlen(arg);
                if (al >= 4u && eq_ci(arg + al - 4u, ".obj")) arg[al - 4u] = '\0';
                char csrc[4096], ssrc[4096], urel[1024], udef[2048];
                {
                    const char *cp[6] = { ctx.root, "/", pr->objs_in, "/", arg, ".c" };
                    const char *sp[6] = { ctx.root, "/", pr->objs_in, "/", arg, ".s" };
                    pb_cat(csrc, sizeof(csrc), cp, 6u);
                    pb_cat(ssrc, sizeof(ssrc), sp, 6u);
                }
                snprintf(udef, sizeof(udef), "%s", pr->defines);
                if (strncmp(arg, "lib/", 4u) == 0 && pr->lib_defines[0] && strcmp(pr->lib_defines, "-") != 0) {
                    if (!udef[0] || strcmp(udef, "-") == 0) snprintf(udef, sizeof(udef), "%s", pr->lib_defines);
                    else {
                        size_t ul = strlen(udef);
                        snprintf(udef + ul, sizeof(udef) - ul, " %s", pr->lib_defines);
                    }
                }
                int is_asm = 0;
                const char *src_use = NULL;
                if (bt_file_exists(csrc)) {
                    src_use = csrc;
                    if (strcmp(pr->objs_in, ".") == 0) snprintf(urel, sizeof(urel), "%s.c", arg);
                    else snprintf(urel, sizeof(urel), "%s/%s.c", pr->objs_in, arg);
                } else if (bt_file_exists(ssrc)) {
                    is_asm = 1;
                    src_use = ssrc;
                    if (strcmp(pr->objs_in, ".") == 0) snprintf(urel, sizeof(urel), "%s.s", arg);
                    else snprintf(urel, sizeof(urel), "%s/%s.s", pr->objs_in, arg);
                } else {
                    fprintf(stderr, "error: missing source for %s/%s\n", pr->objs_in, arg);
                    fclose(cf);
                    free(cline);
                    return 1;
                }
                const PbRecipe *rec = pb_select_recipe(&ctx, pr->prog, urel);
                if (!rec) {
                    fprintf(stderr, "error: no recipe for %s: %s\n", pr->prog, urel);
                    fclose(cf);
                    free(cline);
                    return 1;
                }
                size_t uidx = pb_intern_unit(&ctx, src_use, urel, hinc, pr->hdrs_in, udef, is_asm, rec);
                if (pr->n_units == ucap) {
                    ucap = ucap ? ucap * 2u : 64u;
                    pr->unit_idxs = (size_t *)xrealloc(pr->unit_idxs, ucap * sizeof(size_t));
                }
                pr->unit_idxs[pr->n_units++] = uidx;
            } else if (pb_parse_quoted_directive(cline, "inclib", arg, sizeof(arg))) {
                const char *bn = pb_basename(arg);
                char upper[256];
                size_t bl = strlen(bn);
                if (bl >= sizeof(upper)) bl = sizeof(upper) - 1u;
                for (size_t i = 0; i < bl; i++) upper[i] = (char)toupper((unsigned char)bn[i]);
                upper[bl] = '\0';
                if (bl >= 4u && strcmp(upper + bl - 4u, ".LIB") == 0) upper[bl - 4u] = '\0';

                const PbLibRow *match = NULL;
                if (ctx.scoped_libs) {
                    char pscope[256];
                    snprintf(pscope, sizeof(pscope), "program %s", pr->prog);
                    for (size_t i = 0; i < ctx.n_lib_rows && !match; i++) {
                        if (strcmp(ctx.lib_rows[i].scope, pscope) == 0 && strcmp(ctx.lib_rows[i].lib_name, upper) == 0)
                            match = &ctx.lib_rows[i];
                    }
                    if (!match && strcmp(pr->bname, "-") != 0) {
                        for (size_t i = 0; i < ctx.n_lib_rows && !match; i++) {
                            if (strcmp(ctx.lib_rows[i].scope, pr->bname) == 0 && strcmp(ctx.lib_rows[i].lib_name, upper) == 0)
                                match = &ctx.lib_rows[i];
                        }
                    }
                    if (!match) {
                        for (size_t i = 0; i < ctx.n_lib_rows && !match; i++) {
                            if (strcmp(ctx.lib_rows[i].scope, "-") == 0 && strcmp(ctx.lib_rows[i].lib_name, upper) == 0
                                && strcmp(ctx.lib_rows[i].release, "-") == 0)
                                match = &ctx.lib_rows[i];
                        }
                    }
                } else {
                    for (size_t i = 0; i < ctx.n_lib_rows && !match; i++) {
                        if (strcmp(ctx.lib_rows[i].lib_name, upper) == 0 && strcmp(ctx.lib_rows[i].release, "-") == 0)
                            match = &ctx.lib_rows[i];
                    }
                }
                if (!match) {
                    fprintf(stderr, "error: missing library row for %s (%s)\n", upper, pr->prog);
                    fclose(cf);
                    free(cline);
                    return 1;
                }
                size_t lidx = pb_intern_verified_lib(&ctx, match->kit_file, match->kit_sha);
                if (pr->n_libs == libcap) {
                    libcap = libcap ? libcap * 2u : 32u;
                    pr->lib_idxs = (size_t *)xrealloc(pr->lib_idxs, libcap * sizeof(size_t));
                }
                pr->lib_idxs[pr->n_libs++] = lidx;
            } else if (pb_starts_kw(cline, "regs")) {
                pb_sv_push(&pr->regs_lines, cline);
            } else {
                pb_sv_push(&pr->pre_lines, cline);
            }
        }
        fclose(cf);
        free(cline);
    }
    fclose(prf);
    free(line);

    if (ctx.n_progs == 0u) {
        fprintf(stderr, "error: no matching program selected\n");
        return 1;
    }

    /* Verify and stage each needed kit library EXACTLY ONCE into build_dir/kitlibs */
    for (size_t i = 0; i < ctx.n_vlibs; i++) {
        PbVerifiedLib *v = &ctx.vlibs[i];
        {
            const char *kp[4] = { ctx.build_dir, "/kitlibs/", v->sha, ".lib" };
            pb_cat(v->cached_path, sizeof(v->cached_path), kp, 4u);
        }
        if (bt_file_exists(v->cached_path)) {
            char got[65];
            sha256_file(v->cached_path, got);
            if (hex_eq_ci(got, v->sha)) continue;
        }
        char src_lib[4096];
        src_lib[0] = '\0';
        if (!ctx.scoped_libs) {
            pb_join2(src_lib, sizeof(src_lib), ctx.sdk_lib, v->file);
            if (!bt_file_exists(src_lib)) {
                char low[256];
                size_t fl = strlen(v->file);
                if (fl + 1u < sizeof(low)) {
                    for (size_t k = 0; k <= fl; k++) low[k] = (char)tolower((unsigned char)v->file[k]);
                    pb_join2(src_lib, sizeof(src_lib), ctx.sdk_lib, low);
                }
            }
            if (!bt_file_exists(src_lib)) {
                fprintf(stderr, "error: missing kit library %s in %s\n", v->file, ctx.sdk_lib);
                return 1;
            }
            char got[65];
            sha256_file(src_lib, got);
            if (!hex_eq_ci(got, v->sha)) {
                fprintf(stderr, "error: kit library %s sha256 %s != %s\n", v->file, got, v->sha);
                return 1;
            }
        } else {
            PbStrVec roots = { NULL, 0u, 0u };
            if (ctx.primary_kit[0]) pb_sv_push(&roots, ctx.primary_kit);
            for (size_t j = 0; j < ctx.n_tools; j++) {
                if (ctx.tools[j].kit_dir[0]) pb_sv_push(&roots, ctx.tools[j].kit_dir);
            }
            for (size_t j = 0; j < ctx.kit_roots.len; j++) pb_sv_push(&roots, ctx.kit_roots.items[j]);
            if (ctx.lib_dir[0]) pb_sv_push(&roots, ctx.lib_dir);
            char stem[256], na[264], nl[264];
            snprintf(stem, sizeof(stem), "%s", v->file);
            char *dot = strrchr(stem, '.');
            if (dot) *dot = '\0';
            snprintf(na, sizeof(na), "%s.a", stem);
            snprintf(nl, sizeof(nl), "%s.lib", stem);
            const char *names[3] = { v->file, na, nl };
            char wrong[2048];
            wrong[0] = '\0';
            int found = 0;
            for (size_t j = 0; j < roots.len && !found; j++) {
                if (!bt_dir_exists(roots.items[j])) continue;
                found = bt_find_file_walk(roots.items[j], names, 3u, v->sha, src_lib, sizeof(src_lib), wrong, sizeof(wrong));
            }
            pb_sv_free(&roots);
            if (!found) {
                if (wrong[0]) fprintf(stderr, "error: kit library %s expected %s, found:%s\n", v->file, v->sha, wrong);
                else fprintf(stderr, "error: kit library %s (sha256 %s) not found\n", v->file, v->sha);
                return 1;
            }
        }
        char tmp_lib[4096];
        {
            const char *tp[2] = { v->cached_path, ".tmp" };
            pb_cat(tmp_lib, sizeof(tmp_lib), tp, 2u);
        }
        if (!bt_copy_file(src_lib, tmp_lib) || !bt_rename_replace(tmp_lib, v->cached_path)) {
            fprintf(stderr, "error: failed staging kit library %s\n", v->file);
            return 1;
        }
    }

    /* Phase 3: Compile all unique units across all selected programs in parallel */
    if (bt_run_pool(ctx.jobs, ctx.n_units, pb_compile_unit_worker, &ctx) != 0) {
        bt_rm_rf(ctx.run_cache);
        return 1;
    }

    /* Phase 4: Link and verify all selected programs in parallel */
    if (bt_run_pool(ctx.jobs, ctx.n_progs, pb_link_program_worker, &ctx) != 0) {
        bt_rm_rf(ctx.run_cache);
        return 1;
    }

    for (size_t i = 0; i < ctx.n_progs; i++) fputs(ctx.progs[i].result_line, stdout);
    printf("Verified %zu executable(s) cleanly.\n", ctx.n_progs);

    /* Phase 5: Committed report staging (--report DIR) */
    if (ctx.report_dir[0]) {
        if (ctx.n_progs == ctx.report_total) {
            bt_mkdir_p(ctx.report_dir);
            for (size_t i = 0; i < ctx.report_stems.len; i++) {
                char rsrc[4096], rdst[4096];
                {
                    const char *sp[6] = { ctx.root, "/", ctx.config_dir, "/reports/", ctx.report_stems.items[i], ".json" };
                    const char *dp[4] = { ctx.report_dir, "/", ctx.report_stems.items[i], ".json" };
                    pb_cat(rsrc, sizeof(rsrc), sp, 6u);
                    pb_cat(rdst, sizeof(rdst), dp, 4u);
                }
                if (bt_file_exists(rsrc)) {
                    if (!bt_copy_file(rsrc, rdst)) {
                        fprintf(stderr, "error: failed copying report %s\n", rsrc);
                        return 1;
                    }
                    printf("  committed report: %s\n", rdst);
                }
            }
        } else {
            printf("  committed reports not copied: only %zu of %zu executables verified\n", ctx.n_progs, ctx.report_total);
        }
    }
    fflush(stdout);
    bt_rm_rf(ctx.run_cache);
    bt_cond_destroy(&ctx.cache_cond);
    bt_mutex_destroy(&ctx.dos_lock);
    bt_mutex_destroy(&ctx.cache_lock);
    bt_mutex_destroy(&ctx.io_lock);
    return 0;
}

/* ---- Pure ISO C99 GNU gzip 1.2.4 -9 deflate & gzip-table container packer ---- */

#define GZ124_WSIZE 0x8000u
#define GZ124_WMASK (GZ124_WSIZE - 1u)
#define GZ124_HASH_BITS 15u
#define GZ124_HASH_SIZE (1u << GZ124_HASH_BITS)
#define GZ124_HASH_MASK (GZ124_HASH_SIZE - 1u)
#define GZ124_H_SHIFT ((GZ124_HASH_BITS + GZ124_MIN_MATCH - 1u) / GZ124_MIN_MATCH)
#define GZ124_MIN_MATCH 3u
#define GZ124_MAX_MATCH 258u
#define GZ124_MIN_LOOKAHEAD (GZ124_MAX_MATCH + GZ124_MIN_MATCH + 1u)
#define GZ124_MAX_DIST (GZ124_WSIZE - GZ124_MIN_LOOKAHEAD)
#define GZ124_NIL 0u

#define GZ124_MAX_BITS 15
#define GZ124_MAX_BL_BITS 7
#define GZ124_LENGTH_CODES 29
#define GZ124_LITERALS 256
#define GZ124_END_BLOCK 256
#define GZ124_L_CODES (GZ124_LITERALS + 1 + GZ124_LENGTH_CODES)
#define GZ124_D_CODES 30
#define GZ124_BL_CODES 19
#define GZ124_HEAP_SIZE (2 * GZ124_L_CODES + 1)

#define GZ124_STORED_BLOCK 0
#define GZ124_STATIC_TREES 1
#define GZ124_DYN_TREES 2
#define GZ124_LIT_BUFSIZE 0x8000u
#define GZ124_DIST_BUFSIZE 0x8000u
#define GZ124_REP_3_6 16
#define GZ124_REPZ_3_10 17
#define GZ124_REPZ_11_138 18

typedef struct {
    union {
        uint16_t freq;
        uint16_t code;
    } fc;
    union {
        uint16_t dad;
        uint16_t len;
    } dl;
} Gz124CtData;

typedef struct {
    Gz124CtData *dyn_tree;
    Gz124CtData *static_tree;
    const int *extra_bits;
    int extra_base;
    int elems;
    int max_length;
    int max_code;
} Gz124TreeDesc;

static const int GZ124_EXTRA_LBITS[GZ124_LENGTH_CODES] = {
    0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0
};
static const int GZ124_EXTRA_DBITS[GZ124_D_CODES] = {
    0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13
};
static const int GZ124_EXTRA_BLBITS[GZ124_BL_CODES] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,3,7
};
static const uint8_t GZ124_BL_ORDER[GZ124_BL_CODES] = {
    16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15
};

typedef struct {
    const uint8_t *in_ptr;
    size_t in_len;
    size_t in_pos;

    uint8_t *out_buf;
    size_t out_cap;
    size_t out_len;

    uint16_t bi_buf;
    int bi_valid;

    /* Extra guard tail keeps unrolled longest_match reads strictly in bounds near EOF. */
    uint8_t window[2u * GZ124_WSIZE + GZ124_MAX_MATCH + 16u];
    uint16_t prev[GZ124_WSIZE];
    uint16_t head[GZ124_HASH_SIZE];
    unsigned ins_h;
    long block_start;
    unsigned strstart;
    unsigned match_start;
    int eofile;
    unsigned lookahead;
    unsigned prev_length;
    unsigned max_chain_length;
    unsigned max_lazy_match;
    unsigned good_match;
    int nice_match;

    Gz124CtData dyn_ltree[GZ124_HEAP_SIZE];
    Gz124CtData dyn_dtree[2 * GZ124_D_CODES + 1];
    Gz124CtData static_ltree[GZ124_L_CODES + 2];
    Gz124CtData static_dtree[GZ124_D_CODES];
    Gz124CtData bl_tree[2 * GZ124_BL_CODES + 1];

    Gz124TreeDesc l_desc;
    Gz124TreeDesc d_desc;
    Gz124TreeDesc bl_desc;

    uint16_t bl_count[GZ124_MAX_BITS + 1];
    int heap[2 * GZ124_L_CODES + 1];
    int heap_len;
    int heap_max;
    uint8_t depth[2 * GZ124_L_CODES + 1];

    uint8_t length_code[GZ124_MAX_MATCH - GZ124_MIN_MATCH + 1];
    uint8_t dist_code[512];
    int base_length[GZ124_LENGTH_CODES];
    int base_dist[GZ124_D_CODES];

    uint8_t l_buf[GZ124_LIT_BUFSIZE];
    uint16_t d_buf[GZ124_DIST_BUFSIZE];
    uint8_t flag_buf[GZ124_LIT_BUFSIZE / 8u];
    unsigned last_lit;
    unsigned last_dist;
    unsigned last_flags;
    uint8_t flags;
    uint8_t flag_bit;

    uint32_t opt_len;
    uint32_t static_len;
    uint32_t compressed_len;
    uint32_t input_len;
} Gz124State;

static void gz124_out_byte(Gz124State *s, uint8_t b) {
    if (s->out_len == s->out_cap) {
        s->out_cap = s->out_cap ? s->out_cap * 2u : 65536u;
        s->out_buf = (uint8_t *)xrealloc(s->out_buf, s->out_cap);
    }
    s->out_buf[s->out_len++] = b;
}

static void gz124_out_short(Gz124State *s, uint16_t w) {
    gz124_out_byte(s, (uint8_t)(w & 0xffu));
    gz124_out_byte(s, (uint8_t)((w >> 8) & 0xffu));
}

static void gz124_send_bits(Gz124State *s, int value, int length) {
    if (s->bi_valid > 16 - length) {
        s->bi_buf |= (uint16_t)((unsigned)value << s->bi_valid);
        gz124_out_short(s, s->bi_buf);
        s->bi_buf = (uint16_t)((unsigned)value >> (16 - s->bi_valid));
        s->bi_valid += length - 16;
    } else {
        s->bi_buf |= (uint16_t)((unsigned)value << s->bi_valid);
        s->bi_valid += length;
    }
}

static unsigned gz124_bi_reverse(unsigned code, int len) {
    unsigned res = 0u;
    do {
        res |= code & 1u;
        code >>= 1;
        res <<= 1;
    } while (--len > 0);
    return res >> 1;
}

static void gz124_bi_windup(Gz124State *s) {
    if (s->bi_valid > 8) {
        gz124_out_short(s, s->bi_buf);
    } else if (s->bi_valid > 0) {
        gz124_out_byte(s, (uint8_t)s->bi_buf);
    }
    s->bi_buf = 0u;
    s->bi_valid = 0;
}

static void gz124_copy_block(Gz124State *s, const uint8_t *buf, unsigned len, int header) {
    gz124_bi_windup(s);
    if (header) {
        gz124_out_short(s, (uint16_t)len);
        gz124_out_short(s, (uint16_t)~len);
    }
    while (len--) {
        gz124_out_byte(s, *buf++);
    }
}

static void gz124_gen_codes(Gz124State *s, Gz124CtData *tree, int max_code) {
    uint16_t next_code[GZ124_MAX_BITS + 1];
    uint16_t code = 0u;
    int bits, n;
    for (bits = 1; bits <= GZ124_MAX_BITS; bits++) {
        code = (uint16_t)((code + s->bl_count[bits - 1]) << 1);
        next_code[bits] = code;
    }
    for (n = 0; n <= max_code; n++) {
        int len = tree[n].dl.len;
        if (len == 0) continue;
        tree[n].fc.code = (uint16_t)gz124_bi_reverse(next_code[len]++, len);
    }
}

static void gz124_init_block(Gz124State *s) {
    int n;
    for (n = 0; n < GZ124_L_CODES; n++) s->dyn_ltree[n].fc.freq = 0u;
    for (n = 0; n < GZ124_D_CODES; n++) s->dyn_dtree[n].fc.freq = 0u;
    for (n = 0; n < GZ124_BL_CODES; n++) s->bl_tree[n].fc.freq = 0u;
    s->dyn_ltree[GZ124_END_BLOCK].fc.freq = 1u;
    s->opt_len = 0u;
    s->static_len = 0u;
    s->last_lit = 0u;
    s->last_dist = 0u;
    s->last_flags = 0u;
    s->flags = 0u;
    s->flag_bit = 1u;
}

static void gz124_ct_init(Gz124State *s) {
    int n, length = 0, code, dist, bits;
    s->compressed_len = 0u;
    s->input_len = 0u;

    for (code = 0; code < GZ124_LENGTH_CODES - 1; code++) {
        s->base_length[code] = length;
        for (n = 0; n < (1 << GZ124_EXTRA_LBITS[code]); n++) {
            s->length_code[length++] = (uint8_t)code;
        }
    }
    s->length_code[length - 1] = (uint8_t)code;

    dist = 0;
    for (code = 0; code < 16; code++) {
        s->base_dist[code] = dist;
        for (n = 0; n < (1 << GZ124_EXTRA_DBITS[code]); n++) {
            s->dist_code[dist++] = (uint8_t)code;
        }
    }
    dist >>= 7;
    for (; code < GZ124_D_CODES; code++) {
        s->base_dist[code] = dist << 7;
        for (n = 0; n < (1 << (GZ124_EXTRA_DBITS[code] - 7)); n++) {
            s->dist_code[256 + dist++] = (uint8_t)code;
        }
    }

    for (bits = 0; bits <= GZ124_MAX_BITS; bits++) s->bl_count[bits] = 0u;
    n = 0;
    while (n <= 143) { s->static_ltree[n++].dl.len = 8u; s->bl_count[8]++; }
    while (n <= 255) { s->static_ltree[n++].dl.len = 9u; s->bl_count[9]++; }
    while (n <= 279) { s->static_ltree[n++].dl.len = 7u; s->bl_count[7]++; }
    while (n <= 287) { s->static_ltree[n++].dl.len = 8u; s->bl_count[8]++; }
    gz124_gen_codes(s, s->static_ltree, GZ124_L_CODES + 1);

    for (n = 0; n < GZ124_D_CODES; n++) {
        s->static_dtree[n].dl.len = 5u;
        s->static_dtree[n].fc.code = (uint16_t)gz124_bi_reverse((unsigned)n, 5);
    }

    s->l_desc.dyn_tree = s->dyn_ltree;
    s->l_desc.static_tree = s->static_ltree;
    s->l_desc.extra_bits = GZ124_EXTRA_LBITS;
    s->l_desc.extra_base = GZ124_LITERALS + 1;
    s->l_desc.elems = GZ124_L_CODES;
    s->l_desc.max_length = GZ124_MAX_BITS;
    s->l_desc.max_code = 0;

    s->d_desc.dyn_tree = s->dyn_dtree;
    s->d_desc.static_tree = s->static_dtree;
    s->d_desc.extra_bits = GZ124_EXTRA_DBITS;
    s->d_desc.extra_base = 0;
    s->d_desc.elems = GZ124_D_CODES;
    s->d_desc.max_length = GZ124_MAX_BITS;
    s->d_desc.max_code = 0;

    s->bl_desc.dyn_tree = s->bl_tree;
    s->bl_desc.static_tree = NULL;
    s->bl_desc.extra_bits = GZ124_EXTRA_BLBITS;
    s->bl_desc.extra_base = 0;
    s->bl_desc.elems = GZ124_BL_CODES;
    s->bl_desc.max_length = GZ124_MAX_BL_BITS;
    s->bl_desc.max_code = 0;

    gz124_init_block(s);
}

#define GZ124_SMALLER(tree, n, m) \
    ((tree)[n].fc.freq < (tree)[m].fc.freq || \
     ((tree)[n].fc.freq == (tree)[m].fc.freq && s->depth[n] <= s->depth[m]))

static void gz124_pqdownheap(Gz124State *s, Gz124CtData *tree, int k) {
    int v = s->heap[k];
    int j = k << 1;
    while (j <= s->heap_len) {
        if (j < s->heap_len && GZ124_SMALLER(tree, s->heap[j + 1], s->heap[j])) j++;
        if (GZ124_SMALLER(tree, v, s->heap[j])) break;
        s->heap[k] = s->heap[j];
        k = j;
        j <<= 1;
    }
    s->heap[k] = v;
}

static void gz124_gen_bitlen(Gz124State *s, Gz124TreeDesc *desc) {
    Gz124CtData *tree = desc->dyn_tree;
    const int *extra = desc->extra_bits;
    int base = desc->extra_base;
    int max_code = desc->max_code;
    int max_length = desc->max_length;
    Gz124CtData *stree = desc->static_tree;
    int h, n, m, bits, xbits;
    uint16_t f;
    int overflow = 0;

    for (bits = 0; bits <= GZ124_MAX_BITS; bits++) s->bl_count[bits] = 0u;
    tree[s->heap[s->heap_max]].dl.len = 0u;

    for (h = s->heap_max + 1; h < GZ124_HEAP_SIZE; h++) {
        n = s->heap[h];
        bits = (int)tree[tree[n].dl.dad].dl.len + 1;
        if (bits > max_length) { bits = max_length; overflow++; }
        tree[n].dl.len = (uint16_t)bits;
        if (n > max_code) continue;
        s->bl_count[bits]++;
        xbits = 0;
        if (n >= base) xbits = extra[n - base];
        f = tree[n].fc.freq;
        s->opt_len += (uint32_t)f * (uint32_t)(bits + xbits);
        if (stree) s->static_len += (uint32_t)f * (uint32_t)(stree[n].dl.len + xbits);
    }
    if (overflow == 0) return;

    do {
        bits = max_length - 1;
        while (s->bl_count[bits] == 0u) bits--;
        s->bl_count[bits]--;
        s->bl_count[bits + 1] = (uint16_t)(s->bl_count[bits + 1] + 2u);
        s->bl_count[max_length]--;
        overflow -= 2;
    } while (overflow > 0);

    for (bits = max_length; bits != 0; bits--) {
        n = (int)s->bl_count[bits];
        while (n != 0) {
            m = s->heap[--h];
            if (m > max_code) continue;
            if (tree[m].dl.len != (uint16_t)bits) {
                s->opt_len = (uint32_t)((int32_t)s->opt_len + ((int32_t)bits - (int32_t)tree[m].dl.len) * (int32_t)tree[m].fc.freq);
                tree[m].dl.len = (uint16_t)bits;
            }
            n--;
        }
    }
}

static void gz124_build_tree(Gz124State *s, Gz124TreeDesc *desc) {
    Gz124CtData *tree = desc->dyn_tree;
    Gz124CtData *stree = desc->static_tree;
    int elems = desc->elems;
    int n, m;
    int max_code = -1;
    int node = elems;

    s->heap_len = 0;
    s->heap_max = GZ124_HEAP_SIZE;

    for (n = 0; n < elems; n++) {
        if (tree[n].fc.freq != 0u) {
            s->heap[++s->heap_len] = max_code = n;
            s->depth[n] = 0u;
        } else {
            tree[n].dl.len = 0u;
        }
    }

    while (s->heap_len < 2) {
        int new_node = s->heap[++s->heap_len] = (max_code < 2 ? ++max_code : 0);
        tree[new_node].fc.freq = 1u;
        s->depth[new_node] = 0u;
        s->opt_len--;
        if (stree) s->static_len -= (uint32_t)stree[new_node].dl.len;
    }
    desc->max_code = max_code;

    for (n = s->heap_len / 2; n >= 1; n--) gz124_pqdownheap(s, tree, n);

    do {
        n = s->heap[1];
        s->heap[1] = s->heap[s->heap_len--];
        gz124_pqdownheap(s, tree, 1);
        m = s->heap[1];

        s->heap[--s->heap_max] = n;
        s->heap[--s->heap_max] = m;

        tree[node].fc.freq = (uint16_t)(tree[n].fc.freq + tree[m].fc.freq);
        s->depth[node] = (uint8_t)((s->depth[n] >= s->depth[m] ? s->depth[n] : s->depth[m]) + 1u);
        tree[n].dl.dad = tree[m].dl.dad = (uint16_t)node;
        s->heap[1] = node++;
        gz124_pqdownheap(s, tree, 1);
    } while (s->heap_len >= 2);

    s->heap[--s->heap_max] = s->heap[1];
    gz124_gen_bitlen(s, desc);
    gz124_gen_codes(s, tree, max_code);
}

static void gz124_scan_tree(Gz124State *s, Gz124CtData *tree, int max_code) {
    int n;
    int prevlen = -1;
    int curlen;
    int nextlen = (int)tree[0].dl.len;
    int count = 0;
    int max_count = 7;
    int min_count = 4;

    if (nextlen == 0) { max_count = 138; min_count = 3; }
    tree[max_code + 1].dl.len = 0xffffu;

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = (int)tree[n + 1].dl.len;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            s->bl_tree[curlen].fc.freq = (uint16_t)(s->bl_tree[curlen].fc.freq + (uint16_t)count);
        } else if (curlen != 0) {
            if (curlen != prevlen) s->bl_tree[curlen].fc.freq++;
            s->bl_tree[GZ124_REP_3_6].fc.freq++;
        } else if (count <= 10) {
            s->bl_tree[GZ124_REPZ_3_10].fc.freq++;
        } else {
            s->bl_tree[GZ124_REPZ_11_138].fc.freq++;
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138; min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6; min_count = 3;
        } else {
            max_count = 7; min_count = 4;
        }
    }
}

static void gz124_send_tree(Gz124State *s, Gz124CtData *tree, int max_code) {
    int n;
    int prevlen = -1;
    int curlen;
    int nextlen = (int)tree[0].dl.len;
    int count = 0;
    int max_count = 7;
    int min_count = 4;

    if (nextlen == 0) { max_count = 138; min_count = 3; }

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = (int)tree[n + 1].dl.len;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            do { gz124_send_bits(s, s->bl_tree[curlen].fc.code, s->bl_tree[curlen].dl.len); } while (--count != 0);
        } else if (curlen != 0) {
            if (curlen != prevlen) {
                gz124_send_bits(s, s->bl_tree[curlen].fc.code, s->bl_tree[curlen].dl.len);
                count--;
            }
            gz124_send_bits(s, s->bl_tree[GZ124_REP_3_6].fc.code, s->bl_tree[GZ124_REP_3_6].dl.len);
            gz124_send_bits(s, count - 3, 2);
        } else if (count <= 10) {
            gz124_send_bits(s, s->bl_tree[GZ124_REPZ_3_10].fc.code, s->bl_tree[GZ124_REPZ_3_10].dl.len);
            gz124_send_bits(s, count - 3, 3);
        } else {
            gz124_send_bits(s, s->bl_tree[GZ124_REPZ_11_138].fc.code, s->bl_tree[GZ124_REPZ_11_138].dl.len);
            gz124_send_bits(s, count - 11, 7);
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138; min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6; min_count = 3;
        } else {
            max_count = 7; min_count = 4;
        }
    }
}

static int gz124_build_bl_tree(Gz124State *s) {
    int max_blindex;
    gz124_scan_tree(s, s->dyn_ltree, s->l_desc.max_code);
    gz124_scan_tree(s, s->dyn_dtree, s->d_desc.max_code);
    gz124_build_tree(s, &s->bl_desc);
    for (max_blindex = GZ124_BL_CODES - 1; max_blindex >= 3; max_blindex--) {
        if (s->bl_tree[GZ124_BL_ORDER[max_blindex]].dl.len != 0u) break;
    }
    s->opt_len += (uint32_t)(3 * (max_blindex + 1) + 5 + 5 + 4);
    return max_blindex;
}

static void gz124_send_all_trees(Gz124State *s, int lcodes, int dcodes, int blcodes) {
    int rank;
    gz124_send_bits(s, lcodes - 257, 5);
    gz124_send_bits(s, dcodes - 1, 5);
    gz124_send_bits(s, blcodes - 4, 4);
    for (rank = 0; rank < blcodes; rank++) {
        gz124_send_bits(s, s->bl_tree[GZ124_BL_ORDER[rank]].dl.len, 3);
    }
    gz124_send_tree(s, s->dyn_ltree, lcodes - 1);
    gz124_send_tree(s, s->dyn_dtree, dcodes - 1);
}

static void gz124_compress_block(Gz124State *s, Gz124CtData *ltree, Gz124CtData *dtree) {
    unsigned dist;
    int lc;
    unsigned lx = 0u;
    unsigned dx = 0u;
    unsigned fx = 0u;
    uint8_t flag = 0u;
    unsigned code;
    int extra;

    if (s->last_lit != 0u) do {
        if ((lx & 7u) == 0u) flag = s->flag_buf[fx++];
        lc = (int)s->l_buf[lx++];
        if ((flag & 1u) == 0u) {
            gz124_send_bits(s, ltree[lc].fc.code, ltree[lc].dl.len);
        } else {
            code = s->length_code[lc];
            gz124_send_bits(s, ltree[code + GZ124_LITERALS + 1u].fc.code, ltree[code + GZ124_LITERALS + 1u].dl.len);
            extra = GZ124_EXTRA_LBITS[code];
            if (extra != 0) {
                lc -= s->base_length[code];
                gz124_send_bits(s, lc, extra);
            }
            dist = s->d_buf[dx++];
            code = (dist < 256u) ? s->dist_code[dist] : s->dist_code[256u + (dist >> 7)];
            gz124_send_bits(s, dtree[code].fc.code, dtree[code].dl.len);
            extra = GZ124_EXTRA_DBITS[code];
            if (extra != 0) {
                dist -= (unsigned)s->base_dist[code];
                gz124_send_bits(s, (int)dist, extra);
            }
        }
        flag >>= 1;
    } while (lx < s->last_lit);

    gz124_send_bits(s, ltree[GZ124_END_BLOCK].fc.code, ltree[GZ124_END_BLOCK].dl.len);
}

static void gz124_flush_block(Gz124State *s, const uint8_t *buf, uint32_t stored_len, int eof) {
    uint32_t opt_lenb, static_lenb;
    int max_blindex;

    s->flag_buf[s->last_flags] = s->flags;
    gz124_build_tree(s, &s->l_desc);
    gz124_build_tree(s, &s->d_desc);
    max_blindex = gz124_build_bl_tree(s);

    opt_lenb = (s->opt_len + 3u + 7u) >> 3;
    static_lenb = (s->static_len + 3u + 7u) >> 3;
    s->input_len += stored_len;

    if (static_lenb <= opt_lenb) opt_lenb = static_lenb;

    if (stored_len + 4u <= opt_lenb && buf != NULL) {
        gz124_send_bits(s, (GZ124_STORED_BLOCK << 1) + eof, 3);
        s->compressed_len = (s->compressed_len + 3u + 7u) & ~7u;
        s->compressed_len += (stored_len + 4u) << 3;
        gz124_copy_block(s, buf, (unsigned)stored_len, 1);
    } else if (static_lenb == opt_lenb) {
        gz124_send_bits(s, (GZ124_STATIC_TREES << 1) + eof, 3);
        gz124_compress_block(s, s->static_ltree, s->static_dtree);
        s->compressed_len += 3u + s->static_len;
    } else {
        gz124_send_bits(s, (GZ124_DYN_TREES << 1) + eof, 3);
        gz124_send_all_trees(s, s->l_desc.max_code + 1, s->d_desc.max_code + 1, max_blindex + 1);
        gz124_compress_block(s, s->dyn_ltree, s->dyn_dtree);
        s->compressed_len += 3u + s->opt_len;
    }
    gz124_init_block(s);
    if (eof) {
        gz124_bi_windup(s);
        s->compressed_len += 7u;
    }
}

static int gz124_ct_tally(Gz124State *s, int dist, int lc) {
    s->l_buf[s->last_lit++] = (uint8_t)lc;
    if (dist == 0) {
        s->dyn_ltree[lc].fc.freq++;
    } else {
        dist--;
        s->dyn_ltree[s->length_code[lc] + GZ124_LITERALS + 1].fc.freq++;
        s->dyn_dtree[(dist < 256) ? s->dist_code[dist] : s->dist_code[256 + (dist >> 7)]].fc.freq++;
        s->d_buf[s->last_dist++] = (uint16_t)dist;
        s->flags |= s->flag_bit;
    }
    s->flag_bit = (uint8_t)(s->flag_bit << 1);
    if ((s->last_lit & 7u) == 0u) {
        s->flag_buf[s->last_flags++] = s->flags;
        s->flags = 0u;
        s->flag_bit = 1u;
    }
    if ((s->last_lit & 0xfffu) == 0u) {
        uint32_t out_length = (uint32_t)s->last_lit * 8u;
        uint32_t in_length = (uint32_t)s->strstart - (uint32_t)s->block_start;
        int dcode;
        for (dcode = 0; dcode < GZ124_D_CODES; dcode++) {
            out_length += (uint32_t)s->dyn_dtree[dcode].fc.freq * (uint32_t)(5 + GZ124_EXTRA_DBITS[dcode]);
        }
        out_length >>= 3;
        if (s->last_dist < s->last_lit / 2u && out_length < in_length / 2u) {
            return 1;
        }
    }
    return (s->last_lit == GZ124_LIT_BUFSIZE - 1u || s->last_dist == GZ124_DIST_BUFSIZE);
}

static unsigned gz124_read_buf(Gz124State *s, uint8_t *buf, unsigned size) {
    size_t rem = s->in_len - s->in_pos;
    unsigned n;
    if (rem == 0u) return 0u;
    n = (rem < (size_t)size) ? (unsigned)rem : size;
    memcpy(buf, s->in_ptr + s->in_pos, n);
    s->in_pos += n;
    return n;
}

static void gz124_fill_window(Gz124State *s) {
    unsigned n, m;
    unsigned more = (unsigned)(2u * GZ124_WSIZE - (uint32_t)s->lookahead - (uint32_t)s->strstart);
    if (more == (unsigned)-1) {
        more--;
    } else if (s->strstart >= GZ124_WSIZE + GZ124_MAX_DIST) {
        memcpy(s->window, s->window + GZ124_WSIZE, GZ124_WSIZE);
        s->match_start -= GZ124_WSIZE;
        s->strstart -= GZ124_WSIZE;
        s->block_start -= (long)GZ124_WSIZE;
        for (n = 0u; n < GZ124_HASH_SIZE; n++) {
            m = s->head[n];
            s->head[n] = (uint16_t)(m >= GZ124_WSIZE ? m - GZ124_WSIZE : GZ124_NIL);
        }
        for (n = 0u; n < GZ124_WSIZE; n++) {
            m = s->prev[n];
            s->prev[n] = (uint16_t)(m >= GZ124_WSIZE ? m - GZ124_WSIZE : GZ124_NIL);
        }
        more += GZ124_WSIZE;
    }
    if (!s->eofile) {
        n = gz124_read_buf(s, s->window + s->strstart + s->lookahead, more);
        if (n == 0u) {
            s->eofile = 1;
        } else {
            s->lookahead += n;
        }
    }
}

static int gz124_longest_match(Gz124State *s, unsigned cur_match) {
    unsigned chain_length = s->max_chain_length;
    uint8_t *scan = s->window + s->strstart;
    uint8_t *match;
    int len;
    int best_len = (int)s->prev_length;
    unsigned limit = s->strstart > GZ124_MAX_DIST ? s->strstart - GZ124_MAX_DIST : GZ124_NIL;
    uint8_t *strend = s->window + s->strstart + GZ124_MAX_MATCH;
    uint8_t scan_end1 = scan[best_len - 1];
    uint8_t scan_end = scan[best_len];
    int nice = s->nice_match;

    if (s->prev_length >= s->good_match) {
        chain_length >>= 2;
    }

    do {
        match = s->window + cur_match;
        if (match[best_len] != scan_end ||
            match[best_len - 1] != scan_end1 ||
            *match != *scan ||
            *++match != scan[1]) {
            continue;
        }
        scan += 2;
        match++;
        do {
        } while (*++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match &&
                 scan < strend);
        len = (int)(GZ124_MAX_MATCH - (unsigned)(strend - scan));
        scan = strend - GZ124_MAX_MATCH;

        if (len > best_len) {
            s->match_start = cur_match;
            best_len = len;
            if (len >= nice) break;
            scan_end1 = scan[best_len - 1];
            scan_end = scan[best_len];
        }
    } while ((cur_match = s->prev[cur_match & GZ124_WMASK]) > limit && --chain_length != 0u);

    return best_len;
}

#define GZ124_INSERT_STRING(s, str, match_head) do { \
    (s)->ins_h = (((s)->ins_h << GZ124_H_SHIFT) ^ (s)->window[(str) + GZ124_MIN_MATCH - 1u]) & GZ124_HASH_MASK; \
    (match_head) = (s)->prev[(str) & GZ124_WMASK] = (s)->head[(s)->ins_h]; \
    (s)->head[(s)->ins_h] = (uint16_t)(str); \
} while (0)

static void gz124_deflate_level9(Gz124State *s) {
    unsigned hash_head;
    unsigned prev_match = 0u;
    int flush;
    int match_available = 0;
    unsigned match_length = GZ124_MIN_MATCH - 1u;
    unsigned j;

    s->good_match = 32u;
    s->max_lazy_match = 258u;
    s->nice_match = 258;
    s->max_chain_length = 4096u;

    memset(s->head, 0, sizeof(s->head));
    memset(s->window, 0, sizeof(s->window));
    s->strstart = 0u;
    s->block_start = 0;
    s->eofile = 0;
    s->lookahead = gz124_read_buf(s, s->window, 2u * GZ124_WSIZE);
    if (s->lookahead == 0u) {
        s->eofile = 1;
    } else {
        while (s->lookahead < GZ124_MIN_LOOKAHEAD && !s->eofile) gz124_fill_window(s);
    }
    s->ins_h = 0u;
    for (j = 0u; j < GZ124_MIN_MATCH - 1u; j++) {
        s->ins_h = ((s->ins_h << GZ124_H_SHIFT) ^ s->window[j]) & GZ124_HASH_MASK;
    }

    while (s->lookahead != 0u) {
        GZ124_INSERT_STRING(s, s->strstart, hash_head);
        s->prev_length = match_length;
        prev_match = s->match_start;
        match_length = GZ124_MIN_MATCH - 1u;

        if (hash_head != GZ124_NIL && s->prev_length < s->max_lazy_match &&
            s->strstart - hash_head <= GZ124_MAX_DIST) {
            match_length = (unsigned)gz124_longest_match(s, hash_head);
            if (match_length > s->lookahead) match_length = s->lookahead;
            if (match_length == GZ124_MIN_MATCH && s->strstart - s->match_start > 4096u) {
                match_length--;
            }
        }
        if (s->prev_length >= GZ124_MIN_MATCH && match_length <= s->prev_length) {
            flush = gz124_ct_tally(s, (int)(s->strstart - 1u - prev_match), (int)(s->prev_length - GZ124_MIN_MATCH));
            s->lookahead -= s->prev_length - 1u;
            s->prev_length -= 2u;
            do {
                s->strstart++;
                GZ124_INSERT_STRING(s, s->strstart, hash_head);
            } while (--s->prev_length != 0u);
            match_available = 0;
            match_length = GZ124_MIN_MATCH - 1u;
            s->strstart++;
            if (flush) {
                gz124_flush_block(s, s->block_start >= 0 ? s->window + s->block_start : NULL,
                                  (uint32_t)((long)s->strstart - s->block_start), 0);
                s->block_start = (long)s->strstart;
            }
        } else if (match_available) {
            if (gz124_ct_tally(s, 0, s->window[s->strstart - 1u])) {
                gz124_flush_block(s, s->block_start >= 0 ? s->window + s->block_start : NULL,
                                  (uint32_t)((long)s->strstart - s->block_start), 0);
                s->block_start = (long)s->strstart;
            }
            s->strstart++;
            s->lookahead--;
        } else {
            match_available = 1;
            s->strstart++;
            s->lookahead--;
        }
        while (s->lookahead < GZ124_MIN_LOOKAHEAD && !s->eofile) gz124_fill_window(s);
    }
    if (match_available) {
        (void)gz124_ct_tally(s, 0, s->window[s->strstart - 1u]);
    }
    gz124_flush_block(s, s->block_start >= 0 ? s->window + s->block_start : NULL,
                      (uint32_t)((long)s->strstart - s->block_start), 1);
}

static uint32_t gz124_crc32(const uint8_t *data, size_t len) {
    uint32_t crc = 0xffffffffu;
    size_t i;
    for (i = 0u; i < len; i++) {
        int b;
        crc ^= data[i];
        for (b = 0; b < 8; b++) {
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
        }
    }
    return ~crc;
}

static uint8_t *gz124_compress(const uint8_t *in, size_t in_len, uint32_t mtime, size_t *out_len) {
    Gz124State *s = (Gz124State *)calloc(1u, sizeof(Gz124State));
    uint32_t crc, isz;
    uint8_t *res;
    if (!s) die("out of memory");
    s->in_ptr = in;
    s->in_len = in_len;

    gz124_out_byte(s, 0x1fu);
    gz124_out_byte(s, 0x8bu);
    gz124_out_byte(s, 0x08u);
    gz124_out_byte(s, 0x00u);
    gz124_out_byte(s, (uint8_t)(mtime & 0xffu));
    gz124_out_byte(s, (uint8_t)((mtime >> 8) & 0xffu));
    gz124_out_byte(s, (uint8_t)((mtime >> 16) & 0xffu));
    gz124_out_byte(s, (uint8_t)((mtime >> 24) & 0xffu));
    gz124_out_byte(s, 0x02u);
    gz124_out_byte(s, 0x03u);

    gz124_ct_init(s);
    gz124_deflate_level9(s);

    crc = gz124_crc32(in, in_len);
    isz = (uint32_t)(in_len & 0xffffffffu);
    gz124_out_byte(s, (uint8_t)(crc & 0xffu));
    gz124_out_byte(s, (uint8_t)((crc >> 8) & 0xffu));
    gz124_out_byte(s, (uint8_t)((crc >> 16) & 0xffu));
    gz124_out_byte(s, (uint8_t)((crc >> 24) & 0xffu));
    gz124_out_byte(s, (uint8_t)(isz & 0xffu));
    gz124_out_byte(s, (uint8_t)((isz >> 8) & 0xffu));
    gz124_out_byte(s, (uint8_t)((isz >> 16) & 0xffu));
    gz124_out_byte(s, (uint8_t)((isz >> 24) & 0xffu));

    res = s->out_buf;
    *out_len = s->out_len;
    free(s);
    return res;
}

static void gzip124_cmd(const char *in_path, const char *out_path, const char *mtime_hex) {
    size_t in_len = 0u, out_len = 0u;
    uint32_t mtime = mtime_hex ? (uint32_t)parse_hex_u64(mtime_hex) : 0u;
    uint8_t *in_data = read_file_all(in_path, &in_len);
    uint8_t *out_data = gz124_compress(in_data, in_len, mtime, &out_len);
    write_file_all(out_path, out_data, out_len);
    free(out_data);
    free(in_data);
}

static void pack_gzip_container_cmd(int argc, char **argv) {
    const char *out_path = argv[2];
    size_t slots = (size_t)parse_dec_u64(argv[3]);
    size_t count = (size_t)(argc - 4) / 2u;
    size_t i, table_bytes;
    ByteBuf out = { NULL, 0u, 0u };
    if (argc < 6 || ((argc - 4) % 2) != 0 || slots == 0u || count > slots) {
        die("usage: build_tool pack-gzip-container <out> <slots> <in0> <mtime0_hex> [...]");
    }
    table_bytes = slots * 8u;
    out.data = (uint8_t *)calloc(table_bytes, 1u);
    if (!out.data) die("out of memory");
    out.len = table_bytes;
    out.cap = table_bytes;

    for (i = 0u; i < count; i++) {
        const char *in_path = argv[4 + i * 2u];
        uint32_t mtime = (uint32_t)parse_hex_u64(argv[5 + i * 2u]);
        size_t in_len = 0u, gz_len = 0u;
        uint8_t *in_data = read_file_all(in_path, &in_len);
        uint8_t *gz_data = gz124_compress(in_data, in_len, mtime, &gz_len);
        size_t off;
        while ((out.len & 3u) != 0u) bb_push(&out, 0u);
        off = out.len;
        if (off > 0xffffffffu || gz_len > 0xffffffffu) die("gzip-table container exceeds 32-bit size");
        wr_u32le(out.data + i * 8u, (uint32_t)off);
        wr_u32le(out.data + i * 8u + 4u, (uint32_t)gz_len);
        bb_append(&out, gz_data, gz_len);
        free(gz_data);
        free(in_data);
    }
    while ((out.len & 3u) != 0u) bb_push(&out, 0u);
    write_file_all(out_path, out.data, out.len);
    free(out.data);
}

/* ---- Pure ISO C99 PSLZ backward LZ77 compressor and container verification ---- */

#define PSLZ_HEADER_SIZE 0x800u
#define PSLZ_MAX_BODY (16u * 1024u * 1024u)
#define PSLZ_MAGIC 0x5a4c5350u
#define PSLZ_DESCRIPTOR 0x1cu
#define PSLZ_STUB_SIZE 0x18cu
#define PSLZ_STUB_BODY_OFF (PSLZ_DESCRIPTOR + 8u)
#define PSLZ_STUB_BODY_LEN (PSLZ_STUB_SIZE - PSLZ_STUB_BODY_OFF)
#define PSLZ_LUI_A0 0x3c040000u
#define PSLZ_ORI_A0 0x34840000u
#define PSLZ_WINDOW 0x8000u
#define PSLZ_LONGEST 258u
#define PSLZ_CHAIN 128u
#define PSLZ_CHAIN_AFTER_GOOD 32u
#define PSLZ_GOOD 8u
#define PSLZ_NICE 128u
#define PSLZ_SHORT_REACH 0x80u
#define PSLZ_NIL 0xffffffffu

static uint8_t *pslz_compress(const uint8_t *body, size_t n, size_t *out_len) {
    uint8_t *r = (uint8_t *)xmalloc(n ? n : 1u);
    uint32_t *head = (uint32_t *)xmalloc(65536u * sizeof(uint32_t));
    size_t prev_len = n < PSLZ_WINDOW ? (n ? n : 1u) : PSLZ_WINDOW;
    uint32_t *prev = (uint32_t *)xmalloc(prev_len * sizeof(uint32_t));
    ByteBuf out = { NULL, 0u, 0u };
    size_t i, flags_at = 0u, items = 8u, pos = 0u, inserted = 0u, last = 0u;

    for (i = 0u; i < n; i++) r[i] = body[n - 1u - i];
    for (i = 0u; i < 65536u; i++) head[i] = PSLZ_NIL;
    for (i = 0u; i < prev_len; i++) prev[i] = PSLZ_NIL;

    while (pos < n) {
        size_t cap, length = 2u, distance = 0u;
        while (inserted < pos) {
            if (inserted + 1u < n) {
                size_t k = ((size_t)r[inserted] << 8) | (size_t)r[inserted + 1u];
                prev[inserted & (PSLZ_WINDOW - 1u)] = head[k];
                head[k] = (uint32_t)inserted;
            }
            inserted++;
        }
        cap = n - pos;
        if (cap > PSLZ_LONGEST) cap = PSLZ_LONGEST;
        if (cap >= 3u) {
            size_t budget = (last >= PSLZ_GOOD) ? PSLZ_CHAIN_AFTER_GOOD : PSLZ_CHAIN;
            size_t k = ((size_t)r[pos] << 8) | (size_t)r[pos + 1u];
            uint32_t candidate = head[k];
            while (candidate != PSLZ_NIL && budget > 0u) {
                size_t c = (size_t)candidate;
                if (pos - c > PSLZ_WINDOW) break;
                if (r[pos + length] == r[c + length]) {
                    size_t m = 2u;
                    while (m < cap && r[pos + m] == r[c + m]) m++;
                    if (m > length) {
                        size_t nice_cap = cap < PSLZ_NICE ? cap : PSLZ_NICE;
                        length = m;
                        distance = pos - c;
                        if (m >= nice_cap) break;
                    }
                }
                budget--;
                candidate = prev[c & (PSLZ_WINDOW - 1u)];
            }
        }
        if (items == 8u) {
            flags_at = out.len;
            bb_push(&out, 0u);
            items = 0u;
        }
        if (length >= 3u && !(length == 3u && distance > PSLZ_SHORT_REACH)) {
            size_t d = distance - 1u;
            out.data[flags_at] |= (uint8_t)(1u << items);
            bb_push(&out, (uint8_t)(length - 3u));
            if (d < 0x80u) {
                bb_push(&out, (uint8_t)d);
            } else {
                bb_push(&out, (uint8_t)((d >> 8) | 0x80u));
                bb_push(&out, (uint8_t)(d & 0xffu));
            }
            pos += length;
            last = length;
        } else {
            bb_push(&out, r[pos]);
            pos++;
            last = 0u;
        }
        items++;
    }
    for (i = 0u; i < out.len / 2u; i++) {
        uint8_t tmp = out.data[i];
        out.data[i] = out.data[out.len - 1u - i];
        out.data[out.len - 1u - i] = tmp;
    }
    free(prev);
    free(head);
    free(r);
    *out_len = out.len;
    return out.data;
}

static int pslz_layout(size_t stream_len, size_t body_len, size_t *desc_out, size_t *stub_end_out, uint32_t words_out[2]) {
    size_t desc = (stream_len + 3u) & ~(size_t)3u;
    size_t stub_aligned = (PSLZ_STUB_SIZE + 15u) & ~(size_t)15u;
    size_t stub_end;
    if (desc < stream_len || desc + stub_aligned > body_len) return 0;
    stub_end = desc + PSLZ_STUB_SIZE;
    if (PSLZ_HEADER_SIZE + stub_end > 0xffffffffu) return 0;
    *desc_out = desc;
    *stub_end_out = stub_end;
    words_out[0] = PSLZ_HEADER_SIZE;
    words_out[1] = (uint32_t)(PSLZ_HEADER_SIZE + stub_end);
    return 1;
}

static int pslz_find_descriptor(const uint8_t *data, size_t len, size_t *desc_file_off) {
    uint32_t pc0, t_addr, lui, ori, desc_va;
    size_t at, off;
    if (len < PSLZ_HEADER_SIZE || memcmp(data, "PS-X EXE", 8u) != 0) return 0;
    pc0 = rd_u32le(data + 0x10u);
    t_addr = rd_u32le(data + 0x18u);
    if (pc0 < t_addr) return 0;
    at = (size_t)(pc0 - t_addr) + PSLZ_HEADER_SIZE;
    if (at < PSLZ_HEADER_SIZE + PSLZ_DESCRIPTOR || at + 8u > len) return 0;
    lui = rd_u32le(data + at);
    ori = rd_u32le(data + at + 4u);
    if ((lui & 0xffff0000u) != PSLZ_LUI_A0 || (ori & 0xffff0000u) != PSLZ_ORI_A0) return 0;
    desc_va = (lui << 16) | (ori & 0xffffu);
    if ((uint32_t)(desc_va + PSLZ_DESCRIPTOR) != pc0) return 0;
    off = at - PSLZ_DESCRIPTOR;
    if (off + PSLZ_STUB_SIZE > len) return 0;
    if (rd_u32le(data + off) != PSLZ_MAGIC) return 0;
    if (rd_u32le(data + off + 20u) != PSLZ_STUB_SIZE) return 0;
    *desc_file_off = off;
    return 1;
}

static void pslz_words_cmd(const char *path) {
    size_t n = 0u, body_len, stream_len = 0u, desc = 0u, stub_end = 0u;
    uint8_t *img = read_file_all(path, &n);
    uint32_t words[2], i;
    uint8_t *stream;
    if (n < PSLZ_HEADER_SIZE || memcmp(img, "PS-X EXE", 8u) != 0) {
        die("invalid unpacked PS-X EXE image for PSLZ");
    }
    body_len = (size_t)rd_u32le(img + 0x1cu);
    if (body_len == 0u || body_len > PSLZ_MAX_BODY
        || (body_len % PSLZ_HEADER_SIZE) != 0u
        || n != PSLZ_HEADER_SIZE + body_len
        || rd_u32le(img + 0x20u) != 0u
        || rd_u32le(img + 0x24u) != 0u) {
        die("invalid unpacked PS-X EXE image for PSLZ");
    }
    stream = pslz_compress(img + PSLZ_HEADER_SIZE, body_len, &stream_len);
    free(stream);
    if (!pslz_layout(stream_len, body_len, &desc, &stub_end, words)) {
        die("packed PSLZ text does not fit below the unpacked end");
    }
    for (i = 0u; i < 2u; i++) {
        uint32_t prior = rd_u32le(img + 8u + i * 4u);
        if (prior != 0u && prior != words[i]) {
            die("unpacked PS-X EXE contains a conflicting PSLZ word");
        }
        wr_u32le(img + 8u + i * 4u, words[i]);
    }
    write_file_all(path, img, n);
    free(img);
}

static int pslz_stub_sha256_cmd(const char *path) {
    size_t n = 0u, desc_off = 0u;
    uint8_t *data = read_file_all(path, &n);
    char hex[65];
    if (!pslz_find_descriptor(data, n, &desc_off)) {
        free(data);
        return 1;
    }
    sha256_bytes(data + desc_off + PSLZ_STUB_BODY_OFF, PSLZ_STUB_BODY_LEN, hex);
    puts(hex);
    free(data);
    return 0;
}

static void pslz_verify_inplace_unpack(
    const uint8_t *packed,
    size_t packed_len,
    const uint8_t *expected_body,
    size_t body_len,
    size_t stream_len
) {
    size_t mem_len = body_len > (packed_len - PSLZ_HEADER_SIZE) ? body_len : (packed_len - PSLZ_HEADER_SIZE);
    uint8_t *mem = (uint8_t *)calloc(mem_len ? mem_len : 1u, 1u);
    int64_t src, dst;
    if (!mem) die("out of memory");
    memcpy(mem, packed + PSLZ_HEADER_SIZE, packed_len - PSLZ_HEADER_SIZE);
    src = (int64_t)stream_len - 1;
    dst = (int64_t)body_len - 1;
    while (src < dst) {
        uint8_t flags;
        int bit;
        if (src < 0 || (size_t)src >= mem_len) die("PSLZ verify stream out of bounds");
        flags = mem[src--];
        for (bit = 0; bit < 8; bit++) {
            uint8_t v;
            if (src >= dst) break;
            if (src < 0 || (size_t)src >= mem_len) die("PSLZ verify stream out of bounds");
            v = mem[src--];
            if ((flags & 1u) == 0u) {
                if (dst < 0 || (size_t)dst >= body_len) die("PSLZ verify literal out of bounds");
                mem[dst--] = v;
            } else {
                int64_t dist, from;
                unsigned count;
                if (src < 0 || (size_t)src >= mem_len) die("PSLZ verify distance out of bounds");
                dist = (int64_t)mem[src--];
                if ((dist & 0x80) != 0) {
                    if (src < 0 || (size_t)src >= mem_len) die("PSLZ verify distance out of bounds");
                    dist = ((dist & 0x7f) << 8) | (int64_t)mem[src--];
                }
                from = dst + dist + 1;
                for (count = 0u; count < (unsigned)v + 3u; count++) {
                    if (dst < 0 || (size_t)dst >= body_len || from < 0 || (size_t)from >= body_len) {
                        die("PSLZ verify match out of bounds");
                    }
                    mem[dst--] = mem[from--];
                }
            }
            flags >>= 1;
        }
    }
    if (memcmp(mem, expected_body, body_len) != 0) {
        free(mem);
        die("PSLZ in-place unpack verification failed");
    }
    free(mem);
}

static void pslz_pack_cmd(
    const char *unpacked_path,
    const char *donor_path,
    const char *out_path,
    const char *expected_stub_sha
) {
    size_t unp_len = 0u, donor_len = 0u, donor_desc = 0u, body_len, stream_len = 0u, desc = 0u, stub_end = 0u, text;
    uint8_t *unp = read_file_all(unpacked_path, &unp_len);
    uint8_t *donor = read_file_all(donor_path, &donor_len);
    uint8_t *stream, *out;
    uint32_t words[2], t_addr, orig_pc0, d_va, desc_words[9], i;
    char stub_sha[65];

    if (!pslz_find_descriptor(donor, donor_len, &donor_desc)) {
        die("donor file is not a valid PSLZ executable");
    }
    sha256_bytes(donor + donor_desc + PSLZ_STUB_BODY_OFF, PSLZ_STUB_BODY_LEN, stub_sha);
    if (expected_stub_sha && expected_stub_sha[0] != '\0' && strcmp(expected_stub_sha, "-") != 0
        && !hex_eq_ci(stub_sha, expected_stub_sha)) {
        die("donor PSLZ stub SHA-256 mismatch");
    }
    if (unp_len < PSLZ_HEADER_SIZE || memcmp(unp, "PS-X EXE", 8u) != 0) {
        die("invalid unpacked PS-X EXE for pslz-pack");
    }
    orig_pc0 = rd_u32le(unp + 0x10u);
    t_addr = rd_u32le(unp + 0x18u);
    body_len = (size_t)rd_u32le(unp + 0x1cu);
    if (body_len == 0u || body_len > PSLZ_MAX_BODY
        || unp_len != PSLZ_HEADER_SIZE + body_len
        || rd_u32le(unp + 0x20u) != 0u
        || rd_u32le(unp + 0x24u) != 0u) {
        die("invalid unpacked PS-X EXE header for pslz-pack");
    }
    stream = pslz_compress(unp + PSLZ_HEADER_SIZE, body_len, &stream_len);
    if (!pslz_layout(stream_len, body_len, &desc, &stub_end, words)) {
        free(stream);
        die("packed PSLZ text does not fit below the unpacked end");
    }
    for (i = 0u; i < 2u; i++) {
        uint32_t prior = rd_u32le(unp + 8u + i * 4u);
        if (prior != 0u && prior != words[i]) {
            free(stream);
            die("unpacked PS-X EXE contains a conflicting PSLZ word");
        }
    }
    text = (stub_end + PSLZ_HEADER_SIZE - 1u) & ~(size_t)(PSLZ_HEADER_SIZE - 1u);
    out = (uint8_t *)calloc(PSLZ_HEADER_SIZE + text, 1u);
    if (!out) die("out of memory");
    memcpy(out, unp, PSLZ_HEADER_SIZE);
    wr_u32le(out + 0x08u, words[0]);
    wr_u32le(out + 0x0cu, words[1]);
    wr_u32le(out + 0x10u, (uint32_t)(t_addr + (uint32_t)(desc + PSLZ_DESCRIPTOR)));
    wr_u32le(out + 0x1cu, (uint32_t)text);
    wr_u32le(out + 0x20u, (uint32_t)(t_addr + (uint32_t)text));
    wr_u32le(out + 0x24u, (uint32_t)(text - stub_end));
    memcpy(out + PSLZ_HEADER_SIZE, stream, stream_len);

    d_va = (uint32_t)(t_addr + (uint32_t)desc);
    desc_words[0] = PSLZ_MAGIC;
    desc_words[1] = (uint32_t)(t_addr + (uint32_t)body_len - 1u);
    desc_words[2] = (uint32_t)body_len;
    desc_words[3] = (uint32_t)(t_addr + (uint32_t)stream_len - 1u);
    desc_words[4] = (uint32_t)(t_addr + (uint32_t)body_len);
    desc_words[5] = PSLZ_STUB_SIZE;
    desc_words[6] = orig_pc0;
    desc_words[7] = PSLZ_LUI_A0 | (d_va >> 16);
    desc_words[8] = PSLZ_ORI_A0 | (d_va & 0xffffu);
    for (i = 0u; i < 9u; i++) {
        wr_u32le(out + PSLZ_HEADER_SIZE + desc + i * 4u, desc_words[i]);
    }
    memcpy(out + PSLZ_HEADER_SIZE + desc + PSLZ_STUB_BODY_OFF, donor + donor_desc + PSLZ_STUB_BODY_OFF, PSLZ_STUB_BODY_LEN);

    pslz_verify_inplace_unpack(out, PSLZ_HEADER_SIZE + text, unp + PSLZ_HEADER_SIZE, body_len, stream_len);
    write_file_all(out_path, out, PSLZ_HEADER_SIZE + text);

    free(out);
    free(stream);
    free(donor);
    free(unp);
}

int main(int argc, char **argv) {
    (void)wr_u16le;
    if (argc >= 2) {
        if (strcmp(argv[1], "ps1-build") == 0) {
            need_argc(argc, 3, "ps1-build <plan.tsv>");
            return pb_ps1_build(argv[2]);
        }
        if (strcmp(argv[1], "gzip124") == 0) {
            if (argc != 4 && argc != 5) {
                die("usage: build_tool gzip124 <in> <out> [mtime_hex]");
            }
            gzip124_cmd(argv[2], argv[3], argc == 5 ? argv[4] : NULL);
            return 0;
        }
        if (strcmp(argv[1], "pack-gzip-container") == 0) {
            pack_gzip_container_cmd(argc, argv);
            return 0;
        }
        if (strcmp(argv[1], "pslz-words") == 0) {
            need_argc(argc, 3, "pslz-words <unpacked.exe>");
            pslz_words_cmd(argv[2]);
            return 0;
        }
        if (strcmp(argv[1], "pslz-stub-sha256") == 0) {
            need_argc(argc, 3, "pslz-stub-sha256 <packed.exe>");
            return pslz_stub_sha256_cmd(argv[2]);
        }
        if (strcmp(argv[1], "pslz-pack") == 0) {
            if (argc != 5 && argc != 6) {
                die("usage: build_tool pslz-pack <unpacked.exe> <donor_packed.exe> <out_packed.exe> [stub_sha256]");
            }
            pslz_pack_cmd(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : NULL);
            return 0;
        }
        if (strcmp(argv[1], "read-u32-le") == 0) {
            need_argc(argc, 4, "read-u32-le <file> <offset>");
            read_u32(argv[2], argv[3]);
            return 0;
        }
        if (strcmp(argv[1], "inspect-sn-obj") == 0) {
            need_argc(argc, 3, "inspect-sn-obj <in.obj>");
            inspect_sn(argv[2]);
            return 0;
        }
        if (strcmp(argv[1], "pack-sn-lib") == 0) {
            need_argc(argc, 5, "pack-sn-lib <out.lib> <plain|marked> <spec.tsv>");
            pack_lib(argv[2], argv[3], argv[4]);
            return 0;
        }
        if (strcmp(argv[1], "patch-kit-lib") == 0) {
            need_argc(argc, 6, "patch-kit-lib <kit.lib> <out.lib> <plain|marked> <pmap.tsv>");
            patch_lib(argv[2], argv[3], argv[4], argv[5]);
            return 0;
        }
        if (strcmp(argv[1], "cpe-to-exe") == 0) {
            if (argc != 5 && argc != 6) {
                die("usage: build_tool cpe-to-exe <in.cpe> <out.exe> <marker> [psx-exe|raw]");
            }
            cpe_exe(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : "psx-exe");
            return 0;
        }
        if (strcmp(argv[1], "ecoff-to-exe") == 0) {
            if (argc != 5 && argc != 6) {
                die("usage: build_tool ecoff-to-exe <in.ecoff> <out.exe> <marker> [psx-exe|eco2exe|raw]");
            }
            ecoff_exe(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : "psx-exe");
            return 0;
        }
        if (strcmp(argv[1], "stage-group-archive") == 0) {
            need_argc(argc, 5, "stage-group-archive <src.a> <dst.a> <group>");
            stage_archive(argv[2], argv[3], argv[4]);
            return 0;
        }
        if (strcmp(argv[1], "emit-stated-s") == 0) {
            if (argc != 8 && argc != 9 && argc != 10) {
                die("usage: build_tool emit-stated-s <prog> <lib> <mod> <exe> <stated.tsv> <out.s> [psx-exe|raw] [load_hex]");
            }
            emit_stated(
                argv[2], argv[3], argv[4], argv[5], argv[6], argv[7],
                argc >= 9 ? argv[8] : "psx-exe",
                argc == 10 ? argv[9] : "0"
            );
            return 0;
        }
        if (strcmp(argv[1], "emit-order-sbss-bss") == 0) {
            need_argc(argc, 8, "emit-order-sbss-bss <prog> <all.meta> <inc.meta> <commons.tsv> <bucket_walk> <out.s>");
            emit_order_sbss_bss(argv[2], argv[3], argv[4], argv[5], argv[6], argv[7]);
            return 0;
        }
        if (strcmp(argv[1], "emit-per-object-bss") == 0) {
            need_argc(argc, 6, "emit-per-object-bss <prog> <inc.meta> <commons.tsv> <outdir>");
            emit_per_object_bss(argv[2], argv[3], argv[4], argv[5]);
            return 0;
        }
        if (strcmp(argv[1], "emit-ps1-asset") == 0) {
            need_argc(argc, 5, "emit-ps1-asset <raw> <out> <layout>");
            asset(argv[2], argv[3], argv[4]);
            return 0;
        }
        if (strcmp(argv[1], "extract-ps1-asset") == 0) {
            need_argc(argc, 10, "extract-ps1-asset <exe> <fmt> <load_hex> <addr_hex> <size> <sha256> <layout> <out>");
            extract_ps1_asset(argv[2], argv[3], argv[4], argv[5], argv[6], argv[7], argv[8], argv[9]);
            return 0;
        }
    }
    {
        int r = build_tool_common_dispatch(argc, argv);
        if (r >= 0) return r;
    }
    fprintf(
        stderr,
        "usage: build_tool <ps1-build|gzip124|pack-gzip-container|pslz-words|pslz-stub-sha256|"
        "pslz-pack|read-u32-le|inspect-sn-obj|pack-sn-lib|patch-kit-lib|cpe-to-exe|ecoff-to-exe|"
        "stage-group-archive|emit-stated-s|emit-order-sbss-bss|emit-per-object-bss|"
        "emit-ps1-asset|extract-ps1-asset|sha256|verify-sha256|slice|emit-array> ...\n"
    );
    return 2;
}
