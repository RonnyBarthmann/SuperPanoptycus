/* Minimale UEFI-Definitionen (nur das, was SuperPanoptycus braucht) - ohne gnu-efi/EDK2.
 * Zielplattform: x86_64, Microsoft-ABI (= EFIAPI), PE32+ ("clang --target=x86_64-pc-windows-msvc"). */
#ifndef SUPERPANOPTYCUS_UEFI_H
#define SUPERPANOPTYCUS_UEFI_H

#include <stdint.h>
#include <stddef.h>

#define EFIAPI
typedef uint64_t   UINTN;
typedef int64_t    INTN;
typedef uint64_t   EFI_STATUS;
typedef void      *EFI_HANDLE;
typedef void      *EFI_EVENT;
typedef uint16_t   CHAR16;
typedef uint8_t    BOOLEAN;
typedef uint64_t   EFI_PHYSICAL_ADDRESS;

#define EFI_ERROR_BIT        0x8000000000000000ULL
#define EFI_SUCCESS          0ULL
#define EFI_LOAD_ERROR       (EFI_ERROR_BIT | 1)
#define EFI_INVALID_PARAMETER (EFI_ERROR_BIT | 2)
#define EFI_UNSUPPORTED      (EFI_ERROR_BIT | 3)
#define EFI_BUFFER_TOO_SMALL (EFI_ERROR_BIT | 5)
#define EFI_NOT_READY        (EFI_ERROR_BIT | 6)
#define EFI_DEVICE_ERROR     (EFI_ERROR_BIT | 7)
#define EFI_WRITE_PROTECTED  (EFI_ERROR_BIT | 8)
#define EFI_OUT_OF_RESOURCES (EFI_ERROR_BIT | 9)
#define EFI_NOT_FOUND        (EFI_ERROR_BIT | 14)
#define EFI_TIMEOUT          (EFI_ERROR_BIT | 18)
#define EFI_ERR(s)           (((s) & EFI_ERROR_BIT) != 0)

typedef struct { uint32_t d1; uint16_t d2, d3; uint8_t d4[8]; } EFI_GUID;
typedef struct { uint64_t Signature; uint32_t Revision, HeaderSize, CRC32, Reserved; } EFI_TABLE_HEADER;

typedef struct { uint16_t Year; uint8_t Month, Day, Hour, Minute, Second, Pad1; uint32_t Nanosecond; int16_t TimeZone; uint8_t Daylight, Pad2; } EFI_TIME;
typedef struct { uint32_t Resolution, Accuracy; BOOLEAN SetsToZero; } EFI_TIME_CAPABILITIES;

/* ---------------- Konsole ---------------- */
typedef struct { uint16_t ScanCode; CHAR16 UnicodeChar; } EFI_INPUT_KEY;
typedef struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *ReadKeyStroke)(struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL *, EFI_INPUT_KEY *);
    EFI_EVENT WaitForKey;
} EFI_SIMPLE_TEXT_INPUT_PROTOCOL;

typedef struct { uint32_t KeyShiftState; uint8_t KeyToggleState; } EFI_KEY_STATE;
typedef struct { EFI_INPUT_KEY Key; EFI_KEY_STATE KeyState; } EFI_KEY_DATA;
#define EFI_SHIFT_STATE_VALID 0x80000000u
#define EFI_RIGHT_SHIFT_PRESSED 0x00000001u
#define EFI_LEFT_SHIFT_PRESSED  0x00000002u
#define EFI_RIGHT_CONTROL_PRESSED 0x00000004u
#define EFI_LEFT_CONTROL_PRESSED  0x00000008u
typedef struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *ReadKeyStrokeEx)(struct EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL *, EFI_KEY_DATA *);
    EFI_EVENT WaitForKeyEx;
    void *SetState, *RegisterKeyNotify, *UnregisterKeyNotify;
} EFI_SIMPLE_TEXT_INPUT_EX_PROTOCOL;

