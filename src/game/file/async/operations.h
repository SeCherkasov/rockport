#pragma once
#include "game/file/async/operation.h"
namespace nfs::file {
class FileOperations {
public:
    static FileDeviceWorker* Device(unsigned handle);
    static FileOperation* Find(unsigned handle, FileDeviceWorker* device, int* pending);
    static int Status(unsigned handle);
    static int Wait(unsigned handle);
    static void Cancel(unsigned handle);
    static void OnDone(unsigned handle, FileOperation::Completion* completion);
    static unsigned long long Complete(unsigned handle);
};
}  // namespace nfs::file
