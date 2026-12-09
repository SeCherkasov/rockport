#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/protect/original_data/objects.h"
#include "core/opaque.h"
#include "core/original.h"

// Choosing a key pair: twenty-nine copies of nine instructions.
//
// Each one picks one of four entries from each of two adjacent tables and hands
// both back through pointers. The index is two bits of something that differs
// between runs, and the three variants differ only in where those bits come
// from — the stack pointer, the frame pointer, or the cycle counter. The same
// three sources as the seed functions in seeds.cpp, and for the same reason:
// the choice has to be unpredictable from inside the process, and nothing else
// is asked of it.
//
// The two tables are always sixteen bytes apart, which is the size of one of
// them: four words each, laid out one after the other. The first table's entry
// goes to the first pointer and the second's to the second, and the second
// value is also what comes back in eax.
//
// Every one of them opens with a four-byte slot on the stack and a store of
// zero into it that is immediately overwritten. The zero is dead in all
// twenty-nine.

namespace nfs::protect {
namespace {

template <auto First, auto Second>
unsigned Spread(unsigned seed, unsigned* first, unsigned* second) {
    const unsigned index = seed & 3;
    // Behind a barrier each table keeps its own address: left bare, GCC folds
    // it into the start of the data run plus a shifted index, an address the
    // original never names.
    *first = ::nfs::OpaqueAt<const unsigned>(First.Address())[index];
    const unsigned value = ::nfs::OpaqueAt<const unsigned>(Second.Address())[index];
    *second = value;
    return value;
}

}  // namespace

// The stack pointer, which is the address of the slot itself.
template <auto First, auto Second>
unsigned PickPairFromStack(unsigned* first, unsigned* second) {
    unsigned slot = 0;
    slot = reinterpret_cast<unsigned>(&slot);
    return Spread<First, Second>(slot, first, second);
}

// The frame pointer as it stood on entry.
template <auto First, auto Second>
unsigned PickPairFromFrame(unsigned* first, unsigned* second) {
    unsigned slot = 0;
    slot = reinterpret_cast<unsigned>(__builtin_frame_address(0));
    return Spread<First, Second>(slot, first, second);
}

// The cycle counter, low half.
template <auto First, auto Second>
unsigned PickPairFromCounter(unsigned* first, unsigned* second) {
    unsigned slot = 0;
    slot = static_cast<unsigned>(__builtin_ia32_rdtsc());
    return Spread<First, Second>(slot, first, second);
}

}  // namespace nfs::protect

// от указателя стека — 12.
NFS_BIND_CODE(0x005eab80, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F5BB8), NFS_COPY_LOCATION(data_008F5BA8)>);
NFS_DIAGNOSTIC_CODE(0x005eab80, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F5BB8), NFS_COPY_LOCATION(data_008F5BA8)>);
NFS_BIND_CODE(0x005eac40, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F5BD8), NFS_COPY_LOCATION(data_008F5BC8)>);
NFS_DIAGNOSTIC_CODE(0x005eac40, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F5BD8), NFS_COPY_LOCATION(data_008F5BC8)>);
NFS_BIND_CODE(0x0065e2f0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F85B8), NFS_COPY_LOCATION(data_008F85A8)>);
NFS_DIAGNOSTIC_CODE(0x0065e2f0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F85B8), NFS_COPY_LOCATION(data_008F85A8)>);
NFS_BIND_CODE(0x0065e380, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F8618), NFS_COPY_LOCATION(data_008F8608)>);
NFS_DIAGNOSTIC_CODE(0x0065e380, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_008F8618), NFS_COPY_LOCATION(data_008F8608)>);
NFS_BIND_CODE(0x006dd7b0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901994), NFS_COPY_LOCATION(data_00901984)>);
NFS_DIAGNOSTIC_CODE(0x006dd7b0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901994), NFS_COPY_LOCATION(data_00901984)>);
NFS_BIND_CODE(0x006dd7e0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_009019B4), NFS_COPY_LOCATION(data_009019A4)>);
NFS_DIAGNOSTIC_CODE(0x006dd7e0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_009019B4), NFS_COPY_LOCATION(data_009019A4)>);
NFS_BIND_CODE(0x006dd870, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A14), NFS_COPY_LOCATION(data_00901A04)>);
NFS_DIAGNOSTIC_CODE(0x006dd870, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A14), NFS_COPY_LOCATION(data_00901A04)>);
NFS_BIND_CODE(0x006dd8a0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A34), NFS_COPY_LOCATION(data_00901A24)>);
NFS_DIAGNOSTIC_CODE(0x006dd8a0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A34), NFS_COPY_LOCATION(data_00901A24)>);
NFS_BIND_CODE(0x006dd8d0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A54), NFS_COPY_LOCATION(data_00901A44)>);
NFS_DIAGNOSTIC_CODE(0x006dd8d0, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A54), NFS_COPY_LOCATION(data_00901A44)>);
NFS_BIND_CODE(0x006dd900, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A74), NFS_COPY_LOCATION(data_00901A64)>);
NFS_DIAGNOSTIC_CODE(0x006dd900, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_00901A74), NFS_COPY_LOCATION(data_00901A64)>);
NFS_BIND_CODE(0x007b9e40, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_009061FC), NFS_COPY_LOCATION(data_009061EC)>);
NFS_DIAGNOSTIC_CODE(0x007b9e40, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_009061FC), NFS_COPY_LOCATION(data_009061EC)>);
NFS_BIND_CODE(0x007b9e70, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_0090621C), NFS_COPY_LOCATION(data_0090620C)>);
NFS_DIAGNOSTIC_CODE(0x007b9e70, nfs::protect::PickPairFromStack<NFS_COPY_LOCATION(data_0090621C), NFS_COPY_LOCATION(data_0090620C)>);

