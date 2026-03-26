#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiRuntimeLib.h>
#include <Library/BaseMemoryLib.h>
#include "SharedMemory.h"
#include "MemoryOps.h"

// Globals
STATIC EFI_GET_VARIABLE OrgGetVariable = NULL;
STATIC EFI_SET_VARIABLE OrgSetVariable = NULL;

STATIC NULL_MEMORY mResultBuffer; // Stores the state/result for the client
STATIC EFI_EVENT mVirtualAddressChangeEvent = NULL;

// Helper: Process the command immediately
VOID ProcessCommand(NULL_MEMORY* Cmd) {
    INT32 Status = STATUS_UNSUCCESSFUL;

    // Validate Magic
    if (Cmd->magic != STEALTH_MAGIC) {
        return;
    }

    switch (Cmd->instruction) {
        case READ_PROCESS_MEMORY:
            if (ReadProcessMemory(Cmd->pid, Cmd->address, Cmd->data, Cmd->size)) {
                Status = STATUS_SUCCESS;
            }
            break;
        
        case WRITE_PROCESS_MEMORY:
            if (WriteProcessMemory(Cmd->pid, Cmd->address, Cmd->data, Cmd->size)) {
                Status = STATUS_SUCCESS;
            }
            break;
            
        case GET_MOD_INFO:
            {
                UINT64 Base = GetModuleBase(Cmd->pid, Cmd->module_name_buffer);
                if (Base != 0) {
                    Cmd->BaseAddress = Base;
                    Status = STATUS_SUCCESS;
                }
            }
            break;

        default:
            Status = STATUS_UNSUCCESSFUL;
            break;
    }

    Cmd->status = Status;
    Cmd->completed = 1;
    Cmd->req_pending = 0;

    // Update the result buffer so the client can read it back
    CopyMem(&mResultBuffer, Cmd, sizeof(NULL_MEMORY));
}

// Hooked GetVariable (Client reads Result)
EFI_STATUS EFIAPI HookedGetVariable(
    IN CHAR16 *VariableName,
    IN EFI_GUID *VendorGuid,
    OUT UINT32 *Attributes OPTIONAL,
    IN OUT UINTN *DataSize,
    OUT VOID *Data OPTIONAL
)
{
    // Check for our result key
    if (VariableName != NULL && StrCmp(VariableName, L"StealthResult") == 0) {
        // We assume DataSize is sufficient if Data is present
        if (DataSize && *DataSize >= sizeof(NULL_MEMORY) && Data) {
            CopyMem(Data, &mResultBuffer, sizeof(NULL_MEMORY));
            return EFI_SUCCESS;
        }
        if (DataSize) {
           *DataSize = sizeof(NULL_MEMORY);
           return EFI_BUFFER_TOO_SMALL;
        }
        return EFI_SUCCESS;
    }

    // Call original
    return OrgGetVariable(VariableName, VendorGuid, Attributes, DataSize, Data);
}

// Hooked SetVariable (Client sends Command)
EFI_STATUS EFIAPI HookedSetVariable(
    IN CHAR16 *VariableName,
    IN EFI_GUID *VendorGuid,
    IN UINT32 Attributes,
    IN UINTN DataSize,
    IN VOID *Data
)
{
    // Check for our command key
    if (VariableName != NULL && StrCmp(VariableName, L"StealthCmd") == 0) {
        if (Data && DataSize >= sizeof(NULL_MEMORY)) {
            // Process the command safely using a local copy
            NULL_MEMORY LocalCmd;
            CopyMem(&LocalCmd, Data, sizeof(NULL_MEMORY));
            
            ProcessCommand(&LocalCmd);
            
            // We don't actually set the variable in NVRAM/Storage.
            // We just intercept and return success.
            return EFI_SUCCESS;
        }
    }

    return OrgSetVariable(VariableName, VendorGuid, Attributes, DataSize, Data);
}

// Notification function for SetVirtualAddressMap
VOID
EFIAPI
OnSetVirtualAddressMap (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
    // Convert pointers for Runtime
    EfiConvertPointer(0, (VOID**)&OrgGetVariable);
    EfiConvertPointer(0, (VOID**)&OrgSetVariable);
    // mResultBuffer is static data, doesn't need pointer conversion itself, 
    // but pointers INSIDE it might? No, they are data values (UINT64).
}

EFI_STATUS
EFIAPI
UefiMain (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
    EFI_STATUS Status;

    // Initialize Result Buffer
    ZeroMem(&mResultBuffer, sizeof(NULL_MEMORY));
    mResultBuffer.magic = STEALTH_MAGIC;
    mResultBuffer.status = STATUS_SUCCESS;

    // Create Event for Virtual Address Change
    Status = gBS->CreateEvent(
        EVT_SIGNAL_VIRTUAL_ADDRESS_CHANGE,
        TPL_NOTIFY,
        OnSetVirtualAddressMap,
        NULL,
        &mVirtualAddressChangeEvent
    );

    if (EFI_ERROR(Status)) {
        return Status;
    }

    // Install Hooks
    OrgGetVariable = SystemTable->RuntimeServices->GetVariable;
    OrgSetVariable = SystemTable->RuntimeServices->SetVariable;
    
    SystemTable->RuntimeServices->GetVariable = HookedGetVariable;
    SystemTable->RuntimeServices->SetVariable = HookedSetVariable;

    // Fixup CRC32 of Runtime Services table
    SystemTable->RuntimeServices->Hdr.CRC32 = 0;
    SystemTable->BootServices->CalculateCrc32(
        SystemTable->RuntimeServices,
        SystemTable->RuntimeServices->Hdr.HeaderSize,
        &SystemTable->RuntimeServices->Hdr.CRC32
    );

    return EFI_SUCCESS;
}


