#include "game/containers/key_partition.h"
#include "game/containers/predicate_word_ordering.h"
#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"
#include "core/original.h"

// _Unguarded_partition out of MSVC 7.1's <algorithm>, ten instantiations of
// it: four over four-byte elements, three over eight-byte pairs keyed on the
// first word, and three more over four-byte elements with the comparison
// passed in. stl/sort.cpp holds the introsort loop that calls them, and the
// comment there carries the shape of the whole algorithm.
//
// This is the three-way partition, not the two-way one. It keeps the run of
// elements EQUAL to the pivot together in the middle and reports both of its
// ends, which is what lets the caller recurse into two ranges and leave the
// middle alone. That is why every comparison appears twice -- `ja` and then
// `jb` off the same flags: less, greater, and equal are three answers here,
// and the STL spells them with two calls of one predicate.
//
//     _Mid = _First + (_Last - _First) / 2;
//     _Median(_First, _Mid, _Last - 1);
//     _Pfirst = _Mid, _Plast = _Pfirst + 1;
//     while (_First < _Pfirst && *(_Pfirst - 1) == *_Pfirst) --_Pfirst;
//     while (_Plast < _Last && *_Plast == *_Pfirst) ++_Plast;
//     _Gfirst = _Plast, _Glast = _Pfirst;
//     for (;;) {
//         for (; _Gfirst < _Last; ++_Gfirst)
//             if      (*_Pfirst < *_Gfirst) ;
//             else if (*_Gfirst < *_Pfirst) break;
//             else swap(*_Plast++, *_Gfirst);
//         for (; _First < _Glast; --_Glast)
//             if      (*(_Glast - 1) < *_Pfirst) ;
//             else if (*_Pfirst < *(_Glast - 1)) break;
//             else swap(*--_Pfirst, *(_Glast - 1));
//         if (_Glast == _First && _Gfirst == _Last) return {_Pfirst, _Plast};
//         if (_Glast == _First) {
//             if (_Plast != _Gfirst) swap(*_Pfirst, *_Plast);
//             ++_Plast; swap(*_Pfirst++, *_Gfirst++);
//         } else if (_Gfirst == _Last) {
//             --_Glast; --_Pfirst;
//             if (_Glast != _Pfirst) swap(*_Glast, *_Pfirst);
//             swap(*_Pfirst, *--_Plast);
//         } else swap(*_Gfirst++, *--_Glast);
//     }
//
// The comparison is UNSIGNED in all five (`ja` / `jb`, never `jg` / `jl`), and
// on eight-byte elements it reads the first word only -- the second travels
// with it and is never looked at.
//
// The _Median each one reaches is the number that separates the copies, and
// nothing else is. Two of those addresses are already ours; they are still
// reached by address, for the same reason stl/sort.cpp says next door.

