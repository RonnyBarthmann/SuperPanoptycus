/* printf-Engine, FILE-Schicht (RAM-Overlay -> beschreibbares Volume -> eingebettete Dateien). */
#include "efi_platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ======================= printf ======================= */
typedef struct { char *b; size_t cap, n; } Out;
static void oc(Out *o, char c) { if (o->n + 1 < o->cap) o->b[o->n] = c; o->n++; }
static void os(Out *o, const char *s, size_t n) { while (n--) oc(o, *s++); }
static void pad(Out *o, char c, int n) { while (n-- > 0) oc(o, c); }

static long double p10l(int e)
{
    long double r = 1.0L, b = 10.0L; int n = e < 0 ? -e : e;
    while (n) { if (n & 1) r *= b; b *= b; n >>= 1; }
    return e < 0 ? 1.0L / r : r;
}
static int floor_log10(long double v)
{
    int e = (int)floor(log10((double)v));
    if (v >= p10l(e + 1)) e++; else if (v < p10l(e)) e--;
    return e;
}
static int u64str(char *out, unsigned long long u)   /* Ziffern, vorwaerts; Rueckgabe Laenge */
{
    char t[24]; int n = 0; do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u);
    for (int i = 0; i < n; i++) out[i] = t[n - 1 - i];
    return n;
}
/* ndig (1..18) signifikante Ziffern von v>0 */
static void sci_digits(long double v, int ndig, char *digs, int *exp10)
{
    if (v == 0) { for (int i = 0; i < ndig; i++) digs[i] = '0'; *exp10 = 0; return; }
    int e = floor_log10(v);
    long double x = v * p10l(ndig - 1 - e);
    unsigned long long u = (unsigned long long)(x + 0.5L), lim = (unsigned long long)p10l(ndig);
    if (u >= lim) { e++; u = lim / 10; }
    char t[24]; int n = u64str(t, u);
    for (int i = 0; i < ndig; i++) digs[i] = i < n ? t[i] : '0';
    *exp10 = e;
}
static int fmt_f(char *out, long double v, int prec, int alt)
{
    int n = 0; char t[40];
    long double sc = v * p10l(prec);
    if (sc + 0.5L < 1.8e19L) {
        unsigned long long u = (unsigned long long)(sc + 0.5L);
        int l = u64str(t, u), z = 0;
        if (l < prec + 1) z = prec + 1 - l;
        char all[64]; int k = 0; for (int i = 0; i < z; i++) all[k++] = '0'; for (int i = 0; i < l; i++) all[k++] = t[i];
        int ip = k - prec;
        for (int i = 0; i < ip; i++) out[n++] = all[i];
        if (prec > 0 || alt) out[n++] = '.';
        for (int i = ip; i < k; i++) out[n++] = all[i];
    } else {                                   /* sehr grosse Zahl: 18 gueltige Stellen + Nullen */
        char d[20]; int e; sci_digits(v, 18, d, &e);
        for (int i = 0; i <= e; i++) out[n++] = i < 18 ? d[i] : '0';
        if (prec > 0 || alt) out[n++] = '.';
        for (int i = 0; i < prec; i++) out[n++] = '0';
    }
    return n;
}
static int fmt_e(char *out, long double v, int prec, int alt, char ec)
{
    if (prec > 17) prec = 17;
    char d[20]; int e; sci_digits(v, prec + 1, d, &e);
    int n = 0; out[n++] = d[0];
    if (prec > 0 || alt) out[n++] = '.';
    for (int i = 1; i <= prec; i++) out[n++] = d[i];
    out[n++] = ec; out[n++] = e < 0 ? '-' : '+'; if (e < 0) e = -e;
    if (e >= 100) out[n++] = (char)('0' + e / 100);
    out[n++] = (char)('0' + e / 10 % 10); out[n++] = (char)('0' + e % 10);
    return n;
}
static int fmt_g(char *out, long double v, int prec, int alt, char ec)
{
    int P = prec < 0 ? 6 : prec == 0 ? 1 : prec; if (P > 17) P = 17;
    char d[20]; int X; sci_digits(v, P, d, &X);
    int n = 0;
    if (X < -4 || X >= P) {
        out[n++] = d[0]; int last = P - 1;
        if (!alt) while (last > 0 && d[last] == '0') last--;
        if (last > 0 || alt) out[n++] = '.';
        for (int i = 1; i <= last; i++) out[n++] = d[i];
        out[n++] = ec; out[n++] = X < 0 ? '-' : '+'; int e = X < 0 ? -X : X;
        if (e >= 100) out[n++] = (char)('0' + e / 100);
        out[n++] = (char)('0' + e / 10 % 10); out[n++] = (char)('0' + e % 10);
    } else {
        int last = P - 1; if (!alt) while (last > X && last > 0 && d[last] == '0') last--;
        if (X >= 0) {
            for (int i = 0; i <= X; i++) out[n++] = d[i];
            if (last > X || alt) out[n++] = '.';
            for (int i = X + 1; i <= last; i++) out[n++] = d[i];
        } else {
            out[n++] = '0'; out[n++] = '.';
            for (int i = 0; i < -X - 1; i++) out[n++] = '0';
            for (int i = 0; i <= last; i++) out[n++] = d[i];
        }
    }
    return n;
}

