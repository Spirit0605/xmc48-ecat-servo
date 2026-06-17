#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef struct {
    char name[96];
    uint32_t value;
} Define;

typedef struct {
    Define items[512];
    size_t count;
} Defines;

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} Bytes;

typedef struct {
    char **items;
    size_t count;
    size_t cap;
} StrList;

typedef struct {
    size_t header;
    size_t payload;
    size_t bytes;
    int found;
} Category;

typedef struct {
    int has_sdo_info;
    int sdo_info;
    int has_pdo_assign;
    int pdo_assign;
    int has_pdo_config;
    int pdo_config;
} CoeDetails;

static void die(const char *msg) {
    fprintf(stderr, "error: %s\n", msg);
    exit(1);
}

static void die_path(const char *msg, const char *path) {
    fprintf(stderr, "error: %s: %s (%s)\n", msg, path, strerror(errno));
    exit(1);
}

static char *xstrdup(const char *s) {
    char *p = _strdup(s ? s : "");
    if (!p) die("out of memory");
    return p;
}

static void sl_addf(StrList *list, const char *fmt, ...) {
    va_list ap;
    va_list ap2;
    int n;
    char *buf;
    if (list->count == list->cap) {
        list->cap = list->cap ? list->cap * 2 : 16;
        list->items = (char **)realloc(list->items, list->cap * sizeof(char *));
        if (!list->items) die("out of memory");
    }
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) die("formatting failed");
    buf = (char *)malloc((size_t)n + 1);
    if (!buf) die("out of memory");
    vsnprintf(buf, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    list->items[list->count++] = buf;
}

static void sl_free(StrList *list) {
    size_t i;
    for (i = 0; i < list->count; ++i) free(list->items[i]);
    free(list->items);
}

static int file_exists(const char *path) {
    DWORD attrs = GetFileAttributesA(path);
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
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
    return xstrdup(path);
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

static char *read_text(const char *path, size_t *len_out) {
    FILE *f = fopen(path, "rb");
    long size;
    char *buf;
    if (!f) die_path("cannot open input", path);
    if (fseek(f, 0, SEEK_END) != 0) die_path("cannot seek input", path);
    size = ftell(f);
    if (size < 0) die_path("cannot tell input size", path);
    rewind(f);
    buf = (char *)malloc((size_t)size + 1);
    if (!buf) die("out of memory");
    if (size && fread(buf, 1, (size_t)size, f) != (size_t)size) die_path("cannot read input", path);
    fclose(f);
    buf[size] = '\0';
    if (len_out) *len_out = (size_t)size;
    return buf;
}

static void write_text(const char *path, const char *text, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) die_path("cannot open output", path);
    if (len && fwrite(text, 1, len, f) != len) die_path("cannot write output", path);
    fclose(f);
}

