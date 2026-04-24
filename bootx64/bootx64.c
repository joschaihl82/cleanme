/*
 * bootx64.c - minimal UEFI app (no gnuefi) that flips the framebuffer
 * from black to white and stalls for a few seconds.
 *
 * Build notes (example):
 *  x86_64-w64-mingw32-gcc -ffreestanding -fno-builtin -O2 -c bootx64.c -o bootx64.o -Wall
 *  x86_64-w64-mingw32-ld -entry=efi_main -subsystem=10 -Bdynamic -o bootx64.efi bootx64.o
 *
 * Or with GCC driver linking (may work with mingw-w64):
 *  x86_64-w64-mingw32-gcc -nostdlib -Wl,--subsystem,10 -Wl,-e,efi_main -Wl,--image-base,0x400000 \
 *      -static -o bootx64.efi bootx64.o
 *
 * If linking fails because of missing CRT, try using lld:
 *  clang -target x86_64-windows -ffreestanding -c bootx64.c -o bootx64.o
 *  ld.lld -subsystem:efi_application -entry:efi_main -image-base:0x400000 -o bootx64.efi bootx64.o
 *
 * The exact linker flags depend on your toolchain. See README in reply for more details.
 */

#include <stdint.h>

/* --- Basic UEFI types --- */
typedef uint64_t EFI_STATUS;
typedef void*    EFI_HANDLE;
typedef uint16_t CHAR16;
typedef uint64_t UINTN;
typedef uint64_t EFI_PHYSICAL_ADDRESS;
typedef uint64_t EFI_VIRTUAL_ADDRESS;
typedef uint64_t EFI_LBA;
typedef unsigned long long UINT64;
typedef unsigned int UINT32;
typedef unsigned short UINT16;
typedef unsigned char UINT8;
typedef void VOID;
typedef uint8_t BOOLEAN;

#define EFI_SUCCESS 0
#define EFI_ERROR(a) ((a) != 0)

#ifdef __GNUC__
/* On x86_64 UEFI expects Microsoft's x64 calling convention */
#define EFIAPI __attribute__((ms_abi))
#else
#define EFIAPI
#endif

/* GUID structure */
typedef struct {
    uint32_t  Data1;
    uint16_t  Data2;
    uint16_t  Data3;
    uint8_t   Data4[8];
} EFI_GUID;

/* Table header (first field of SystemTable/BootServices/RuntimeServices) */
typedef struct {
    uint64_t Signature;
    uint32_t Revision;
    uint32_t HeaderSize;
    uint32_t CRC32;
    uint32_t Reserved;
} EFI_TABLE_HEADER;

/* Forward declarations of protocols we use */
struct EFI_GRAPHICS_OUTPUT_PROTOCOL;
struct EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;
struct EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

/* --- Simple typedefs for function pointers we'll use --- */
typedef EFI_STATUS (EFIAPI *EFI_LOCATE_PROTOCOL)(
    const EFI_GUID *Protocol,
    VOID *Registration,
    VOID **Interface
);

typedef VOID (EFIAPI *EFI_STALL)(UINTN Microseconds);

/* Minimal Boot Services type - only the fields we need.
   Order must match the UEFI spec up to the functions we use.
   This is a truncated definition containing many placeholders
   so offsets of LocateProtocol and Stall match the real table.
*/
typedef struct {
    EFI_TABLE_HEADER Hdr;

    /* Task priority level functions (placeholders) */
    VOID *RaiseTPL;
    VOID *RestoreTPL;

    /* Memory */
    VOID *AllocatePages;
    VOID *FreePages;
    VOID *GetMemoryMap;
    VOID *AllocatePool;
    VOID *FreePool;

    /* Events */
    VOID *CreateEvent;
    VOID *SetTimer;
    VOID *WaitForEvent;
    VOID *SignalEvent;
    VOID *CloseEvent;
    VOID *CheckEvent;

    /* Protocol handlers */
    VOID *InstallProtocolInterface;
    VOID *ReinstallProtocolInterface;
    VOID *UninstallProtocolInterface;
    VOID *HandleProtocol;
    VOID *Reserved; /* formerly Reserved */

    VOID *RegisterProtocolNotify;
    VOID *LocateHandle;
    VOID *LocateDevicePath;
    VOID *InstallConfigurationTable;

    /* Image services */
    VOID *LoadImage;
    VOID *StartImage;
    VOID *Exit;
    VOID *UnloadImage;
    VOID *ExitBootServices;

    /* Misc */
    VOID *GetNextMonotonicCount;
    VOID *Stall; /* <-- Stall usually appears around here in real spec */
    VOID *SetWatchdogTimer;

    /* many more - we stop listing; LocateProtocol is farther down */
    VOID *ConnectController;
    VOID *DisconnectController;
    VOID *OpenProtocol;
    VOID *CloseProtocol;
    VOID *OpenProtocolInformation;
    VOID *ProtocolsPerHandle;
    VOID *LocateHandleBuffer;
    VOID *LocateProtocol; /* <-- LocateProtocol (common place in many headers) */

    /* ... (rest omitted) ... */
} EFI_BOOT_SERVICES;

