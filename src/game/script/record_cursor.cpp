#include "game/script/speedscript.h"
#include "game/string/string.h"
#include "core/hook.h"

namespace nfs::script {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x00461F40: skip a run marker once, then consume the reached event.
// The original unchecked landing and signed limit/cursor arithmetic remain.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SpeedScript::TakeNextEvent(void* self) {
    auto* const obj = static_cast<SpeedScript*>(self);
    const int limit = At<int>(self, 0x154);
    if (obj->field_160 >= limit) return nullptr;
    char* const base = At<char*>(self, 0x15c);
    char* entry = base + obj->field_160 * 0xc;
    if (entry == nullptr) return nullptr;
    if (At<unsigned char>(entry, 0x1) == 0) {
        const unsigned run = At<unsigned short>(entry, 0x2);
        const int moved = obj->field_160 + static_cast<int>(run);
        obj->field_160 = moved;
        if (moved >= limit) return nullptr;
        entry = base + moved * 0xc;
        if (entry == nullptr) return nullptr;
    }
    obj->field_160 = obj->field_160 + 1;
    const unsigned kind = At<unsigned char>(entry, 0x0) + 1u;
    return At<char*>(self, kind * 0x54u) + At<unsigned>(entry, 0x4);
}

// 0x00461FB0: scan from the held cursor/base/bound, publishing each advance
// before comparing the resolved text. A skip marker can land on any record.
__attribute__((force_align_arg_pointer))
const char* NFS_THISCALL SpeedScript::FindNextCommand(void* self, const char* name) {
    auto* const script = static_cast<::nfs::script::SpeedScript*>(self);
    const int bound = script->field_154;
    int index = script->field_160;
    unsigned char* const base = At<unsigned char*>(self, 0x15c);

    while (index < bound) {
        unsigned char* record = base + index * 12;
        if (record == nullptr) {
            return nullptr;
        }

        if (record[1] == 0) {
            const unsigned short delta =
                *reinterpret_cast<unsigned short*>(record + 2);
            index = index + delta;
            script->field_160 = index;
            if (index >= bound) {
                return nullptr;
            }
            record = base + index * 12;
            if (record == nullptr) {
                return nullptr;
            }
        }
        ++index;
        script->field_160 = index;

        const unsigned slot = (static_cast<unsigned>(record[0]) + 1u) * 0x54u;
        const char* const candidate =
            At<char*>(self, slot) + *reinterpret_cast<unsigned*>(record + 4);

        // `add edi,[eax+0x4]; je` -- the sum, not either half, decides. A
        // zero base with a zero offset leaves the walk here rather than
        // handing bStrICmp a null pointer.
        if (candidate == nullptr) {
            return nullptr;
        }

        if (nfs::str::CompareNoCase(candidate, name) == 0) {
            return candidate;
        }
    }
    return nullptr;
}

// 0x00462060: the current record must exist and its second byte must be zero.
// Full signed EAX 0/1, not a bool-return declaration.
__attribute__((force_align_arg_pointer))
int NFS_THISCALL SpeedScript::HasNextArgument(void* self) {
    auto* const script = static_cast<::nfs::script::SpeedScript*>(self);
    const int index = script->field_160;
    if (index >= script->field_154) {
        return 0;
    }
    unsigned char* const record =
        At<unsigned char*>(self, 0x15c) + static_cast<unsigned>(index) * 12u;
    if (record == nullptr) {
        return 0;
    }
    if (At<unsigned char>(record, 0x1) != 0) {
        return 0;
    }
    return 1;
}

}  // namespace nfs::script

NFS_BIND_CODE(0x00461f40, nfs::script::SpeedScript::TakeNextEvent);
NFS_DIAGNOSTIC_CODE(0x00461f40, nfs::script::SpeedScript::TakeNextEvent);
NFS_BIND_CODE(0x00461fb0, nfs::script::SpeedScript::FindNextCommand);
NFS_DIAGNOSTIC_CODE(0x00461fb0, nfs::script::SpeedScript::FindNextCommand);
NFS_BIND_CODE(0x00462060, nfs::script::SpeedScript::HasNextArgument);
NFS_DIAGNOSTIC_CODE(0x00462060, nfs::script::SpeedScript::HasNextArgument);