static void bytes_push(Bytes *b, uint8_t v) {
    if (b->len == b->cap) {
        b->cap = b->cap ? b->cap * 2 : 1024;
        b->data = (uint8_t *)realloc(b->data, b->cap);
        if (!b->data) die("out of memory");
    }
    b->data[b->len++] = v;
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static Bytes read_eeprom_bytes(const char *path) {
    size_t len;
    char *text = read_text(path, &len);
    Bytes out = {0};
    size_t i;
    for (i = 0; i + 3 < len; ++i) {
        if (text[i] == '0' && (text[i + 1] == 'x' || text[i + 1] == 'X')) {
            int hi = hex_value(text[i + 2]);
            int lo = hex_value(text[i + 3]);
            if (hi >= 0 && lo >= 0) {
                bytes_push(&out, (uint8_t)((hi << 4) | lo));
                i += 3;
            }
        }
    }
    free(text);
    if (out.len == 0) die("no EEPROM byte array data found");
    return out;
}

static uint16_t read_u16le(const uint8_t *data, size_t off) {
    return (uint16_t)(data[off] | ((uint16_t)data[off + 1] << 8));
}

static uint32_t read_u32le(const uint8_t *data, size_t off) {
    return (uint32_t)data[off] |
           ((uint32_t)data[off + 1] << 8) |
           ((uint32_t)data[off + 2] << 16) |
           ((uint32_t)data[off + 3] << 24);
}

static void write_u32le(uint8_t *data, size_t off, uint32_t value) {
    data[off] = (uint8_t)(value & 0xFF);
    data[off + 1] = (uint8_t)((value >> 8) & 0xFF);
    data[off + 2] = (uint8_t)((value >> 16) & 0xFF);
    data[off + 3] = (uint8_t)((value >> 24) & 0xFF);
}

static void write_u16le(uint8_t *data, size_t off, uint16_t value) {
    data[off] = (uint8_t)(value & 0xFF);
    data[off + 1] = (uint8_t)((value >> 8) & 0xFF);
}

static Category find_category(const Bytes *eeprom, uint16_t category_id) {
    Category c = {0, 0, 0, 0};
    size_t pos = 0x80;
    while (pos + 4 <= eeprom->len) {
        uint16_t cat = read_u16le(eeprom->data, pos);
        uint16_t words = read_u16le(eeprom->data, pos + 2);
        size_t bytes = (size_t)words * 2;
        if (cat == 0xFFFF) break;
        if (cat == category_id) {
            c.header = pos;
            c.payload = pos + 4;
            c.bytes = bytes;
            c.found = 1;
            return c;
        }
        pos += 4 + bytes;
    }
    return c;
}

static int parse_define_value(char *value, uint32_t *out) {
    char *p = value;
    char *end;
    while (isspace((unsigned char)*p)) ++p;
    if (!strncmp(p, "TRUE", 4) || !strncmp(p, "true", 4)) {
        *out = 1;
        return 1;
    }
    if (!strncmp(p, "FALSE", 5) || !strncmp(p, "false", 5)) {
        *out = 0;
        return 1;
    }
    while (*p == '(') ++p;
    end = p + strlen(p);
    while (end > p && isspace((unsigned char)end[-1])) *--end = '\0';
    while (end > p && (end[-1] == ')' || end[-1] == 'u' || end[-1] == 'U' || end[-1] == 'l' || end[-1] == 'L')) *--end = '\0';
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        *out = (uint32_t)strtoul(p + 2, &end, 16);
        return end != p + 2;
    }
    if (isdigit((unsigned char)p[0])) {
        *out = (uint32_t)strtoul(p, &end, 10);
        return end != p;
    }
    return 0;
}

static void read_defines(const char *path, Defines *defs) {
    size_t len;
    char *text = read_text(path, &len);
    char *line = text;
    while (line && *line) {
        char *next = strpbrk(line, "\r\n");
        char *comment;
        char name[96];
        uint32_t value;
        char *p;
        if (next) {
            *next++ = '\0';
            if (*next == '\n') ++next;
        }
        comment = strstr(line, "//");
        if (comment) *comment = '\0';
        comment = strstr(line, "/*");
        if (comment) *comment = '\0';
        p = line;
        while (isspace((unsigned char)*p)) ++p;
        if (*p == '#') {
            ++p;
            while (isspace((unsigned char)*p)) ++p;
            if (!strncmp(p, "define", 6) && isspace((unsigned char)p[6])) {
                p += 6;
                while (isspace((unsigned char)*p)) ++p;
                if (sscanf(p, "%95[A-Za-z0-9_]", name) == 1) {
                    p += strlen(name);
                    while (isspace((unsigned char)*p)) ++p;
                    if (parse_define_value(p, &value) && defs->count < sizeof(defs->items) / sizeof(defs->items[0])) {
                        strcpy(defs->items[defs->count].name, name);
                        defs->items[defs->count].value = value;
                        defs->count++;
                    }
                }
            }
        }
        line = next;
    }
    free(text);
}

static int get_define(const Defines *defs, const char *name, uint32_t def, uint32_t *out) {
    size_t i;
    for (i = 0; i < defs->count; ++i) {
        if (!strcmp(defs->items[i].name, name)) {
            *out = defs->items[i].value;
            return 1;
        }
    }
    *out = def;
    return 0;
}

