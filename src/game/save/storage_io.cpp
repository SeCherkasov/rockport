#include "game/save/storage_defaults.h"
#include "game/string/byte_string.h"
#include "game/save/storage.h"
#include "game/save/storage_request_token.h"
#include "game/save/storage_consumers.h"
#include "game/save/storage_path.h"
#include "game/save/requests.h"
#include "game/file/descriptors/open.h"
#include "game/file/descriptors/registry.h"
#include "game/file/filesystem/directory.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::video {
void* NFS_THISCALL ClearObject_7f5ac3(void*);
}

namespace nfs::save {
namespace {
constexpr unsigned kHeaderSize = sizeof(SaveFileHeader);
constexpr int kCodeNone=0, kCodeTruncated=7, kCodeCorrupt=8, kCodeNoFile=9;
// Borrow only the two load slots; other callback roles have separate contracts.
struct StorageLoadCallbackOwner;
using RequestBuffers = int NFS_THISCALL(StorageLoadCallbackOwner*, const char*,
                                         int, int, void**, void**);
using AcceptRawBuffer = int NFS_THISCALL(StorageLoadCallbackOwner*, void*);

struct __attribute__((may_alias)) StorageLoadCallbackTable {
    unsigned otherSlots[5];
    RequestBuffers* requestBuffers;
    AcceptRawBuffer* acceptRawBuffer;
};
static_assert(offsetof(StorageLoadCallbackTable, requestBuffers) == 0x14);
static_assert(offsetof(StorageLoadCallbackTable, acceptRawBuffer) == 0x18);

struct __attribute__((may_alias)) StorageLoadCallbackOwner {
    const volatile StorageLoadCallbackTable* volatile table;
};
static_assert(offsetof(StorageLoadCallbackOwner, table) == 0);

enum class LoadBufferMode { Mc02, Raw };

void RequestLoadBuffers(SaveStorageBackend& backend, LoadBufferMode mode,
                        int rawBytes = 0) {
    volatile SaveStorageBackend& state = backend;
    auto* const owner = static_cast<StorageLoadCallbackOwner*>(state.callbackOwner);
    const auto* const table = owner->table;
    const int secondBytes = mode == LoadBufferMode::Raw ? rawBytes : state.header.secondBytes;
    const int firstBytes = mode == LoadBufferMode::Raw ? 0 : state.header.firstBytes;
    state.bufferResult = table->requestBuffers(owner, backend.fileName,
        firstBytes, secondBytes, &backend.firstBuffer, &backend.secondBuffer);
}

int AcceptRawLoad(SaveStorageBackend& backend) {
    volatile SaveStorageBackend& state = backend;
    auto* const owner = static_cast<StorageLoadCallbackOwner*>(state.callbackOwner);
    void* const block = state.secondBuffer;
    const auto* const table = owner->table;
    return table->acceptRawBuffer(owner, block);
}

int ReadDescriptor(int descriptor, void* buffer, int count) { return file::DescriptorRegistry::Read(descriptor, static_cast<char*>(buffer), count); }
int WriteDescriptor(int descriptor, const void* buffer, unsigned count) { return file::DescriptorRegistry::Write(descriptor, static_cast<const char*>(buffer), count); }
void ArmNamed(void* request,int key,unsigned token,int bytes) { static_cast<StorageNamedCommand*>(request)->Initialize(key,reinterpret_cast<const char*>(token),bytes); }
void Fail(SaveStorageBackend* self, int code) {
    self->outcome = 1;
    self->code = code;
}

bool Failed(SaveStorageBackend* self) {
    return self->outcome == 1;
}

int Checksum(SaveStorageBackend*, const void* data, int count) {
    return SaveStorageBackend::Checksum(data, count);
}

bool HeaderMatches(SaveStorageBackend* self) {
    return SaveFileHeaderMatches(self->header, self->fileBytes);
}

void LoadStoredFile(SaveStorageBackend* self) {
    StoragePath path;
    JoinStoragePath(path, self->rootPath, self->directoryName, self->fileName);

    // 0x8000 is the binary flag, 0x180 the mode word the original passes.
    const int file =
    file::DescriptorOpen::Open(path, 0x8000, 0x180);
    self->descriptor = file;
    if (file == -1) {
        self->code = kCodeNoFile;
        self->outcome = 1;
        return;
    }

    const int length = file::DescriptorRegistry::Length(file);
    self->fileBytes = length;
    if (length == -1) {
        Fail(self, kCodeTruncated);
    }

    if (self->rawLoad == 0) {
        bool read = true;
        if (!Failed(self)) {
            const int got = ReadDescriptor(
                file, reinterpret_cast<char*>(&self->header), static_cast<int>(kHeaderSize));
            if (got != static_cast<int>(kHeaderSize)) {
                self->code = kCodeTruncated;
                self->outcome = 1;
                read = false;
            }
        }
        if (read && !HeaderMatches(self)) {
            self->code = kCodeCorrupt;
            self->outcome = 1;
        }

        if (self->firstBuffer == nullptr &&
            self->secondBuffer == nullptr) {
            RequestLoadBuffers(*self, LoadBufferMode::Mc02);
        }
        // The owner answers 0 when it handed the buffers over and 1 when it
        // would not: 0x005192F0 fills both pointers and leaves by `xor eax,eax`,
        // and both of its refusals leave by `mov eax,1`. So the failure arm is
        // the one where +0x138 IS one -- `jne` at 0x007F543E jumps past it.
        if (self->bufferResult == 1) {
            Fail(self, kCodeCorrupt);
        }

        if (!Failed(self)) {
            const int first = self->header.firstBytes;
            void* const firstBuffer = self->firstBuffer;
            if (first != 0 && firstBuffer != nullptr) {
                const int got = ReadDescriptor(
                    file, firstBuffer, first);
                if (self->header.firstBytes != got) {
                    Fail(self, kCodeTruncated);
                }
            }

            if (!Failed(self) && self->header.secondBytes != 0 &&
                self->secondBuffer != nullptr) {
                // Nothing was read into the first block, so the file has to be
                // wound past it by hand; the answer is counted from the head
                // of the file, header included.
                if (self->firstBuffer == nullptr) {
                    const int at = file::DescriptorRegistry::Seek(
                        file, self->header.firstBytes, 1);
                    if (static_cast<int>(static_cast<unsigned>(self->header.firstBytes) + kHeaderSize) !=
                        at) {
                        Fail(self, kCodeTruncated);
                    }
                }
                if (!Failed(self)) {
                    const int got = ReadDescriptor(
                        file, self->secondBuffer, self->header.secondBytes);
                    if (self->header.secondBytes != got) {
                        Fail(self, kCodeTruncated);
                    }
                }
            }
        }

        file::DescriptorRegistry::Close(file);
        self->descriptor = 0;
    } else {
        // The whole file in one block, and no header to go by. This arm never
        // closes the file, which is how the original leaves it.
        if (self->secondBuffer == nullptr) {
            RequestLoadBuffers(*self, LoadBufferMode::Raw, length);
        }
        // Same polarity as above; `jne` at 0x007F5569 jumps past the failure.
        if (self->bufferResult == 1) {
            Fail(self, kCodeCorrupt);
        }
        if (Failed(self)) {
            return;
        }

        const int got = ReadDescriptor(
            file, self->secondBuffer, self->fileBytes);
        if (self->fileBytes != got) {
            self->code = kCodeTruncated;
            self->outcome = 1;
        }
    }

    if (Failed(self)) {
        return;
    }

    if (self->rawLoad != 0) {
        if (AcceptRawLoad(*self) != 0) {
            Fail(self, kCodeCorrupt);
            return;
        }
        self->outcome = 0;
        self->code = kCodeNone;
        return;
    }

    if (!HeaderMatches(self)) {
        Fail(self, kCodeCorrupt);
        return;
    }

    void* const firstBuffer = self->firstBuffer;
    if (firstBuffer != nullptr &&
        self->header.firstChecksum !=
        Checksum(self, firstBuffer, self->header.firstBytes)) {
        Fail(self, kCodeCorrupt);
    }

    void* const secondBuffer = self->secondBuffer;
    if (secondBuffer != nullptr &&
        self->header.secondChecksum !=
        Checksum(self, secondBuffer, self->header.secondBytes)) {
        Fail(self, kCodeCorrupt);
    }

    // Both stores are unconditional in the image, and they undo the two checks
    // above them.
    self->outcome = 0;
    self->code = kCodeNone;
}
void RemoveOneEntry(SaveStorageBackend* self, bool& removed) {

    // The name is taken only from the second entry on, and only when the
    // listing holds more than one. Both tests are unsigned.
    if (self->nameCount >= 2u && self->nameIndex >= 1u) {
        FillWords(self->fileName, 0u, 8u);
        ::nfs::str::bytes::CopyPadded(
            self->fileName,
            self->names[self->nameIndex], 0x1fu);
    }
    self->nameIndex += 1u;

    StoragePath pattern;
    JoinStoragePath(pattern, self->rootPath, self->fileName,
                    DefaultSaveSearchPatternSlot());

    self->busy = 0;
    self->files.Reset();
    self->files.Advance(pattern);

    if (self->files.status == kCodeNoFile) {
        self->code = kCodeNoFile;
        self->busy = 1;
        return;
    }

    // 0x007F58B3: the walk stops on the first failure and on the first state
    // that is not nought -- the end of the listing.
    while (self->outcome != 1) {
        if (self->files.status != 0) {
            break;
        }

        if (self->files.isDirectory == 0) {
            StoragePath path;
            JoinStoragePath(path, self->rootPath, self->fileName, self->files.entry.name);
            if (file::DirectoryService::RemoveFile(path) != 0) {
                Fail(self, kCodeTruncated);
            } else {
                removed = true;
            }
        }

        self->files.Advance(pattern);
    }

    if (self->outcome != 1) {
        StoragePath folder;
        JoinStoragePath(folder, self->rootPath, self->fileName);
        if (file::DirectoryService::Remove(folder) != 0) {
            Fail(self, kCodeTruncated);
        } else {
            removed = true;
        }
    }

    self->busy = 1;
}

void RemoveListedFiles(SaveStorageBackend* self) {
    bool removed = false;

    while (self->nameCount > self->nameIndex) {
        RemoveOneEntry(self, removed);
    }

    // 0x007F592B. Written with the original's own branches: the pair is
    // cleared on the two paths that reach 0x007F594D and set to 1 and 9 on the
    // two that reach 0x007F595D.
    bool clear;
    if (self->outcome == 1 || !removed) {
        clear = self->code == kCodeNoFile && removed;
    } else {
        clear = true;
    }

    if (clear) {
        self->outcome = kCodeNone;
        self->code = kCodeNone;
    } else {
        self->outcome = 1;
        self->code = kCodeNoFile;
    }

    self->step = 0x16u;
}
}  // namespace

void SaveStorageBackend::ProcessLoad() {
    auto* const self = this;
    const unsigned step = self->step;

    if (step == 0x0fu) {
        LoadStoredFile(self);
        self->step = 0x10u;
        return;
    }

    if (step == 0x10u) {
        // 104 bytes, the size 0x007F5AC3 clears; the request handed on is the
        // address four bytes into it.
        unsigned char request[0x68];
        video::ClearObject_7f5ac3(request);

        const int mode = self->outcome;
        if (mode == 0) {
            reinterpret_cast<StorageNamedCommand*>(request)->Initialize(0xa, 5);
        } else if (mode == 1) {
            ArmNamed(
                request, 0xb, SaveRequestToken<int>(), 5);
        }

        self->deviceAnswer = 0;
        self->QueryDeviceState(request + 4);
        self->step = 0x11u;
        return;
    }

    if (step == 0x11u) {
        if (self->deviceAnswer == 1) {
            self->step = 0x12u;
        }
        return;
    }

    if (step == 0x12u) {
        auto* const listener = self->requests;
        self->operation = 0;
        self->step = 0;
        SaveRequestToken<int>() = 0;
        listener->Complete(self->outcome, self->code,
            self->fileName);
    }
}

void SaveStorageBackend::ProcessSave() {
    auto* const self = this;
    StoragePath path;
    unsigned char request[0x68];
    switch (self->step) {
        case 0x9: {
            // 0x007F51A7..0x007F5250.
            JoinStoragePath(path, self->rootPath, self->fileName);
            unsigned char found = 0;
            self->files.Reset();
            self->files.Advance(path);
            while (self->files.status == 0) {
                if (self->files.isDirectory == 1) {
                    found = 1;
                }
                self->files.Advance(path);
                if (found != 0) {
                    break;
                }
            }
            if (found == 0) {
                self->step = 0xb;
                return;
            }
            video::ClearObject_7f5ac3(request);
            reinterpret_cast<StorageNamedCommand*>(request)->Initialize(7, 0x304);
            self->QueryDeviceState(request + 4);
            self->step = 0xa;
            return;
        }
        case 0xa: {
            // 0x007F517A..0x007F5183, 0x007F5191.
            const int answer = self->deviceAnswer;
            if (answer == 1) {
                self->code = 0;
                self->outcome = 2;
                self->step = 0xe;
            } else if (answer == 2) {
                self->step = 0xb;
            }
            return;
        }
        case 0xb: {
            // 0x007F4FE0..0x007F5178.
            if (self->writeEnabled == 0) {
                self->outcome = 0;
                self->code = 0;
                self->step = 0xe;
                return;
            }
            char* const name = self->fileName;
            JoinStoragePath(path, self->rootPath, name);
            file::DirectoryService::Create(path);
            JoinStoragePath(path, self->rootPath, name, name);
            self->busy = 0;
            const int handle =
            file::DescriptorOpen::Open(path, 0x8301, 0x180);
            self->descriptor = handle;
            if (handle == -1) {
                Fail(self, 7);
            } else {
                if (WriteDescriptor(
                    handle, reinterpret_cast<char*>(&self->header), kHeaderSize) !=
                    static_cast<int>(kHeaderSize)) {
                    Fail(self, 7);
                }
                // 0x007F50B0..0x007F5134: the two blocks.
                if (self->header.firstBytes != 0 &&
                    self->firstBuffer != nullptr &&
                    self->outcome != 1) {
                    if (self->header.firstBytes !=
                        WriteDescriptor(
                        self->descriptor, self->firstBuffer,
                        self->header.firstBytes)) {
                        Fail(self, 7);
                    }
                }
                if (self->header.secondBytes != 0 &&
                    self->secondBuffer != nullptr &&
                    self->outcome != 1) {
                    if (self->header.secondBytes !=
                        WriteDescriptor(
                        self->descriptor, self->secondBuffer,
                        self->header.secondBytes)) {
                        Fail(self, 7);
                    }
                }
                file::DescriptorRegistry::Close(self->descriptor);
                self->descriptor = 0;
                self->outcome = 0;
                self->code = 0;
            }
            self->busy = 1;
            self->step = 0xc;
            return;
        }
        case 0xc: {
            // 0x007F4F8E..0x007F4FDB.
            video::ClearObject_7f5ac3(request);
            const int outcome = self->outcome;
            if (outcome == 0) {
                reinterpret_cast<StorageNamedCommand*>(request)->Initialize(8, 5);
            } else if (outcome == 1) {
                ArmNamed(
                    request, 9, SaveRequestToken<int>(), 5);
            }
            self->deviceAnswer = 0;
            self->QueryDeviceState(request + 4);
            self->step = 0xd;
            return;
        }
        case 0xd:
        // 0x007F4F78.
        if (self->deviceAnswer == 1) {
            self->step = 0xe;
        }
        return;
        case 0xe:
        // 0x007F4F46..0x007F4F73.
        self->operation = 0;
        self->step = 0;
        SaveRequestToken<int>() = 0;
        self->ReleaseOwner();
        self->requests->Complete( self->outcome,
            self->code, self->fileName);
        return;
        default:
        return;
    }
}

void SaveStorageBackend::ProcessDelete() {
    auto* const self = this;
    const unsigned step = self->step;

    if (step == 0x13u) {
        // 104 bytes, the size 0x007F5AC3 clears; the request handed on is the
        // address four bytes into it.
        unsigned char request[0x68];
        video::ClearObject_7f5ac3(request);
        ArmNamed(
            request, 0xc, SaveRequestToken<int>(), 0x304);
        self->QueryDeviceState(request + 4);
        self->step = 0x14u;
        return;
    }

    if (step == 0x14u) {
        const int answer = self->deviceAnswer;
        if (answer == 1) {
            self->code = kCodeNone;
            self->outcome = 2;
            self->step = 0x18u;
        } else if (answer == 2) {
            self->step = 0x15u;
        }
        return;
    }

    if (step == 0x15u) {
        RemoveListedFiles(self);
        return;
    }

    if (step == 0x16u) {
        unsigned char request[0x68];
        video::ClearObject_7f5ac3(request);

        const int mode = self->outcome;
        if (mode == 0) {
            reinterpret_cast<StorageNamedCommand*>(request)->Initialize(0xd, 5);
        } else if (mode == 1) {
            ArmNamed(
                request, 0xe, SaveRequestToken<int>(), 5);
        }

        self->deviceAnswer = 0;
        self->QueryDeviceState(request + 4);
        self->step = 0x17u;
        return;
    }

    if (step == 0x17u) {
        if (self->deviceAnswer == 1) {
            self->step = 0x18u;
        }
        return;
    }

    if (step == 0x18u) {
        self->operation = 0;
        self->step = 0;
        SaveRequestToken<int>() = 0;

        // The object is still in ecx where the door left it; MSVC carries it
        // that far and the call takes it there.
        self->ReleaseOwner();

        self->requests->Complete( self->outcome, self->code,
            self->fileName);
    }
}
}  // namespace nfs::save
