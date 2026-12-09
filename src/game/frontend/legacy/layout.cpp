#include "game/frontend/scripts/fereflist.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/legacy/beb70_feminlist.h"
#include "game/frontend/legacy/fejoypad.h"
#include "game/frontend/original_data/objects.h"

// One run of 0x005AD330..0x005AF9C0, the plain leaves of the layout and input
// code that sits there. Nothing in this file calls out of the image and
// nothing allocates: every body is arithmetic over its own object, a walk of a
// doubly linked list, or a pass over a grid of 0x30-byte cells.
//
// The remaining list and arithmetic leaves stay here; FEList owns its axis
// arrays and cells in frontend/widgets.

namespace nfs::frontend {
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The bit pattern of 1.0f, written as the instruction stream carries it.
const unsigned kOne = 0x3f800000u;

// The one predicate two pairs of functions here share: a small window of
// values with a hole in the middle of it.
int InWindow(unsigned value) {
    if (value < 0x200u || value > 0x204u) {
        return 0;
    }
    return value != 0x203u ? 1 : 0;
}

}  // namespace

// ------------------------------------------------------------- remainder ---

// 0x005ADC30. Remainder whose sign follows the divisor. A negative dividend is
// negated, divided and taken away from the divisor; a divisor of one or less
// answers zero rather than dividing at all. The positive half divides without
// checking, exactly as the original does -- a zero divisor faults there too.
int PositiveMod(int value, int modulus) {
    if (value >= 0) {
        return value % modulus;
    }
    if (modulus <= 1) {
        return 0;
    }
    return modulus - ((-value) % modulus);
}

// ----------------------------------------------------------- constructors ---

// 0x005AD330. Table, then two fields set to the word that is meant to be
// recognised in a dump rather than read as a number.
void* NFS_THISCALL Construct_5ad330(void* self) {
    auto* const obj = static_cast<BEB70_FEMinList*>(self);
    obj->field_0 = NFS_AT(rdata_008A2C14);
    At<unsigned>(self, 0x4) = 0xabadcafeu;
    At<unsigned>(self, 0x8) = 0xabadcafeu;
    return self;
}

// 0x005AD3B0. The same with a table of its own and one argument kept at +0xC.
void* NFS_THISCALL Construct_5ad3b0(void* self, unsigned value) {
    At<unsigned>(self, 0x4) = 0xabadcafeu;
    At<unsigned>(self, 0x8) = 0xabadcafeu;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14, 0x8);
    At<unsigned>(self, 0xc) = value;
    return self;
}

// 0x005AEE40. The same again, two more fields cleared behind the guards.
void* NFS_THISCALL Construct_5aee40(void* self) {
    At<unsigned>(self, 0x4) = 0xabadcafeu;
    At<unsigned>(self, 0x8) = 0xabadcafeu;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2C14, 0x18);
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    return self;
}

// 0x005ADA60. A 0x28-byte record put back to its starting state: two ones at
// +0x04 and +0x08, all ones at +0x24, zero elsewhere. +0x1C is left alone --
// the original writes +0x18 and then +0x20, skipping it.
void* NFS_THISCALL Construct_5ada60(void* self) {
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = kOne;
    At<unsigned>(self, 0x8) = kOne;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x24) = 0xffffffffu;
    return self;
}

// 0x005AF890. The array form of a neighbouring record, 0x30 bytes to the
// element. The body is written out because the fields do not take one value:
// -1 at the front, four ones spread through it, zero for the rest. The count
// is not known until runtime, so the loop around the body stays a loop -- it
// cannot fold into a fill, the stores inside it differ from each other.
void InitRecords_5af890(void* records, unsigned count) {
    unsigned char* item = static_cast<unsigned char*>(records);
    for (; count != 0; --count) {
        At<unsigned>(item, 0x0) = 0xffffffffu;
        At<unsigned>(item, 0x4) = kOne;
        At<unsigned>(item, 0x8) = kOne;
        At<unsigned>(item, 0xc) = 0u;
        At<unsigned>(item, 0x10) = 0u;
        At<unsigned>(item, 0x14) = 0u;
        At<unsigned>(item, 0x18) = 0u;
        At<unsigned>(item, 0x20) = 0u;
        At<unsigned>(item, 0x24) = 0u;
        At<unsigned>(item, 0x28) = kOne;
        At<unsigned>(item, 0x2c) = kOne;
        At<unsigned>(item, 0x1c) = 0u;
        item += 0x30;
    }
}

// ---------------------------------------------------------------- fields ---

// 0x005AD5B0. The link at +0x30 as it stands, or, when the flag at +0x2C is
// set, the end of the chain that starts there. The original reaches the chase
// with a bare jump; 0x005AD440 is ours already, so it goes by name.
void* NFS_THISCALL Link_5ad5b0(void* self) {
    void* const link = At<void*>(self, 0x30);
    if (At<unsigned char>(self, 0x2c) == 0) {
        return link;
    }
    return FERefList::ResolveHead(
        static_cast<FERefList*>(link));
}

// 0x005AD520. Twenty times over, as `lea` and `shl` rather than a multiply.
unsigned Scale_5ad520(unsigned value) {
    return value * 20u;
}

// 0x005AD660 and 0x005AD6C0: the window over the argument and over +0.
int InWindow_5ad660(unsigned value) { return InWindow(value); }

int NFS_THISCALL InWindow_5ad6c0(void* self) {
    return InWindow(At<unsigned>(self, 0x0));
}

// 0x005AD690 and 0x005AD6E0: the same window with one more value let through.
int InWindow_5ad690(unsigned value) {
    if (value == 0x2c1u) {
        return 1;
    }
    return InWindow(value);
}

int NFS_THISCALL InWindow_5ad6e0(void* self) {
    return InWindow_5ad690(At<unsigned>(self, 0x0));
}

// 0x005AD880. A store into the table the object keeps at +0.
void NFS_THISCALL Store_5ad880(void* self, unsigned index, void* value) {
    void** const table = At<void**>(self, 0x0);
    table[index] = value;
}

// 0x005ADA40. Three words in a row.
void NFS_THISCALL Store_5ada40(void* self, unsigned first, unsigned second,
                               unsigned third) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned>(self, 0x8) = third;
}

// ------------------------------------------------------------ small array ---

// 0x005AE6F0. Where in the array of 0xC-byte records at +4 the key first turns
// up, or -1. The count at +0 is read as signed.
int NFS_THISCALL IndexOf_5ae6f0(void* self, unsigned key) {
    const int count = At<int>(self, 0x0);
    if (count <= 0) {
        return -1;
    }
    unsigned char* item = At<unsigned char*>(self, 0x4);
    for (int index = 0; index < count; ++index) {
        if (At<unsigned>(item, 0x0) == key) {
            return index;
        }
        item += 0xc;
    }
    return -1;
}

// 0x005AE7C0. The same array put in order of the word at +8, ascending and
// without sign. Every record is compared with each one before it and swapped
// into place at once, so the pass is a sort by exchange rather than by
// insertion; the swap moves all three words through registers.
void NFS_THISCALL Sort_5ae7c0(void* self) {
    if (At<int>(self, 0x0) <= 1) {
        return;
    }
    for (int high = 1; high < At<int>(self, 0x0); ++high) {
        for (int low = 0; low < high; ++low) {
            unsigned char* const items = At<unsigned char*>(self, 0x4);
            unsigned char* const one = items + 0xc * high;
            unsigned char* const other = items + 0xc * low;
            if (At<unsigned>(one, 0x8) >= At<unsigned>(other, 0x8)) {
                continue;
            }
            const unsigned first = At<unsigned>(one, 0x0);
            const unsigned second = At<unsigned>(one, 0x4);
            const unsigned third = At<unsigned>(one, 0x8);
            At<unsigned>(one, 0x0) = At<unsigned>(other, 0x0);
            At<unsigned>(one, 0x4) = At<unsigned>(other, 0x4);
            At<unsigned>(one, 0x8) = At<unsigned>(other, 0x8);
            At<unsigned>(other, 0x0) = first;
            At<unsigned>(other, 0x4) = second;
            At<unsigned>(other, 0x8) = third;
        }
    }
}

// ----------------------------------------------------------------- masks ---

// 0x005AED50. A negative argument is refused outright; two of the kinds at +2
// refuse a zero one as well, and everything else is let through.
bool NFS_THISCALL Allows_5aed50(void* self, int value) {
    if (value < 0) {
        return false;
    }
    const unsigned char kind = At<unsigned char>(self, 0x2);
    if (kind == 3 || kind == 4) {
        return value != 0;
    }
    return true;
}

// ---------------------------------------------------------------- strings ---

// 0x005AED80 and 0x005AED90: case by hand over the ASCII letters only, with
// signed comparisons, so anything above 0x7F is left as it stands.
char ToUpper_5aed80(char value) {
    if (value >= 'a' && value <= 'z') {
        return static_cast<char>(value - 32);
    }
    return value;
}

char ToLower_5aed90(char value) {
    if (value >= 'A' && value <= 'Z') {
        return static_cast<char>(value + 0x20);
    }
    return value;
}