typedef struct { int32_t MaxMode, Mode, Attribute, CursorColumn, CursorRow; BOOLEAN CursorVisible; } EFI_SIMPLE_TEXT_OUTPUT_MODE;
typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *OutputString)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, const CHAR16 *);
    EFI_STATUS (EFIAPI *TestString)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, const CHAR16 *);
    EFI_STATUS (EFIAPI *QueryMode)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, UINTN, UINTN *, UINTN *);
    EFI_STATUS (EFIAPI *SetMode)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, UINTN);
    EFI_STATUS (EFIAPI *SetAttribute)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, UINTN);
    EFI_STATUS (EFIAPI *ClearScreen)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *);
    EFI_STATUS (EFIAPI *SetCursorPosition)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, UINTN, UINTN);
    EFI_STATUS (EFIAPI *EnableCursor)(struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *, BOOLEAN);
    EFI_SIMPLE_TEXT_OUTPUT_MODE *Mode;
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* ---------------- Zeiger ---------------- */
typedef struct { uint64_t ResolutionX, ResolutionY, ResolutionZ; BOOLEAN LeftButton, RightButton; } EFI_SIMPLE_POINTER_MODE;
typedef struct { int32_t RelativeMovementX, RelativeMovementY, RelativeMovementZ; BOOLEAN LeftButton, RightButton; } EFI_SIMPLE_POINTER_STATE;
typedef struct EFI_SIMPLE_POINTER_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_SIMPLE_POINTER_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *GetState)(struct EFI_SIMPLE_POINTER_PROTOCOL *, EFI_SIMPLE_POINTER_STATE *);
    EFI_EVENT WaitForInput;
    EFI_SIMPLE_POINTER_MODE *Mode;
} EFI_SIMPLE_POINTER_PROTOCOL;

typedef struct { uint64_t AbsoluteMinX, AbsoluteMinY, AbsoluteMinZ, AbsoluteMaxX, AbsoluteMaxY, AbsoluteMaxZ; uint32_t Attributes; } EFI_ABSOLUTE_POINTER_MODE;
typedef struct { uint64_t CurrentX, CurrentY, CurrentZ; uint32_t ActiveButtons; } EFI_ABSOLUTE_POINTER_STATE;
typedef struct EFI_ABSOLUTE_POINTER_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(struct EFI_ABSOLUTE_POINTER_PROTOCOL *, BOOLEAN);
    EFI_STATUS (EFIAPI *GetState)(struct EFI_ABSOLUTE_POINTER_PROTOCOL *, EFI_ABSOLUTE_POINTER_STATE *);
    EFI_EVENT WaitForInput;
    EFI_ABSOLUTE_POINTER_MODE *Mode;
} EFI_ABSOLUTE_POINTER_PROTOCOL;

/* ---------------- Grafik (GOP) ---------------- */
typedef struct { uint32_t RedMask, GreenMask, BlueMask, ReservedMask; } EFI_PIXEL_BITMASK;
typedef enum { PixelRedGreenBlueReserved8BitPerColor = 0, PixelBlueGreenRedReserved8BitPerColor = 1, PixelBitMask = 2, PixelBltOnly = 3 } EFI_GRAPHICS_PIXEL_FORMAT;
typedef struct { uint32_t Version, HorizontalResolution, VerticalResolution; uint32_t PixelFormat; EFI_PIXEL_BITMASK PixelInformation; uint32_t PixelsPerScanLine; } EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;
typedef struct { uint32_t MaxMode, Mode; EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *Info; UINTN SizeOfInfo; EFI_PHYSICAL_ADDRESS FrameBufferBase; UINTN FrameBufferSize; } EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;
typedef struct { uint8_t Blue, Green, Red, Reserved; } EFI_GRAPHICS_OUTPUT_BLT_PIXEL;
#define EfiBltVideoFill 0
#define EfiBltVideoToBltBuffer 1
#define EfiBltBufferToVideo 2
#define EfiBltVideoToVideo 3
typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *QueryMode)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, uint32_t, UINTN *, EFI_GRAPHICS_OUTPUT_MODE_INFORMATION **);
    EFI_STATUS (EFIAPI *SetMode)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, uint32_t);
    EFI_STATUS (EFIAPI *Blt)(struct EFI_GRAPHICS_OUTPUT_PROTOCOL *, EFI_GRAPHICS_OUTPUT_BLT_PIXEL *, uint32_t, UINTN, UINTN, UINTN, UINTN, UINTN, UINTN, UINTN);
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE *Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