static char *format_eeprom_header(const Bytes *eeprom, size_t *len_out) {
    size_t cap = 256 + eeprom->len * 6;
    char *out = (char *)malloc(cap);
    size_t len = 0;
    size_t off;
    if (!out) die("out of memory");
    len += snprintf(out + len, cap - len,
        "/*\r\n"
        "The EEPROM data is generated/updated by SSC/Tools/Sync-EepromWithEcatDef.c.\r\n"
        "Source configuration: SSC/Src/ecat_def.h\r\n"
        "*/\r\n"
        "unsigned char aEepromData[] = {\r\n");
    for (off = 0; off < eeprom->len; off += 16) {
        size_t end = off + 16;
        size_t i;
        if (end > eeprom->len) end = eeprom->len;
        for (i = off; i < end; ++i) {
            len += snprintf(out + len, cap - len, "0x%02X", eeprom->data[i]);
            if (i + 1 < eeprom->len) len += snprintf(out + len, cap - len, ",");
        }
        len += snprintf(out + len, cap - len, "\r\n");
    }
    len += snprintf(out + len, cap - len, "};\r\n");
    *len_out = len;
    return out;
}

static void replace_range(char **text, size_t *len, size_t start, size_t old_len, const char *new_text, size_t new_len) {
    char *out = (char *)malloc(*len - old_len + new_len + 1);
    if (!out) die("out of memory");
    memcpy(out, *text, start);
    memcpy(out + start, new_text, new_len);
    memcpy(out + start + new_len, *text + start + old_len, *len - start - old_len);
    *len = *len - old_len + new_len;
    out[*len] = '\0';
    free(*text);
    *text = out;
}

static char *strnstr_local(const char *hay, size_t hay_len, const char *needle) {
    size_t nlen = strlen(needle);
    size_t i;
    if (nlen == 0) return (char *)hay;
    if (hay_len < nlen) return NULL;
    for (i = 0; i + nlen <= hay_len; ++i) {
        if (!memcmp(hay + i, needle, nlen)) return (char *)(hay + i);
    }
    return NULL;
}

static void hex_attr(uint32_t v, char out[12]) {
    snprintf(out, 12, "#x%08X", v);
}

static void le_hex(uint32_t v, int bytes, char *out) {
    int i;
    for (i = 0; i < bytes; ++i) sprintf(out + i * 2, "%02X", (unsigned)((v >> (i * 8)) & 0xFF));
}

static void byte_hex(const uint8_t *data, size_t len, char *out) {
    size_t i;
    for (i = 0; i < len; ++i) sprintf(out + i * 2, "%02X", data[i]);
}

static int replace_first_between(char **text, size_t *len, const char *scope_start, const char *open, const char *close, const char *value) {
    char *scope = strstr(*text, scope_start);
    char *a;
    char *b;
    if (!scope) return 0;
    a = strstr(scope, open);
    if (!a) return 0;
    a += strlen(open);
    b = strstr(a, close);
    if (!b) return 0;
    if ((size_t)(b - a) == strlen(value) && !memcmp(a, value, strlen(value))) return 0;
    replace_range(text, len, (size_t)(a - *text), (size_t)(b - a), value, strlen(value));
    return 1;
}

static void update_esi_vendor_id(char **text, size_t *len, uint32_t vendor, StrList *changes) {
    char value[12];
    char *vendor_tag = strstr(*text, "<Vendor>");
    char *a;
    char *b;
    hex_attr(vendor, value);
    if (!vendor_tag) return;
    a = strstr(vendor_tag, "<Id>");
    if (!a) return;
    a += 4;
    b = strstr(a, "</Id>");
    if (!b) return;
    if ((size_t)(b - a) != strlen(value) || memcmp(a, value, strlen(value))) {
        char old[128];
        size_t old_len = (size_t)(b - a);
        if (old_len >= sizeof(old)) old_len = sizeof(old) - 1;
        memcpy(old, a, old_len);
        old[old_len] = '\0';
        replace_range(text, len, (size_t)(a - *text), (size_t)(b - a), value, strlen(value));
        sl_addf(changes, "ESI Vendor Id: %s -> %s", old, value);
    }
}

