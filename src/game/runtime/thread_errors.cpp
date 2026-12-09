#include "game/runtime/thread_errors.h"
#include "game/runtime/thread_record.h"
#include "core/hook.h"
#include "core/opaque.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
struct SystemErrorMapping {
    unsigned systemCode;
    unsigned errorNumber;
};
static_assert(sizeof(SystemErrorMapping) == 8);
static_assert(offsetof(SystemErrorMapping, errorNumber) == 4);
constexpr unsigned kSystemErrorMappingCount = 45;

// Keep the original ordering: system code 6 occurs twice and the first match wins.
constexpr SystemErrorMapping kSystemErrorMappings[] = {
    {0x01u, 0x16u}, {0x02u, 0x02u}, {0x03u, 0x02u},
    {0x04u, 0x18u}, {0x05u, 0x0du}, {0x06u, 0x09u},
    {0x07u, 0x0cu}, {0x08u, 0x0cu}, {0x09u, 0x0cu},
    {0x0au, 0x07u}, {0x0bu, 0x08u}, {0x0cu, 0x16u},
    {0x0du, 0x16u}, {0x0fu, 0x02u}, {0x10u, 0x0du},
    {0x11u, 0x12u}, {0x12u, 0x02u}, {0x21u, 0x0du},
    {0x35u, 0x02u}, {0x41u, 0x0du}, {0x43u, 0x02u},
    {0x50u, 0x11u}, {0x52u, 0x0du}, {0x53u, 0x0du},
    {0x57u, 0x16u}, {0x59u, 0x0bu}, {0x6cu, 0x0du},
    {0x6du, 0x20u}, {0x70u, 0x1cu}, {0x72u, 0x09u},
    {0x06u, 0x16u}, {0x80u, 0x0au}, {0x81u, 0x0au},
    {0x82u, 0x09u}, {0x83u, 0x16u}, {0x84u, 0x0du},
    {0x91u, 0x29u}, {0x9eu, 0x0du}, {0xa1u, 0x02u},
    {0xa4u, 0x0bu}, {0xa7u, 0x0du}, {0xb7u, 0x11u},
    {0xceu, 0x02u}, {0xd7u, 0x0bu}, {0x718u, 0x0cu},
};
static_assert(sizeof(kSystemErrorMappings) == kSystemErrorMappingCount * sizeof(SystemErrorMapping));

const SystemErrorMapping* SystemErrorMappings() {
    return kSystemErrorMappings;
}

ThreadRecord& CurrentRecord() {
    return *ThreadRecord::Current();
}
}
int& ThreadErrors::Number() { return CurrentRecord().errorNumber; }
unsigned& ThreadErrors::SystemCode() { return CurrentRecord().systemError; }

// 0x007CB1D0. Preserve the two separate thread-record acquisitions and the
// unsigned lookup/range rules used by the game's error-number ABI.
void ThreadErrors::RecordSystemError(unsigned code) {
    SystemCode() = code;
    const SystemErrorMapping* const mappings = SystemErrorMappings();
    for (unsigned index = 0; index < kSystemErrorMappingCount; ++index) {
        const SystemErrorMapping& mapping = mappings[index];
        if (code == mapping.systemCode) {
            int& errorNumber = Number();
            errorNumber = static_cast<int>(mapping.errorNumber);
            return;
        }
    }
    unsigned answer;
    if (code >= 0x13u && code <= 0x24u) answer = 0xdu;
    else if (code >= 0xbcu && code <= 0xcau) answer = 0x8u;
    else answer = 0x16u;
    Number() = static_cast<int>(answer);
}
}
namespace nfs::runtime {
int* LegacyErrorNumber() { return &ThreadErrors::Number(); }
unsigned* LegacySystemError() { return &ThreadErrors::SystemCode(); }
}
NFS_BIND_CODE(0x007cb1d0, nfs::runtime::ThreadErrors::RecordSystemError);
NFS_DIAGNOSTIC_CODE(0x007cb1d0, nfs::runtime::ThreadErrors::RecordSystemError);
NFS_BIND_CODE(0x007cb270, nfs::runtime::LegacyErrorNumber);
NFS_DIAGNOSTIC_CODE(0x007cb270, nfs::runtime::LegacyErrorNumber);
NFS_BIND_CODE(0x007cb280, nfs::runtime::LegacySystemError);
NFS_DIAGNOSTIC_CODE(0x007cb280, nfs::runtime::LegacySystemError);
