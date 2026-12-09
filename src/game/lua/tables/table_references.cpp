#include "game/lua/tables/raw_table_operations.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/tables/table_length.h"
#include "game/lua/input/parser_value_workspace.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

static void CopyValue615970(unsigned char* to, const unsigned char* from) {
    At<unsigned>(to, 0x0) = At<unsigned>(const_cast<unsigned char*>(from), 0);
    At<unsigned>(to, 0x4) = At<unsigned>(const_cast<unsigned char*>(from), 4);
}

// Preserve the existing float argument store and CRT x87 truncation packet.
static int TruncateThroughCrt6165a0(float value) {
    int low;
    void (*const target)() = ::nfs::math::LoadX87TruncationEntry();
    __asm__ volatile("flds %1\n\t"
                     "call *%2"
                     : "=a"(low)
                     : "m"(value), "r"(target)
                     : "edx", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return low;
}

// A borrowed raw-table operation: slot one is the free-list head, and the
// original top value stays on the VM stack until the final indexed store.
// No cleanup object crosses the VM's error paths.
class ReferenceCreation {
public:
    ReferenceCreation(ValueStack* input, int index) : state(input), table(index) {}

    bool PrepareTarget() {
        if (table <= 0 && table > -10000) {
            table += ((At<int>(state, 0x8) - At<int>(state, 0xc)) >> 3) + 1;
        }
        top = At<unsigned char*>(state, 0x8);
        const unsigned lastAddress = reinterpret_cast<unsigned>(top) - 8;
        if (lastAddress != 0 &&
            At<unsigned>(reinterpret_cast<void*>(lastAddress), 0x0) == 0) {
            At<unsigned>(state, 0x8) = lastAddress;
            return false;
        }

        return true;
    }

    int ReadFreeHead() {
        void* const holder =
            table > 0 ? At<unsigned char*>(state, 0xc) + (table - 1) * 8
                      : reinterpret_cast<void*>(static_cast<ValueStack*>(state)->PseudoIndex(table));
        const unsigned char* const head = reinterpret_cast<unsigned char*>(
            TableKeyLookup::FindInteger(
                static_cast<TableStorage*>(At<void*>(holder, 0x4)), 1));
        CopyValue615970(top, head);
        ::nfs::StoreWord<unsigned char*>(state, 0x8,
            At<unsigned char*>(state, 0x8) + 8);

        const unsigned valueAddress = At<unsigned>(state, 0x8) - 8;
        void* value = reinterpret_cast<void*>(valueAddress);
        Value spare;
        float number;
        if (valueAddress == 0) {
            number = NFS_OBJ(sharedFloatZero);
        } else {
            if (At<unsigned>(value, 0x0) != 3) {
                value = ParserValueWorkspace::ResolveNumber(static_cast<Value*>(value), &spare);
            }
            number = value != nullptr ? At<float>(value, 0x4)
                                      : NFS_OBJ(sharedFloatZero);
        }
        int ref = TruncateThroughCrt6165a0(number);
        At<unsigned char*>(state, 0x8) = At<unsigned char*>(state, 0x8) - 8;

        return ref;
    }

    int ReserveSlot(int ref) {
        if (ref != 0) {
            RawTableOperations::PushInteger(static_cast<ValueStack*>(state), table, ref);
            RawTableOperations::SetInteger(static_cast<ValueStack*>(state), table, 1);
        } else {
            ref = TableLength::Get(static_cast<ValueStack*>(state), table);
            if (ref < 2) {
                ref = 2;
            }
            ++ref;
            TableLength::Set(static_cast<ValueStack*>(state), table, ref);
        }
        return ref;
    }

    int StoreValue(int ref) {
        RawTableOperations::SetInteger(static_cast<ValueStack*>(state), table, ref);
        return ref;
    }

private:
    void* state;
    int table;
    unsigned char* top;
};

}  // namespace

// 0x006165A0, luaL_ref: cdecl2, full signed reference in EAX, plain RET.
int RawTableOperations::CreateReference(ValueStack* state, int table) {
    ReferenceCreation creation{state, table};
    if (!creation.PrepareTarget()) { return -1; }
    const int free = creation.ReadFreeHead();
    const int ref = creation.ReserveSlot(free);
    return creation.StoreValue(ref);
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006165a0, nfs::lua::RawTableOperations::CreateReference);
NFS_DIAGNOSTIC_CODE(0x006165a0, nfs::lua::RawTableOperations::CreateReference);
