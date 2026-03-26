#pragma once

/**
 * SharedMemory.h - Shared data structures for EFI <-> Usermode communication
 *
 * This header is shared between:
 *   - EfiMemoryDriver (UEFI side, compiled with EDK2)
 *   - efi_client (Windows side, compiled with MSVC)
 *
 * IMPORTANT: Keep structures identical and packed on both sides.
 */

// Types are defined by Uefi.h / Base.h in EDK2 environment
// If using in Windows, include Windows.h before this file.

#define STEALTH_MAGIC 0x544C41455453ULL // "STEALT"

#define STATUS_SUCCESS      0x00000000
#define STATUS_UNSUCCESSFUL 0xC0000001
#define STATUS_PENDING      0x00000103
#define STATUS_TIMEOUT      0x00000102

#define MAX_MODULE_NAME     256
#define MAX_DATA_BUFFER     1024

#pragma pack(push, 1)

typedef enum {
    WRITE_KERNEL_MEMORY = 0,
    WRITE_PROCESS_MEMORY,
    READ_KERNEL_MEMORY,
    READ_PROCESS_MEMORY,
    ALLOCATE_MEMORY,
    FREE_MEMORY,
    PROTECT_MEMORY,
    ATTACH_PROCESS,
    OPEN_PROCESS,
    READ_PROCESS_MEMORY64,
    WRITE_PROCESS_MEMORY64,
    GET_MOD_INFO
} INSTRUCTIONS;

typedef struct _NULL_MEMORY
{
    volatile UINT64 magic;        // 8 bytes
    volatile INT32  status;       // 4 bytes
    volatile UINT8  req_pending;  // 1 byte
    volatile UINT8  completed;    // 1 byte
    UINT8           _padding[2];  // 2 bytes alignment

    UINT32          instruction;
    UINT32          pid;
    UINT64          address;
    UINT64          size;
    UINT64          buffer_address;
    UINT64          allocate_base;
    UINT32          protect;
    UINT32          _padding2;

    UINT64          BaseAddress;
    char            module_name_buffer[MAX_MODULE_NAME];

    UINT8           data[MAX_DATA_BUFFER];
} NULL_MEMORY, * PNULL_MEMORY;

#pragma pack(pop)
