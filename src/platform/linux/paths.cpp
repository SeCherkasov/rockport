#include "core/paths.h"
#include <cstdio>
#include <cstring>
#include <unistd.h>
namespace nfs {
void PathNextToModule(const char* filename,char* out,unsigned size) {
    if(!size)return;
    const auto n=readlink("/proc/self/exe",out,size-1);
    if(n>0) {out[n]=0;char* slash=strrchr(out,'/');if(slash){snprintf(slash+1,size-(slash+1-out),"%s",filename);return;}}
    snprintf(out,size,"%s",filename);
}
}
