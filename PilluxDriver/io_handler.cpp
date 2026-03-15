#include "io_handler.h"
#include "process.h"
#include "memory.h"

NTSTATUS CreateCloseClient(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

NTSTATUS DeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    
    NTSTATUS status = STATUS_SUCCESS;
    PIO_STACK_LOCATION stack = IoGetCurrentIrpStackLocation(Irp);
    ULONG controlCode = stack->Parameters.DeviceIoControl.IoControlCode;
    PVOID buffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG inSize = stack->Parameters.DeviceIoControl.InputBufferLength;
    ULONG outSize = stack->Parameters.DeviceIoControl.OutputBufferLength;
    ULONG_PTR bytesIO = 0;

    if (!buffer) {
        status = STATUS_INVALID_PARAMETER;
        goto End;
    }

    switch (controlCode) {
        case IOCTL_ATTACH:
            if (inSize >= sizeof(ATTACH_REQUEST)) status = ProcessAttach((PATTACH_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_GET_PID:
            if (inSize >= sizeof(GET_PID_REQUEST) && outSize >= sizeof(GET_PID_REQUEST)) status = ProcessGetPid((PGET_PID_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_GET_MODULE_BASE:
            if (inSize >= sizeof(MODULE_BASE_REQUEST) && outSize >= sizeof(MODULE_BASE_REQUEST))  status = ProcessGetModuleBase((PMODULE_BASE_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_READ_MEMORY:
            if (inSize >= sizeof(MEMORY_READ_REQUEST)) status = MemoryRead((PMEMORY_READ_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_WRITE_MEMORY:
            if (inSize >= sizeof(MEMORY_WRITE_REQUEST)) status = MemoryWrite((PMEMORY_WRITE_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_BATCH_READ:
            status = MemoryBatchRead((PBATCH_READ_REQUEST)buffer, inSize, &bytesIO);
            break;

        case IOCTL_PROTECT_MEMORY:
            if (inSize >= sizeof(MEMORY_PROTECT_REQUEST)) status = MemoryProtect((PMEMORY_PROTECT_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_ALLOC_MEMORY:
            if (inSize >= sizeof(MEMORY_ALLOC_REQUEST)) status = MemoryAlloc((PMEMORY_ALLOC_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        case IOCTL_FREE_MEMORY:
            if (inSize >= sizeof(MEMORY_FREE_REQUEST)) status = MemoryFree((PMEMORY_FREE_REQUEST)buffer, &bytesIO);
            else status = STATUS_INVALID_PARAMETER;
            break;

        default:
            status = STATUS_INVALID_DEVICE_REQUEST;
            break;
    }

End:
    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = bytesIO;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}