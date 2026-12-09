#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

}  // namespace

// -------------------------------------------------------------- predicates

// 0x00852910. A small rule evaluated against a record of facts.
//
// The rule is a header of three words -- a value, a mask and a count -- and
// then up to six terms; the facts are a header word and then the values the
// terms are about, at the matching offsets. Anything past the sixth term is
// not looked at, and a rule with no terms is only its header.
//
// Every term is one word and carries three things at once: the low two bits
// pick the comparison, bit 2 picks how the term joins the running answer, and
// what is left, shifted down by three, is the number compared against. The
// first term's join bit is the one that folds in the header's own test, which
// is why it is read a second time at the end.
//
// The joins are `and` unless the bit says `or`, and they are strictly left to
// right: there is no precedence here.
int EvaluateRule_852910(const void* rule, const void* facts) {
    const unsigned key = At<unsigned>(facts, 0x0);
    const unsigned mask = At<unsigned>(rule, 0x4);
    const int header = (At<unsigned>(rule, 0x0) & mask) == (mask & key) ? 1 : 0;

    int count = At<int>(rule, 0x8);
    if (count > 6) {
        count = 6;
    } else if (count <= 0) {
        return header;
    }

    int term[6];
    for (int index = 0; index < count; ++index) {
        const unsigned word = At<unsigned>(rule, 0xc + 4u * index);
        const int wanted = static_cast<int>(word >> 3);
        const int found = At<int>(facts, 0xc + 4u * index);
        switch (word & 3u) {
            case 0:
                term[index] = found == wanted ? 1 : 0;
                break;
            case 1:
                term[index] = found != wanted ? 1 : 0;
                break;
            case 2:
                term[index] = found <= wanted ? 1 : 0;
                break;
            default:
                term[index] = found >= wanted ? 1 : 0;
                break;
        }
    }

    int answer = term[0];
    for (int index = 1; index < count; ++index) {
        if ((At<unsigned>(rule, 0xc + 4u * index) & 4u) != 0) {
            answer |= term[index];
        } else {
            answer &= term[index];
        }
    }

    if ((At<unsigned>(rule, 0xc) & 4u) != 0) {
        return answer | header;
    }
    return answer & header;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00852910, nfs::net::EvaluateRule_852910);
NFS_DIAGNOSTIC_CODE(0x00852910, nfs::net::EvaluateRule_852910);