static void do_format(Out *o, const char *f, va_list ap)
{
    for (; *f; f++) {
        if (*f != '%') { oc(o, *f); continue; }
        f++;
        int minus = 0, plus = 0, space = 0, zero = 0, alt = 0;
        for (;; f++) { if (*f == '-') minus = 1; else if (*f == '+') plus = 1; else if (*f == ' ') space = 1; else if (*f == '0') zero = 1; else if (*f == '#') alt = 1; else break; }
        int width = 0, prec = -1;
        if (*f == '*') { width = va_arg(ap, int); if (width < 0) { minus = 1; width = -width; } f++; } else while (*f >= '0' && *f <= '9') width = width * 10 + (*f++ - '0');
        if (*f == '.') { f++; prec = 0; if (*f == '*') { prec = va_arg(ap, int); f++; } else while (*f >= '0' && *f <= '9') prec = prec * 10 + (*f++ - '0'); }
        int lm = 0;   /* 1=hh 2=h 3=l 4=ll/z/j/t 5=L */
        for (;; f++) { if (*f == 'h') lm = lm == 2 ? 1 : 2; else if (*f == 'l') lm = lm == 3 ? 4 : 3; else if (*f == 'z' || *f == 'j' || *f == 't') lm = 4; else if (*f == 'L') lm = 5; else break; }
        char c = *f; if (!c) break;
        char tmp[420]; int n = 0; const char *pre = ""; int prelen = 0;
        switch (c) {
            case '%': oc(o, '%'); continue;
            case 'c': { char ch = (char)va_arg(ap, int); if (!minus) pad(o, ' ', width - 1); oc(o, ch); if (minus) pad(o, ' ', width - 1); continue; }
            case 's': {
                const char *s = va_arg(ap, const char *); if (!s) s = "(null)";
                size_t l = 0; while (s[l] && (prec < 0 || (int)l < prec)) l++;
                if (!minus) pad(o, ' ', width - (int)l); os(o, s, l); if (minus) pad(o, ' ', width - (int)l); continue;
            }
            case 'd': case 'i': {
                long long v = lm == 4 ? va_arg(ap, long long) : lm == 3 ? (long long)va_arg(ap, long) : (long long)va_arg(ap, int);
                if (lm == 1) v = (signed char)v; else if (lm == 2) v = (short)v;
                unsigned long long u = v < 0 ? 0ull - (unsigned long long)v : (unsigned long long)v;
                if (v < 0) { pre = "-"; prelen = 1; } else if (plus) { pre = "+"; prelen = 1; } else if (space) { pre = " "; prelen = 1; }
                n = (prec == 0 && u == 0) ? 0 : u64str(tmp, u);
                goto emit_int;
            }
            case 'u': case 'x': case 'X': case 'o': case 'p': {
                unsigned long long u;
                if (c == 'p') { u = (unsigned long long)(uintptr_t)va_arg(ap, void *); c = 'x'; alt = 1; }
                else u = lm == 4 ? va_arg(ap, unsigned long long) : lm == 3 ? (unsigned long long)va_arg(ap, unsigned long) : (unsigned long long)va_arg(ap, unsigned);
                if (lm == 1) u = (unsigned char)u; else if (lm == 2) u = (unsigned short)u;
                if (c == 'u') n = (prec == 0 && u == 0) ? 0 : u64str(tmp, u);
                else {
                    int base = c == 'o' ? 8 : 16; const char *dg = c == 'X' ? "0123456789ABCDEF" : "0123456789abcdef"; char r[24]; int k = 0;
                    unsigned long long w = u; do { r[k++] = dg[w % base]; w /= base; } while (w);
                    if (prec == 0 && u == 0) k = 0;
                    for (int i = 0; i < k; i++) tmp[i] = r[k - 1 - i]; n = k;
                    if (alt && u != 0 && base == 16) { pre = c == 'X' ? "0X" : "0x"; prelen = 2; }
                    if (alt && base == 8 && (n == 0 || tmp[0] != '0')) { memmove(tmp + 1, tmp, n); tmp[0] = '0'; n++; }
                }
                goto emit_int;
            }
            case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': {
                long double v = lm == 5 ? va_arg(ap, long double) : (long double)va_arg(ap, double);
                int neg = 0; if (v < 0 || (v == 0 && 1.0L / v < 0)) { neg = 1; v = -v; }
                if (neg) { pre = "-"; prelen = 1; } else if (plus) { pre = "+"; prelen = 1; } else if (space) { pre = " "; prelen = 1; }
                if (v != v) { n = 3; memcpy(tmp, "nan", 3); zero = 0; }
                else if (v > 1.0e4000L) { n = 3; memcpy(tmp, "inf", 3); zero = 0; }
                else {
                    int p = prec < 0 ? 6 : prec; if (p > 40) p = 40;
                    if (c == 'f' || c == 'F') n = fmt_f(tmp, v, p, alt);
                    else if (c == 'e' || c == 'E') n = fmt_e(tmp, v, p, alt, c);
                    else n = fmt_g(tmp, v, prec, alt, c == 'G' ? 'E' : 'e');
                }
                int total = prelen + n;
                if (!minus && !zero) pad(o, ' ', width - total);
                os(o, pre, prelen);
                if (!minus && zero) pad(o, '0', width - total);
                os(o, tmp, n);
                if (minus) pad(o, ' ', width - total);
                continue;
            }
            default: oc(o, '%'); oc(o, c); continue;
        }
    emit_int: {
            int zeros = prec > n ? prec - n : 0, total = prelen + zeros + n;
            if (prec >= 0) zero = 0;
            if (!minus && !zero) pad(o, ' ', width - total);
            os(o, pre, prelen);
            if (!minus && zero) pad(o, '0', width - total);
            pad(o, '0', zeros); os(o, tmp, n);
            if (minus) pad(o, ' ', width - total);
        }
    }
}

