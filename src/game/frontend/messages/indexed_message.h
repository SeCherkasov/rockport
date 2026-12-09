#pragma once

namespace nfs::frontend {
// Original RelayIndexedMessage comparison tree at 0x005724D0.
inline int ResolveIndexedMessage(unsigned message) {
    int index = -1;

    switch (message) {
        case 0x480df13fu:
        case 0x4a7c2341u:
        case 0xb205316cu:
        case 0xe7dafaeeu:
            index = 0x00;
            break;
        case 0x48122792u:
        case 0x4a805994u:
        case 0x4ac5e165u:
            index = 0x02;
            break;
        case 0x9afa53a7u:
            index = 0x03;
            break;
        case 0x7b6b89d7u:
        case 0xfc543e69u:
            index = 0x04;
            break;
        case 0x480c9a58u:
        case 0x4a7acc5au:
            index = 0x05;
            break;
        case 0xdc49a694u:
            index = 0x06;
            break;
        case 0x610fb233u:
        case 0x610fb234u:
        case 0x610fb235u:
        case 0x610fb236u:
        case 0x610fb237u:
        case 0x610fb238u:
        case 0x9b59e056u:
            index = 0x07;
            break;
        case 0x6b283007u:
        case 0x6bc1cd5du:
        case 0xc989909fu:
            index = 0x0a;
            break;
        case 0xe3fb93beu:
        case 0xf4b32d4du:
        case 0xfabbbf40u:
            index = 0x0b;
            break;
        case 0x7d35da25u:
        case 0x905fb857u:
            index = 0x0c;
            break;
        case 0xee54c987u:
            index = 0x0d;
            break;
        case 0x5c928ac2u:
            index = 0x0e;
            break;
        case 0x6a95f040u:
            index = 0x0f;
            break;
        case 0x6a9aa0eau:
            index = 0x10;
            break;
        case 0x65a03426u:
            index = 0x11;
            break;
        case 0x4e7ccc80u:
            index = 0x12;
            break;
        case 0xac57bdb2u:
            index = 0x13;
            break;
        case 0x1cfad52bu:
            index = 0x14;
            break;
        case 0x91970159u:
            index = 0x15;
            break;
        case 0xc477473au:
            index = 0x16;
            break;
        case 0x5a0fdf7cu:
            index = 0x18;
            break;
        case 0x5a0fdf7du:
        case 0xc45af53bu:
            index = 0x19;
            break;
        case 0x43be891au:
        case 0x4fb99ccdu:
            index = 0x1a;
            break;
        case 0x334f3b79u:
            index = 0x1b;
            break;
        case 0x334f3b7au:
        case 0x4810a91bu:
            index = 0x1c;
            break;
        case 0x2dd4fe18u:
            index = 0x26;
            break;
        case 0x56d0cb98u:
            index = 0x27;
            break;
        case 0x3159062bu:
            index = 0x28;
            break;
        case 0x46bb84c6u:
        case 0x4fb99cceu:
            index = 0x29;
            break;
        case 0x1e9ae519u:
            index = 0x2a;
            break;
        case 0x90429475u:
            index = 0x2e;
            break;
        case 0x2ac2cd24u:
            index = 0x2f;
            break;
        case 0x802009f9u:
            index = 0x30;
            break;
        case 0xddd9c41eu:
            index = 0x31;
            break;
        case 0x4beaf019u:
            index = 0x32;
            break;
        case 0x2e287c68u:
            index = 0x33;
            break;
        case 0xed78878cu:
            index = 0x34;
            break;
        case 0xb8afe646u:
            index = 0x35;
            break;
        case 0x2e21e843u:
            index = 0x36;
            break;
        case 0x4fbfb02bu:
        case 0x7358a1f0u:
        case 0xaab576abu:
            index = 0x4a;
            break;
        case 0xa4f871dbu:
        case 0xdedf0b4cu:
            index = 0x4b;
            break;
        case 0x4e1da7e5u:
            index = 0x55;
            break;
        case 0xb25c8563u:
            index = 0x56;
            break;
        case 0x299148c8u:
            index = 0x57;
            break;
        case 0x145b13c0u:
        case 0x58aa827au:
            index = 0x58;
            break;
        case 0x478ffb47u:
        case 0x8c40ed95u:
        case 0xc4a06d0fu:
            index = 0x59;
            break;
        case 0xb6471cc6u:
            index = 0x5a;
            break;
        case 0x1abbe49bu:
        case 0xb1bf9795u:
            index = 0x67;
            break;
        case 0x7238782du:
        case 0xe9b28a67u:
            index = 0x68;
            break;
        case 0x52f69b81u:
        case 0xab7a5fc7u:
            index = 0x69;
            break;
        case 0x4949060au:
        case 0xe28cac90u:
            index = 0x6a;
            break;
        case 0x0a888ddcu:
        case 0xa3cc3462u:
            index = 0x6b;
            break;
        case 0x81da4b22u:
        case 0xf9545d5cu:
            index = 0x6c;
            break;
        case 0x59e562d8u:
        case 0xd15f7512u:
            index = 0x6d;
            break;
        case 0x8f7385abu:
        case 0xd792ff31u:
            index = 0x6e;
            break;
        case 0x08464444u:
        case 0x3a62513eu:
            index = 0x6f;
            break;
        case 0x3b7fac4cu:
        case 0x8e2658c6u:
            index = 0x70;
            break;
        case 0x6b267e15u:
        case 0xe2a0904fu:
            index = 0x71;
            break;
        case 0x01cd9276u:
        case 0x97b397b0u:
            index = 0x72;
            break;
        case 0x4688f23fu:
        case 0x84d07af9u:
            index = 0x73;
            break;
        case 0x40927e58u:
        case 0xcaf4d21eu:
            index = 0x74;
            break;
        case 0x3b7ff2abu:
        case 0x8e269f25u:
            index = 0x75;
            break;
        case 0x52f29a56u:
            index = 0x76;
            break;
        case 0x54ebd897u:
            index = 0x7b;
            break;
        case 0xb4ff8cd3u:
            index = 0x7c;
            break;
        case 0xadce9eecu:
            index = 0x7d;
            break;
        case 0x14c85c88u:
            index = 0x7e;
            break;
        case 0x2e70dc92u:
            index = 0x7f;
            break;
        case 0xfa274177u:
            index = 0x80;
            break;
        case 0xba0159b3u:
            index = 0x81;
            break;
        case 0xad0fbb98u:
            index = 0x82;
            break;
        case 0x14c293b4u:
            index = 0x83;
            break;
        case 0xa07f7ea9u:
            index = 0x84;
            break;
        case 0x4a7e0941u:
            index = 0x85;
            break;
        case 0x672dfafdu:
            index = 0x86;
            break;
        case 0x50b3fa79u:
            index = 0x87;
            break;
        case 0x7f63059bu:
            index = 0x88;
            break;
        case 0x9f032957u:
            index = 0x89;
            break;
        case 0x1b325f9du:
            index = 0x8a;
            break;
        case 0xa6362b4bu:
            index = 0x8b;
            break;
        case 0x00b06e92u:
            index = 0x8c;
            break;
        case 0xd93bcf6eu:
            index = 0x8d;
            break;
        case 0x0bddc0d2u:
            index = 0x8e;
            break;
        case 0xee0eea7eu:
            index = 0x8f;
            break;
        case 0x48ed7349u:
            index = 0x90;
            break;
        case 0x44d43738u:
            index = 0x91;
            break;
        case 0x0217c99fu:
            index = 0x92;
            break;
        case 0xb11fb113u:
            index = 0x93;
            break;
        case 0x1ca2354cu:
            index = 0x94;
            break;
        case 0xea2747c5u:
            index = 0x95;
            break;
        case 0x63e5ed6fu:
            index = 0x96;
            break;
        case 0x958e0bd3u:
            index = 0x97;
            break;
        case 0x746d7cdbu:
            index = 0x98;
            break;
        case 0x7c002dcau:
            index = 0x99;
            break;
        case 0xb86367cbu:
            index = 0x9a;
            break;
        case 0x4b680587u:
            index = 0x9b;
            break;
        case 0x80f21152u:
            index = 0x9c;
            break;
        case 0x4f072ecau:
            index = 0x9d;
            break;
        case 0x997dd91du:
            index = 0x9e;
            break;
        case 0x6e437a7bu:
            index = 0x9f;
            break;
        default:
            break;
    }

    return index;
}
}
