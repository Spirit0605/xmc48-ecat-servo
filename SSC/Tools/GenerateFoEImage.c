#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} ByteBuffer;

static void die(const char *msg) {
    fprintf(stderr, "error: %s\n", msg);
    exit(1);
}

static void die_errno(const char *msg, const char *path) {
    fprintf(stderr, "error: %s: %s (%s)\n", msg, path, strerror(errno));
    exit(1);
}

static int file_exists(const char *path) {
    DWORD attrs = GetFileAttributesA(path);
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static void make_parent_dirs(const char *path) {
    char *tmp = _strdup(path);
    char *p;
    if (!tmp) die("out of memory");
    for (p = tmp; *p; ++p) {
        if (*p == '/' || *p == '\\') {
            char old = *p;
            *p = '\0';
            if (strlen(tmp) > 0 && tmp[strlen(tmp) - 1] != ':') {
                CreateDirectoryA(tmp, NULL);
            }
            *p = old;
        }
    }
    free(tmp);
}

static char *absolute_path(const char *path) {
    DWORD needed = GetFullPathNameA(path, 0, NULL, NULL);
    char *buf;
    if (needed == 0) die("GetFullPathName failed");
    buf = (char *)malloc(needed + 1);
    if (!buf) die("out of memory");
    if (GetFullPathNameA(path, needed + 1, buf, NULL) == 0) die("GetFullPathName failed");
    return buf;
}

static char *module_dir(void) {
    char path[MAX_PATH * 4];
    char *slash;
    DWORD n = GetModuleFileNameA(NULL, path, sizeof(path));
    if (n == 0 || n >= sizeof(path)) die("GetModuleFileName failed");
    slash = strrchr(path, '\\');
    if (!slash) slash = strrchr(path, '/');
    if (slash) *slash = '\0';
    return _strdup(path);
}

static char *path_join(const char *a, const char *b) {
    size_t alen = strlen(a);
    size_t blen = strlen(b);
    int sep = alen > 0 && a[alen - 1] != '\\' && a[alen - 1] != '/';
    char *out = (char *)malloc(alen + blen + (sep ? 2 : 1));
    if (!out) die("out of memory");
    strcpy(out, a);
    if (sep) strcat(out, "\\");
    strcat(out, b);
    return out;
}

static char *default_repo_path(const char *rel) {
    char *dir = module_dir();
    char *up = path_join(dir, "..\\..");
    char *path = path_join(up, rel);
    char *abs = absolute_path(path);
    free(dir);
    free(up);
    free(path);
    return abs;
}

static char *change_extension(const char *path, const char *ext) {
    char *out = _strdup(path);
    char *slash;
    char *dot;
    if (!out) die("out of memory");
    slash = strrchr(out, '\\');
    if (!slash) slash = strrchr(out, '/');
    dot = strrchr(out, '.');
    if (!dot || (slash && dot < slash)) {
        size_t n = strlen(out) + strlen(ext) + 1;
        out = (char *)realloc(out, n);
        if (!out) die("out of memory");
        strcat(out, ext);
    } else {
        size_t prefix = (size_t)(dot - out);
        char *next = (char *)malloc(prefix + strlen(ext) + 1);
        if (!next) die("out of memory");
        memcpy(next, out, prefix);
        strcpy(next + prefix, ext);
        free(out);
        out = next;
    }
    return out;
}

static char *find_in_path(const char *name) {
    DWORD needed = SearchPathA(NULL, name, NULL, 0, NULL, NULL);
    char *buf;
    if (needed == 0) return NULL;
    buf = (char *)malloc(needed + 1);
    if (!buf) die("out of memory");
    if (SearchPathA(NULL, name, NULL, needed + 1, buf, NULL) == 0) {
        free(buf);
        return NULL;
    }
    return buf;
}

static char *find_ielftool(const char *explicit_path) {
    const char *known = "C:\\Program Files (x86)\\IAR Systems\\Embedded Workbench 8.3\\arm\\bin\\ielftool.exe";
    char *found;
    if (explicit_path && explicit_path[0] && file_exists(explicit_path)) {
        return absolute_path(explicit_path);
    }
    found = find_in_path("ielftool.exe");
    if (found) return found;
    if (file_exists(known)) return _strdup(known);
    die("ielftool.exe not found. Pass -IelfToolPath explicitly.");
    return NULL;
}

static void bb_reserve(ByteBuffer *bb, size_t extra) {
    size_t need = bb->len + extra;
    if (need <= bb->cap) return;
    if (bb->cap == 0) bb->cap = 4096;
    while (bb->cap < need) bb->cap *= 2;
    bb->data = (uint8_t *)realloc(bb->data, bb->cap);
    if (!bb->data) die("out of memory");
}

static void bb_push(ByteBuffer *bb, uint8_t value) {
    bb_reserve(bb, 1);
    bb->data[bb->len++] = value;
}

static ByteBuffer read_binary(const char *path) {
    ByteBuffer bb = {0};
    FILE *f = fopen(path, "rb");
    size_t n;
    uint8_t tmp[8192];
    if (!f) die_errno("cannot open input", path);
    while ((n = fread(tmp, 1, sizeof(tmp), f)) > 0) {
        bb_reserve(&bb, n);
        memcpy(bb.data + bb.len, tmp, n);
        bb.len += n;
    }
    if (ferror(f)) die_errno("cannot read input", path);
    fclose(f);
    return bb;
}

static void write_binary(const char *path, const uint8_t *data, size_t len) {
    FILE *f;
    make_parent_dirs(path);
    f = fopen(path, "wb");
    if (!f) die_errno("cannot open output", path);
    if (len && fwrite(data, 1, len, f) != len) die_errno("cannot write output", path);
    fclose(f);
}

static uint32_t crc32_reflected(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    for (i = 0; i < len; ++i) {
        int bit;
        crc ^= data[i];
        for (bit = 0; bit < 8; ++bit) {
            if (crc & 1u) {
                crc = (crc >> 1) ^ 0xEDB88320u;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

static uint8_t *word_byte_swapped(const uint8_t *data, size_t len) {
    uint8_t *out;
    size_t i;
    if ((len % 4) != 0) die("data length must be 4-byte aligned before word byte swap");
    out = (uint8_t *)malloc(len ? len : 1);
    if (!out) die("out of memory");
    for (i = 0; i < len; i += 4) {
        out[i] = data[i + 3];
        out[i + 1] = data[i + 2];
        out[i + 2] = data[i + 1];
        out[i + 3] = data[i];
    }
    return out;
}

static int run_ielftool(const char *tool, const char *elf, const char *raw_bin) {
    char cmd[8192];
    int rc;
    snprintf(cmd, sizeof(cmd), "\"%s\" --silent --bin \"%s\" \"%s\"", tool, elf, raw_bin);
    rc = system(cmd);
    return rc;
}

static void usage(const char *exe) {
    printf("Usage: %s [-ElfPath path] [-RawBinPath path] [-OutputPath path] [-IelfToolPath path]\n", exe);
    printf("Defaults match SSC/Bootloader/FoE/GenerateFoEImage.ps1.\n");
}

int main(int argc, char **argv) {
    char *elf_path = default_repo_path("Debug\\Exe\\XMC4800ServoMotor.elf");
    char *raw_path = default_repo_path("Debug\\Exe\\XMC4800ServoMotor.bin");
    char *out_path = default_repo_path("SSC\\Bootloader\\FoE\\XMC4800ServoMotor_foe.bin");
    const char *tool_path = "";
    char *raw_abs = NULL;
    char *out_abs;
    char *elf_abs = NULL;
    ByteBuffer bytes;
    uint8_t *crc_input;
    uint32_t crc;
    size_t payload_len;
    int i;

    for (i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            usage(argv[0]);
            goto cleanup_args;
        } else if ((!strcmp(argv[i], "-ElfPath") || !strcmp(argv[i], "--elf")) && i + 1 < argc) {
            free(elf_path);
            elf_path = absolute_path(argv[++i]);
        } else if ((!strcmp(argv[i], "-RawBinPath") || !strcmp(argv[i], "--raw-bin")) && i + 1 < argc) {
            free(raw_path);
            raw_path = absolute_path(argv[++i]);
        } else if ((!strcmp(argv[i], "-OutputPath") || !strcmp(argv[i], "--output")) && i + 1 < argc) {
            free(out_path);
            out_path = absolute_path(argv[++i]);
        } else if ((!strcmp(argv[i], "-IelfToolPath") || !strcmp(argv[i], "--ielftool")) && i + 1 < argc) {
            tool_path = argv[++i];
        } else {
            usage(argv[0]);
            free(elf_path);
            free(raw_path);
            free(out_path);
            return 1;
        }
    }

    out_abs = absolute_path(out_path);
    make_parent_dirs(out_abs);

    if (raw_path && raw_path[0] && file_exists(raw_path)) {
        raw_abs = absolute_path(raw_path);
    } else {
        char *ielftool;
        if (!file_exists(elf_path)) die_errno("ELF file not found", elf_path);
        elf_abs = absolute_path(elf_path);
        raw_abs = change_extension(out_abs, ".raw.bin");
        ielftool = find_ielftool(tool_path);
        if (run_ielftool(ielftool, elf_abs, raw_abs) != 0) die("ielftool failed");
        free(ielftool);
    }

    bytes = read_binary(raw_abs);
    while ((bytes.len % 4) != 0) bb_push(&bytes, 0x00);

    payload_len = bytes.len;
    crc_input = word_byte_swapped(bytes.data, payload_len);
    crc = crc32_reflected(crc_input, payload_len);
    free(crc_input);

    bb_push(&bytes, (uint8_t)(crc & 0xFF));
    bb_push(&bytes, (uint8_t)((crc >> 8) & 0xFF));
    bb_push(&bytes, (uint8_t)((crc >> 16) & 0xFF));
    bb_push(&bytes, (uint8_t)((crc >> 24) & 0xFF));

    write_binary(out_abs, bytes.data, bytes.len);

    printf("Raw binary : %s\n", raw_abs);
    printf("FoE image  : %s\n", out_abs);
    printf("Payload    : %llu bytes\n", (unsigned long long)payload_len);
    printf("CRC model  : srec_cat pad 0x00 + byte-swap 4 + crc32-b-e + byte-swap 4\n");
    printf("CRC32      : 0x%08X\n", crc);
    printf("Total size : %llu bytes\n", (unsigned long long)bytes.len);

    free(bytes.data);
    free(raw_abs);
    free(out_abs);
    free(elf_abs);
cleanup_args:
    free(elf_path);
    free(raw_path);
    free(out_path);
    return 0;
}