namespace nfs::stl {
namespace {

// What the partition hands back: the two ends of the equal run. MSVC returns
// it through a hidden first argument, and the original writes the second word
// before the first.
struct PartitionResult {
    unsigned char* first;   // +0x00
    unsigned char* second;  // +0x04
};

struct Wide {
    unsigned key;    // +0x00
    unsigned value;  // +0x04
};

using Median4Fn = void(unsigned* first, unsigned* mid, unsigned* last);

using Median8Fn = void(Wide* first, Wide* mid, Wide* last);

void Swap4(unsigned* lhs, unsigned* rhs) {
    const unsigned held = *lhs;
    *lhs = *rhs;
    *rhs = held;
}

void Swap8(Wide* lhs, Wide* rhs) {
    const Wide held = *lhs;
    *lhs = *rhs;
    *rhs = held;
}

}  // namespace

// 0x005ED170 and one copy: four-byte elements.
template <unsigned Median>
__attribute__((always_inline)) static inline void UnguardedPartition4(PartitionResult* result, unsigned* first,
                         unsigned* last) {
    unsigned* const mid = first + (last - first) / 2;
    CodeAddress<Median4Fn*>(Median)(first, mid, last - 1);

    unsigned* pfirst = mid;
    unsigned* plast = mid + 1;
    while (first < pfirst && *(pfirst - 1) == *pfirst) {
        --pfirst;
    }
    while (plast < last && *plast == *pfirst) {
        ++plast;
    }

    unsigned* gfirst = plast;
    unsigned* glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (*pfirst < *gfirst) {
                continue;
            }
            if (*gfirst < *pfirst) {
                break;
            }
            Swap4(plast, gfirst);
            ++plast;
        }
        for (; first < glast; --glast) {
            if (*(glast - 1) < *pfirst) {
                continue;
            }
            if (*pfirst < *(glast - 1)) {
                break;
            }
            --pfirst;
            Swap4(pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            reinterpret_cast<containers::PartitionRun*>(result)->last =
                reinterpret_cast<std::uintptr_t>(plast);
            reinterpret_cast<containers::PartitionRun*>(result)->first =
                reinterpret_cast<std::uintptr_t>(pfirst);
            return;
        }
        if (glast == first) {
            if (plast != gfirst) {
                Swap4(pfirst, plast);
            }
            ++plast;
            Swap4(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else if (gfirst == last) {
            --glast;
            --pfirst;
            if (glast != pfirst) {
                Swap4(glast, pfirst);
            }
            --plast;
            Swap4(pfirst, plast);
        } else {
            --glast;
            Swap4(gfirst, glast);
            ++gfirst;
        }
    }
}

// 0x004C9A30 and two copies: eight-byte pairs, keyed on the first word.
template <unsigned Median>
__attribute__((always_inline)) static inline void UnguardedPartition8(PartitionResult* result, Wide* first, Wide* last) {
    Wide* const mid = first + (last - first) / 2;
    if constexpr (Median == 0x004c7390u || Median == 0x005d3740u ||
                  Median == 0x005d37d0u) {
        containers::KeyHeapOrdering::SelectPairPivot(first, mid, last - 1);
    } else {
        CodeAddress<Median8Fn*>(Median)(first, mid, last - 1);
    }

    Wide* pfirst = mid;
    Wide* plast = mid + 1;
    while (first < pfirst && (pfirst - 1)->key == pfirst->key) {
        --pfirst;
    }
    while (plast < last && plast->key == pfirst->key) {
        ++plast;
    }

    Wide* gfirst = plast;
    Wide* glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (pfirst->key < gfirst->key) {
                continue;
            }
            if (gfirst->key < pfirst->key) {
                break;
            }
            Swap8(plast, gfirst);
            ++plast;
        }
        for (; first < glast; --glast) {
            if ((glast - 1)->key < pfirst->key) {
                continue;
            }
            if (pfirst->key < (glast - 1)->key) {
                break;
            }
            --pfirst;
            Swap8(pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            reinterpret_cast<containers::PartitionRun*>(result)->last =
                reinterpret_cast<std::uintptr_t>(plast);
            reinterpret_cast<containers::PartitionRun*>(result)->first =
                reinterpret_cast<std::uintptr_t>(pfirst);
            return;
        }
        if (glast == first) {
            if (plast != gfirst) {
                Swap8(pfirst, plast);
            }
            ++plast;
            Swap8(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else if (gfirst == last) {
            --glast;
            --pfirst;
            if (glast != pfirst) {
                Swap8(glast, pfirst);
            }
            --plast;
            Swap8(pfirst, plast);
        } else {
            --glast;
            Swap8(gfirst, glast);
            ++gfirst;
        }
    }
}

// 0x0042DD40 and three copies: four-byte elements again, and the comparison
// passed in rather than built in. Every one of the six comparisons above turns
// into two calls of it here -- less, greater and equal are still three answers,
// and the predicate gives one bit at a time.
template <unsigned Med3>
void UnguardedPartitionPred(PredicatePartitionRun* result, unsigned* first,
                            unsigned* last, WordOrderPredicate* less) {
    unsigned* const mid = first + (last - first) / 2;
    MedianPred<Med3>(first, mid, last - 1, less);

    unsigned* pfirst = mid;
    unsigned* plast = mid + 1;
    while (first < pfirst && less(*(pfirst - 1), *pfirst) == 0 &&
           less(*pfirst, *(pfirst - 1)) == 0) {
        --pfirst;
    }
    while (plast < last && less(*plast, *pfirst) == 0 &&
           less(*pfirst, *plast) == 0) {
        ++plast;
    }

    unsigned* gfirst = plast;
    unsigned* glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (less(*pfirst, *gfirst) != 0) {
                continue;
            }
            if (less(*gfirst, *pfirst) != 0) {
                break;
            }
            Swap4(plast, gfirst);
            ++plast;
        }
        for (; first < glast; --glast) {
            if (less(*(glast - 1), *pfirst) != 0) {
                continue;
            }
            if (less(*pfirst, *(glast - 1)) != 0) {
                break;
            }
            --pfirst;
            Swap4(pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            result->first = reinterpret_cast<unsigned char*>(pfirst);
            result->second = reinterpret_cast<unsigned char*>(plast);
            return;
        }
        if (glast == first) {
            if (plast != gfirst) {
                Swap4(pfirst, plast);
            }
            ++plast;
            Swap4(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else if (gfirst == last) {
            --glast;
            --pfirst;
            if (glast != pfirst) {
                Swap4(glast, pfirst);
            }
            --plast;
            Swap4(pfirst, plast);
        } else {
            --glast;
            Swap4(gfirst, glast);
            ++gfirst;
        }
    }
}

}  // namespace nfs::stl

namespace nfs::containers {
PartitionRun* KeyPartition::Resolvers(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition8<0x005d3740u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<stl::Wide*>(first), reinterpret_cast<stl::Wide*>(last));
    return result;
}
PartitionRun* KeyPartition::Builtins(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition8<0x005d37d0u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<stl::Wide*>(first), reinterpret_cast<stl::Wide*>(last));
    return result;
}
PartitionRun* KeyPartition::AudioEffects(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition8<0x004c7390u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<stl::Wide*>(first), reinterpret_cast<stl::Wide*>(last));
    return result;
}
PartitionRun* KeyPartition::GameplayEntries(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition8<0x005eafc0u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<stl::Wide*>(first), reinterpret_cast<stl::Wide*>(last));
    return result;
}
PartitionRun* KeyPartition::GameplayKeys(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition4<0x005eb0d0u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last));
    return result;
}
PartitionRun* KeyPartition::GameplayRecords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition4<0x005eb230u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last));
    return result;
}
PartitionRun* KeyPartition::RequestWords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition4<0x007092d0u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last));
    return result;
}
PartitionRun* KeyPartition::PursuitWords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition4<0x00709560u>(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last));
    return result;
}
}  // namespace nfs::containers


NFS_BIND_CODE(0x005ed170, nfs::containers::KeyPartition::GameplayKeys);
NFS_DIAGNOSTIC_CODE(0x005ed170, nfs::containers::KeyPartition::GameplayKeys);
NFS_BIND_CODE(0x005ed350, nfs::containers::KeyPartition::GameplayRecords);
NFS_DIAGNOSTIC_CODE(0x005ed350, nfs::containers::KeyPartition::GameplayRecords);

NFS_BIND_CODE(0x0070b960, nfs::containers::KeyPartition::RequestWords);
NFS_DIAGNOSTIC_CODE(0x0070b960, nfs::containers::KeyPartition::RequestWords);
NFS_BIND_CODE(0x0070bef0, nfs::containers::KeyPartition::PursuitWords);
NFS_DIAGNOSTIC_CODE(0x0070bef0, nfs::containers::KeyPartition::PursuitWords);

NFS_BIND_CODE(0x0042dd40, nfs::stl::UnguardedPartitionPred<0x0041e7c0u>);
NFS_DIAGNOSTIC_CODE(0x0042dd40, nfs::stl::UnguardedPartitionPred<0x0041e7c0u>);
NFS_BIND_CODE(0x004f4770, nfs::stl::UnguardedPartitionPred<0x004eb4f0u>);
NFS_DIAGNOSTIC_CODE(0x004f4770, nfs::stl::UnguardedPartitionPred<0x004eb4f0u>);
NFS_BIND_CODE(0x0067e540, nfs::stl::UnguardedPartitionPred<0x00676c80u>);
NFS_DIAGNOSTIC_CODE(0x0067e540, nfs::stl::UnguardedPartitionPred<0x00676c80u>);
NFS_BIND_CODE(0x0070bab0, nfs::stl::UnguardedPartitionPred<0x00707070u>);
NFS_DIAGNOSTIC_CODE(0x0070bab0, nfs::stl::UnguardedPartitionPred<0x00707070u>);

NFS_BIND_CODE(0x004c9a30, nfs::containers::KeyPartition::AudioEffects);
NFS_DIAGNOSTIC_CODE(0x004c9a30, nfs::containers::KeyPartition::AudioEffects);
NFS_BIND_CODE(0x005d4b00, nfs::containers::KeyPartition::Resolvers);
NFS_DIAGNOSTIC_CODE(0x005d4b00, nfs::containers::KeyPartition::Resolvers);
NFS_BIND_CODE(0x005d4cc0, nfs::containers::KeyPartition::Builtins);
NFS_DIAGNOSTIC_CODE(0x005d4cc0, nfs::containers::KeyPartition::Builtins);
NFS_BIND_CODE(0x005ecf10, nfs::containers::KeyPartition::GameplayEntries);
NFS_DIAGNOSTIC_CODE(0x005ecf10, nfs::containers::KeyPartition::GameplayEntries);