int vsnprintf(char *b, size_t size, const char *f, va_list ap)
{
    Out o = { b, size, 0 };
    do_format(&o, f, ap);
    if (size) b[o.n < size ? o.n : size - 1] = 0;
    return (int)o.n;
}
int snprintf(char *b, size_t s, const char *f, ...) { va_list ap; va_start(ap, f); int r = vsnprintf(b, s, f, ap); va_end(ap); return r; }
int sprintf(char *b, const char *f, ...) { va_list ap; va_start(ap, f); int r = vsnprintf(b, (size_t)1 << 30, f, ap); va_end(ap); return r; }
int sscanf(const char *s, const char *f, ...) { (void)s; (void)f; return 0; }   /* nur von Test-Hooks benutzt */

/* ======================= Dateien ======================= */
struct EFI_FILE_IMPL {
    int kind;                       /* 0 = Konsole, 1 = Speicher */
    int fd;
    unsigned char *buf; size_t len, cap, pos;
    int write, eof, err, owned;
    char path[128];
};
static FILE efi_std_files[3] = { { 0, 0 }, { 0, 1 }, { 0, 2 } };
FILE *efi_stdio_ptrs[3] = { &efi_std_files[0], &efi_std_files[1], &efi_std_files[2] };

typedef struct { char name[128]; unsigned char *data; size_t len; } RamFile;
static RamFile *ram; static int nRam;

typedef struct { const char *name; const unsigned char *data; size_t size; } EmbFile;
extern const EmbFile efi_embedded[];
extern const int efi_embedded_count;

/* ---- Volumes ---- */
static EFI_FILE_PROTOCOL *roots[8]; static int nRoots; static int bootRoot = -1;
static const EFI_GUID gSfs = EFI_GUID_SFS, gLoaded = EFI_GUID_LOADED_IMG, gFileInfo = EFI_GUID_FILE_INFO;