/* Minimal Console I/O - not used except to follow spec layout if needed */
typedef struct {
    EFI_TABLE_HEADER Hdr;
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

/* --- Graphics Output Protocol (GOP) definitions (simplified) --- */

typedef enum {
    PixelRedGreenBlueReserved8BitPerColor,
    PixelBlueGreenRedReserved8BitPerColor,
    PixelBitMask,
    PixelBltOnly
} EFI_GRAPHICS_PIXEL_FORMAT;

typedef struct EFI_PIXEL_BITMASK {
    uint32_t RedMask;
    uint32_t GreenMask;
    uint32_t BlueMask;
} EFI_PIXEL_BITMASK;

typedef struct EFI_GRAPHICS_OUTPUT_MODE_INFORMATION {
    UINT32 Version;
    UINT32 HorizontalResolution;
    UINT32 VerticalResolution;
    EFI_GRAPHICS_PIXEL_FORMAT PixelFormat;
    EFI_PIXEL_BITMASK PixelInformation; /* valid if PixelFormat == PixelBitMask */
    UINT32 PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE {
    UINT32                    MaxMode;
    UINT32                    Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info;
    UINTN                     SizeOfInfo;
    EFI_PHYSICAL_ADDRESS      FrameBufferBase;
    UINTN                     FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef struct EFI_GRAPHICS_OUTPUT_BLT_PIXEL {
    UINT8 Blue;
    UINT8 Green;
    UINT8 Red;
    UINT8 Reserved;
} EFI_GRAPHICS_OUTPUT_BLT_PIXEL;

/* Blt operation enum (we won't use complex blt) */
typedef enum {
    EfiBltVideoFill,
    EfiBltVideoToBltBuffer,
    EfiBltBufferToVideo,
    EfiBltVideoToVideo,
    EfiGraphicsOutputBltOperationMax
} EFI_GRAPHICS_OUTPUT_BLT_OPERATION;

/* GOP structure with the functions we might use */
typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_PROTOCOL_QUERY_MODE)(
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    UINT32 ModeNumber,
    UINTN *SizeOfInfo,
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **Info
);

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_PROTOCOL_SET_MODE)(
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    UINT32 ModeNumber
);

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_PROTOCOL_BLT)(
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL *BltBuffer, /* Optional */
    EFI_GRAPHICS_OUTPUT_BLT_OPERATION BltOperation,
    UINTN SourceX,
    UINTN SourceY,
    UINTN DestinationX,
    UINTN DestinationY,
    UINTN Width,
    UINTN Height,
    UINTN Delta OPTIONAL
);

typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_TABLE_HEADER Hdr;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_QUERY_MODE QueryMode;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_SET_MODE   SetMode;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_BLT       Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE      *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

/* GOP GUID:  9042a9de-23dc-4a38-96fb-7aded080516a */
static const EFI_GUID gEfiGraphicsOutputProtocolGuid = {
    0x9042a9de, 0x23dc, 0x4a38,
    {0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}
};

/* Helper: write memory with 64-bit moves (we won't use libc) */
static inline void memset8(void *dst, uint8_t v, UINTN count) {
    uint8_t *b = (uint8_t*)dst;
    for (UINTN i = 0; i < count; ++i) b[i] = v;
}