// от кадра — 6.
NFS_BIND_CODE(0x00594730, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F5620), NFS_COPY_LOCATION(data_008F5610)>);
NFS_DIAGNOSTIC_CODE(0x00594730, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F5620), NFS_COPY_LOCATION(data_008F5610)>);
NFS_BIND_CODE(0x005eaca0, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F5C18), NFS_COPY_LOCATION(data_008F5C08)>);
NFS_DIAGNOSTIC_CODE(0x005eaca0, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F5C18), NFS_COPY_LOCATION(data_008F5C08)>);
NFS_BIND_CODE(0x0065e350, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F85F8), NFS_COPY_LOCATION(data_008F85E8)>);
NFS_DIAGNOSTIC_CODE(0x0065e350, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F85F8), NFS_COPY_LOCATION(data_008F85E8)>);
NFS_BIND_CODE(0x0065e410, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F8678), NFS_COPY_LOCATION(data_008F8668)>);
NFS_DIAGNOSTIC_CODE(0x0065e410, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_008F8678), NFS_COPY_LOCATION(data_008F8668)>);
NFS_BIND_CODE(0x006dd750, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_00901954), NFS_COPY_LOCATION(data_00901944)>);
NFS_DIAGNOSTIC_CODE(0x006dd750, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_00901954), NFS_COPY_LOCATION(data_00901944)>);
NFS_BIND_CODE(0x006dd840, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_009019F4), NFS_COPY_LOCATION(data_009019E4)>);
NFS_DIAGNOSTIC_CODE(0x006dd840, nfs::protect::PickPairFromFrame<NFS_COPY_LOCATION(data_009019F4), NFS_COPY_LOCATION(data_009019E4)>);

// от счётчика тактов — 11.
NFS_BIND_CODE(0x00594760, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5640), NFS_COPY_LOCATION(data_008F5630)>);
NFS_DIAGNOSTIC_CODE(0x00594760, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5640), NFS_COPY_LOCATION(data_008F5630)>);
NFS_BIND_CODE(0x00594790, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5660), NFS_COPY_LOCATION(data_008F5650)>);
NFS_DIAGNOSTIC_CODE(0x00594790, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5660), NFS_COPY_LOCATION(data_008F5650)>);
NFS_BIND_CODE(0x005eac70, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5BF8), NFS_COPY_LOCATION(data_008F5BE8)>);
NFS_DIAGNOSTIC_CODE(0x005eac70, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5BF8), NFS_COPY_LOCATION(data_008F5BE8)>);
NFS_BIND_CODE(0x005eacd0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5C38), NFS_COPY_LOCATION(data_008F5C28)>);
NFS_DIAGNOSTIC_CODE(0x005eacd0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F5C38), NFS_COPY_LOCATION(data_008F5C28)>);
NFS_BIND_CODE(0x0065e2c0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F8598), NFS_COPY_LOCATION(data_008F8588)>);
NFS_DIAGNOSTIC_CODE(0x0065e2c0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F8598), NFS_COPY_LOCATION(data_008F8588)>);
NFS_BIND_CODE(0x0065e320, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F85D8), NFS_COPY_LOCATION(data_008F85C8)>);
NFS_DIAGNOSTIC_CODE(0x0065e320, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F85D8), NFS_COPY_LOCATION(data_008F85C8)>);
NFS_BIND_CODE(0x0065e3b0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F8638), NFS_COPY_LOCATION(data_008F8628)>);
NFS_DIAGNOSTIC_CODE(0x0065e3b0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F8638), NFS_COPY_LOCATION(data_008F8628)>);
NFS_BIND_CODE(0x0065e3e0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F8658), NFS_COPY_LOCATION(data_008F8648)>);
NFS_DIAGNOSTIC_CODE(0x0065e3e0, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_008F8658), NFS_COPY_LOCATION(data_008F8648)>);
NFS_BIND_CODE(0x006dd780, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_00901974), NFS_COPY_LOCATION(data_00901964)>);
NFS_DIAGNOSTIC_CODE(0x006dd780, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_00901974), NFS_COPY_LOCATION(data_00901964)>);
NFS_BIND_CODE(0x006dd810, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_009019D4), NFS_COPY_LOCATION(data_009019C4)>);
NFS_DIAGNOSTIC_CODE(0x006dd810, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_009019D4), NFS_COPY_LOCATION(data_009019C4)>);
NFS_BIND_CODE(0x007b9e10, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_009061DC), NFS_COPY_LOCATION(data_009061CC)>);
NFS_DIAGNOSTIC_CODE(0x007b9e10, nfs::protect::PickPairFromCounter<NFS_COPY_LOCATION(data_009061DC), NFS_COPY_LOCATION(data_009061CC)>);