static void to16(CHAR16 *d, const char *s, size_t max) { size_t i = 0; for (; s[i] && i + 1 < max; i++) d[i] = (CHAR16)(unsigned char)s[i]; d[i] = 0; }

static EFI_FILE_PROTOCOL *open_dir(EFI_FILE_PROTOCOL *root, int create)
{
    EFI_FILE_PROTOCOL *d = NULL; CHAR16 n[] = { '\\', 'p', 'a', 'n', 'o', 'p', 't', 'y', 'c', 'u', 's', 0 };
    if (root->Open(root, &d, n, EFI_FILE_MODE_READ, 0) == EFI_SUCCESS) return d;
    if (!create) return NULL;
    if (root->Open(root, &d, n, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, EFI_FILE_DIRECTORY) == EFI_SUCCESS) return d;
    return NULL;
}

void efi_fs_init(void)
{
    EFI_LOADED_IMAGE_PROTOCOL *li = NULL; EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *sfs = NULL;
    EFI_HANDLE bootDev = NULL;
    if (gBS->HandleProtocol(gImage, &gLoaded, (void **)&li) == EFI_SUCCESS && li) bootDev = li->DeviceHandle;
    UINTN n = 0; EFI_HANDLE *h = NULL;
    /* 1. Boot-Volume, 2. Volumes, die schon einen Ordner \superpanoptycus haben */
    if (bootDev && gBS->HandleProtocol(bootDev, &gSfs, (void **)&sfs) == EFI_SUCCESS) {
        EFI_FILE_PROTOCOL *r; if (sfs->OpenVolume(sfs, &r) == EFI_SUCCESS) { roots[nRoots++] = r; bootRoot = 0; }
    }
    if (gBS->LocateHandleBuffer(ByProtocol, &gSfs, NULL, &n, &h) == EFI_SUCCESS) {
        for (UINTN i = 0; i < n && nRoots < 8; i++) {
            if (h[i] == bootDev) continue;
            if (gBS->HandleProtocol(h[i], &gSfs, (void **)&sfs) != EFI_SUCCESS) continue;
            EFI_FILE_PROTOCOL *r, *d; if (sfs->OpenVolume(sfs, &r) != EFI_SUCCESS) continue;
            if ((d = open_dir(r, 0))) { d->Close(d); roots[nRoots++] = r; } else r->Close(r);
        }
    }
}

static int vol_read(const char *name, unsigned char **data, size_t *len)
{
    CHAR16 p[160]; char full[150]; snprintf(full, sizeof full, "\\superpanoptycus\\%s", name); to16(p, full, 160);
    for (int i = 0; i < nRoots; i++) {
        EFI_FILE_PROTOCOL *f = NULL;
        if (roots[i]->Open(roots[i], &f, p, EFI_FILE_MODE_READ, 0) != EFI_SUCCESS) continue;
        uint64_t sz = 0; f->SetPosition(f, ~0ull); f->GetPosition(f, &sz); f->SetPosition(f, 0);
        unsigned char *b = malloc(sz ? (size_t)sz : 1); UINTN rd = (UINTN)sz;
        if (b && (sz == 0 || f->Read(f, &rd, b) == EFI_SUCCESS)) { f->Close(f); *data = b; *len = rd; return 1; }
        free(b); f->Close(f);
    }
    return 0;
}

static int vol_write(const char *name, const unsigned char *data, size_t len)
{
    CHAR16 p[160]; char full[150]; snprintf(full, sizeof full, "\\superpanoptycus\\%s", name); to16(p, full, 160);
    for (int i = 0; i < nRoots; i++) {
        EFI_FILE_PROTOCOL *dir = open_dir(roots[i], 1);
        if (!dir) continue;
        dir->Close(dir);
        EFI_FILE_PROTOCOL *f = NULL;
        if (roots[i]->Open(roots[i], &f, p, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0) == EFI_SUCCESS) f->Delete(f);   /* alte Datei weg (Delete schliesst) */
        f = NULL;
        if (roots[i]->Open(roots[i], &f, p, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0) != EFI_SUCCESS) continue;
        UINTN w = len; EFI_STATUS s = len ? f->Write(f, &w, (void *)data) : EFI_SUCCESS;
        f->Flush(f); f->Close(f);
        if (s == EFI_SUCCESS && w == len) return 1;
    }
    return 0;
}

