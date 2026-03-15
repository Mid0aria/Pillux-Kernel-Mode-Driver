#pragma once
#include "globals.h"

NTSTATUS CreateCloseClient(PDEVICE_OBJECT DeviceObject, PIRP Irp);
NTSTATUS DeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp);