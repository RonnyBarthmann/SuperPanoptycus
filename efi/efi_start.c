/* Einstieg, Stackwechsel, Konsole, Zeit (TSC), Beenden. */
#include "efi_platform.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

EFI_SYSTEM_TABLE *gST;
EFI_BOOT_SERVICES *gBS;
EFI_HANDLE gImage;

void __main(void) { }   /* MinGW-Triple ruft das aus main() auf */
int _fltused = 0;   /* vom Compiler bei Gleitkomma-Code verlangt (COFF) */

/* ---------------- Stackwechsel ---------------- */
__asm__(
    ".text\n"
    ".globl efi_call_on_stack\n"
    "efi_call_on_stack:\n"
    "  push %rbp\n"
    "  mov %rsp, %rbp\n"
    "  mov %rcx, %rax\n"      /* fn */
    "  mov %rdx, %rcx\n"      /* arg -> 1. Argument */
    "  mov %r8, %rsp\n"       /* neuer Stack (16-Byte-ausgerichtet) */
    "  sub $32, %rsp\n"       /* Shadow-Space */
    "  call *%rax\n"
    "  mov %rbp, %rsp\n"
    "  pop %rbp\n"
    "  ret\n"
    ".globl efi_call_on_main_stack\n"
    "efi_call_on_main_stack:\n"
    "  push %rbp\n  push %rbx\n  push %rsi\n  push %rdi\n  push %r12\n  push %r13\n  push %r14\n  push %r15\n"
    "  mov %rsp, efi_saved_rsp(%rip)\n"
    "  mov %rcx, %rax\n"
    "  mov %rdx, %rcx\n"
    "  mov %r8, %rsp\n"
    "  sub $32, %rsp\n"
    "  call *%rax\n"
    "efi_main_stack_back:\n"
    "  mov efi_saved_rsp(%rip), %rsp\n"
    "  pop %r15\n  pop %r14\n  pop %r13\n  pop %r12\n  pop %rdi\n  pop %rsi\n  pop %rbx\n  pop %rbp\n"
    "  ret\n"
    ".globl efi_unwind_main\n"
    "efi_unwind_main:\n"
    "  jmp efi_main_stack_back\n"
);
unsigned long long efi_saved_rsp;

/* ---------------- Konsole + Log ---------------- */
static int conActive = 1;
static char logBuf[16384];
static size_t logLen;

void efi_con_set_active(int on) { conActive = on; }
const char *efi_log_text(void) { logBuf[logLen < sizeof logBuf ? logLen : sizeof logBuf - 1] = 0; return logBuf; }

static void con_out(const char *s, size_t n)
{
    if (!gST || !gST->ConOut) return;
    CHAR16 buf[130]; size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\n') { if (k > 126) { buf[k] = 0; gST->ConOut->OutputString(gST->ConOut, buf); k = 0; } buf[k++] = '\r'; buf[k++] = '\n'; continue; }
        if (c == '\r') continue;
        if (c >= 0x80) {                         /* UTF-8 grob in ASCII umsetzen (Umlaute) */
            if (c == 0xC3 && i + 1 < n) {
                unsigned char d = (unsigned char)s[++i];
                c = d == 0xA4 ? 'a' : d == 0xB6 ? 'o' : d == 0xBC ? 'u' : d == 0x9F ? 's' : d == 0x84 ? 'A' : d == 0x96 ? 'O' : d == 0x9C ? 'U' : '?';
                if (c != '?' && c != 's') { buf[k++] = c; c = 'e'; }
                else if (c == 's') { buf[k++] = 's'; c = 's'; }
            } else if (c >= 0xC0) continue; else continue;
        }
        buf[k++] = c;
        if (k > 126) { buf[k] = 0; gST->ConOut->OutputString(gST->ConOut, buf); k = 0; }
    }
    if (k) { buf[k] = 0; gST->ConOut->OutputString(gST->ConOut, buf); }
}

#ifdef EFI_DEBUG
static void serial_out(const char *s, size_t n)       /* COM1, nur im Debug-Build (make DEBUG=1) */
{
    for (size_t i = 0; i < n; i++) { __asm__ volatile("outb %0, %1" : : "a"((unsigned char)s[i]), "Nd"((unsigned short)0x3F8)); }
}
#endif

void efi_con_write(const char *s, size_t n)
{
#ifdef EFI_DEBUG
    serial_out(s, n);
#endif
    if (conActive) con_out(s, n);
    for (size_t i = 0; i < n && logLen < sizeof logBuf - 1; i++) logBuf[logLen++] = s[i];
    if (logLen >= sizeof logBuf - 1) {            /* alten Teil verwerfen */
        memmove(logBuf, logBuf + sizeof logBuf / 2, sizeof logBuf / 2);
        logLen = sizeof logBuf / 2;
    }
}