static const char *vol_name(const char *path)       /* "data/x.dat" -> "x.dat" */
{
    if (!strncmp(path, "./", 2)) path += 2;
    if (!strncmp(path, "data/", 5)) return path + 5;
    return NULL;
}

/* ---- Gemeinsamer Dateispeicher: der Launcher legt einen Block im Firmware-Speicher an (ueberlebt das Ende der Kindprogramme)
 *      und meldet ihn als Konfigurationstabelle an; Spiel/Editor/Map-Vorschau legen ihre geschriebenen Dateien dort ab.
 *      Ohne Launcher (kein Block) bleibt es beim lokalen RAM-Overlay. ---- */
#define STORE_MAGIC 0x31545350u          /* "PST1" */
#define STORE_BYTES (8u << 20)
#define STORE_FILES 48
typedef struct { char name[96]; uint64_t off, len, cap; } StoreFile;
typedef struct { uint32_t magic, count; uint64_t used; StoreFile f[STORE_FILES]; } Store;
static Store *store;

static Store *store_find(void)
{
    static const EFI_GUID g = EFI_GUID_SUPERPANOPTYCUS_STORE;
    for (UINTN i = 0; i < gST->NumberOfTableEntries; i++) {
        EFI_CONFIGURATION_TABLE *t = &gST->ConfigurationTable[i];
        if (!memcmp(&t->VendorGuid, &g, sizeof g)) { Store *s = (Store *)t->VendorTable; return s && s->magic == STORE_MAGIC ? s : NULL; }
    }
    return NULL;
}

void efi_store_create(void)                    /* Launcher: Block anlegen und anmelden */
{
    static const EFI_GUID g = EFI_GUID_SUPERPANOPTYCUS_STORE;
    if (store || store_find()) { store = store ? store : store_find(); return; }
    void *p = NULL;
    if (gBS->AllocatePool(4 /* EfiBootServicesData */, STORE_BYTES, &p) != EFI_SUCCESS || !p) return;
    memset(p, 0, sizeof(Store));
    Store *s = (Store *)p; s->magic = STORE_MAGIC; s->used = (sizeof(Store) + 63) & ~63ull;
    EFI_STATUS (EFIAPI *install)(const EFI_GUID *, void *) = (void *)gBS->InstallConfigurationTable;
    if (install(&g, s) != EFI_SUCCESS) { gBS->FreePool(p); return; }
    store = s;
}

void efi_store_destroy(void)                   /* Launcher beim Beenden: Tabelle abmelden, Speicher freigeben */
{
    static const EFI_GUID g = EFI_GUID_SUPERPANOPTYCUS_STORE;
    if (!store) return;
    EFI_STATUS (EFIAPI *install)(const EFI_GUID *, void *) = (void *)gBS->InstallConfigurationTable;
    install(&g, NULL);
    gBS->FreePool(store); store = NULL;
}

static StoreFile *store_lookup(const char *path) { static int tried; if (!store && !tried) { tried = 1; store = store_find(); } if (!store) return NULL; for (uint32_t i = 0; i < store->count; i++) if (!strcmp(store->f[i].name, path)) return &store->f[i]; return NULL; }

static int store_put(const char *path, const unsigned char *data, size_t len)
{
    store_lookup("");                          /* erster Zugriff: Block des Launchers suchen */
    if (!store || strlen(path) >= sizeof store->f[0].name) return 0;
    StoreFile *f = store_lookup(path);
    int isNew = f == NULL;
    if (!f || len > f->cap) {                  /* neu oder zu klein: neuen Platz mit etwas Reserve belegen (alter bleibt ungenutzt) */
        uint64_t cap = ((uint64_t)len * 5 / 4 + 4096 + 63) & ~63ull;
        if (store->used + cap > STORE_BYTES) return 0;
        if (isNew) { if (store->count >= STORE_FILES) return 0; f = &store->f[store->count++]; memset(f, 0, sizeof *f); strcpy(f->name, path); }
        f->off = store->used; f->cap = cap; store->used += cap;
    }
    memcpy((unsigned char *)store + f->off, data, len);
    f->len = len;
    return 1;
}

static RamFile *ram_find(const char *path) { for (int i = 0; i < nRam; i++) if (!strcmp(ram[i].name, path)) return &ram[i]; return NULL; }

