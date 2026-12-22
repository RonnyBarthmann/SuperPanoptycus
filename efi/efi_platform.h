/* Interne Schnittstellen der UEFI-Plattformschicht (alles, was nicht libc/SDL-Attrappe ist). */
#ifndef EFI_PLATFORM_H
#define EFI_PLATFORM_H
#include "uefi.h"
#include <stdarg.h>

extern EFI_SYSTEM_TABLE *gST;
extern EFI_BOOT_SERVICES *gBS;
extern EFI_HANDLE gImage;

/* Start / Ende / Konsole */
void efi_con_write(const char *s, size_t n);     /* Text (UTF-8/ASCII) auf die Firmware-Konsole, nur solange Konsole aktiv */
void efi_con_set_active(int on);                  /* aus, sobald der Framebuffer benutzt wird; Meldungen landen im Log */
const char *efi_log_text(void);
void efi_fatal(const char *msg);
void efi_exit(int status) __attribute__((noreturn));
void efi_call_on_stack(void (*fn)(void *), void *arg, void *stack_top);        /* beliebige CPU */
void efi_call_on_main_stack(void (*fn)(void *), void *arg, void *stack_top);   /* nur BSP; mit efi_unwind_main() verlassbar */
void efi_unwind_main(void) __attribute__((noreturn));

/* Zeit (TSC) */
void efi_time_init(void);
double efi_now(void);                 /* Sekunden seit Start, auf allen CPUs benutzbar */
void efi_spin_us(uint64_t us);        /* aktiv warten, auf allen CPUs benutzbar */
long long efi_unix_time(void);

/* Speicher */
void efi_mem_init(void);
size_t efi_mem_total(void);
size_t efi_mem_free(void);
uint64_t efi_mem_top(void);                       /* hoechste benutzte RAM-Adresse (fuer die Seitentabellen der APs) */
void efi_mem_release(void);                       /* gibt alle Arena-Seiten an die Firmware zurueck */
void *efi_alloc_aligned(size_t n, size_t align);   /* nie freigeben */

/* Threads (MP-Services) */
void efi_mp_init(void);
int  efi_cpu_count(void);             /* alle benutzbaren logischen Prozessoren inkl. BSP */
int  efi_ap_free(void);               /* noch freie Hilfsprozessoren */
void efi_mp_shutdown(void);

/* Dateien */
void efi_fs_init(void);

/* Grafik */
int  efi_gfx_init(int want_w, int want_h);          /* 0 = ok */
int  efi_gfx_width(void);
int  efi_gfx_height(void);
const char *efi_gfx_describe(void);
void efi_gfx_present(const uint32_t *src, int w, int h);
void efi_gfx_shutdown(void);

/* Eingabe */
typedef struct { int key; int f1; int wheel; } EfiKeyEvent;
void efi_input_init(void);
int  efi_input_key(uint16_t *scan, uint16_t *uni, int *shift);          /* 1 = Taste gelesen */
void efi_input_pointer(int sw, int sh, int *x, int *y, int *left, int *right, int *wheel, int *present);

/* Launcher: ein zweites EFI-Programm (\EFI\superpanoptycus\GAME.EFI) auf demselben Datentraeger starten und warten */
void efi_store_create(void);              /* Launcher: gemeinsamer Dateispeicher fuer Kindprogramme */
void efi_store_destroy(void);
int  efi_run_child(const char *args);     /* 0 = Programm lief und endete ohne Fehler, sonst Fehlerwert */
void efi_launcher_suspend(void);          /* vor dem Start: nichts mehr auf die Konsole/den Framebuffer ausgeben */
void efi_launcher_resume(void);

/* eigenes main() des Spiels */
int main(int argc, char **argv);

#endif
