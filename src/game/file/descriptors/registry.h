#pragma once

#include "game/file/descriptors/descriptor.h"

namespace nfs::file {

// A view of the existing process-wide banks, not a new owner of their memory.
// Borrowed records must be fetched again after calls that can change a bank.
class DescriptorRegistry {
public:
    static int Initialize();
    static void Shutdown();
    static unsigned Count();
    static Descriptor& Record(int descriptor);
    static bool IsOpen(int descriptor);
    static bool IsDevice(int descriptor);
    // Changes the native 0x80 flag and returns the previous 0x4000/0x8000 mode.
    static int SetTextMode(int descriptor, int mode);
    // A successful allocation returns with the record's section held.
    static int Allocate();
    static int Lock(int descriptor);
    static void Unlock(int descriptor);
    static int Adopt(unsigned nativeHandle, unsigned flags);
    static int NativeHandle(int descriptor);
    static int BindNativeHandle(int descriptor, int nativeHandle);
    static int ReleaseNativeHandle(int descriptor);

    static int Close(int descriptor);
    static int CloseLocked(int descriptor);
    static int Read(int descriptor, char* buffer, int count);
    static int Write(int descriptor, const char* buffer, unsigned count);
    static int Seek(int descriptor, int distance, unsigned origin);
    static int SeekLocked(int descriptor, int distance, unsigned origin);
    static long long Seek64(int descriptor, long long distance, int origin);
    static long long Seek64Locked(int descriptor, unsigned low, int high, unsigned origin);
    static int Commit(int descriptor);
    static int Length(int descriptor);
    // Changes the length without changing the successful caller's seek position.
    // The caller already holds this descriptor's lock.
    static int ResizeLocked(int descriptor, int length);

private:
    static void InitializeBank(unsigned bank, unsigned char* cursor);
    static bool InitializeInitialBank();
    static int InitializeInheritedDescriptors(unsigned char* inheritedData);
    static int InitializeStandardHandles();
};

}  // namespace nfs::file