/* liefert die zuletzt geschriebene Fassung (gemeinsamer Speicher vor lokalem Overlay) */
static int ram_lookup(const char *path, const unsigned char **data, size_t *len)
{
    StoreFile *s = store_lookup(path);
    if (s) { *data = (const unsigned char *)store + s->off; *len = (size_t)s->len; return 1; }
    RamFile *r = ram_find(path);
    if (r) { *data = r->data; *len = r->len; return 1; }
    return 0;
}

static void ram_put(const char *path, unsigned char *data, size_t len)
{
    if (store_put(path, data, len)) { free(data); return; }
    RamFile *r = ram_find(path);
    if (!r) { ram = realloc(ram, sizeof(RamFile) * (nRam + 1)); r = &ram[nRam++]; memset(r, 0, sizeof *r); strncpy(r->name, path, sizeof r->name - 1); }
    free(r->data); r->data = data; r->len = len;
}

FILE *fopen(const char *path, const char *mode)
{
    FILE *f = calloc(1, sizeof *f);
    if (!f) return NULL;
    f->kind = 1; strncpy(f->path, path, sizeof f->path - 1);
    int wr = mode[0] == 'w' || mode[0] == 'a' || strchr(mode, '+');
    const unsigned char *rd = NULL; size_t rl = 0;
    int r = ram_lookup(path, &rd, &rl);
    unsigned char *vd = NULL; size_t vl = 0;
    if (mode[0] == 'r' || mode[0] == 'a') {
        if (r) { f->buf = malloc(rl ? rl : 1); if (f->buf) memcpy(f->buf, rd, rl); f->len = rl; f->owned = 1; }
        else {
            const char *vn = vol_name(path);
            if (vn && vol_read(vn, &vd, &vl)) { f->buf = vd; f->len = vl; f->owned = 1; }
            else {
                const unsigned char *e = NULL; size_t el = 0;
                for (int i = 0; i < efi_embedded_count; i++) if (!strcmp(efi_embedded[i].name, path)) { e = efi_embedded[i].data; el = efi_embedded[i].size; break; }
                if (e) { f->buf = (unsigned char *)e; f->len = el; f->owned = 0; }
                else if (mode[0] == 'r') { free(f); return NULL; }
            }
        }
        f->cap = f->len;
        if (mode[0] == 'a') f->pos = f->len;
        if (wr && !f->owned && f->buf) { unsigned char *c = malloc(f->len ? f->len : 1); memcpy(c, f->buf, f->len); f->buf = c; f->owned = 1; }
    } else f->owned = 1;
    f->write = wr && mode[0] != 'r' ? 1 : (strchr(mode, '+') != NULL);
    if (mode[0] == 'w' || mode[0] == 'a') f->write = 1;
    return f;
}

int fclose(FILE *f)
{
    if (!f || f->kind == 0) return 0;
    if (f->write) {
        unsigned char *c = malloc(f->len ? f->len : 1);
        if (c) { memcpy(c, f->buf, f->len);
            const char *vn = vol_name(f->path); if (vn) vol_write(vn, c, f->len);     /* zuerst auf den Datentraeger: ram_put gibt c ggf. frei */
            ram_put(f->path, c, f->len); }
    }
    if (f->owned) free(f->buf);
    free(f);
    return 0;
}