static void update_esi_type_attr(char **text, size_t *len, const char *attr, const char *value, StrList *changes, const char *name) {
    size_t pos = 0;
    int changed = 0;
    char old[128] = "";
    while (pos < *len) {
        char *type = strstr(*text + pos, "<Type");
        char *end;
        char *a;
        char pattern[64];
        if (!type) break;
        end = strchr(type, '>');
        if (!end) break;
        snprintf(pattern, sizeof(pattern), "%s=\"", attr);
        a = strnstr_local(type, (size_t)(end - type), pattern);
        if (a) {
            char *vstart = a + strlen(pattern);
            char *vend = strchr(vstart, '"');
            if (vend && vend <= end) {
                if ((size_t)(vend - vstart) != strlen(value) || memcmp(vstart, value, strlen(value))) {
                    size_t old_len = (size_t)(vend - vstart);
                    if (!changed) {
                        size_t copy_len = old_len < sizeof(old) - 1 ? old_len : sizeof(old) - 1;
                        memcpy(old, vstart, copy_len);
                        old[copy_len] = '\0';
                    }
                    replace_range(text, len, (size_t)(vstart - *text), old_len, value, strlen(value));
                    changed = 1;
                    pos = (size_t)(vstart - *text) + strlen(value);
                    continue;
                }
            }
        }
        pos = (size_t)(end - *text) + 1;
    }
    if (changed) sl_addf(changes, "%s: %s -> %s", name, old, value);
}

static void update_identity_default(char **text, size_t *len, const char *sub_name, const char *value, StrList *changes) {
    char *obj = strstr(*text, "<Object>");
    while (obj) {
        char *obj_end = strstr(obj, "</Object>");
        char *idx;
        char *name;
        if (!obj_end) return;
        idx = strnstr_local(obj, (size_t)(obj_end - obj), "<Index>#x1018</Index>");
        if (idx) {
            name = obj;
            while ((name = strnstr_local(name, (size_t)(obj_end - name), "<Name>"))) {
                char *nstart = name + 6;
                char *nend = strstr(nstart, "</Name>");
                char *def;
                char *dstart;
                char *dend;
                if (!nend || nend > obj_end) break;
                if ((size_t)(nend - nstart) == strlen(sub_name) && !memcmp(nstart, sub_name, strlen(sub_name))) {
                    def = strnstr_local(nend, (size_t)(obj_end - nend), "<DefaultData>");
                    if (!def) return;
                    dstart = def + strlen("<DefaultData>");
                    dend = strstr(dstart, "</DefaultData>");
                    if (!dend || dend > obj_end) return;
                    if ((size_t)(dend - dstart) != strlen(value) || memcmp(dstart, value, strlen(value))) {
                        char old[128];
                        size_t old_len = (size_t)(dend - dstart);
                        size_t copy_len = old_len < sizeof(old) - 1 ? old_len : sizeof(old) - 1;
                        memcpy(old, dstart, copy_len);
                        old[copy_len] = '\0';
                        replace_range(text, len, (size_t)(dstart - *text), old_len, value, strlen(value));
                        sl_addf(changes, "ESI Identity %s: %s -> %s", sub_name, old, value);
                    }
                    return;
                }
                name = nend + 7;
            }
            return;
        }
        obj = strstr(obj_end + 9, "<Object>");
    }
}

static void replace_all_element_text(char **text, size_t *len, const char *element, const char *value, StrList *changes, const char *name) {
    char open[64];
    char close[64];
    size_t pos = 0;
    int changed = 0;
    char old[128] = "";
    snprintf(open, sizeof(open), "<%s>", element);
    snprintf(close, sizeof(close), "</%s>", element);
    while (pos < *len) {
        char *a = strstr(*text + pos, open);
        char *b;
        if (!a) break;
        a += strlen(open);
        b = strstr(a, close);
        if (!b) break;
        if ((size_t)(b - a) != strlen(value) || memcmp(a, value, strlen(value))) {
            size_t old_len = (size_t)(b - a);
            if (!changed) {
                size_t copy_len = old_len < sizeof(old) - 1 ? old_len : sizeof(old) - 1;
                memcpy(old, a, copy_len);
                old[copy_len] = '\0';
            }
            replace_range(text, len, (size_t)(a - *text), old_len, value, strlen(value));
            changed = 1;
            pos = (size_t)(a - *text) + strlen(value);
        } else {
            pos = (size_t)(b - *text) + strlen(close);
        }
    }
    if (changed) sl_addf(changes, "%s: %s -> %s", name, old, value);
}

static const char *detect_newline(const char *text) {
    return strstr(text, "\r\n") ? "\r\n" : "\n";
}