static void wait_key(void)
{
    if (!gST || !gST->ConIn) return;
    EFI_INPUT_KEY k;
    gST->ConIn->Reset(gST->ConIn, 0);
    for (;;) { if (gST->ConIn->ReadKeyStroke(gST->ConIn, &k) == EFI_SUCCESS) break; efi_spin_us(10000); }
}

static int gExitCode, gOnMainStack, gFatal;

static void finish(int status)
{
    efi_mp_shutdown();
    efi_gfx_shutdown();
    if (status != 0 || gFatal) {
        efi_con_set_active(1);
        if (gST->ConOut) gST->ConOut->ClearScreen(gST->ConOut);
        const char *l = efi_log_text();
        con_out(l, strlen(l));
        con_out("\nSuperPanoptycus beendet mit Fehler. Taste druecken ...", 49);
        wait_key();
    }
    efi_mem_release();                           /* RAM zurueck an die Firmware (wichtig fuer Ventoy & Co.) */
    gBS->Exit(gImage, status ? EFI_LOAD_ERROR : EFI_SUCCESS, 0, NULL);
    for (;;) { }
}

void efi_fatal(const char *msg)
{
    efi_con_write(msg, strlen(msg)); efi_con_write("\n", 1);
    gExitCode = 1; gFatal = 1;
    if (gOnMainStack) efi_unwind_main();         /* zurueck in efi_main, dort wird aufgeraeumt */
    finish(1);
}

void efi_exit(int status)
{
    gExitCode = status;
    if (gOnMainStack) efi_unwind_main();
    finish(status);
    for (;;) { }
}

void exit(int s) { efi_exit(s); for (;;) { } }
void abort(void) { efi_fatal("abort() aufgerufen"); for (;;) { } }

/* ---------------- Zeit ---------------- */
static uint64_t tscHz, tsc0;
static long long epoch0;

static inline uint64_t rdtsc_(void) { uint32_t lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return ((uint64_t)hi << 32) | lo; }

static long long days_from_civil(long long y, unsigned m, unsigned d)
{
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long long)doe - 719468;
}

void efi_time_init(void)
{
    EFI_TIME t; memset(&t, 0, sizeof t);
    epoch0 = 1700000000LL;
    if (gST->RuntimeServices->GetTime(&t, NULL) == EFI_SUCCESS && t.Year >= 2000)
        epoch0 = days_from_civil(t.Year, t.Month, t.Day) * 86400LL + t.Hour * 3600 + t.Minute * 60 + t.Second;
    uint64_t a = rdtsc_();
    gBS->Stall(60000);                         /* 60 ms messen */
    uint64_t b = rdtsc_();
    tscHz = (b - a) * 1000000ULL / 60000ULL;
    if (tscHz < 100000000ULL) tscHz = 2000000000ULL;
    tsc0 = rdtsc_();
}

double efi_now(void) { return (double)(rdtsc_() - tsc0) / (double)tscHz; }
long long efi_unix_time(void) { return epoch0 + (long long)efi_now(); }

void efi_spin_us(uint64_t us)
{
    uint64_t end = rdtsc_() + us * (tscHz / 1000000ULL);
    while (rdtsc_() < end) __asm__ volatile("pause");
}

/* ---------------- Einstieg ---------------- */
static void game_thread(void *unused)
{
    (void)unused;
    efi_time_init();
    efi_fs_init();
    efi_mp_init();
    efi_input_init();
    static char arg0[] = "superpanoptycus";
    static char arg1[] = "--software";
    static char optBuf[512];
    char *argv[24]; int argc = 0;
    argv[argc++] = arg0;
    argv[argc++] = arg1;
    /* Parameter vom Launcher: UTF-16-Zeichenkette in den LoadOptions des Programms (nur druckbares ASCII wird akzeptiert) */
    {
        static const EFI_GUID gLi = EFI_GUID_LOADED_IMG;
        EFI_LOADED_IMAGE_PROTOCOL *li = NULL;
        if (gBS->HandleProtocol(gImage, &gLi, (void **)&li) == EFI_SUCCESS && li && li->LoadOptions && li->LoadOptionsSize >= 2) {
            const CHAR16 *w = (const CHAR16 *)li->LoadOptions; size_t n = li->LoadOptionsSize / 2, k = 0; int ok = 1;
            for (size_t i = 0; i < n && w[i] && k < sizeof optBuf - 1; i++) { if (w[i] < 32 || w[i] > 126) { ok = 0; break; } optBuf[k++] = (char)w[i]; }
            optBuf[k] = 0;
            if (ok && k) {
                char *p = optBuf;
                while (*p && argc < 22) {
                    while (*p == ' ') *p++ = 0;
                    if (!*p) break;
                    argv[argc++] = p;
                    while (*p && *p != ' ') p++;
                }
            }
        }
    }
    argv[argc] = NULL;
    gExitCode = main(argc, argv);
}