/* ---------------- Dateisystem ---------------- */
#define EFI_FILE_MODE_READ   0x0000000000000001ULL
#define EFI_FILE_MODE_WRITE  0x0000000000000002ULL
#define EFI_FILE_MODE_CREATE 0x8000000000000000ULL
#define EFI_FILE_DIRECTORY   0x0000000000000010ULL
typedef struct EFI_FILE_PROTOCOL {
    uint64_t Revision;
    EFI_STATUS (EFIAPI *Open)(struct EFI_FILE_PROTOCOL *, struct EFI_FILE_PROTOCOL **, const CHAR16 *, uint64_t, uint64_t);
    EFI_STATUS (EFIAPI *Close)(struct EFI_FILE_PROTOCOL *);
    EFI_STATUS (EFIAPI *Delete)(struct EFI_FILE_PROTOCOL *);
    EFI_STATUS (EFIAPI *Read)(struct EFI_FILE_PROTOCOL *, UINTN *, void *);
    EFI_STATUS (EFIAPI *Write)(struct EFI_FILE_PROTOCOL *, UINTN *, void *);
    EFI_STATUS (EFIAPI *GetPosition)(struct EFI_FILE_PROTOCOL *, uint64_t *);
    EFI_STATUS (EFIAPI *SetPosition)(struct EFI_FILE_PROTOCOL *, uint64_t);
    EFI_STATUS (EFIAPI *GetInfo)(struct EFI_FILE_PROTOCOL *, const EFI_GUID *, UINTN *, void *);
    EFI_STATUS (EFIAPI *SetInfo)(struct EFI_FILE_PROTOCOL *, const EFI_GUID *, UINTN, void *);
    EFI_STATUS (EFIAPI *Flush)(struct EFI_FILE_PROTOCOL *);
} EFI_FILE_PROTOCOL;
typedef struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    uint64_t Revision;
    EFI_STATUS (EFIAPI *OpenVolume)(struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *, EFI_FILE_PROTOCOL **);
} EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;
typedef struct { uint64_t Size, FileSize, PhysicalSize; EFI_TIME CreateTime, LastAccessTime, ModificationTime; uint64_t Attribute; CHAR16 FileName[1]; } EFI_FILE_INFO;

/* ---------------- Multiprozessor ---------------- */
typedef void (EFIAPI *EFI_AP_PROCEDURE)(void *);
typedef struct { uint64_t ProcessorId; uint32_t StatusFlag; uint32_t Location[3]; uint32_t Extended[8]; } EFI_PROCESSOR_INFORMATION;   /* großzügig bemessen */
#define PROCESSOR_AS_BSP_BIT 0x1
#define PROCESSOR_ENABLED_BIT 0x2
typedef struct EFI_MP_SERVICES_PROTOCOL {
    EFI_STATUS (EFIAPI *GetNumberOfProcessors)(struct EFI_MP_SERVICES_PROTOCOL *, UINTN *, UINTN *);
    EFI_STATUS (EFIAPI *GetProcessorInfo)(struct EFI_MP_SERVICES_PROTOCOL *, UINTN, EFI_PROCESSOR_INFORMATION *);
    EFI_STATUS (EFIAPI *StartupAllAPs)(struct EFI_MP_SERVICES_PROTOCOL *, EFI_AP_PROCEDURE, BOOLEAN, EFI_EVENT, UINTN, void *, UINTN **);
    EFI_STATUS (EFIAPI *StartupThisAP)(struct EFI_MP_SERVICES_PROTOCOL *, EFI_AP_PROCEDURE, UINTN, EFI_EVENT, UINTN, void *, BOOLEAN *);
    EFI_STATUS (EFIAPI *SwitchBSP)(struct EFI_MP_SERVICES_PROTOCOL *, UINTN, BOOLEAN);
    EFI_STATUS (EFIAPI *EnableDisableAP)(struct EFI_MP_SERVICES_PROTOCOL *, UINTN, BOOLEAN, uint32_t *);
    EFI_STATUS (EFIAPI *WhoAmI)(struct EFI_MP_SERVICES_PROTOCOL *, UINTN *);
} EFI_MP_SERVICES_PROTOCOL;