// 0x005AEDA0. Compare two strings with the case folded up, and answer the
// difference of the two folded characters where they part -- as signed chars
// widened, not as bytes.
int CompareNoCase_5aeda0(const char* first, const char* second) {
    for (;;) {
        const char left = ToUpper_5aed80(*first++);
        const char right = ToUpper_5aed80(*second++);
        if (left == 0 || left != right) {
            return static_cast<int>(left) - static_cast<int>(right);
        }
    }
}

// 0x005AEDE0. Whether the second string turns up inside the first. Two edges
// of it are worth writing down, because they are what the code does rather
// than what the name would promise: the run ends in a yes when the text runs
// out mid-comparison, and an empty pattern is a no, because the first
// character it is compared against is the terminator of the text and the text
// is known not to be empty by then.
bool Contains_5aede0(const char* text, const char* pattern) {
    if (text[0] == 0) {
        return false;
    }
    for (const char* at = text;; ++at) {
        if (at[0] == pattern[0]) {
            char have = at[1];
            if (have == 0) {
                return true;
            }
            for (unsigned index = 1;; ++index) {
                const char want = pattern[index];
                if (want == 0) {
                    return true;
                }
                if (have != want) {
                    break;
                }
                have = at[index + 1];
                if (have == 0) {
                    return true;
                }
            }
        }
        if (at[1] == 0) {
            return false;
        }
    }
}

// 0x005AF190. The string folded into a word, starting from all ones and
// multiplying by 0x21 a character at a time. A null pointer and an empty
// string both answer with the value it started from.
unsigned Hash_5af190(const char* text) {
    unsigned hash = 0xffffffffu;
    if (text == nullptr) {
        return hash;
    }
    for (; *text != 0; ++text) {
        hash = hash * 0x21u + static_cast<unsigned char>(*text);
    }
    return hash;
}

// ------------------------------------------------------------------ list ---

// 0x005AEE90. Put a node into the doubly linked list the object keeps -- next
// at +4, back at +8, head at +8 of the object, tail at +0xC, length at +4.
// A null second argument is a request to put the node at the head; a null
// first argument is nothing at all.
//
// The node comes back out again: it is in eax on every path out of the
// original, the early one included, and both callers return straight after the
// call without writing eax themselves.
void* NFS_THISCALL FEMinList_AddNode(void* self, void* after, void* node) {
    if (node == nullptr) {
        return node;
    }
    if (after != nullptr) {
        void* const next = At<void*>(after, 0x4);
        At<void*>(node, 0x4) = next;
        if (next != nullptr) {
            At<void*>(next, 0x8) = node;
        }
        At<void*>(node, 0x8) = after;
        At<void*>(after, 0x4) = node;
    } else {
        void* const head = At<void*>(self, 0x8);
        At<void*>(node, 0x4) = head;
        if (head != nullptr) {
            At<void*>(head, 0x8) = node;
        }
        At<void*>(node, 0x8) = nullptr;
        At<void*>(self, 0x8) = node;
    }
    if (At<void*>(self, 0xc) == after) {
        At<void*>(self, 0xc) = node;
    }
    At<unsigned>(self, 0x4) = At<unsigned>(self, 0x4) + 1u;
    return node;
}

// 0x005AEEE0. Whether the node is on that list.
bool NFS_THISCALL Holds_5aeee0(void* self, void* node) {
    for (void* at = At<void*>(self, 0x8); at != nullptr;
         at = At<void*>(at, 0x4)) {
        if (at == node) {
            return true;
        }
    }
    return false;
}

// 0x005AEF10. How far along that list the node is, or -1.
int NFS_THISCALL IndexOf_5aef10(void* self, void* node) {
    int index = 0;
    for (void* at = At<void*>(self, 0x8); at != nullptr;
         at = At<void*>(at, 0x4), ++index) {
        if (at == node) {
            return index;
        }
    }
    return -1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005ad330, nfs::frontend::Construct_5ad330);
