#pragma once
#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/BaseMemoryLib.h>

BOOLEAN ReadProcessMemory(UINT32 Pid, UINT64 Address, VOID* Buffer, UINT64 Size);
BOOLEAN WriteProcessMemory(UINT32 Pid, UINT64 Address, VOID* Buffer, UINT64 Size);
UINT64  GetModuleBase(UINT32 Pid, CHAR8* ModuleName);

BOOLEAN ReadPhysical(UINT64 Address, VOID* Buffer, UINT64 Size);
BOOLEAN WritePhysical(UINT64 Address, VOID* Buffer, UINT64 Size);