/* ---------------- DXE-Services (für Write-Combining auf dem Framebuffer) ---------------- */
typedef struct {
    uint64_t BaseAddress, Length, Capabilities, Attributes;
    uint32_t GcdMemoryType; EFI_HANDLE ImageHandle, DeviceHandle;
} EFI_GCD_MEMORY_SPACE_DESCRIPTOR;
typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *AddMemorySpace, *AllocateMemorySpace, *FreeMemorySpace, *RemoveMemorySpace;
    EFI_STATUS (EFIAPI *GetMemorySpaceDescriptor)(EFI_PHYSICAL_ADDRESS, EFI_GCD_MEMORY_SPACE_DESCRIPTOR *);
    EFI_STATUS (EFIAPI *SetMemorySpaceAttributes)(EFI_PHYSICAL_ADDRESS, uint64_t, uint64_t);
} EFI_DXE_SERVICES;
#define EFI_MEMORY_UC 0x1ULL
#define EFI_MEMORY_WC 0x2ULL
#define EFI_MEMORY_WT 0x4ULL
#define EFI_MEMORY_WB 0x8ULL

/* ---------------- Loaded Image ---------------- */
typedef struct {
    uint32_t Revision; EFI_HANDLE ParentHandle; void *SystemTable; EFI_HANDLE DeviceHandle; void *FilePath; void *Reserved;
    uint32_t LoadOptionsSize; void *LoadOptions; void *ImageBase; uint32_t ImageCodeType, ImageDataType; void *Unload;
} EFI_LOADED_IMAGE_PROTOCOL;

/* ---------------- Speicher ---------------- */
typedef struct { uint32_t Type; uint32_t Pad; EFI_PHYSICAL_ADDRESS PhysicalStart, VirtualStart; uint64_t NumberOfPages, Attribute; } EFI_MEMORY_DESCRIPTOR;
#define EfiLoaderData 2
#define EfiConventionalMemory 7
#define AllocateAnyPages 0
#define AllocateMaxAddress 1
#define AllocateAddress 2

/* ---------------- Boot- und Runtime-Services ---------------- */
typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *RaiseTPL, *RestoreTPL;
    EFI_STATUS (EFIAPI *AllocatePages)(uint32_t, uint32_t, UINTN, EFI_PHYSICAL_ADDRESS *);
    EFI_STATUS (EFIAPI *FreePages)(EFI_PHYSICAL_ADDRESS, UINTN);
    EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN *, EFI_MEMORY_DESCRIPTOR *, UINTN *, UINTN *, uint32_t *);
    EFI_STATUS (EFIAPI *AllocatePool)(uint32_t, UINTN, void **);
    EFI_STATUS (EFIAPI *FreePool)(void *);
    EFI_STATUS (EFIAPI *CreateEvent)(uint32_t, UINTN, void *, void *, EFI_EVENT *);
    void *SetTimer;
    void *WaitForEvent;
    void *SignalEvent;
    EFI_STATUS (EFIAPI *CloseEvent)(EFI_EVENT);
    EFI_STATUS (EFIAPI *CheckEvent)(EFI_EVENT);
    void *InstallProtocolInterface, *ReinstallProtocolInterface, *UninstallProtocolInterface;
    EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE, const EFI_GUID *, void **);
    void *Reserved, *RegisterProtocolNotify;
    EFI_STATUS (EFIAPI *LocateHandle)(uint32_t, const EFI_GUID *, void *, UINTN *, EFI_HANDLE *);
    void *LocateDevicePath, *InstallConfigurationTable;
    void *LoadImage, *StartImage;
    EFI_STATUS (EFIAPI *Exit)(EFI_HANDLE, EFI_STATUS, UINTN, CHAR16 *);
    void *UnloadImage, *ExitBootServices;
    void *GetNextMonotonicCount;
    EFI_STATUS (EFIAPI *Stall)(UINTN);
    EFI_STATUS (EFIAPI *SetWatchdogTimer)(UINTN, uint64_t, UINTN, const CHAR16 *);
    void *ConnectController, *DisconnectController;
    void *OpenProtocol, *CloseProtocol, *OpenProtocolInformation;
    void *ProtocolsPerHandle;
    EFI_STATUS (EFIAPI *LocateHandleBuffer)(uint32_t, const EFI_GUID *, void *, UINTN *, EFI_HANDLE **);
    EFI_STATUS (EFIAPI *LocateProtocol)(const EFI_GUID *, void *, void **);
} EFI_BOOT_SERVICES;
#define ByProtocol 2

