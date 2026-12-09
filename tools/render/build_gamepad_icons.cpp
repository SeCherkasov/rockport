// Host C++17 gamepad artwork packer.
#include "texture_pack_builder.h"
int main(int argc,char** argv) try {
    if(argc!=3) throw std::runtime_error("usage: build_gamepad_icons <dds-directory> <output.tpk>");
    return build_texture_pack(argv[1],argv[2],"NFSMOSTWANTEDWIDESCREENFIX",0xb3aeffbcu,"",{},"NFSMostWantedWidescreenFix");
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