/* Helper to write pixel in native framebuffer layout.
   We'll inspect PixelFormat and write accordingly.
*/
static void fill_framebuffer_white(EFI_GRAPHICS_OUTPUT_PROTOCOL *gop) {
    if (!gop || !gop->Mode || !gop->Mode->Info) return;

    UINTN pixels = (UINTN)gop->Mode->Info->HorizontalResolution *
                   (UINTN)gop->Mode->Info->VerticalResolution;
    UINT8 *fb = (UINT8*)(uintptr_t)gop->Mode->FrameBufferBase;
    UINTN fbsize = gop->Mode->FrameBufferSize;

    /* If the firmware only supports Blt, use the Blt() operation */
    if (gop->Mode->Info->PixelFormat == PixelBltOnly || gop->Blt == 0) {
        /* Use a one-pixel buffer with white color and Blt VideoFill */
        EFI_GRAPHICS_OUTPUT_BLT_PIXEL white = { .Blue = 0xFF, .Green = 0xFF, .Red = 0xFF, .Reserved = 0x00 };
        /* Fill entire screen */
        gop->Blt(&white, EfiBltVideoFill, 0,0, 0,0,
                 gop->Mode->Info->HorizontalResolution,
                 gop->Mode->Info->VerticalResolution,
                 0);
        return;
    }

    /* Otherwise, write directly to the framebuffer.
       We must write bytes according to PixelFormat and PixelsPerScanLine.
    */
    UINT32 h = gop->Mode->Info->HorizontalResolution;
    UINT32 v = gop->Mode->Info->VerticalResolution;
    UINT32 pps = gop->Mode->Info->PixelsPerScanLine;
    UINTN stride_bytes = (UINTN)pps * 4; /* assuming 32bpp common */

    /* Prevent writing outside buffer */
    if (fbsize < (UINTN)stride_bytes * v) {
        /* fallback: fill whole fb with 0xFF bytes */
        memset8(fb, 0xFF, fbsize);
        return;
    }

    if (gop->Mode->Info->PixelFormat == PixelRedGreenBlueReserved8BitPerColor) {
        /* Order: R G B Reserved; but stored typically as little-endian 32-bit:
           Byte layout in memory often: B G R 0 (depending on firmware). We'll write as 0x00FFFFFF in 32-bit chunks.
        */
        uint32_t *pixels32 = (uint32_t*)fb;
        UINTN total32 = fbsize / 4;
        for (UINTN i = 0; i < total32; ++i) pixels32[i] = 0x00FFFFFFu;
    } else if (gop->Mode->Info->PixelFormat == PixelBlueGreenRedReserved8BitPerColor) {
        /* B G R 0 ; white = 0x00FFFFFF as well */
        uint32_t *pixels32 = (uint32_t*)fb;
        UINTN total32 = fbsize / 4;
        for (UINTN i = 0; i < total32; ++i) pixels32[i] = 0x00FFFFFFu;
    } else if (gop->Mode->Info->PixelFormat == PixelBitMask) {
        /* Using bitmasks, assume 8 bits per color and write 0xFFFFFFFF */
        uint32_t *pixels32 = (uint32_t*)fb;
        UINTN total32 = fbsize / 4;
        for (UINTN i = 0; i < total32; ++i) pixels32[i] = 0xFFFFFFFFu;
    } else {
        /* fallback */
        memset8(fb, 0xFF, fbsize);
    }
}

/* The UEFI entry point */
EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    /* Basic sanity */
    if (!SystemTable) return 1;

    EFI_BOOT_SERVICES *Boot = SystemTable->BootServices;
    if (!Boot) return 2;

    /* Acquire pointers to LocateProtocol and Stall via casting from Boot */
    /* We declared BootServices with LocateProtocol and Stall as void* placeholders;
       cast them to the proper function pointers. */
    EFI_LOCATE_PROTOCOL LocateProtocol = (EFI_LOCATE_PROTOCOL)(Boot->LocateProtocol);
    EFI_STALL Stall = (EFI_STALL)(Boot->Stall);

    if (!LocateProtocol || !Stall) {
        /* Some firmwares may place these functions at different offsets -
           if this fails, return error. */
        return 3;
    }

    /* Find Graphics Output Protocol */
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = 0;
    EFI_STATUS st = LocateProtocol(&gEfiGraphicsOutputProtocolGuid, NULL, (void**)&gop);
    if (EFI_ERROR(st) || !gop || !gop->Mode) {
        /* cannot acquire GOP */
        return 4;
    }

    /* Fill framebuffer white */
    fill_framebuffer_white(gop);

    /* Wait (stall) a little so the user can see the white screen */
    if (Stall) Stall(5 * 1000 * 1000); /* 5 seconds */

    /* After stall, attempt to set screen back to black quickly by filling zeros */
    if (gop && gop->Mode && gop->Mode->FrameBufferBase) {
        memset8((void*)(uintptr_t)gop->Mode->FrameBufferBase, 0x00, (UINTN)gop->Mode->FrameBufferSize);
    }

    /* Exit - return to firmware */
    return EFI_SUCCESS;
}

/* Ensure the compiler doesn't optimize away our symbols */
volatile int keep_me = 0;