static void update_mailbox(char **text, size_t *len, const Defines *defs, StrList *changes) {
    char *mb = *text;
    uint32_t mailbox, coe, foe, eoe, soe, ca;
    get_define(defs, "MAILBOX_SUPPORTED", 1, &mailbox);
    get_define(defs, "COE_SUPPORTED", 0, &coe);
    get_define(defs, "FOE_SUPPORTED", 0, &foe);
    get_define(defs, "EOE_SUPPORTED", 0, &eoe);
    get_define(defs, "SOE_SUPPORTED", 0, &soe);
    get_define(defs, "COMPLETE_ACCESS_SUPPORTED", 0, &ca);
    while ((mb = strstr(mb, "<Mailbox"))) {
        char *tag_end = strchr(mb, '>');
        char *close;
        char *line_start;
        char *p;
        char indent[128];
        size_t indent_len;
        char block[1024];
        size_t blen = 0;
        const char *nl = detect_newline(*text);
        if (!tag_end) return;
        if (!strnstr_local(mb, (size_t)(tag_end - mb), "DataLinkLayer=\"true\"")) {
            mb = tag_end + 1;
            continue;
        }
        close = strstr(tag_end, "</Mailbox>");
        if (!close) return;
        close += strlen("</Mailbox>");
        line_start = mb;
        while (line_start > *text && line_start[-1] != '\n' && line_start[-1] != '\r') --line_start;
        indent_len = 0;
        for (p = line_start; p < mb && (*p == ' ' || *p == '\t') && indent_len < sizeof(indent) - 1; ++p) {
            indent[indent_len++] = *p;
        }
        indent[indent_len] = '\0';
        blen += snprintf(block + blen, sizeof(block) - blen, "%s<Mailbox DataLinkLayer=\"true\">%s", indent, nl);
        if (mailbox) {
            if (coe) blen += snprintf(block + blen, sizeof(block) - blen, "%s\t<CoE SdoInfo=\"true\" PdoAssign=\"true\" PdoConfig=\"true\" CompleteAccess=\"%s\" SegmentedSdo=\"true\" />%s", indent, ca ? "true" : "false", nl);
            if (foe) blen += snprintf(block + blen, sizeof(block) - blen, "%s\t<FoE />%s", indent, nl);
            if (eoe) blen += snprintf(block + blen, sizeof(block) - blen, "%s\t<EoE />%s", indent, nl);
            if (soe) blen += snprintf(block + blen, sizeof(block) - blen, "%s\t<SoE />%s", indent, nl);
        }
        blen += snprintf(block + blen, sizeof(block) - blen, "%s</Mailbox>", indent);
        if ((size_t)(close - line_start) != blen || memcmp(line_start, block, blen)) {
            replace_range(text, len, (size_t)(line_start - *text), (size_t)(close - line_start), block, blen);
            sl_addf(changes, "ESI Mailbox protocols updated from ecat_def.h");
        }
        return;
    }
}

