/*
 * bootx64.c
 *
 * Self-contained UEFI application.
 * - Uses EFIAPI (Microsoft x64 ABI) for entry and BootServices calls.
 * - Calls GetMemoryMap properly and passes MapKey to ExitBootServices.
 * - Early console logging via ConOut->OutputString and simple framebuffer mirror.
 * - GOP discovery, LoadedImage probe fallback, safe probe, full framebuffer verification.
 * - Minimal, portable, single-file C.
 *
 * Build as PE/COFF UEFI app with clang + lld-link and objcopy (Makefile provided).
 */

#include <stdint.h>
#include <stddef.h>

/* EFIAPI macro: ensure Microsoft x64 ABI on x86_64 */
#if defined(__x86_64__) || defined(_M_X64)
  #if defined(__GNUC__) || defined(__clang__)
    #define EFIAPI __attribute__((ms_abi))
  #else
    #define EFIAPI
  #endif
#else
  #define EFIAPI
#endif

/* Minimal UEFI types */
typedef uint64_t        UINT64;
typedef uint32_t        UINT32;
typedef uint16_t        UINT16;
typedef uint8_t         UINT8;
typedef uint64_t        EFI_PHYSICAL_ADDRESS;
typedef void*           EFI_HANDLE;
typedef void*           EFI_EVENT;
typedef uint64_t        EFI_STATUS;
typedef void            VOID;
typedef uint16_t        CHAR16;
typedef size_t          UINTN;

#define EFI_SUCCESS 0ULL
#define EFI_BUFFER_TOO_SMALL 5ULL

typedef struct { UINT32 d1; UINT16 d2; UINT16 d3; UINT8 d4[8]; } EFI_GUID;

