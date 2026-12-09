#include "game/attrib/database/current_database.h"
#include "game/containers/pair_sequence.h"
#include "game/ai/navigation/traffic_manager_internal.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
constexpr unsigned kTrafficClass=0x20d08342u;
using ReserveCatalog=void NFS_THISCALL(TrafficPatternCatalog*,unsigned);
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void OpenPattern(attrib::CollectionHandle& handle,unsigned key) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    // FindCollection borrows the preceding HandleInit's two pending zeros.
    asm volatile("pushl $0\n\tpushl $0\n\tpushl %%esi\n\tpushl $0x20d08342\n\t"
        "call %P[find]\n\taddl $8,%%esp\n\tpushl %%eax\n\t"
        "movl %%ebx,%%ecx\n\tcall %P[init]"
        ::"b"(&handle),"S"(key),[find]"i"(&attrib::FindCollection),[init]"i"(&attrib::HandleInit)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
TrafficPatternName* UpperBound(TrafficPatternCatalog& catalog,unsigned hash) {
    unsigned where=reinterpret_cast<unsigned>(catalog.first);
    const unsigned bytes=reinterpret_cast<unsigned>(catalog.last)-where;
    int remaining=static_cast<int>(bytes)>>3;
    while(remaining>0) {
        const int half=remaining/2;
        const unsigned middle=where+(static_cast<unsigned>(half)<<3);
        const int current=*reinterpret_cast<const volatile int*>(middle);
        if(static_cast<int>(hash)<current) remaining=half;
        else { where=middle+8u; remaining+=-1-half; }
    }
    return reinterpret_cast<TrafficPatternName*>(where);
}
}
void AITrafficManager::BuildPopulationPatternCatalog(Lifetime& state) {
    const auto* const trafficClass = static_cast<const attrib::Class*>(
        attrib::DatabaseFindClass(::nfs::attrib::CurrentDatabase(), kTrafficClass));
    if(trafficClass==nullptr) return;
    ClearPopulationPatternCatalog();
    const unsigned count=trafficClass->CollectionCount();
    CodeAt<ReserveCatalog>(0x004382f0)(&patternCatalog,count);
    unsigned key=trafficClass->FirstCollectionKey();
    while(key!=0) {
        OpenPattern(state.localPattern,key);
        unsigned base=state.localPattern.base;
        asm volatile("" : "+r"(base) : : "memory");
        state.credit=8;
        if(base==0) {
            base=reinterpret_cast<unsigned>(attrib::DefaultValuePtr(4));
            state.localPattern.base=base;
        }
        const char* const name=*reinterpret_cast<const char* const volatile*>(base);
        state.credit=9;
        TrafficPatternName value{str::Hash(name),key};
        void* const where=UpperBound(patternCatalog,value.hash);
        ::nfs::containers::PairSequence::InsertPooled(reinterpret_cast<::nfs::containers::PairSequenceState*>(&patternCatalog), where, 1u, &value);
        key=trafficClass->NextCollectionKey(key);
        state.credit=6;
        state.localPattern.Release();
    }
}
}