/* ---------------- Launcher: Kindprogramm starten ---------------- */
void efi_launcher_suspend(void) { efi_con_set_active(0); }     /* der Launcher darf waehrenddessen nichts ausgeben */
void efi_launcher_resume(void) { }

typedef struct { uint8_t type, sub, len[2]; } DP_NODE;

int efi_run_child(const char *args)
{
    static const EFI_GUID gLi = EFI_GUID_LOADED_IMG, gDp = EFI_GUID_DEVICE_PATH;
    static const CHAR16 path[] = L"\\EFI\\superpanoptycus\\GAME.EFI";
    EFI_LOADED_IMAGE_PROTOCOL *li = NULL; DP_NODE *dev = NULL;
    if (gBS->HandleProtocol(gImage, &gLi, (void **)&li) != EFI_SUCCESS || !li || !li->DeviceHandle) return -1;
    if (gBS->HandleProtocol(li->DeviceHandle, &gDp, (void **)&dev) != EFI_SUCCESS || !dev) return -1;
    size_t devLen = 0;                                          /* Geraetepfad bis vor den End-Knoten */
    for (DP_NODE *n = dev; !(n->type == 0x7F && n->sub == 0xFF); n = (DP_NODE *)((char *)n + (n->len[0] | (n->len[1] << 8)))) {
        size_t l = n->len[0] | (n->len[1] << 8); if (l < 4) return -1; devLen += l;
    }
    size_t fileLen = 4 + sizeof path;
    uint8_t *full = (uint8_t *)malloc(devLen + fileLen + 4);
    if (!full) return -1;
    memcpy(full, dev, devLen);
    DP_NODE *fn = (DP_NODE *)(full + devLen);
    fn->type = 4; fn->sub = 4; fn->len[0] = (uint8_t)(fileLen & 255); fn->len[1] = (uint8_t)(fileLen >> 8);
    memcpy((char *)fn + 4, path, sizeof path);
    DP_NODE *end = (DP_NODE *)((char *)fn + fileLen);
    end->type = 0x7F; end->sub = 0xFF; end->len[0] = 4; end->len[1] = 0;

    EFI_HANDLE child = NULL;
    EFI_STATUS (EFIAPI *loadImage)(uint8_t, EFI_HANDLE, void *, void *, UINTN, EFI_HANDLE *) = (void *)gBS->LoadImage;
    EFI_STATUS (EFIAPI *startImage)(EFI_HANDLE, UINTN *, CHAR16 **) = (void *)gBS->StartImage;
    EFI_STATUS (EFIAPI *unloadImage)(EFI_HANDLE) = (void *)gBS->UnloadImage;
    EFI_STATUS st = loadImage(0, gImage, full, NULL, 0, &child);
    free(full);
    if (st != EFI_SUCCESS) return -1;
    static CHAR16 opt[520];
    size_t n = 0; for (; args && args[n] && n < 510; n++) opt[n] = (CHAR16)(unsigned char)args[n];
    opt[n] = 0;
    EFI_LOADED_IMAGE_PROTOCOL *cli = NULL;
    if (gBS->HandleProtocol(child, &gLi, (void **)&cli) == EFI_SUCCESS && cli) { cli->LoadOptions = opt; cli->LoadOptionsSize = (uint32_t)((n + 1) * 2); }
    st = startImage(child, NULL, NULL);
    unloadImage(child);
    return st == EFI_SUCCESS ? 0 : (int)(st & 0xFFFF);
}

EFI_STATUS efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st)
{
    gST = st; gBS = st->BootServices; gImage = image;
    gBS->SetWatchdogTimer(0, 0, 0, NULL);          /* sonst startet die Firmware nach 5 Minuten neu */
    if (st->ConOut) { st->ConOut->EnableCursor(st->ConOut, 0); }
    efi_mem_init();
    size_t stackSize = 16u << 20;
    if (efi_mem_total() < (256u << 20)) stackSize = 4u << 20;
    char *stack = (char *)efi_alloc_aligned(stackSize, 4096);
    if (!stack) { efi_fatal("Kein Speicher fuer den Stack"); }
    gOnMainStack = 1;
    efi_call_on_main_stack(game_thread, NULL, stack + stackSize - 64);
    gOnMainStack = 0;
    finish(gExitCode);
    return EFI_SUCCESS;
}
