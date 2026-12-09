#include "core/original_data/shared/camera_support_tables.h"
#include "game/containers/policy_array.h"
#include "game/array/policy_base_tables.h"

#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/audio/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstdint>
#include <limits>

namespace nfs::array {

// The inline array storage starts immediately after the 16-byte header.
// Its grow and limit callbacks both report the number of reserved elements;
// acquiring and releasing the embedded storage never allocate or free it.
// The entry key keeps otherwise identical native callbacks distinct.
template <unsigned Entry, unsigned Capacity>
struct FixedInlineArrayPolicy {
    static __attribute__((noipa)) unsigned* NFS_THISCALL AcquireInlineStorage(
        Array* self, unsigned, unsigned) {
        return reinterpret_cast<unsigned*>(
            reinterpret_cast<std::uintptr_t>(self) + sizeof(Array));
    }

    static __attribute__((naked, noipa)) void NFS_THISCALL ReleaseInlineStorage(
        Array*, unsigned*, unsigned) {
        // No register or flag changes: only discard the two stack arguments.
        asm volatile("ret $8");
    }

    static __attribute__((noipa)) unsigned NFS_THISCALL GrowthCapacity(
        Array*, unsigned) {
        return Capacity;
    }

    static __attribute__((noipa)) unsigned NFS_THISCALL MaximumCount(Array*) {
        return Capacity;
    }
};

namespace {

// The dynamic policy returns max(requested, capacity + ceil(capacity / 2))
// with 32-bit wrapping. Copied tables still use distinct entry identities.
template <unsigned Entry>
__attribute__((naked, noipa))
unsigned NFS_THISCALL GeometricGrowthCapacity(Array*, unsigned) {
    asm volatile(
        "mov %c[capacity](%%ecx),%%ecx\n\tlea 1(%%ecx),%%eax\n\t"
        "shr $1,%%eax\n\tadd %%ecx,%%eax\n\t"
        "mov 4(%%esp),%%ecx\n\tcmp %%eax,%%ecx\n\tjbe 1f\n\t"
        "mov %%ecx,%%eax\n1: ret $4"
        :: [capacity] "i"(offsetof(Array, capacity)) : "memory", "cc");
}


// The native entry preserves the signed nonpositive result in EAX and
// leaves EDX alone on that path. The positive path leaves both at zero
// and publishes the count only after the last decrement.
template <unsigned Identity>
__attribute__((naked, noipa))
void NFS_THISCALL ClearNativeTrivialElements(Array*) {
    asm volatile(
        "movl %c[count](%%ecx),%%eax\n\ttestl %%eax,%%eax\n\tjle 2f\n\t"
        "movl %%eax,%%edx\n\t"
        "1: decl %%edx\n\tdecl %%eax\n\tjne 1b\n\t"
        "movl %%edx,%c[count](%%ecx)\n\t2: ret"
        : : [count] "i"(offsetof(Array, count)) : "memory", "cc");
}

#define NFS_POLICY_ARRAY_TABLE                                           \
    (TableGroup == ::nfs::copy::at::rdata_00890EC8 ? NFS_AT(rdata_00890EC8, TableOffset) : \
     TableGroup == ::nfs::copy::at::cameraWordArrayPolicyDispatch ? NFS_AT(cameraWordArrayPolicyDispatch, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_00896EA0 ? NFS_AT(rdata_00896EA0, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_00898BBC ? NFS_AT(rdata_00898BBC, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_008A7A6C ? NFS_AT(rdata_008A7A6C, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_008B0488 ? NFS_AT(rdata_008B0488, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_008B1F70 ? NFS_AT(rdata_008B1F70, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_008B4B18 ? NFS_AT(rdata_008B4B18, TableOffset) : \
     TableGroup == ::nfs::copy::at::rdata_008B5C00 ? NFS_AT(rdata_008B5C00, TableOffset) : \
                                                   NFS_AT(rdata_008A9504, TableOffset))

// Slot 4 of these base tables answers the maximum signed element count.
// Concrete reserve policies still enforce their storage limits independently.
// Keep separate native entries for each table, even though they agree.
template <unsigned TableOffset, unsigned TableGroup = ::nfs::copy::at::rdata_008A9504>
__attribute__((noipa))
unsigned NFS_THISCALL PolicyBaseMaximumCount(Array*) {
    return static_cast<unsigned>(std::numeric_limits<int>::max());
}

// The base destructor restores dispatch only. Concrete array destructors own
// element storage; the EH funclets enter this table reset with ECX already set.
template <unsigned TableOffset, unsigned TableGroup = ::nfs::copy::at::rdata_008A9504>
__attribute__((naked, noipa))
void NFS_THISCALL ResetPolicyBaseTable(Array*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_POLICY_ARRAY_TABLE) : "memory");
}

// Retain the deleting entry's low-byte flag, pre-store test, and EAX=self reply
// on both paths. The optional release applies to the array object itself.
template <unsigned TableOffset, unsigned TableGroup = ::nfs::copy::at::rdata_008A9504>
__attribute__((naked, noipa))
Array* NFS_THISCALL DeletePolicyBase(Array*, unsigned) {
    asm volatile(
        "testb $1,4(%%esp)\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmovl $%c[table],(%%esi)\n\tjz 1f\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[release]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: mov %%esi,%%eax\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        : : [table] "i"(NFS_POLICY_ARRAY_TABLE),
            [release] "i"(&memory::runtime::ReleaseUnspecified)
        : "memory", "cc");
}

#undef NFS_POLICY_ARRAY_TABLE

}  // namespace

unsigned* Array::EraseRange(unsigned* first, unsigned* last) {
    if (first == last) {
        return first;
    }

    const unsigned erased = static_cast<unsigned>(last - first);
    const unsigned index = static_cast<unsigned>(first - data);

    // Retain the accepted C++ loop bound. The native entry reloads count after
    // each store; arbitrary overlap with the array header is not proved here.
    const unsigned moved = static_cast<unsigned>(count) - erased - index;
    for (unsigned i = 0; i != moved; ++i) {
        unsigned* const destination = data + index + i;
        if (destination != nullptr) {
            *destination = data[index + erased + i];
        }
    }

    const unsigned size = static_cast<unsigned>(count) - erased;
    count = __builtin_bit_cast(int, size);
    return data + (index < size ? index : size);
}

unsigned* Array::RemoveValues(unsigned value) {
    unsigned* elements = data;
    unsigned* const first = elements;
    unsigned* const last = first + static_cast<unsigned>(count);

    unsigned* out = first;
    if (first != last) {
        unsigned* found = first;
        while (found != last) {
            unsigned element;
            __builtin_memcpy(&element, found, sizeof(element));
            if (element == value) {
                break;
            }
            ++found;
        }
        if (found == last) {
            out = last;
        } else {
            unsigned* hole = found;
            for (unsigned* source = found + 1; source != last; ++source) {
                unsigned element;
                __builtin_memcpy(&element, source, sizeof(element));
                if (element != value) {
                    // Owner lists contain pointer representations as well as
                    // integer words. Copy the complete word without type punning.
                    __builtin_memcpy(hole, &element, sizeof(element));
                    elements = data;
                    ++hole;
                }
            }
            out = hole;
        }
    }

    // Refresh data after each retained-word store above and count only after
    // compaction. The scan interval stays held even if a store aliases the header.
    unsigned* const end = elements + static_cast<unsigned>(count);
    return out == end ? out : EraseRange(out, end);
}

void Array::Release() {
    ClearTrivialElements();
    void* const elements = data;
    if (elements == nullptr) {
        return;
    }

    const unsigned old_capacity = capacity;
    // Release is shared with arrays whose element width is policy-defined.
    using ReleaseFn = void NFS_THISCALL(void*, void*, unsigned);
    reinterpret_cast<ReleaseFn*>(vtable[2])(this, elements, old_capacity);

    data = nullptr;
    capacity = 0;
    count = 0;
}
}  // namespace nfs::array

NFS_BIND_CODE(0x0066d110, nfs::array::DeletePolicyBase<0x0u>);
NFS_DIAGNOSTIC_CODE(0x0066d110, nfs::array::DeletePolicyBase<0x0u>);
NFS_BIND_CODE(0x0066ca50, nfs::array::ResetPolicyBaseTable<0x0u>);
NFS_DIAGNOSTIC_CODE(0x0066ca50, nfs::array::ResetPolicyBaseTable<0x0u>);
NFS_BIND_CODE(0x0066ca60, nfs::array::PolicyBaseMaximumCount<0x0u>);
NFS_DIAGNOSTIC_CODE(0x0066ca60, nfs::array::PolicyBaseMaximumCount<0x0u>);
NFS_BIND_CODE(0x0066d130, nfs::array::DeletePolicyBase<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0066d130, nfs::array::DeletePolicyBase<0x18u>);
NFS_BIND_CODE(0x0066ca80, nfs::array::ResetPolicyBaseTable<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0066ca80, nfs::array::ResetPolicyBaseTable<0x18u>);
NFS_BIND_CODE(0x0066ca90, nfs::array::PolicyBaseMaximumCount<0x18u>);
NFS_DIAGNOSTIC_CODE(0x0066ca90, nfs::array::PolicyBaseMaximumCount<0x18u>);
NFS_BIND_CODE(0x0066d150, nfs::array::DeletePolicyBase<0x30u>);
NFS_DIAGNOSTIC_CODE(0x0066d150, nfs::array::DeletePolicyBase<0x30u>);
NFS_BIND_CODE(0x0066cad0, nfs::array::ResetPolicyBaseTable<0x30u>);
NFS_DIAGNOSTIC_CODE(0x0066cad0, nfs::array::ResetPolicyBaseTable<0x30u>);
NFS_BIND_CODE(0x0066cae0, nfs::array::PolicyBaseMaximumCount<0x30u>);
NFS_DIAGNOSTIC_CODE(0x0066cae0, nfs::array::PolicyBaseMaximumCount<0x30u>);
NFS_BIND_CODE(0x0066d170, nfs::array::DeletePolicyBase<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0066d170, nfs::array::DeletePolicyBase<0x48u>);
NFS_BIND_CODE(0x0066cb00, nfs::array::ResetPolicyBaseTable<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0066cb00, nfs::array::ResetPolicyBaseTable<0x48u>);
NFS_BIND_CODE(0x0066cb10, nfs::array::PolicyBaseMaximumCount<0x48u>);
NFS_DIAGNOSTIC_CODE(0x0066cb10, nfs::array::PolicyBaseMaximumCount<0x48u>);
NFS_BIND_CODE(0x0066d190, nfs::array::DeletePolicyBase<0x60u>);
NFS_DIAGNOSTIC_CODE(0x0066d190, nfs::array::DeletePolicyBase<0x60u>);
NFS_BIND_CODE(0x0066cb40, nfs::array::ResetPolicyBaseTable<0x60u>);
NFS_DIAGNOSTIC_CODE(0x0066cb40, nfs::array::ResetPolicyBaseTable<0x60u>);
NFS_BIND_CODE(0x0066cb50, nfs::array::PolicyBaseMaximumCount<0x60u>);
NFS_DIAGNOSTIC_CODE(0x0066cb50, nfs::array::PolicyBaseMaximumCount<0x60u>);
NFS_BIND_CODE(0x0066d1b0, nfs::array::DeletePolicyBase<0x78u>);
NFS_DIAGNOSTIC_CODE(0x0066d1b0, nfs::array::DeletePolicyBase<0x78u>);
NFS_BIND_CODE(0x0066cb80, nfs::array::ResetPolicyBaseTable<0x78u>);
NFS_DIAGNOSTIC_CODE(0x0066cb80, nfs::array::ResetPolicyBaseTable<0x78u>);
NFS_BIND_CODE(0x0066cbb0, nfs::array::PolicyBaseMaximumCount<0x78u>);
NFS_DIAGNOSTIC_CODE(0x0066cbb0, nfs::array::PolicyBaseMaximumCount<0x78u>);
NFS_BIND_CODE(0x0066d1d0, nfs::array::DeletePolicyBase<0x90u>);
NFS_DIAGNOSTIC_CODE(0x0066d1d0, nfs::array::DeletePolicyBase<0x90u>);
NFS_BIND_CODE(0x0066cbd0, nfs::array::ResetPolicyBaseTable<0x90u>);
NFS_DIAGNOSTIC_CODE(0x0066cbd0, nfs::array::ResetPolicyBaseTable<0x90u>);
NFS_BIND_CODE(0x0066cbe0, nfs::array::PolicyBaseMaximumCount<0x90u>);
NFS_DIAGNOSTIC_CODE(0x0066cbe0, nfs::array::PolicyBaseMaximumCount<0x90u>);
NFS_BIND_CODE(0x0066d1f0, nfs::array::DeletePolicyBase<0xa8u>);
NFS_DIAGNOSTIC_CODE(0x0066d1f0, nfs::array::DeletePolicyBase<0xa8u>);
NFS_BIND_CODE(0x0066cc00, nfs::array::ResetPolicyBaseTable<0xa8u>);
NFS_DIAGNOSTIC_CODE(0x0066cc00, nfs::array::ResetPolicyBaseTable<0xa8u>);
NFS_BIND_CODE(0x0066cc10, nfs::array::PolicyBaseMaximumCount<0xa8u>);
NFS_DIAGNOSTIC_CODE(0x0066cc10, nfs::array::PolicyBaseMaximumCount<0xa8u>);
NFS_BIND_CODE(0x0066d210, nfs::array::DeletePolicyBase<0xc0u>);
NFS_DIAGNOSTIC_CODE(0x0066d210, nfs::array::DeletePolicyBase<0xc0u>);
NFS_BIND_CODE(0x0066cc30, nfs::array::ResetPolicyBaseTable<0xc0u>);
NFS_DIAGNOSTIC_CODE(0x0066cc30, nfs::array::ResetPolicyBaseTable<0xc0u>);
NFS_BIND_CODE(0x0066cc40, nfs::array::PolicyBaseMaximumCount<0xc0u>);
NFS_DIAGNOSTIC_CODE(0x0066cc40, nfs::array::PolicyBaseMaximumCount<0xc0u>);
NFS_BIND_CODE(0x0066d230, nfs::array::DeletePolicyBase<0xd8u>);
NFS_DIAGNOSTIC_CODE(0x0066d230, nfs::array::DeletePolicyBase<0xd8u>);
NFS_BIND_CODE(0x0066cc60, nfs::array::ResetPolicyBaseTable<0xd8u>);
NFS_DIAGNOSTIC_CODE(0x0066cc60, nfs::array::ResetPolicyBaseTable<0xd8u>);
NFS_BIND_CODE(0x0066cc70, nfs::array::PolicyBaseMaximumCount<0xd8u>);
NFS_DIAGNOSTIC_CODE(0x0066cc70, nfs::array::PolicyBaseMaximumCount<0xd8u>);
NFS_BIND_CODE(0x0066d250, nfs::array::DeletePolicyBase<0xf0u>);
NFS_DIAGNOSTIC_CODE(0x0066d250, nfs::array::DeletePolicyBase<0xf0u>);
NFS_BIND_CODE(0x0066cc90, nfs::array::ResetPolicyBaseTable<0xf0u>);
NFS_DIAGNOSTIC_CODE(0x0066cc90, nfs::array::ResetPolicyBaseTable<0xf0u>);
NFS_BIND_CODE(0x0066cca0, nfs::array::PolicyBaseMaximumCount<0xf0u>);
NFS_DIAGNOSTIC_CODE(0x0066cca0, nfs::array::PolicyBaseMaximumCount<0xf0u>);
NFS_BIND_CODE(0x0066d270, nfs::array::DeletePolicyBase<0x108u>);
NFS_DIAGNOSTIC_CODE(0x0066d270, nfs::array::DeletePolicyBase<0x108u>);
NFS_BIND_CODE(0x0066ccc0, nfs::array::ResetPolicyBaseTable<0x108u>);
NFS_DIAGNOSTIC_CODE(0x0066ccc0, nfs::array::ResetPolicyBaseTable<0x108u>);
NFS_BIND_CODE(0x0066ccd0, nfs::array::PolicyBaseMaximumCount<0x108u>);
NFS_DIAGNOSTIC_CODE(0x0066ccd0, nfs::array::PolicyBaseMaximumCount<0x108u>);
NFS_BIND_CODE(0x0066d290, nfs::array::DeletePolicyBase<0x120u>);
NFS_DIAGNOSTIC_CODE(0x0066d290, nfs::array::DeletePolicyBase<0x120u>);
NFS_BIND_CODE(0x0066ccf0, nfs::array::ResetPolicyBaseTable<0x120u>);
NFS_DIAGNOSTIC_CODE(0x0066ccf0, nfs::array::ResetPolicyBaseTable<0x120u>);
NFS_BIND_CODE(0x0066cd00, nfs::array::PolicyBaseMaximumCount<0x120u>);
NFS_DIAGNOSTIC_CODE(0x0066cd00, nfs::array::PolicyBaseMaximumCount<0x120u>);
NFS_BIND_CODE(0x0066d2b0, nfs::array::DeletePolicyBase<0x138u>);
NFS_DIAGNOSTIC_CODE(0x0066d2b0, nfs::array::DeletePolicyBase<0x138u>);
NFS_BIND_CODE(0x0066cd30, nfs::array::ResetPolicyBaseTable<0x138u>);
NFS_DIAGNOSTIC_CODE(0x0066cd30, nfs::array::ResetPolicyBaseTable<0x138u>);
NFS_BIND_CODE(0x0066cd40, nfs::array::PolicyBaseMaximumCount<0x138u>);
NFS_DIAGNOSTIC_CODE(0x0066cd40, nfs::array::PolicyBaseMaximumCount<0x138u>);
NFS_BIND_CODE(0x0066d2d0, nfs::array::DeletePolicyBase<0x150u>);
NFS_DIAGNOSTIC_CODE(0x0066d2d0, nfs::array::DeletePolicyBase<0x150u>);
NFS_BIND_CODE(0x0066cd60, nfs::array::ResetPolicyBaseTable<0x150u>);
NFS_DIAGNOSTIC_CODE(0x0066cd60, nfs::array::ResetPolicyBaseTable<0x150u>);
NFS_BIND_CODE(0x0066cd70, nfs::array::PolicyBaseMaximumCount<0x150u>);
NFS_DIAGNOSTIC_CODE(0x0066cd70, nfs::array::PolicyBaseMaximumCount<0x150u>);
NFS_BIND_CODE(0x0066d2f0, nfs::array::DeletePolicyBase<0x168u>);
NFS_DIAGNOSTIC_CODE(0x0066d2f0, nfs::array::DeletePolicyBase<0x168u>);
NFS_BIND_CODE(0x0066cd90, nfs::array::ResetPolicyBaseTable<0x168u>);
NFS_DIAGNOSTIC_CODE(0x0066cd90, nfs::array::ResetPolicyBaseTable<0x168u>);
NFS_BIND_CODE(0x0066cda0, nfs::array::PolicyBaseMaximumCount<0x168u>);
NFS_DIAGNOSTIC_CODE(0x0066cda0, nfs::array::PolicyBaseMaximumCount<0x168u>);
NFS_BIND_CODE(0x0066d310, nfs::array::DeletePolicyBase<0x180u>);
NFS_DIAGNOSTIC_CODE(0x0066d310, nfs::array::DeletePolicyBase<0x180u>);
NFS_BIND_CODE(0x0066cdf0, nfs::array::ResetPolicyBaseTable<0x180u>);
NFS_DIAGNOSTIC_CODE(0x0066cdf0, nfs::array::ResetPolicyBaseTable<0x180u>);
NFS_BIND_CODE(0x0066ce00, nfs::array::PolicyBaseMaximumCount<0x180u>);
NFS_DIAGNOSTIC_CODE(0x0066ce00, nfs::array::PolicyBaseMaximumCount<0x180u>);
NFS_BIND_CODE(0x0066d330, nfs::array::DeletePolicyBase<0x198u>);
NFS_DIAGNOSTIC_CODE(0x0066d330, nfs::array::DeletePolicyBase<0x198u>);
NFS_BIND_CODE(0x0066ce50, nfs::array::ResetPolicyBaseTable<0x198u>);
NFS_DIAGNOSTIC_CODE(0x0066ce50, nfs::array::ResetPolicyBaseTable<0x198u>);
NFS_BIND_CODE(0x0066ce90, nfs::array::PolicyBaseMaximumCount<0x198u>);
NFS_DIAGNOSTIC_CODE(0x0066ce90, nfs::array::PolicyBaseMaximumCount<0x198u>);
NFS_BIND_CODE(0x0066d350, nfs::array::DeletePolicyBase<0x1b0u>);
NFS_DIAGNOSTIC_CODE(0x0066d350, nfs::array::DeletePolicyBase<0x1b0u>);
NFS_BIND_CODE(0x0066cf60, nfs::array::ResetPolicyBaseTable<0x1b0u>);
NFS_DIAGNOSTIC_CODE(0x0066cf60, nfs::array::ResetPolicyBaseTable<0x1b0u>);
NFS_BIND_CODE(0x0066cf90, nfs::array::PolicyBaseMaximumCount<0x1b0u>);
NFS_DIAGNOSTIC_CODE(0x0066cf90, nfs::array::PolicyBaseMaximumCount<0x1b0u>);

NFS_BIND_CODE(0x0046f620, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_DIAGNOSTIC_CODE(0x0046f620, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_BIND_CODE(0x0046ef00, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_DIAGNOSTIC_CODE(0x0046ef00, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_BIND_CODE(0x0046ef50, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_DIAGNOSTIC_CODE(0x0046ef50, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_BIND_CODE(0x0046f640, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_DIAGNOSTIC_CODE(0x0046f640, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_BIND_CODE(0x0046ef90, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_DIAGNOSTIC_CODE(0x0046ef90, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_BIND_CODE(0x0046efa0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_DIAGNOSTIC_CODE(0x0046efa0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::cameraWordArrayPolicyDispatch>);
NFS_BIND_CODE(0x004b6c60, nfs::array::DeletePolicyBase<0x34u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6c60, nfs::array::DeletePolicyBase<0x34u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6910, nfs::array::ResetPolicyBaseTable<0x34u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6910, nfs::array::ResetPolicyBaseTable<0x34u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6950, nfs::array::PolicyBaseMaximumCount<0x34u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6950, nfs::array::PolicyBaseMaximumCount<0x34u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6c80, nfs::array::DeletePolicyBase<0x4cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6c80, nfs::array::DeletePolicyBase<0x4cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6970, nfs::array::ResetPolicyBaseTable<0x4cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6970, nfs::array::ResetPolicyBaseTable<0x4cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6980, nfs::array::PolicyBaseMaximumCount<0x4cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6980, nfs::array::PolicyBaseMaximumCount<0x4cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6ca0, nfs::array::DeletePolicyBase<0x64u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6ca0, nfs::array::DeletePolicyBase<0x64u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6a40, nfs::array::ResetPolicyBaseTable<0x64u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6a40, nfs::array::ResetPolicyBaseTable<0x64u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6a80, nfs::array::PolicyBaseMaximumCount<0x64u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6a80, nfs::array::PolicyBaseMaximumCount<0x64u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6cc0, nfs::array::DeletePolicyBase<0x7cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6cc0, nfs::array::DeletePolicyBase<0x7cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6aa0, nfs::array::ResetPolicyBaseTable<0x7cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6aa0, nfs::array::ResetPolicyBaseTable<0x7cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6b00, nfs::array::PolicyBaseMaximumCount<0x7cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6b00, nfs::array::PolicyBaseMaximumCount<0x7cu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6ce0, nfs::array::DeletePolicyBase<0x94u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6ce0, nfs::array::DeletePolicyBase<0x94u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6b40, nfs::array::ResetPolicyBaseTable<0x94u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6b40, nfs::array::ResetPolicyBaseTable<0x94u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6b70, nfs::array::PolicyBaseMaximumCount<0x94u, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6b70, nfs::array::PolicyBaseMaximumCount<0x94u, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6d00, nfs::array::DeletePolicyBase<0xacu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6d00, nfs::array::DeletePolicyBase<0xacu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6c00, nfs::array::ResetPolicyBaseTable<0xacu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6c00, nfs::array::ResetPolicyBaseTable<0xacu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004b6c30, nfs::array::PolicyBaseMaximumCount<0xacu, ::nfs::copy::at::rdata_00896EA0>);
NFS_DIAGNOSTIC_CODE(0x004b6c30, nfs::array::PolicyBaseMaximumCount<0xacu, ::nfs::copy::at::rdata_00896EA0>);
NFS_BIND_CODE(0x004e46b0, nfs::array::DeletePolicyBase<0xcu, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e46b0, nfs::array::DeletePolicyBase<0xcu, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e4550, nfs::array::ResetPolicyBaseTable<0xcu, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e4550, nfs::array::ResetPolicyBaseTable<0xcu, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e4580, nfs::array::PolicyBaseMaximumCount<0xcu, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e4580, nfs::array::PolicyBaseMaximumCount<0xcu, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e46d0, nfs::array::DeletePolicyBase<0x24u, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e46d0, nfs::array::DeletePolicyBase<0x24u, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e45a0, nfs::array::ResetPolicyBaseTable<0x24u, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e45a0, nfs::array::ResetPolicyBaseTable<0x24u, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e45d0, nfs::array::PolicyBaseMaximumCount<0x24u, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e45d0, nfs::array::PolicyBaseMaximumCount<0x24u, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e46f0, nfs::array::DeletePolicyBase<0x3cu, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e46f0, nfs::array::DeletePolicyBase<0x3cu, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e45f0, nfs::array::ResetPolicyBaseTable<0x3cu, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e45f0, nfs::array::ResetPolicyBaseTable<0x3cu, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e4620, nfs::array::PolicyBaseMaximumCount<0x3cu, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e4620, nfs::array::PolicyBaseMaximumCount<0x3cu, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e4710, nfs::array::DeletePolicyBase<0x54u, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e4710, nfs::array::DeletePolicyBase<0x54u, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e4640, nfs::array::ResetPolicyBaseTable<0x54u, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e4640, nfs::array::ResetPolicyBaseTable<0x54u, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x004e4670, nfs::array::PolicyBaseMaximumCount<0x54u, ::nfs::copy::at::rdata_00898BBC>);
NFS_DIAGNOSTIC_CODE(0x004e4670, nfs::array::PolicyBaseMaximumCount<0x54u, ::nfs::copy::at::rdata_00898BBC>);
NFS_BIND_CODE(0x006290b0, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_DIAGNOSTIC_CODE(0x006290b0, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_BIND_CODE(0x00628eb0, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_DIAGNOSTIC_CODE(0x00628eb0, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_BIND_CODE(0x00628ec0, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_DIAGNOSTIC_CODE(0x00628ec0, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_BIND_CODE(0x006290d0, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_DIAGNOSTIC_CODE(0x006290d0, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_BIND_CODE(0x00628ee0, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_DIAGNOSTIC_CODE(0x00628ee0, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_BIND_CODE(0x00628ef0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_DIAGNOSTIC_CODE(0x00628ef0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_008A7A6C>);
NFS_BIND_CODE(0x006eae50, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eae50, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006eac00, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eac00, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006eac10, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eac10, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006eae70, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eae70, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006eac90, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eac90, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006eaca0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eaca0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006eae90, nfs::array::DeletePolicyBase<0x30u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006eae90, nfs::array::DeletePolicyBase<0x30u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006ead00, nfs::array::ResetPolicyBaseTable<0x30u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006ead00, nfs::array::ResetPolicyBaseTable<0x30u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x006ead10, nfs::array::PolicyBaseMaximumCount<0x30u, ::nfs::copy::at::rdata_008B0488>);
NFS_DIAGNOSTIC_CODE(0x006ead10, nfs::array::PolicyBaseMaximumCount<0x30u, ::nfs::copy::at::rdata_008B0488>);
NFS_BIND_CODE(0x007024d0, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B1F70>);
NFS_DIAGNOSTIC_CODE(0x007024d0, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B1F70>);
NFS_BIND_CODE(0x00702260, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B1F70>);
NFS_DIAGNOSTIC_CODE(0x00702260, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B1F70>);
NFS_BIND_CODE(0x00702290, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B1F70>);
NFS_DIAGNOSTIC_CODE(0x00702290, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B1F70>);
NFS_BIND_CODE(0x007024f0, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_008B1F70>);
NFS_DIAGNOSTIC_CODE(0x007024f0, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_008B1F70>);
NFS_BIND_CODE(0x007023c0, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_008B1F70>);
NFS_DIAGNOSTIC_CODE(0x007023c0, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_008B1F70>);
NFS_BIND_CODE(0x007023d0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_008B1F70>);
NFS_DIAGNOSTIC_CODE(0x007023d0, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_008B1F70>);
NFS_BIND_CODE(0x0073f580, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B4B18>);
NFS_DIAGNOSTIC_CODE(0x0073f580, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B4B18>);
NFS_BIND_CODE(0x0073edf0, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B4B18>);
NFS_DIAGNOSTIC_CODE(0x0073edf0, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B4B18>);
NFS_BIND_CODE(0x0073ee00, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B4B18>);
NFS_DIAGNOSTIC_CODE(0x0073ee00, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B4B18>);
NFS_BIND_CODE(0x00769c00, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B5C00>);
NFS_DIAGNOSTIC_CODE(0x00769c00, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_008B5C00>);
NFS_BIND_CODE(0x00769770, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B5C00>);
NFS_DIAGNOSTIC_CODE(0x00769770, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_008B5C00>);
NFS_BIND_CODE(0x007697a0, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B5C00>);
NFS_DIAGNOSTIC_CODE(0x007697a0, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_008B5C00>);
NFS_BIND_CODE(0x0040bc60, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040bc60, nfs::array::DeletePolicyBase<0x0u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040b5d0, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040b5d0, nfs::array::ResetPolicyBaseTable<0x0u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040b630, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040b630, nfs::array::PolicyBaseMaximumCount<0x0u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040bc80, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040bc80, nfs::array::DeletePolicyBase<0x18u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040b910, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040b910, nfs::array::ResetPolicyBaseTable<0x18u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040b940, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040b940, nfs::array::PolicyBaseMaximumCount<0x18u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040bca0, nfs::array::DeletePolicyBase<0x30u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040bca0, nfs::array::DeletePolicyBase<0x30u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040b970, nfs::array::ResetPolicyBaseTable<0x30u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040b970, nfs::array::ResetPolicyBaseTable<0x30u, ::nfs::copy::at::rdata_00890EC8>);
NFS_BIND_CODE(0x0040b9a0, nfs::array::PolicyBaseMaximumCount<0x30u, ::nfs::copy::at::rdata_00890EC8>);
NFS_DIAGNOSTIC_CODE(0x0040b9a0, nfs::array::PolicyBaseMaximumCount<0x30u, ::nfs::copy::at::rdata_00890EC8>);

NFS_BIND_CODE(0x00679820, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679820, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679830, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679830, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679800, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679800, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x00679810, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679810, nfs::array::FixedInlineArrayPolicy<0x00679810u, 20>::MaximumCount);

NFS_BIND_CODE(0x00679a00, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679a00, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679a10, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679a10, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::ReleaseInlineStorage);
NFS_BIND_CODE(0x006799e0, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x006799e0, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::GrowthCapacity);
NFS_BIND_CODE(0x006799f0, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x006799f0, nfs::array::FixedInlineArrayPolicy<0x006799f0u, 160>::MaximumCount);

NFS_BIND_CODE(0x00679a60, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679a60, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679a70, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679a70, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679a40, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679a40, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x00679a50, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679a50, nfs::array::FixedInlineArrayPolicy<0x00679a50u, 8>::MaximumCount);

NFS_BIND_CODE(0x00679b10, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679b10, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679b20, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679b20, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679af0, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679af0, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x00679b00, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679b00, nfs::array::FixedInlineArrayPolicy<0x00679b00u, 8>::MaximumCount);

NFS_BIND_CODE(0x00679bc0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679bc0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679bd0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679bd0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679ba0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679ba0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::GrowthCapacity);
NFS_BIND_CODE(0x00679bb0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679bb0, nfs::array::FixedInlineArrayPolicy<0x00679bb0u, 40>::MaximumCount);

NFS_BIND_CODE(0x00679c20, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679c20, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679c30, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679c30, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679c00, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679c00, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::GrowthCapacity);
NFS_BIND_CODE(0x00679c10, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679c10, nfs::array::FixedInlineArrayPolicy<0x00679c10u, 2296>::MaximumCount);

NFS_BIND_CODE(0x00679cd0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679cd0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679ce0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679ce0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679cb0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679cb0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::GrowthCapacity);
NFS_BIND_CODE(0x00679cc0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679cc0, nfs::array::FixedInlineArrayPolicy<0x00679cc0u, 96>::MaximumCount);

NFS_BIND_CODE(0x00679d80, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679d80, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679d90, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679d90, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679d60, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679d60, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x00679d70, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679d70, nfs::array::FixedInlineArrayPolicy<0x00679d70u, 8>::MaximumCount);

NFS_BIND_CODE(0x00679e30, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679e30, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679e40, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679e40, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679e10, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679e10, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::GrowthCapacity);
NFS_BIND_CODE(0x00679e20, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679e20, nfs::array::FixedInlineArrayPolicy<0x00679e20u, 28>::MaximumCount);

NFS_BIND_CODE(0x00679ee0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679ee0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679ef0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679ef0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679ec0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679ec0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::GrowthCapacity);
NFS_BIND_CODE(0x00679ed0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679ed0, nfs::array::FixedInlineArrayPolicy<0x00679ed0u, 160>::MaximumCount);

NFS_BIND_CODE(0x00679f90, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679f90, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::AcquireInlineStorage);
NFS_BIND_CODE(0x00679fa0, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00679fa0, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00679f70, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00679f70, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::GrowthCapacity);
NFS_BIND_CODE(0x00679f80, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00679f80, nfs::array::FixedInlineArrayPolicy<0x00679f80u, 96>::MaximumCount);

NFS_BIND_CODE(0x0067a040, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a040, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a050, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a050, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a020, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a020, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::GrowthCapacity);
NFS_BIND_CODE(0x0067a030, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a030, nfs::array::FixedInlineArrayPolicy<0x0067a030u, 160>::MaximumCount);

NFS_BIND_CODE(0x0067a0f0, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a0f0, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a100, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a100, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a0d0, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a0d0, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x0067a0e0, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a0e0, nfs::array::FixedInlineArrayPolicy<0x0067a0e0u, 20>::MaximumCount);

NFS_BIND_CODE(0x0067a150, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a150, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a160, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a160, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a130, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a130, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x0067a140, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a140, nfs::array::FixedInlineArrayPolicy<0x0067a140u, 8>::MaximumCount);

NFS_BIND_CODE(0x0067a200, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a200, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a210, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a210, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a1e0, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a1e0, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x0067a1f0, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a1f0, nfs::array::FixedInlineArrayPolicy<0x0067a1f0u, 8>::MaximumCount);

NFS_BIND_CODE(0x0067a2b0, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a2b0, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a2c0, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a2c0, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a290, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a290, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x0067a2a0, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a2a0, nfs::array::FixedInlineArrayPolicy<0x0067a2a0u, 8>::MaximumCount);

NFS_BIND_CODE(0x0067a360, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a360, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a370, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a370, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a340, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a340, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::GrowthCapacity);
NFS_BIND_CODE(0x0067a350, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a350, nfs::array::FixedInlineArrayPolicy<0x0067a350u, 160>::MaximumCount);

NFS_BIND_CODE(0x0067a410, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a410, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a420, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a420, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a3f0, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a3f0, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x0067a400, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a400, nfs::array::FixedInlineArrayPolicy<0x0067a400u, 8>::MaximumCount);

NFS_BIND_CODE(0x0067a4c0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a4c0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a4d0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a4d0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a4a0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a4a0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x0067a4b0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a4b0, nfs::array::FixedInlineArrayPolicy<0x0067a4b0u, 20>::MaximumCount);

NFS_BIND_CODE(0x0067a570, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a570, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a580, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a580, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a550, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a550, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::GrowthCapacity);
NFS_BIND_CODE(0x0067a560, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a560, nfs::array::FixedInlineArrayPolicy<0x0067a560u, 2>::MaximumCount);

NFS_BIND_CODE(0x0067a680, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a680, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a690, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a690, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a660, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a660, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::GrowthCapacity);
NFS_BIND_CODE(0x0067a670, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a670, nfs::array::FixedInlineArrayPolicy<0x0067a670u, 160>::MaximumCount);

NFS_BIND_CODE(0x0067a8e0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a8e0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::AcquireInlineStorage);
NFS_BIND_CODE(0x0067a8f0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0067a8f0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0067a8c0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0067a8c0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::GrowthCapacity);
NFS_BIND_CODE(0x0067a8d0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0067a8d0, nfs::array::FixedInlineArrayPolicy<0x0067a8d0u, 160>::MaximumCount);

NFS_BIND_CODE(0x0047b7d0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0047b7d0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::AcquireInlineStorage);
NFS_BIND_CODE(0x0047b7e0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0047b7e0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0047b7b0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0047b7b0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::GrowthCapacity);
NFS_BIND_CODE(0x0047b7c0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0047b7c0, nfs::array::FixedInlineArrayPolicy<0x0047b7c0u, 2>::MaximumCount);

NFS_BIND_CODE(0x0047b880, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0047b880, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::AcquireInlineStorage);
NFS_BIND_CODE(0x0047b890, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0047b890, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0047b860, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0047b860, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::GrowthCapacity);
NFS_BIND_CODE(0x0047b870, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0047b870, nfs::array::FixedInlineArrayPolicy<0x0047b870u, 2>::MaximumCount);

NFS_BIND_CODE(0x004c6520, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6520, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::AcquireInlineStorage);
NFS_BIND_CODE(0x004c6530, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6530, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004c6500, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004c6500, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::GrowthCapacity);
NFS_BIND_CODE(0x004c6510, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004c6510, nfs::array::FixedInlineArrayPolicy<0x004c6510u, 43>::MaximumCount);

NFS_BIND_CODE(0x004c66e0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c66e0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x004c66f0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c66f0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004c66c0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004c66c0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x004c66d0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004c66d0, nfs::array::FixedInlineArrayPolicy<0x004c66d0u, 20>::MaximumCount);

NFS_BIND_CODE(0x004c6790, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6790, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x004c67a0, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c67a0, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004c6770, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004c6770, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x004c6780, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004c6780, nfs::array::FixedInlineArrayPolicy<0x004c6780u, 20>::MaximumCount);

NFS_BIND_CODE(0x004c69f0, nfs::array::FixedInlineArrayPolicy<0x004c69d0u, 25>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c69f0, nfs::array::FixedInlineArrayPolicy<0x004c69d0u, 25>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004c69c0, nfs::array::FixedInlineArrayPolicy<0x004c69d0u, 25>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004c69c0, nfs::array::FixedInlineArrayPolicy<0x004c69d0u, 25>::GrowthCapacity);
NFS_BIND_CODE(0x004c69d0, nfs::array::FixedInlineArrayPolicy<0x004c69d0u, 25>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004c69d0, nfs::array::FixedInlineArrayPolicy<0x004c69d0u, 25>::MaximumCount);

NFS_BIND_CODE(0x004c6a90, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6a90, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x004c6aa0, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6aa0, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004c6a70, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004c6a70, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x004c6a80, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004c6a80, nfs::array::FixedInlineArrayPolicy<0x004c6a80u, 20>::MaximumCount);

NFS_BIND_CODE(0x004c6ba0, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6ba0, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x004c6bb0, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004c6bb0, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004c6b80, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004c6b80, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x004c6b90, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004c6b90, nfs::array::FixedInlineArrayPolicy<0x004c6b90u, 20>::MaximumCount);

NFS_BIND_CODE(0x004f20c0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f20c0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::AcquireInlineStorage);
NFS_BIND_CODE(0x004f20d0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f20d0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004f20a0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004f20a0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::GrowthCapacity);
NFS_BIND_CODE(0x004f20b0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004f20b0, nfs::array::FixedInlineArrayPolicy<0x004f20b0u, 64>::MaximumCount);

NFS_BIND_CODE(0x004f2190, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f2190, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::AcquireInlineStorage);
NFS_BIND_CODE(0x004f21a0, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f21a0, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004f2170, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004f2170, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::GrowthCapacity);
NFS_BIND_CODE(0x004f2180, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004f2180, nfs::array::FixedInlineArrayPolicy<0x004f2180u, 24>::MaximumCount);

NFS_BIND_CODE(0x004f2260, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f2260, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x004f2270, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f2270, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004f2240, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004f2240, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x004f2250, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004f2250, nfs::array::FixedInlineArrayPolicy<0x004f2250u, 8>::MaximumCount);

NFS_BIND_CODE(0x004f22e0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f22e0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::AcquireInlineStorage);
NFS_BIND_CODE(0x004f22f0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f22f0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004f22c0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004f22c0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::GrowthCapacity);
NFS_BIND_CODE(0x004f22d0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004f22d0, nfs::array::FixedInlineArrayPolicy<0x004f22d0u, 24>::MaximumCount);

NFS_BIND_CODE(0x004f2400, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f2400, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::AcquireInlineStorage);
NFS_BIND_CODE(0x004f2410, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x004f2410, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::ReleaseInlineStorage);
NFS_BIND_CODE(0x004f23e0, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x004f23e0, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::GrowthCapacity);
NFS_BIND_CODE(0x004f23f0, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x004f23f0, nfs::array::FixedInlineArrayPolicy<0x004f23f0u, 15>::MaximumCount);

NFS_BIND_CODE(0x0063fc50, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0063fc50, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x0063fc60, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0063fc60, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0063fc30, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0063fc30, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x0063fc40, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0063fc40, nfs::array::FixedInlineArrayPolicy<0x0063fc40u, 20>::MaximumCount);

NFS_BIND_CODE(0x0063fd00, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0063fd00, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::AcquireInlineStorage);
NFS_BIND_CODE(0x0063fd10, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x0063fd10, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::ReleaseInlineStorage);
NFS_BIND_CODE(0x0063fce0, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x0063fce0, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::GrowthCapacity);
NFS_BIND_CODE(0x0063fcf0, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x0063fcf0, nfs::array::FixedInlineArrayPolicy<0x0063fcf0u, 2296>::MaximumCount);

NFS_BIND_CODE(0x006f3830, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x006f3830, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::AcquireInlineStorage);
NFS_BIND_CODE(0x006f3840, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x006f3840, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::ReleaseInlineStorage);
NFS_BIND_CODE(0x006f3810, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x006f3810, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::GrowthCapacity);
NFS_BIND_CODE(0x006f3820, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x006f3820, nfs::array::FixedInlineArrayPolicy<0x006f3820u, 40>::MaximumCount);

NFS_BIND_CODE(0x006f3940, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x006f3940, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::AcquireInlineStorage);
NFS_BIND_CODE(0x006f3950, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x006f3950, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::ReleaseInlineStorage);
NFS_BIND_CODE(0x006f3920, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x006f3920, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::GrowthCapacity);
NFS_BIND_CODE(0x006f3930, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x006f3930, nfs::array::FixedInlineArrayPolicy<0x006f3930u, 8>::MaximumCount);

NFS_BIND_CODE(0x006f3a70, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x006f3a70, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::AcquireInlineStorage);
NFS_BIND_CODE(0x006f3a80, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x006f3a80, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::ReleaseInlineStorage);
NFS_BIND_CODE(0x006f3a50, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x006f3a50, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::GrowthCapacity);
NFS_BIND_CODE(0x006f3a60, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x006f3a60, nfs::array::FixedInlineArrayPolicy<0x006f3a60u, 2296>::MaximumCount);

NFS_BIND_CODE(0x00708580, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00708580, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::AcquireInlineStorage);
NFS_BIND_CODE(0x00708590, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00708590, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00708560, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00708560, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::GrowthCapacity);
NFS_BIND_CODE(0x00708570, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00708570, nfs::array::FixedInlineArrayPolicy<0x00708570u, 264>::MaximumCount);

NFS_BIND_CODE(0x00708670, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00708670, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::AcquireInlineStorage);
NFS_BIND_CODE(0x00708680, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00708680, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00708650, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00708650, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::GrowthCapacity);
NFS_BIND_CODE(0x00708660, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00708660, nfs::array::FixedInlineArrayPolicy<0x00708660u, 264>::MaximumCount);

NFS_BIND_CODE(0x00754800, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00754800, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x00754810, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00754810, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x007547e0, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x007547e0, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x007547f0, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x007547f0, nfs::array::FixedInlineArrayPolicy<0x007547f0u, 20>::MaximumCount);

NFS_BIND_CODE(0x00779d80, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00779d80, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::AcquireInlineStorage);
NFS_BIND_CODE(0x00779d90, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00779d90, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00779d60, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00779d60, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::GrowthCapacity);
NFS_BIND_CODE(0x00779d70, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00779d70, nfs::array::FixedInlineArrayPolicy<0x00779d70u, 100>::MaximumCount);

NFS_BIND_CODE(0x00424520, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00424520, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x00424530, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00424530, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00424500, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00424500, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x00424510, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00424510, nfs::array::FixedInlineArrayPolicy<0x00424510u, 20>::MaximumCount);

NFS_BIND_CODE(0x00424920, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::AcquireInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00424920, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::AcquireInlineStorage);
NFS_BIND_CODE(0x00424930, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::ReleaseInlineStorage);
NFS_DIAGNOSTIC_CODE(0x00424930, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::ReleaseInlineStorage);
NFS_BIND_CODE(0x00424900, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::GrowthCapacity);
NFS_DIAGNOSTIC_CODE(0x00424900, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::GrowthCapacity);
NFS_BIND_CODE(0x00424910, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::MaximumCount);
NFS_DIAGNOSTIC_CODE(0x00424910, nfs::array::FixedInlineArrayPolicy<0x00424910u, 20>::MaximumCount);

NFS_BIND_CODE(0x00478f20, nfs::array::ClearNativeTrivialElements<0x00478f20>);
NFS_DIAGNOSTIC_CODE(0x00478f20, nfs::array::ClearNativeTrivialElements<0x00478f20>);
NFS_BIND_CODE(0x00478fa0, nfs::array::ClearNativeTrivialElements<0x00478fa0>);
NFS_DIAGNOSTIC_CODE(0x00478fa0, nfs::array::ClearNativeTrivialElements<0x00478fa0>);
NFS_BIND_CODE(0x004b7100, nfs::array::ClearNativeTrivialElements<0x004b7100>);
NFS_DIAGNOSTIC_CODE(0x004b7100, nfs::array::ClearNativeTrivialElements<0x004b7100>);
NFS_BIND_CODE(0x004c0580, nfs::array::ClearNativeTrivialElements<0x004c0580>);
NFS_DIAGNOSTIC_CODE(0x004c0580, nfs::array::ClearNativeTrivialElements<0x004c0580>);
NFS_BIND_CODE(0x004c0600, nfs::array::ClearNativeTrivialElements<0x004c0600>);
NFS_DIAGNOSTIC_CODE(0x004c0600, nfs::array::ClearNativeTrivialElements<0x004c0600>);
NFS_BIND_CODE(0x004c06e0, nfs::array::ClearNativeTrivialElements<0x004c06e0>);
NFS_DIAGNOSTIC_CODE(0x004c06e0, nfs::array::ClearNativeTrivialElements<0x004c06e0>);
NFS_BIND_CODE(0x004c0760, nfs::array::ClearNativeTrivialElements<0x004c0760>);
NFS_DIAGNOSTIC_CODE(0x004c0760, nfs::array::ClearNativeTrivialElements<0x004c0760>);
NFS_BIND_CODE(0x004c08d0, nfs::array::ClearNativeTrivialElements<0x004c08d0>);
NFS_DIAGNOSTIC_CODE(0x004c08d0, nfs::array::ClearNativeTrivialElements<0x004c08d0>);
NFS_BIND_CODE(0x004eaa70, nfs::array::ClearNativeTrivialElements<0x004eaa70>);
NFS_DIAGNOSTIC_CODE(0x004eaa70, nfs::array::ClearNativeTrivialElements<0x004eaa70>);
NFS_BIND_CODE(0x004eabb0, nfs::array::ClearNativeTrivialElements<0x004eabb0>);
NFS_DIAGNOSTIC_CODE(0x004eabb0, nfs::array::ClearNativeTrivialElements<0x004eabb0>);
NFS_BIND_CODE(0x004eadd0, nfs::array::ClearNativeTrivialElements<0x004eadd0>);
NFS_DIAGNOSTIC_CODE(0x004eadd0, nfs::array::ClearNativeTrivialElements<0x004eadd0>);
NFS_BIND_CODE(0x004eaf70, nfs::array::ClearNativeTrivialElements<0x004eaf70>);
NFS_DIAGNOSTIC_CODE(0x004eaf70, nfs::array::ClearNativeTrivialElements<0x004eaf70>);
NFS_BIND_CODE(0x006352b0, nfs::array::ClearNativeTrivialElements<0x006352b0>);
NFS_DIAGNOSTIC_CODE(0x006352b0, nfs::array::ClearNativeTrivialElements<0x006352b0>);
NFS_BIND_CODE(0x00635330, nfs::array::ClearNativeTrivialElements<0x00635330>);
NFS_DIAGNOSTIC_CODE(0x00635330, nfs::array::ClearNativeTrivialElements<0x00635330>);
NFS_BIND_CODE(0x00674ed0, nfs::array::ClearNativeTrivialElements<0x00674ed0>);
NFS_DIAGNOSTIC_CODE(0x00674ed0, nfs::array::ClearNativeTrivialElements<0x00674ed0>);
NFS_BIND_CODE(0x00674f50, nfs::array::ClearNativeTrivialElements<0x00674f50>);
NFS_DIAGNOSTIC_CODE(0x00674f50, nfs::array::ClearNativeTrivialElements<0x00674f50>);
NFS_BIND_CODE(0x00674fd0, nfs::array::ClearNativeTrivialElements<0x00674fd0>);
NFS_DIAGNOSTIC_CODE(0x00674fd0, nfs::array::ClearNativeTrivialElements<0x00674fd0>);
NFS_BIND_CODE(0x00675050, nfs::array::ClearNativeTrivialElements<0x00675050>);
NFS_DIAGNOSTIC_CODE(0x00675050, nfs::array::ClearNativeTrivialElements<0x00675050>);
NFS_BIND_CODE(0x006750d0, nfs::array::ClearNativeTrivialElements<0x006750d0>);
NFS_DIAGNOSTIC_CODE(0x006750d0, nfs::array::ClearNativeTrivialElements<0x006750d0>);
NFS_BIND_CODE(0x00675110, nfs::array::ClearNativeTrivialElements<0x00675110>);
NFS_DIAGNOSTIC_CODE(0x00675110, nfs::array::ClearNativeTrivialElements<0x00675110>);
NFS_BIND_CODE(0x00675190, nfs::array::ClearNativeTrivialElements<0x00675190>);
NFS_DIAGNOSTIC_CODE(0x00675190, nfs::array::ClearNativeTrivialElements<0x00675190>);
NFS_BIND_CODE(0x00675210, nfs::array::ClearNativeTrivialElements<0x00675210>);
NFS_DIAGNOSTIC_CODE(0x00675210, nfs::array::ClearNativeTrivialElements<0x00675210>);
NFS_BIND_CODE(0x00675290, nfs::array::ClearNativeTrivialElements<0x00675290>);
NFS_DIAGNOSTIC_CODE(0x00675290, nfs::array::ClearNativeTrivialElements<0x00675290>);
NFS_BIND_CODE(0x006752d0, nfs::array::ClearNativeTrivialElements<0x006752d0>);
NFS_DIAGNOSTIC_CODE(0x006752d0, nfs::array::ClearNativeTrivialElements<0x006752d0>);
NFS_BIND_CODE(0x00675310, nfs::array::ClearNativeTrivialElements<0x00675310>);
NFS_DIAGNOSTIC_CODE(0x00675310, nfs::array::ClearNativeTrivialElements<0x00675310>);
NFS_BIND_CODE(0x00675350, nfs::array::ClearNativeTrivialElements<0x00675350>);
NFS_DIAGNOSTIC_CODE(0x00675350, nfs::array::ClearNativeTrivialElements<0x00675350>);
NFS_BIND_CODE(0x006753d0, nfs::array::ClearNativeTrivialElements<0x006753d0>);
NFS_DIAGNOSTIC_CODE(0x006753d0, nfs::array::ClearNativeTrivialElements<0x006753d0>);
NFS_BIND_CODE(0x00675450, nfs::array::ClearNativeTrivialElements<0x00675450>);
NFS_DIAGNOSTIC_CODE(0x00675450, nfs::array::ClearNativeTrivialElements<0x00675450>);
NFS_BIND_CODE(0x006754d0, nfs::array::ClearNativeTrivialElements<0x006754d0>);
NFS_DIAGNOSTIC_CODE(0x006754d0, nfs::array::ClearNativeTrivialElements<0x006754d0>);
NFS_BIND_CODE(0x00675510, nfs::array::ClearNativeTrivialElements<0x00675510>);
NFS_DIAGNOSTIC_CODE(0x00675510, nfs::array::ClearNativeTrivialElements<0x00675510>);
NFS_BIND_CODE(0x00675590, nfs::array::ClearNativeTrivialElements<0x00675590>);
NFS_DIAGNOSTIC_CODE(0x00675590, nfs::array::ClearNativeTrivialElements<0x00675590>);
NFS_BIND_CODE(0x006756d0, nfs::array::ClearNativeTrivialElements<0x006756d0>);
NFS_DIAGNOSTIC_CODE(0x006756d0, nfs::array::ClearNativeTrivialElements<0x006756d0>);
NFS_BIND_CODE(0x00675820, nfs::array::ClearNativeTrivialElements<0x00675820>);
NFS_DIAGNOSTIC_CODE(0x00675820, nfs::array::ClearNativeTrivialElements<0x00675820>);
NFS_BIND_CODE(0x006efd60, nfs::array::ClearNativeTrivialElements<0x006efd60>);
NFS_DIAGNOSTIC_CODE(0x006efd60, nfs::array::ClearNativeTrivialElements<0x006efd60>);
NFS_BIND_CODE(0x006efda0, nfs::array::ClearNativeTrivialElements<0x006efda0>);
NFS_DIAGNOSTIC_CODE(0x006efda0, nfs::array::ClearNativeTrivialElements<0x006efda0>);
NFS_BIND_CODE(0x006efde0, nfs::array::ClearNativeTrivialElements<0x006efde0>);
NFS_DIAGNOSTIC_CODE(0x006efde0, nfs::array::ClearNativeTrivialElements<0x006efde0>);
NFS_BIND_CODE(0x00705900, nfs::array::ClearNativeTrivialElements<0x00705900>);
NFS_DIAGNOSTIC_CODE(0x00705900, nfs::array::ClearNativeTrivialElements<0x00705900>);
NFS_BIND_CODE(0x00705c50, nfs::array::ClearNativeTrivialElements<0x00705c50>);
NFS_DIAGNOSTIC_CODE(0x00705c50, nfs::array::ClearNativeTrivialElements<0x00705c50>);
NFS_BIND_CODE(0x0074cce0, nfs::array::ClearNativeTrivialElements<0x0074cce0>);
NFS_DIAGNOSTIC_CODE(0x0074cce0, nfs::array::ClearNativeTrivialElements<0x0074cce0>);
NFS_BIND_CODE(0x00771880, nfs::array::ClearNativeTrivialElements<0x00771880>);
NFS_DIAGNOSTIC_CODE(0x00771880, nfs::array::ClearNativeTrivialElements<0x00771880>);

NFS_BIND_CODE(0x00478b30, nfs::array::GeometricGrowthCapacity<0x00478b30u>);
NFS_DIAGNOSTIC_CODE(0x00478b30, nfs::array::GeometricGrowthCapacity<0x00478b30u>);

NFS_BIND_CODE(0x004bfbc0, nfs::array::GeometricGrowthCapacity<0x004bfbc0u>);
NFS_DIAGNOSTIC_CODE(0x004bfbc0, nfs::array::GeometricGrowthCapacity<0x004bfbc0u>);

NFS_BIND_CODE(0x004bfbe0, nfs::array::GeometricGrowthCapacity<0x004bfbe0u>);
NFS_DIAGNOSTIC_CODE(0x004bfbe0, nfs::array::GeometricGrowthCapacity<0x004bfbe0u>);

NFS_BIND_CODE(0x004bfcc0, nfs::array::GeometricGrowthCapacity<0x004bfcc0u>);
NFS_DIAGNOSTIC_CODE(0x004bfcc0, nfs::array::GeometricGrowthCapacity<0x004bfcc0u>);

NFS_BIND_CODE(0x004bfdb0, nfs::array::GeometricGrowthCapacity<0x004bfdb0u>);
NFS_DIAGNOSTIC_CODE(0x004bfdb0, nfs::array::GeometricGrowthCapacity<0x004bfdb0u>);

NFS_BIND_CODE(0x004bfdd0, nfs::array::GeometricGrowthCapacity<0x004bfdd0u>);
NFS_DIAGNOSTIC_CODE(0x004bfdd0, nfs::array::GeometricGrowthCapacity<0x004bfdd0u>);

NFS_BIND_CODE(0x004bfe10, nfs::array::GeometricGrowthCapacity<0x004bfe10u>);
NFS_DIAGNOSTIC_CODE(0x004bfe10, nfs::array::GeometricGrowthCapacity<0x004bfe10u>);

NFS_BIND_CODE(0x004ea650, nfs::array::GeometricGrowthCapacity<0x004ea650u>);
NFS_DIAGNOSTIC_CODE(0x004ea650, nfs::array::GeometricGrowthCapacity<0x004ea650u>);

NFS_BIND_CODE(0x004ea750, nfs::array::GeometricGrowthCapacity<0x004ea750u>);
NFS_DIAGNOSTIC_CODE(0x004ea750, nfs::array::GeometricGrowthCapacity<0x004ea750u>);

NFS_BIND_CODE(0x004ea7f0, nfs::array::GeometricGrowthCapacity<0x004ea7f0u>);
NFS_DIAGNOSTIC_CODE(0x004ea7f0, nfs::array::GeometricGrowthCapacity<0x004ea7f0u>);

NFS_BIND_CODE(0x004ea850, nfs::array::GeometricGrowthCapacity<0x004ea850u>);
NFS_DIAGNOSTIC_CODE(0x004ea850, nfs::array::GeometricGrowthCapacity<0x004ea850u>);

NFS_BIND_CODE(0x00634e80, nfs::array::GeometricGrowthCapacity<0x00634e80u>);
NFS_DIAGNOSTIC_CODE(0x00634e80, nfs::array::GeometricGrowthCapacity<0x00634e80u>);

NFS_BIND_CODE(0x00634ea0, nfs::array::GeometricGrowthCapacity<0x00634ea0u>);
NFS_DIAGNOSTIC_CODE(0x00634ea0, nfs::array::GeometricGrowthCapacity<0x00634ea0u>);

NFS_BIND_CODE(0x00673d50, nfs::array::GeometricGrowthCapacity<0x00673d50u>);
NFS_DIAGNOSTIC_CODE(0x00673d50, nfs::array::GeometricGrowthCapacity<0x00673d50u>);

NFS_BIND_CODE(0x00673d70, nfs::array::GeometricGrowthCapacity<0x00673d70u>);
NFS_DIAGNOSTIC_CODE(0x00673d70, nfs::array::GeometricGrowthCapacity<0x00673d70u>);

NFS_BIND_CODE(0x00673da0, nfs::array::GeometricGrowthCapacity<0x00673da0u>);
NFS_DIAGNOSTIC_CODE(0x00673da0, nfs::array::GeometricGrowthCapacity<0x00673da0u>);

NFS_BIND_CODE(0x00673dc0, nfs::array::GeometricGrowthCapacity<0x00673dc0u>);
NFS_DIAGNOSTIC_CODE(0x00673dc0, nfs::array::GeometricGrowthCapacity<0x00673dc0u>);

NFS_BIND_CODE(0x00673de0, nfs::array::GeometricGrowthCapacity<0x00673de0u>);
NFS_DIAGNOSTIC_CODE(0x00673de0, nfs::array::GeometricGrowthCapacity<0x00673de0u>);

NFS_BIND_CODE(0x00673e00, nfs::array::GeometricGrowthCapacity<0x00673e00u>);
NFS_DIAGNOSTIC_CODE(0x00673e00, nfs::array::GeometricGrowthCapacity<0x00673e00u>);

NFS_BIND_CODE(0x00673e20, nfs::array::GeometricGrowthCapacity<0x00673e20u>);
NFS_DIAGNOSTIC_CODE(0x00673e20, nfs::array::GeometricGrowthCapacity<0x00673e20u>);

NFS_BIND_CODE(0x00673e40, nfs::array::GeometricGrowthCapacity<0x00673e40u>);
NFS_DIAGNOSTIC_CODE(0x00673e40, nfs::array::GeometricGrowthCapacity<0x00673e40u>);

NFS_BIND_CODE(0x00673e60, nfs::array::GeometricGrowthCapacity<0x00673e60u>);
NFS_DIAGNOSTIC_CODE(0x00673e60, nfs::array::GeometricGrowthCapacity<0x00673e60u>);

NFS_BIND_CODE(0x00673e80, nfs::array::GeometricGrowthCapacity<0x00673e80u>);
NFS_DIAGNOSTIC_CODE(0x00673e80, nfs::array::GeometricGrowthCapacity<0x00673e80u>);

NFS_BIND_CODE(0x00673ea0, nfs::array::GeometricGrowthCapacity<0x00673ea0u>);
NFS_DIAGNOSTIC_CODE(0x00673ea0, nfs::array::GeometricGrowthCapacity<0x00673ea0u>);

NFS_BIND_CODE(0x00673ec0, nfs::array::GeometricGrowthCapacity<0x00673ec0u>);
NFS_DIAGNOSTIC_CODE(0x00673ec0, nfs::array::GeometricGrowthCapacity<0x00673ec0u>);

NFS_BIND_CODE(0x00673ee0, nfs::array::GeometricGrowthCapacity<0x00673ee0u>);
NFS_DIAGNOSTIC_CODE(0x00673ee0, nfs::array::GeometricGrowthCapacity<0x00673ee0u>);

NFS_BIND_CODE(0x00673f00, nfs::array::GeometricGrowthCapacity<0x00673f00u>);
NFS_DIAGNOSTIC_CODE(0x00673f00, nfs::array::GeometricGrowthCapacity<0x00673f00u>);

NFS_BIND_CODE(0x00673f20, nfs::array::GeometricGrowthCapacity<0x00673f20u>);
NFS_DIAGNOSTIC_CODE(0x00673f20, nfs::array::GeometricGrowthCapacity<0x00673f20u>);

NFS_BIND_CODE(0x00673f40, nfs::array::GeometricGrowthCapacity<0x00673f40u>);
NFS_DIAGNOSTIC_CODE(0x00673f40, nfs::array::GeometricGrowthCapacity<0x00673f40u>);

NFS_BIND_CODE(0x00673f60, nfs::array::GeometricGrowthCapacity<0x00673f60u>);
NFS_DIAGNOSTIC_CODE(0x00673f60, nfs::array::GeometricGrowthCapacity<0x00673f60u>);

NFS_BIND_CODE(0x006741c0, nfs::array::GeometricGrowthCapacity<0x006741c0u>);
NFS_DIAGNOSTIC_CODE(0x006741c0, nfs::array::GeometricGrowthCapacity<0x006741c0u>);

NFS_BIND_CODE(0x00674350, nfs::array::GeometricGrowthCapacity<0x00674350u>);
NFS_DIAGNOSTIC_CODE(0x00674350, nfs::array::GeometricGrowthCapacity<0x00674350u>);

NFS_BIND_CODE(0x006ef650, nfs::array::GeometricGrowthCapacity<0x006ef650u>);
NFS_DIAGNOSTIC_CODE(0x006ef650, nfs::array::GeometricGrowthCapacity<0x006ef650u>);

NFS_BIND_CODE(0x006ef670, nfs::array::GeometricGrowthCapacity<0x006ef670u>);
NFS_DIAGNOSTIC_CODE(0x006ef670, nfs::array::GeometricGrowthCapacity<0x006ef670u>);

NFS_BIND_CODE(0x006ef6a0, nfs::array::GeometricGrowthCapacity<0x006ef6a0u>);
NFS_DIAGNOSTIC_CODE(0x006ef6a0, nfs::array::GeometricGrowthCapacity<0x006ef6a0u>);

NFS_BIND_CODE(0x00705370, nfs::array::GeometricGrowthCapacity<0x00705370u>);
NFS_DIAGNOSTIC_CODE(0x00705370, nfs::array::GeometricGrowthCapacity<0x00705370u>);

NFS_BIND_CODE(0x00705410, nfs::array::GeometricGrowthCapacity<0x00705410u>);
NFS_DIAGNOSTIC_CODE(0x00705410, nfs::array::GeometricGrowthCapacity<0x00705410u>);

NFS_BIND_CODE(0x0074c6b0, nfs::array::GeometricGrowthCapacity<0x0074c6b0u>);
NFS_DIAGNOSTIC_CODE(0x0074c6b0, nfs::array::GeometricGrowthCapacity<0x0074c6b0u>);

NFS_BIND_CODE(0x00771060, nfs::array::GeometricGrowthCapacity<0x00771060u>);
NFS_DIAGNOSTIC_CODE(0x00771060, nfs::array::GeometricGrowthCapacity<0x00771060u>);
