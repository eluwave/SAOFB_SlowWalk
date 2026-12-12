#define WALK_TEST
#include "main.cpp"
#include <cassert>
#include <cstdio>

int wmain(int argc, wchar_t** argv) {
    assert(argc==2);
    HANDLE file=CreateFileW(argv[1],GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    assert(file!=INVALID_HANDLE_VALUE);
    HANDLE mapping=CreateFileMappingW(file,nullptr,PAGE_READONLY|SEC_IMAGE,0,0,nullptr);
    assert(mapping);
    auto image=static_cast<Byte*>(MapViewOfFile(mapping,FILE_MAP_READ,0,0,0));
    assert(image);
    Byte* p=image+first;
    DWORD old;
    assert(VirtualProtect(p-8,3*stride+32,PAGE_EXECUTE_READWRITE,&old));
    Walk walk;
    p[3*stride]^=1;
    assert(!walk.install(image) && !memcmp(p,storeY,6));
    p[3*stride]^=1;
    assert(walk.install(image));
    for (int i=0;i<4;i++) {
        Byte* site=p+i*stride;
        // Only in this private mapping: initialize r11 from the second argument and return after the store.
        memcpy(site-3,"\x49\x89\xd3",3);
        site[6]=0xc3;
        FlushInstructionCache(GetCurrentProcess(),site-3,10);
        auto run=reinterpret_cast<void(*)(float,float*)>(site-3);
        for (bool held : {false,true,false}) {
            walk.scale(held);
            for (float input : {-1.f,0.f,1.f}) {
                float out[18]{};
                run(input,out);
                for (int j=0;j<18;j++)
                    assert(out[j]==(j==(i<2?15:14) ? input*(held?0.4f:1.f) : 0.f));
            }
        }
    }
    walk.restore();
    for (int i=0;i<4;i++) assert(!memcmp(p+i*stride,original(i),6));
    puts("PASS: mismatch rejection, four movement stores, press/release, untouched adjacent axes, restore");
}