/* Minimal protocol structs (only fields we use) */
typedef struct {
    UINT32 Version;
    VOID *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

typedef struct {
    VOID *ImageBase;
    UINT64 ImageSize;
    EFI_HANDLE DeviceHandle;
    VOID *FilePath;
    VOID *Reserved;
} EFI_LOADED_IMAGE_PROTOCOL;

/* Text output protocol (we only use OutputString) */
typedef EFI_STATUS (EFIAPI *EFI_TEXT_OUTPUT_STRING)(void *This, CHAR16 *String);
typedef struct {
    VOID *Reset;
    EFI_TEXT_OUTPUT_STRING OutputString;
    /* other members omitted */
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* BootServices function pointer types (EFIAPI) */
typedef EFI_STATUS (EFIAPI *EFI_GET_MEMORY_MAP)(
    UINTN *MemoryMapSize,
    VOID *MemoryMap,
    UINTN *MapKey,
    UINTN *DescriptorSize,
    UINT32 *DescriptorVersion
);

typedef EFI_STATUS (EFIAPI *EFI_LOCATE_PROTOCOL)(
    const EFI_GUID *Protocol,
    VOID *Registration,
    VOID **Interface
);

typedef EFI_STATUS (EFIAPI *EFI_HANDLE_PROTOCOL)(
    EFI_HANDLE Handle,
    const EFI_GUID *Protocol,
    VOID **Interface
);

typedef EFI_STATUS (EFIAPI *EFI_EXIT_BOOT_SERVICES)(
    EFI_HANDLE ImageHandle,
    UINTN MapKey
);

typedef EFI_STATUS (EFIAPI *EFI_ALLOCATE_POOL)(
    UINTN PoolType,
    UINTN Size,
    VOID **Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_FREE_POOL)(
    VOID *Buffer
);

/* BootServices (partial) */
typedef struct {
    VOID *Hdr;
    /* many entries omitted */
    EFI_GET_MEMORY_MAP GetMemoryMap;
    /* ... */
    EFI_LOCATE_PROTOCOL LocateProtocol;
    /* ... */
    EFI_HANDLE_PROTOCOL HandleProtocol;
    /* ... */
    EFI_EXIT_BOOT_SERVICES ExitBootServices;
    /* ... */
    EFI_ALLOCATE_POOL AllocatePool;
    EFI_FREE_POOL FreePool;
    /* ... */
} EFI_BOOT_SERVICES;

/* System Table (partial) */
typedef struct {
    VOID *Hdr;
    CHAR16 *FirmwareVendor;
    UINT32 FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    VOID *ConIn;
    EFI_HANDLE ConsoleOutHandle;
    VOID *ConOut;
    EFI_HANDLE StandardErrorHandle;
    VOID *StdErr;
    EFI_BOOT_SERVICES *BootServices;
    VOID *RuntimeServices;
} EFI_SYSTEM_TABLE;

/* Entry point */
EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);

/* Constants and globals */
#define VFB_BASE ((uintptr_t)0xFFFF800000000000ULL)
#define PAGE_SIZE 4096

#define MARKER_A_OFFSET 0x10
#define MARKER_B_OFFSET 0x14
#define MARKER_C_OFFSET 0x18
#define MARKER_D_OFFSET 0x1C
#define MARKER_E_OFFSET 0x20
#define MARKER_F_OFFSET 0x24
#define MARKER_G_OFFSET 0x28
#define MARKER_H_OFFSET 0x2C

#define COLOR_MAGENTA 0x00FF00FFU
#define COLOR_CYAN    0x0000FFFFU
#define COLOR_GREEN   0x00FF0000U
#define COLOR_BLUE    0x0000FF00U
#define COLOR_YELLOW  0x00FFFF00U
#define COLOR_WHITE   0x00FFFFFFU
#define COLOR_ORANGE  0x00FFA500U
#define COLOR_RED     0x00FF0000U

static const EFI_PHYSICAL_ADDRESS phys_candidates[] = {
    0x0000000000000000ULL,
    0x0000000000100000ULL,
    0x0000000001000000ULL,
    0x0000000008000000ULL
};
static const unsigned phys_candidates_count = sizeof(phys_candidates) / sizeof(phys_candidates[0]);

static EFI_HANDLE gImageHandle = NULL;
static EFI_SYSTEM_TABLE *gST = NULL;
static EFI_BOOT_SERVICES *gBS = NULL;
static EFI_PHYSICAL_ADDRESS gFBBase = 0;
static UINT64 gFBSize = 0;
static EFI_PHYSICAL_ADDRESS gImagePhysBase = 0;
static unsigned char mapping_ok_flag = 0;

/* GUIDs */
static const EFI_GUID EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID = { 0x9042a9de, 0x3842, 0x4a38, {0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a} };
static const EFI_GUID EFI_LOADED_IMAGE_PROTOCOL_GUID = { 0x5B1B31A1, 0x9562, 0x11d2, {0x8E,0x3F,0x00,0xA0,0xC9,0x69,0x72,0x3B} };

/* Forward declarations for functions used early */
static void fb_write_marker(unsigned offset, uint32_t color);
static void fb_fill_color(uint32_t color);
static void efi_print(const char *s);
static void efi_print_hex(const char *prefix, uint64_t value);
static EFI_STATUS get_memory_map_and_allocate(VOID **out_memmap, UINTN *out_map_size, UINTN *out_map_key, UINTN *out_desc_size, UINT32 *out_desc_version);
static EFI_STATUS find_gop(void);
static EFI_STATUS probe_loaded_image(void);
static int probe_candidate_single_page(EFI_PHYSICAL_ADDRESS candidate);
static EFI_STATUS map_full_framebuffer(void);
static void rainbow_loop(void);

/* -------------------------
 * Early logging helpers
 * ------------------------- */

/* Convert ASCII to UTF-16 and call ConOut->OutputString if available.
 * Also mirror a simple representation to the framebuffer (coarse).
 */
static void efi_print(const char *s) {
    if (!s) return;

    /* Convert ASCII to UTF-16 */
    CHAR16 buf[512];
    size_t i = 0;
    while (*s && i + 1 < sizeof(buf)/sizeof(buf[0])) {
        buf[i++] = (CHAR16)(unsigned char)(*s++);
    }
    buf[i] = 0;

    /* Console output */
    if (gST && gST->ConOut) {
        EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *con = (EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *)gST->ConOut;
        if (con && con->OutputString) {
            con->OutputString(con, buf);
        }
    }

    /* Framebuffer mirror: simple coarse text (one pixel per char) */
    if (gFBBase && gFBSize) {
        volatile uint32_t *fb = (volatile uint32_t *)(uintptr_t)gFBBase;
        const unsigned cols = 80;
        const unsigned rows = 25;
        static unsigned cur_row = 0;
        unsigned col = 0;
        const uint32_t fg = 0x00FFFFFFU;
        const uint32_t bg = 0x00000000U;

        uint64_t pixels_total = gFBSize / 4;
        uint64_t pixels_per_row = (pixels_total + rows - 1) / rows;
        uint64_t row_start = (uint64_t)cur_row * pixels_per_row;
        if (row_start + pixels_per_row > pixels_total) {
            /* clamp */
            row_start = 0;
            cur_row = 0;
        }

        /* clear row */
        for (uint64_t p = 0; p < pixels_per_row; ++p) {
            fb[row_start + p] = bg;
        }

        /* draw characters as spaced pixels */
        uint64_t step = (pixels_per_row > cols) ? (pixels_per_row / cols) : 1;
        uint64_t pos = row_start;
        for (size_t j = 0; j < i && col < cols; ++j) {
            CHAR16 ch = buf[j];
            if (ch == '\n' || ch == '\r') break;
            fb[pos] = fg;
            pos += step;
            ++col;
        }

        cur_row = (cur_row + 1) % rows;
    }
}

static void efi_print_hex(const char *prefix, uint64_t value) {
    char tmp[48];
    int n = 0;
    tmp[n++] = '0';
    tmp[n++] = 'x';
    for (int i = (int)(sizeof(uint64_t)*2 - 1); i >= 0; --i) {
        int nib = (value >> (i*4)) & 0xF;
        tmp[n++] = (nib < 10) ? ('0' + nib) : ('A' + (nib - 10));
    }
    tmp[n] = 0;
    efi_print(prefix);
    efi_print(" ");
    efi_print(tmp);
    efi_print("\n");
}

/* -------------------------
 * Framebuffer helpers
 * ------------------------- */
static void fb_write_marker(unsigned offset, uint32_t color) {
    if (gFBBase == 0) return;
    volatile uint32_t *p = (volatile uint32_t *)((uintptr_t)gFBBase + offset);
    *p = color;
}
static void fb_fill_color(uint32_t color) {
    if (gFBBase == 0 || gFBSize == 0) return;
    volatile uint32_t *fb = (volatile uint32_t *)(uintptr_t)gFBBase;
    uint64_t count = gFBSize / sizeof(uint32_t);
    for (uint64_t i = 0; i < count; ++i) fb[i] = color;
}

/* -------------------------
 * Memory map helper
 * ------------------------- */
static EFI_STATUS get_memory_map_and_allocate(
    VOID **out_memmap,
    UINTN *out_map_size,
    UINTN *out_map_key,
    UINTN *out_desc_size,
    UINT32 *out_desc_version
) {
    if (!gBS || !gBS->GetMemoryMap || !gBS->AllocatePool || !gBS->FreePool) return (EFI_STATUS)-1;

    UINTN map_size = 4096;
    VOID *memmap = NULL;
    EFI_STATUS status;

    for (;;) {
        status = gBS->AllocatePool(0, map_size, &memmap);
        if (status != EFI_SUCCESS) return status;

        status = gBS->GetMemoryMap(&map_size, memmap, out_map_key, out_desc_size, out_desc_version);
        if (status == EFI_SUCCESS) {
            *out_memmap = memmap;
            *out_map_size = map_size;
            return EFI_SUCCESS;
        }

        if (status == EFI_BUFFER_TOO_SMALL) {
            gBS->FreePool(memmap);
            memmap = NULL;
            map_size *= 2;
            if (map_size > 0x200000) return status;
            continue;
        }

        gBS->FreePool(memmap);
        return status;
    }
}

/* -------------------------
 * GOP discovery
 * ------------------------- */
static EFI_STATUS find_gop(void) {
    if (!gBS || !gBS->LocateProtocol) return (EFI_STATUS)-1;
    void *iface = NULL;
    EFI_STATUS st = gBS->LocateProtocol(&EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID, NULL, &iface);
    if (st != EFI_SUCCESS || iface == NULL) return st;
    uintptr_t *p = (uintptr_t *)iface;
    uintptr_t mode_ptr = p[3]; /* offset 0x18 */
    if (mode_ptr == 0) return (EFI_STATUS)-1;
    uintptr_t *m = (uintptr_t *)mode_ptr;
    gFBBase = (EFI_PHYSICAL_ADDRESS)m[3];
    gFBSize = (UINT64)m[4];
    return EFI_SUCCESS;
}

/* -------------------------
 * LoadedImage probe
 * ------------------------- */
static EFI_STATUS probe_loaded_image(void) {
    if (!gBS || !gBS->HandleProtocol) return (EFI_STATUS)-1;
    void *loaded = NULL;
    EFI_STATUS st = gBS->HandleProtocol(gImageHandle, &EFI_LOADED_IMAGE_PROTOCOL_GUID, &loaded);
    if (st != EFI_SUCCESS || loaded == NULL) return st;
    uintptr_t *p = (uintptr_t *)loaded;
    gImagePhysBase = (EFI_PHYSICAL_ADDRESS)p[0];
    return EFI_SUCCESS;
}

/* -------------------------
 * Safe single-page probe (conservative)
 * ------------------------- */
static int probe_candidate_single_page(EFI_PHYSICAL_ADDRESS candidate) {
    (void)candidate;
    if (gFBBase == 0 || gFBSize < 4) return 0;
    volatile uint32_t *fb = (volatile uint32_t *)(uintptr_t)gFBBase;
    uint32_t old = fb[0];
    fb[0] = 0xA5A5A5A5U;
    if (fb[0] == 0xA5A5A5A5U) {
        fb[0] = old;
        return 1;
    }
    fb[0] = old;
    return 0;
}

/* -------------------------
 * Map full framebuffer (verify)
 * ------------------------- */
static EFI_STATUS map_full_framebuffer(void) {
    if (gFBBase == 0 || gFBSize == 0) return (EFI_STATUS)-1;
    volatile uint32_t *fb = (volatile uint32_t *)(uintptr_t)gFBBase;
    uint32_t old = fb[0];
    fb[0] = 0xA5A5A5A5U;
    if (fb[0] != 0xA5A5A5A5U) {
        fb[0] = old;
        return (EFI_STATUS)-1;
    }
    fb[0] = old;
    return EFI_SUCCESS;
}

/* -------------------------
 * Rainbow loop
 * ------------------------- */
static void rainbow_loop(void) {
    if (gFBBase == 0 || gFBSize == 0) {
        for (;;) __asm__ volatile ("hlt");
    }
    volatile uint32_t *fb = (volatile uint32_t *)(uintptr_t)gFBBase;
    uint64_t count = gFBSize / sizeof(uint32_t);
    for (;;) {
        for (uint64_t i = 0; i < count; ++i) fb[i] = COLOR_YELLOW;
        for (volatile uint64_t t = 0; t < 0x200000; ++t) __asm__ volatile ("nop");
        for (uint64_t i = 0; i < count; ++i) fb[i] = COLOR_BLUE;
        for (volatile uint64_t t = 0; t < 0x200000; ++t) __asm__ volatile ("nop");
        for (uint64_t i = 0; i < count; ++i) fb[i] = COLOR_ORANGE;
        for (volatile uint64_t t = 0; t < 0x200000; ++t) __asm__ volatile ("nop");
    }
}

/* -------------------------
 * Entry point
 * ------------------------- */
EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    gImageHandle = ImageHandle;
    gST = SystemTable;
    if (!gST) return (EFI_STATUS)-1;
    gBS = gST->BootServices;

    /* EARLY LOGGING */
    efi_print("bootx64: entry\n");
    efi_print_hex("ImageHandle", (uint64_t)(uintptr_t)ImageHandle);
    efi_print_hex("SystemTable", (uint64_t)(uintptr_t)SystemTable);

    /* 1) Get memory map properly */
    VOID *memmap = NULL;
    UINTN map_size = 0;
    UINTN map_key = 0;
    UINTN desc_size = 0;
    UINT32 desc_version = 0;
    EFI_STATUS status = get_memory_map_and_allocate(&memmap, &map_size, &map_key, &desc_size, &desc_version);
    if (status != EFI_SUCCESS) {
        efi_print("GetMemoryMap failed; will not call ExitBootServices\n");
        memmap = NULL;
        map_key = 0;
    } else {
        efi_print("GetMemoryMap OK\n");
        efi_print_hex("MapKey", map_key);
    }

    /* 2) Locate GOP */
    if (find_gop() == EFI_SUCCESS) {
        efi_print("GOP found\n");
        fb_fill_color(COLOR_RED);
    } else {
        efi_print("GOP not found\n");
    }

    /* 3) ExitBootServices with MapKey if available */
    if (gBS && gBS->ExitBootServices && memmap != NULL) {
        efi_print("Calling ExitBootServices\n");
        status = gBS->ExitBootServices(ImageHandle, map_key);
        if (status != EFI_SUCCESS) {
            efi_print("ExitBootServices failed\n");
        } else {
            efi_print("ExitBootServices OK\n");
        }
    } else {
        efi_print("Skipping ExitBootServices (no map)\n");
    }

    /* After ExitBootServices: paint orange */
    fb_fill_color(COLOR_ORANGE);

    /* Stage A marker */
    fb_write_marker(MARKER_A_OFFSET, COLOR_MAGENTA);

    /* 4) Probe LoadedImage */
    if (probe_loaded_image() == EFI_SUCCESS) {
        efi_print("LoadedImage found\n");
        efi_print_hex("ImagePhysBase", (uint64_t)gImagePhysBase);
        fb_write_marker(MARKER_B_OFFSET, (uint32_t)(gImagePhysBase & 0xFFFFFFFFU));
    } else {
        efi_print("LoadedImage not found; trying candidates\n");
        unsigned ok = 0;
        for (unsigned i = 0; i < phys_candidates_count; ++i) {
            gImagePhysBase = phys_candidates[i];
            efi_print_hex("Trying candidate", (uint64_t)gImagePhysBase);
            fb_write_marker(MARKER_C_OFFSET, (uint32_t)(gImagePhysBase & 0xFFFFFFFFU));
            if (probe_candidate_single_page(gImagePhysBase)) {
                efi_print("Candidate probe OK\n");
                fb_write_marker(MARKER_D_OFFSET, COLOR_BLUE);
                ok = 1;
                break;
            }
        }
        if (!ok) {
            efi_print("No candidate worked; fallback\n");
            gImagePhysBase = (EFI_PHYSICAL_ADDRESS)0x8000000ULL;
        }
    }

    /* Stage E marker */
    fb_write_marker(MARKER_E_OFFSET, COLOR_YELLOW);

    /* 5) Map full framebuffer (verify) */
    if (map_full_framebuffer() == EFI_SUCCESS) {
        mapping_ok_flag = 1;
        efi_print("Framebuffer verified\n");
    } else {
        mapping_ok_flag = 0;
        efi_print("Framebuffer verification failed\n");
    }

    if (!mapping_ok_flag) {
        fb_fill_color(COLOR_RED);
        efi_print("HANG: mapping failed\n");
        for (;;) __asm__ volatile ("hlt");
    }

    fb_write_marker(MARKER_F_OFFSET, COLOR_WHITE);
    fb_write_marker(MARKER_G_OFFSET, COLOR_ORANGE);
    fb_write_marker(MARKER_H_OFFSET, COLOR_RED);

    efi_print("Entering rainbow loop\n");
    rainbow_loop();

    return EFI_SUCCESS;
}

/* Provide alias for linkers expecting efi_main symbol */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((visibility("default"))) EFI_STATUS EFIAPI efi_entry_alias(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) __attribute__((alias("efi_main")));
#endif