static int get_bootstrap_from_esi(const char *path, uint8_t out[8]) {
    size_t len;
    char *text;
    char *a;
    char *b;
    int i;
    if (!path || !path[0] || !file_exists(path)) return 0;
    text = read_text(path, &len);
    a = strstr(text, "<BootStrap>");
    if (!a) {
        free(text);
        return 0;
    }
    a += strlen("<BootStrap>");
    while (isspace((unsigned char)*a)) ++a;
    b = strstr(a, "</BootStrap>");
    if (!b || b - a < 16) {
        free(text);
        return 0;
    }
    for (i = 0; i < 8; ++i) {
        int hi = hex_value(a[i * 2]);
        int lo = hex_value(a[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            free(text);
            return 0;
        }
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    free(text);
    return 1;
}

static int attr_bool(const char *start, size_t len, const char *name, int *out) {
    size_t name_len = strlen(name);
    size_t i;
    for (i = 0; i + name_len < len; ++i) {
        const char *p = start + i;
        const char *q;
        const char *value;
        size_t value_len;
        if (_strnicmp(p, name, name_len) != 0) continue;
        q = p + name_len;
        while (q < start + len && isspace((unsigned char)*q)) ++q;
        if (q >= start + len || *q != '=') continue;
        ++q;
        while (q < start + len && isspace((unsigned char)*q)) ++q;
        if (q >= start + len || *q != '"') continue;
        ++q;
        value = q;
        while (q < start + len && *q != '"') ++q;
        if (q >= start + len) return 0;
        value_len = (size_t)(q - value);
        if ((value_len == 4 && _strnicmp(value, "true", 4) == 0) ||
            (value_len == 1 && value[0] == '1')) {
            *out = 1;
            return 1;
        }
        if ((value_len == 5 && _strnicmp(value, "false", 5) == 0) ||
            (value_len == 1 && value[0] == '0')) {
            *out = 0;
            return 1;
        }
    }
    return 0;
}

static CoeDetails get_coe_details_from_esi(const char *path) {
    CoeDetails details = {0};
    size_t len;
    char *text;
    char *p;
    if (!path || !path[0] || !file_exists(path)) return details;

    text = read_text(path, &len);
    p = text;
    while ((p = strstr(p, "<CoE")) != NULL) {
        char *tag_end = strchr(p, '>');
        int value;
        int found = 0;
        if (!tag_end) break;
        if (attr_bool(p, (size_t)(tag_end - p), "SdoInfo", &value)) {
            details.has_sdo_info = 1;
            details.sdo_info = value;
            found = 1;
        }
        if (attr_bool(p, (size_t)(tag_end - p), "PdoAssign", &value)) {
            details.has_pdo_assign = 1;
            details.pdo_assign = value;
            found = 1;
        }
        if (attr_bool(p, (size_t)(tag_end - p), "PdoConfig", &value)) {
            details.has_pdo_config = 1;
            details.pdo_config = value;
            found = 1;
        }
        if (found) {
            free(text);
            return details;
        }
        p = tag_end + 1;
    }
    free(text);
    return details;
}

static char *update_esi(const char *path, const Defines *defs, const Bytes *eeprom, const uint8_t boot[8], StrList *changes, size_t *len_out) {
    char *text;
    size_t len;
    uint32_t v;
    char value[64];
    if (!path || !path[0] || !file_exists(path)) {
        *len_out = 0;
        return NULL;
    }
    text = read_text(path, &len);
    if (get_define(defs, "VENDOR_ID", 0, &v)) {
        update_esi_vendor_id(&text, &len, v, changes);
        le_hex(v, 4, value);
        update_identity_default(&text, &len, "Vendor ID", value, changes);
    }
    if (get_define(defs, "PRODUCT_CODE", 0, &v)) {
        hex_attr(v, value);
        update_esi_type_attr(&text, &len, "ProductCode", value, changes, "ESI Type ProductCode");
        le_hex(v, 4, value);
        update_identity_default(&text, &len, "Product Code", value, changes);
    }
    if (get_define(defs, "REVISION_NUMBER", 0, &v)) {
        hex_attr(v, value);
        update_esi_type_attr(&text, &len, "RevisionNo", value, changes, "ESI Type RevisionNo");
        le_hex(v, 4, value);
        update_identity_default(&text, &len, "Revision Number", value, changes);
    }
    if (get_define(defs, "SERIAL_NUMBER", 0, &v)) {
        le_hex(v, 4, value);
        update_identity_default(&text, &len, "Serial number", value, changes);
    }
    update_mailbox(&text, &len, defs, changes);
    if (get_define(defs, "ESC_EEPROM_SIZE", 0, &v)) {
        snprintf(value, sizeof(value), "%u", (unsigned)v);
        replace_all_element_text(&text, &len, "ByteSize", value, changes, "ESI EEPROM ByteSize");
    }
    if (get_define(defs, "PREOPTIMEOUT", 0, &v)) {
        snprintf(value, sizeof(value), "%u", (unsigned)v);
        replace_all_element_text(&text, &len, "PreopTimeout", value, changes, "ESI PreopTimeout");
    }
    if (get_define(defs, "SAFEOP2OPTIMEOUT", 0, &v)) {
        snprintf(value, sizeof(value), "%u", (unsigned)v);
        replace_all_element_text(&text, &len, "SafeopOpTimeout", value, changes, "ESI SafeopOpTimeout");
    }
    if (eeprom->len >= 10) {
        char cfg[21];
        byte_hex(eeprom->data, 10, cfg);
        replace_all_element_text(&text, &len, "ConfigData", cfg, changes, "ESI EEPROM ConfigData");
    }
    {
        char bs[17];
        byte_hex(boot, 8, bs);
        replace_all_element_text(&text, &len, "BootStrap", bs, changes, "ESI EEPROM BootStrap");
    }
    *len_out = len;
    return text;
}

static void usage(const char *exe) {
    printf("Usage: %s [-EcatDefPath path] [-EepromPath path] [-EsiPath path] [-WhatIf]\n", exe);
}

int main(int argc, char **argv) {
    char *ecat_def_path = NULL;
    char *eeprom_path = NULL;
    char *esi_path = NULL;
    int what_if = 0;
    Defines defs = {0};
    Bytes eeprom;
    StrList eeprom_changes = {0};
    StrList esi_changes = {0};
    Category general;
    uint32_t mailbox, coe, foe, eoe, soe, ca, bootstrap;
    CoeDetails coe_details;
    uint8_t boot[8] = {0};
    char *esi_text = NULL;
    size_t esi_len = 0;
    int i;

    for (i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            usage(argv[0]);
            return 0;
        } else if ((!strcmp(argv[i], "-EcatDefPath") || !strcmp(argv[i], "--ecat-def")) && i + 1 < argc) {
            ecat_def_path = absolute_path(argv[++i]);
        } else if ((!strcmp(argv[i], "-EepromPath") || !strcmp(argv[i], "--eeprom")) && i + 1 < argc) {
            eeprom_path = absolute_path(argv[++i]);
        } else if ((!strcmp(argv[i], "-EsiPath") || !strcmp(argv[i], "--esi")) && i + 1 < argc) {
            esi_path = absolute_path(argv[++i]);
        } else if (!strcmp(argv[i], "-WhatIf") || !strcmp(argv[i], "--what-if")) {
            what_if = 1;
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    if (!ecat_def_path) ecat_def_path = default_repo_path("SSC\\Src\\ecat_def.h");
    if (!eeprom_path) eeprom_path = default_repo_path("SSC\\Src\\eeprom.h");
    if (!esi_path) {
        char *candidate = default_repo_path("SSC\\UNIONT_ECT_Cia402.xml");
        if (file_exists(candidate)) esi_path = candidate;
        else free(candidate);
    }

    read_defines(ecat_def_path, &defs);
    eeprom = read_eeprom_bytes(eeprom_path);

    {
        const char *names[] = {"VENDOR_ID", "PRODUCT_CODE", "REVISION_NUMBER", "SERIAL_NUMBER"};
        const size_t offsets[] = {0x10, 0x14, 0x18, 0x1C};
        for (i = 0; i < 4; ++i) {
            uint32_t value;
            if (get_define(&defs, names[i], 0, &value) && offsets[i] + 4 <= eeprom.len) {
                uint32_t old = read_u32le(eeprom.data, offsets[i]);
                if (old != value) {
                    write_u32le(eeprom.data, offsets[i], value);
                    sl_addf(&eeprom_changes, "%s: 0x%08X -> 0x%08X", names[i], old, value);
                }
            }
        }
    }

    general = find_category(&eeprom, 0x001E);
    if (!general.found) die("EEPROM General category 0x001E was not found.");
    if (general.bytes < 12) die("EEPROM General category is too short.");

    get_define(&defs, "COE_SUPPORTED", 0, &coe);
    get_define(&defs, "FOE_SUPPORTED", 0, &foe);
    get_define(&defs, "EOE_SUPPORTED", 0, &eoe);
    get_define(&defs, "SOE_SUPPORTED", 0, &soe);
    get_define(&defs, "COMPLETE_ACCESS_SUPPORTED", 0, &ca);
    get_define(&defs, "MAILBOX_SUPPORTED", 1, &mailbox);
    coe_details = get_coe_details_from_esi(esi_path);

    {
        size_t off = general.payload + 5;
        uint8_t old = eeprom.data[off];
        uint8_t next = coe ? (uint8_t)(old | 0x01) : 0;
        if (coe) {
            if (coe_details.has_sdo_info) {
                if (coe_details.sdo_info) next = (uint8_t)(next | 0x02);
                else next = (uint8_t)(next & 0xFD);
            }
            if (coe_details.has_pdo_assign) {
                if (coe_details.pdo_assign) next = (uint8_t)(next | 0x04);
                else next = (uint8_t)(next & 0xFB);
            }
            if (coe_details.has_pdo_config) {
                if (coe_details.pdo_config) next = (uint8_t)(next | 0x08);
                else next = (uint8_t)(next & 0xF7);
            }
            if (ca) next = (uint8_t)(next | 0x20);
            else next = (uint8_t)(next & 0xDF);
        }
        if (old != next) {
            eeprom.data[off] = next;
            sl_addf(&eeprom_changes, "General.CoE details: 0x%02X -> 0x%02X", old, next);
        }
    }

    {
        const char *names[] = {"General.FoE details", "General.EoE details", "General.SoE details"};
        uint32_t vals[] = {foe, eoe, soe};
        size_t offs[] = {general.payload + 6, general.payload + 7, general.payload + 8};
        for (i = 0; i < 3; ++i) {
            uint8_t old = eeprom.data[offs[i]];
            uint8_t next = vals[i] ? 1 : 0;
            if (old != next) {
                eeprom.data[offs[i]] = next;
                sl_addf(&eeprom_changes, "%s: 0x%02X -> 0x%02X", names[i], old, next);
            }
        }
    }

    if (eeprom.len >= 0x3A) {
        uint16_t old = read_u16le(eeprom.data, 0x38);
        uint16_t next = 0;
        if (mailbox) {
            if (eoe) next = (uint16_t)(next | 0x0002);
            if (coe) next = (uint16_t)(next | 0x0004);
            if (foe) next = (uint16_t)(next | 0x0008);
            if (soe) next = (uint16_t)(next | 0x0010);
        }
        if (old != next) {
            write_u16le(eeprom.data, 0x38, next);
            sl_addf(&eeprom_changes, "Mailbox protocols: 0x%04X -> 0x%04X", old, next);
        }
    }

    get_define(&defs, "BOOTSTRAPMODE_SUPPORTED", 0, &bootstrap);
    if (bootstrap && foe) {
        if (!get_bootstrap_from_esi(esi_path, boot)) {
            if (eeprom.len >= 0x38) memcpy(boot, eeprom.data + 0x30, 8);
        }
    }
    if (eeprom.len >= 0x30) {
        if (memcmp(eeprom.data + 0x28, boot, 8)) {
            char old_hex[17], new_hex[17];
            byte_hex(eeprom.data + 0x28, 8, old_hex);
            byte_hex(boot, 8, new_hex);
            memcpy(eeprom.data + 0x28, boot, 8);
            sl_addf(&eeprom_changes, "Bootstrap mailbox: %s -> %s", old_hex, new_hex);
        }
    }

    esi_text = update_esi(esi_path, &defs, &eeprom, boot, &esi_changes, &esi_len);

    if (eeprom_changes.count == 0 && esi_changes.count == 0) {
        printf("ESI and eeprom.h are already aligned with ecat_def.h for supported fields.\n");
        goto done;
    }

    if (eeprom_changes.count) {
        printf("EEPROM updates:\n");
        for (i = 0; i < (int)eeprom_changes.count; ++i) printf("  - %s\n", eeprom_changes.items[i]);
    }
    if (esi_changes.count) {
        printf("ESI updates:\n");
        for (i = 0; i < (int)esi_changes.count; ++i) printf("  - %s\n", esi_changes.items[i]);
    }
    if (what_if) {
        printf("WhatIf set; no files were written.\n");
        goto done;
    }
    if (eeprom_changes.count) {
        size_t out_len;
        char *out = format_eeprom_header(&eeprom, &out_len);
        write_text(eeprom_path, out, out_len);
        printf("Updated %s\n", eeprom_path);
        free(out);
    }
    if (esi_changes.count && esi_text) {
        write_text(esi_path, esi_text, esi_len);
        printf("Updated %s\n", esi_path);
    }

done:
    free(ecat_def_path);
    free(eeprom_path);
    free(esi_path);
    free(eeprom.data);
    free(esi_text);
    sl_free(&eeprom_changes);
    sl_free(&esi_changes);
    return 0;
}
