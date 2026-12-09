#include "game/lua/state/call_frame_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void Throw_606980(void* state, int code);
void RunError_613880(void* state, const char* format, ...);

namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
}  // namespace

// 60AE50: slot counts and distances use native signed, wrapping arithmetic;
// the final frame-top comparison is an unsigned address comparison.
int CallFrameStorage::EnsureValueRoom(ValueStack* state, int extra) {
    asm volatile("" : "+r"(state), "+r"(extra) :: "memory");
    ThreadStorage& storage = ThreadStorage::Of(state);
    Value* const initialTop = storage.top;
    Value* const base = storage.base;
    const int used = Signed(Bits(initialTop) - Bits(base)) >> 3;
    const int requested = Signed(static_cast<unsigned>(used) +
                                 static_cast<unsigned>(extra));
    if (requested > 0x800) {
        return 0;
    }

    Value* const limit = storage.lastValue;
    const unsigned bytes = static_cast<unsigned>(extra) * 8u;
    if (Signed(Bits(limit) - Bits(initialTop)) <= Signed(bytes)) {
        GrowValues(state, extra);
    }

    // Growth may relocate both the values and the active call record.
    Value* const top = storage.top;
    CallFrame* const frame = storage.current;
    Value* const frameTop = frame->top;
    const unsigned wanted = Bits(top) + bytes;
    if (Bits(frameTop) < wanted) {
        frame->top = reinterpret_cast<Value*>(wanted);
    }
    return 1;
}

// 606BE0: the first unsigned halfword is held through the resize; the second
// threshold deliberately reads the newly published capacity after it.
void CallFrameStorage::GrowFrames(ValueStack* state) {
    asm volatile("" : "+r"(state) :: "memory");
    ThreadStorage& storage = ThreadStorage::Of(state);
    const unsigned short count = storage.frameCapacity;
    if (count > 0x1000u) {
        Throw_606980(state, 5);
    }
    ResizeFrames(state, static_cast<int>(count) * 2);
    if (storage.frameCapacity > 0x1000u) {
        RunError_613880(state,
                       reinterpret_cast<const char*>(NFS_AT(rdata_008A3F1C)));
    }
}

}  // namespace nfs::lua