size_t fread(void *p, size_t sz, size_t n, FILE *f)
{
    if (f->kind == 0 || !sz || !n) return 0;
    size_t want = sz * n, have = f->pos < f->len ? f->len - f->pos : 0;
    if (want > have) { want = have - have % sz; f->eof = 1; }
    memcpy(p, f->buf + f->pos, want); f->pos += want;
    return want / sz;
}
size_t fwrite(const void *p, size_t sz, size_t n, FILE *f)
{
    size_t tot = sz * n; if (!tot) return 0;
    if (f->kind == 0) { if (f->fd) efi_con_write((const char *)p, tot); return n; }
    if (!f->write) { f->err = 1; return 0; }
    if (f->pos + tot > f->cap) {
        size_t nc = (f->pos + tot) * 2 + 256; unsigned char *b = realloc(f->owned ? f->buf : NULL, nc);
        if (!b) { f->err = 1; return 0; }
        if (!f->owned && f->buf) memcpy(b, f->buf, f->len);
        f->buf = b; f->cap = nc; f->owned = 1;
    }
    if (f->pos > f->len) memset(f->buf + f->len, 0, f->pos - f->len);
    memcpy(f->buf + f->pos, p, tot); f->pos += tot; if (f->pos > f->len) f->len = f->pos;
    return n;
}
int fgetc(FILE *f) { unsigned char c; return (f->kind && fread(&c, 1, 1, f) == 1) ? c : EOF; }
char *fgets(char *s, int n, FILE *f)
{
    if (f->kind == 0 || n < 2) return NULL;
    int i = 0;
    while (i < n - 1) { int c = fgetc(f); if (c == EOF) break; s[i++] = (char)c; if (c == '\n') break; }
    if (!i) return NULL;
    s[i] = 0; return s;
}
int fseek(FILE *f, long off, int wh)
{
    if (f->kind == 0) return -1;
    long long np = wh == SEEK_SET ? off : wh == SEEK_CUR ? (long long)f->pos + off : (long long)f->len + off;
    if (np < 0) return -1;
    f->pos = (size_t)np; f->eof = 0; return 0;
}
long ftell(FILE *f) { return f->kind ? (long)f->pos : -1; }
int feof(FILE *f) { return f->eof; }
int ferror(FILE *f) { return f->err; }
int fflush(FILE *f) { (void)f; return 0; }
int fputs(const char *s, FILE *f) { return fwrite(s, 1, strlen(s), f) ? 0 : EOF; }
int fputc(int c, FILE *f) { unsigned char ch = (unsigned char)c; return fwrite(&ch, 1, 1, f) ? c : EOF; }
int putchar(int c) { return fputc(c, stdout); }
int puts(const char *s) { fputs(s, stdout); fputc('\n', stdout); return 0; }
static void ram_remove(const char *path)
{
    StoreFile *sf = store_lookup(path);
    if (sf) { *sf = store->f[--store->count]; memset(&store->f[store->count], 0, sizeof store->f[0]); }
    RamFile *r = ram_find(path);
    if (r) { free(r->data); *r = ram[--nRam]; }
}
static void vol_delete(const char *name)
{
    CHAR16 p[160]; char full[150]; snprintf(full, sizeof full, "\\superpanoptycus\\%s", name); to16(p, full, 160);
    for (int i = 0; i < nRoots; i++) {
        EFI_FILE_PROTOCOL *f = NULL;
        if (roots[i]->Open(roots[i], &f, p, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0) == EFI_SUCCESS) f->Delete(f);   /* Delete schliesst */
    }
}
/* Dateien liegen in drei Schichten (RAM/gemeinsamer Speicher, FAT-Datenträger, eingebettet): remove/rename wirken auf RAM und FAT */
int remove(const char *path)
{
    const unsigned char *d; size_t l; const char *vn = vol_name(path);
    int had = ram_lookup(path, &d, &l);
    unsigned char *vd = NULL; size_t vl = 0;
    if (!had && vn && vol_read(vn, &vd, &vl)) { had = 1; free(vd); }
    if (!had) return -1;
    ram_remove(path);
    if (vn) vol_delete(vn);
    return 0;
}
int rename(const char *a, const char *b)
{
    const unsigned char *d = NULL; size_t l = 0; unsigned char *c = NULL;
    const char *an = vol_name(a), *bn = vol_name(b);
    if (ram_lookup(a, &d, &l)) { c = malloc(l ? l : 1); if (c) memcpy(c, d, l); }
    else if (an && vol_read(an, &c, &l)) { }
    if (!c) return -1;
    if (bn) vol_write(bn, c, l);
    ram_put(b, c, l);                                  /* übernimmt c */
    ram_remove(a);
    if (an) vol_delete(an);
    return 0;
}
FILE *fmemopen(void *b, size_t n, const char *m) { (void)b; (void)n; (void)m; return NULL; }

int vfprintf(FILE *f, const char *fmt, va_list ap)
{
    va_list ap2; va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap2); va_end(ap2);
    char *b = malloc((size_t)n + 1);
    if (!b) return -1;
    vsnprintf(b, (size_t)n + 1, fmt, ap);
    fwrite(b, 1, (size_t)n, f);
    free(b); return n;
}
int vprintf(const char *fmt, va_list ap) { return vfprintf(stdout, fmt, ap); }
int fprintf(FILE *f, const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vfprintf(f, fmt, ap); va_end(ap); return r; }
int printf(const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vfprintf(stdout, fmt, ap); va_end(ap); return r; }