typedef struct {
    EFI_TABLE_HEADER Hdr;
    EFI_STATUS (EFIAPI *GetTime)(EFI_TIME *, EFI_TIME_CAPABILITIES *);
    void *SetTime, *GetWakeupTime, *SetWakeupTime, *SetVirtualAddressMap, *ConvertPointer;
    void *GetVariable, *GetNextVariableName, *SetVariable, *GetNextHighMonotonicCount;
    void (EFIAPI *ResetSystem)(uint32_t, EFI_STATUS, UINTN, void *);
} EFI_RUNTIME_SERVICES;
#define EfiResetCold 0
#define EfiResetShutdown 2

typedef struct { EFI_GUID VendorGuid; void *VendorTable; } EFI_CONFIGURATION_TABLE;
typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16 *FirmwareVendor; uint32_t FirmwareRevision;
    EFI_HANDLE ConsoleInHandle; EFI_SIMPLE_TEXT_INPUT_PROTOCOL *ConIn;
    EFI_HANDLE ConsoleOutHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
    EFI_HANDLE StandardErrorHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;
    EFI_RUNTIME_SERVICES *RuntimeServices; EFI_BOOT_SERVICES *BootServices;
    UINTN NumberOfTableEntries; EFI_CONFIGURATION_TABLE *ConfigurationTable;
} EFI_SYSTEM_TABLE;

/* ---------------- GUIDs ---------------- */
#define EFI_GUID_GOP        { 0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a } }
#define EFI_GUID_TEXT_EX    { 0xdd9e7534, 0x7762, 0x4698, { 0x8c, 0x14, 0xf5, 0x85, 0x17, 0xa6, 0x25, 0xaa } }
#define EFI_GUID_SIMPLE_PTR { 0x31878c87, 0x0b75, 0x11d5, { 0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d } }
#define EFI_GUID_ABS_PTR    { 0x8d59d32b, 0xc655, 0x4ae9, { 0x9b, 0x15, 0xf2, 0x59, 0x04, 0x99, 0x2a, 0x43 } }
#define EFI_GUID_SFS        { 0x964e5b22, 0x6459, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_GUID_FILE_INFO  { 0x09576e92, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_GUID_LOADED_IMG { 0x5b1b31a1, 0x9562, 0x11d2, { 0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
#define EFI_GUID_DEVICE_PATH { 0x09576e91, 0x6d3f, 0x11d2, { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } }
/* eigene Tabelle: gemeinsamer Dateispeicher von Launcher und Kindprogrammen */
#define EFI_GUID_SUPERPANOPTYCUS_STORE { 0x8d41c2a7, 0x52b9, 0x4e6a, { 0xb3, 0x17, 0x73, 0x75, 0x70, 0x65, 0x72, 0x70 } }
#define EFI_GUID_MP         { 0x3fdda605, 0xa76e, 0x4f46, { 0xad, 0x29, 0x12, 0xf4, 0x53, 0x1b, 0x3b, 0x08 } }
#define EFI_GUID_DXE_TABLE  { 0x05ad34ba, 0x6f02, 0x4214, { 0x95, 0x2e, 0x4d, 0xa0, 0x39, 0x8e, 0x2b, 0xb9 } }

#endif