NFS_DIAGNOSTIC_CODE(0x005ad330, nfs::frontend::Construct_5ad330);
NFS_BIND_CODE(0x005ad3b0, nfs::frontend::Construct_5ad3b0);
NFS_DIAGNOSTIC_CODE(0x005ad3b0, nfs::frontend::Construct_5ad3b0);
NFS_BIND_CODE(0x005ad520, nfs::frontend::Scale_5ad520);
NFS_DIAGNOSTIC_CODE(0x005ad520, nfs::frontend::Scale_5ad520);
NFS_BIND_CODE(0x005ad5b0, nfs::frontend::Link_5ad5b0);
NFS_DIAGNOSTIC_CODE(0x005ad5b0, nfs::frontend::Link_5ad5b0);
NFS_BIND_CODE(0x005ad660, nfs::frontend::InWindow_5ad660);
NFS_DIAGNOSTIC_CODE(0x005ad660, nfs::frontend::InWindow_5ad660);
NFS_BIND_CODE(0x005ad690, nfs::frontend::InWindow_5ad690);
NFS_DIAGNOSTIC_CODE(0x005ad690, nfs::frontend::InWindow_5ad690);
NFS_BIND_CODE(0x005ad6c0, nfs::frontend::InWindow_5ad6c0);
NFS_DIAGNOSTIC_CODE(0x005ad6c0, nfs::frontend::InWindow_5ad6c0);
NFS_BIND_CODE(0x005ad6e0, nfs::frontend::InWindow_5ad6e0);
NFS_DIAGNOSTIC_CODE(0x005ad6e0, nfs::frontend::InWindow_5ad6e0);
NFS_BIND_CODE(0x005ad880, nfs::frontend::Store_5ad880);
NFS_DIAGNOSTIC_CODE(0x005ad880, nfs::frontend::Store_5ad880);
NFS_BIND_CODE(0x005ada40, nfs::frontend::Store_5ada40);
NFS_DIAGNOSTIC_CODE(0x005ada40, nfs::frontend::Store_5ada40);
NFS_BIND_CODE(0x005ada60, nfs::frontend::Construct_5ada60);
NFS_DIAGNOSTIC_CODE(0x005ada60, nfs::frontend::Construct_5ada60);
NFS_BIND_CODE(0x005adc30, nfs::frontend::PositiveMod);
NFS_DIAGNOSTIC_CODE(0x005adc30, nfs::frontend::PositiveMod);
NFS_BIND_CODE(0x005ae6f0, nfs::frontend::IndexOf_5ae6f0);
NFS_DIAGNOSTIC_CODE(0x005ae6f0, nfs::frontend::IndexOf_5ae6f0);
NFS_BIND_CODE(0x005ae7c0, nfs::frontend::Sort_5ae7c0);
NFS_DIAGNOSTIC_CODE(0x005ae7c0, nfs::frontend::Sort_5ae7c0);
NFS_BIND_CODE(0x005aed50, nfs::frontend::Allows_5aed50);
NFS_DIAGNOSTIC_CODE(0x005aed50, nfs::frontend::Allows_5aed50);
NFS_BIND_CODE(0x005aed80, nfs::frontend::ToUpper_5aed80);
NFS_DIAGNOSTIC_CODE(0x005aed80, nfs::frontend::ToUpper_5aed80);
NFS_BIND_CODE(0x005aed90, nfs::frontend::ToLower_5aed90);
NFS_DIAGNOSTIC_CODE(0x005aed90, nfs::frontend::ToLower_5aed90);
NFS_BIND_CODE(0x005aeda0, nfs::frontend::CompareNoCase_5aeda0);
NFS_DIAGNOSTIC_CODE(0x005aeda0, nfs::frontend::CompareNoCase_5aeda0);
NFS_BIND_CODE(0x005aede0, nfs::frontend::Contains_5aede0);
NFS_DIAGNOSTIC_CODE(0x005aede0, nfs::frontend::Contains_5aede0);
NFS_BIND_CODE(0x005aee40, nfs::frontend::Construct_5aee40);
NFS_DIAGNOSTIC_CODE(0x005aee40, nfs::frontend::Construct_5aee40);
NFS_BIND_CODE(0x005aee90, nfs::frontend::FEMinList_AddNode);
NFS_DIAGNOSTIC_CODE(0x005aee90, nfs::frontend::FEMinList_AddNode);
NFS_BIND_CODE(0x005aeee0, nfs::frontend::Holds_5aeee0);
NFS_DIAGNOSTIC_CODE(0x005aeee0, nfs::frontend::Holds_5aeee0);
NFS_BIND_CODE(0x005aef10, nfs::frontend::IndexOf_5aef10);
NFS_DIAGNOSTIC_CODE(0x005aef10, nfs::frontend::IndexOf_5aef10);
NFS_BIND_CODE(0x005af190, nfs::frontend::Hash_5af190);
NFS_DIAGNOSTIC_CODE(0x005af190, nfs::frontend::Hash_5af190);
NFS_BIND_CODE(0x005af890, nfs::frontend::InitRecords_5af890);
NFS_DIAGNOSTIC_CODE(0x005af890, nfs::frontend::InitRecords_5af890);
