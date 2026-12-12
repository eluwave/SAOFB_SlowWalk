#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <cstring>
#include <initializer_list>
#include <cstdint>
#pragma comment(lib,"user32.lib")
#ifndef WALK_TEST
#include <Mod/CppUserModBase.hpp>
#endif

namespace {
using Byte = unsigned char;
constexpr size_t first = 0x4e2927, stride = 0xb0;
constexpr size_t page = 4096;
constexpr Byte storeY[] = {0xf3,0x41,0x0f,0x11,0x43,0x3c};
constexpr Byte storeX[] = {0xf3,0x41,0x0f,0x11,0x43,0x38};
const Byte* original(int i) { return i < 2 ? storeY : storeX; }

void relative(Byte* field, Byte* dest) {
    auto offset = static_cast<int32_t>(reinterpret_cast<intptr_t>(dest) -
                                       reinterpret_cast<intptr_t>(field+4));
    memcpy(field, &offset, 4);
}

struct Walk {
    Byte* code{};
    Byte* sites{};
    Byte jumps[4][6]{};

    void scale(bool down) {
        if (code) InterlockedExchange(reinterpret_cast<volatile LONG*>(code+page),
                                      down ? 0x3ecccccd : 0x3f800000); // 0.4f / 1.0f
    }

    bool install(Byte* image) {
        auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(image +
            reinterpret_cast<IMAGE_DOS_HEADER*>(image)->e_lfanew);
        if (nt->FileHeader.TimeDateStamp != 0x5e0517a6 ||
            nt->OptionalHeader.SizeOfImage != 0xfa65000) return false;
        sites = image+first;
        for (int i=0; i<4; ++i) {
            Byte* p = sites+i*stride;
            if (memcmp(p,original(i),6) || p[-5] != ((i==0 || i==3) ? 0x74 : 0x75) ||
                memcmp(p-4,"\x03\x0f\x57\xc1",4)) return false;
        }
        // Keep the four rel32 branches in range. Separate RX instructions and RW scale.
        auto base = reinterpret_cast<uintptr_t>(image);
        for (uintptr_t delta=0x10000000; !code && delta<0x70000000; delta+=0x10000) {
            for (auto addr : {base+delta,base-delta}) {
                code = static_cast<Byte*>(VirtualAlloc(reinterpret_cast<void*>(addr),
                    page*2,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
                if (code) break;
            }
        }
        if (!code) return false;
        scale(false);
        for (int i=0; i<4; ++i) {
            Byte* p = sites+i*stride;
            Byte* stub = code+i*32;
            // mulss xmm0,[rip+scale]; original movss [r11+axis],xmm0; jmp back
            memcpy(stub,"\xf3\x0f\x59\x05",4);
            relative(stub+4,code+page);
            memcpy(stub+8,original(i),6);
            stub[14]=0xe9;
            relative(stub+15,p+6);
            jumps[i][0]=0xe9;
            int32_t disp = static_cast<int32_t>(reinterpret_cast<intptr_t>(stub) -
                                                reinterpret_cast<intptr_t>(p+5));
            memcpy(jumps[i]+1,&disp,4);
            jumps[i][5]=0x90;
        }
        DWORD old;
        if (!VirtualProtect(code,page,PAGE_EXECUTE_READ,&old) ||
            !FlushInstructionCache(GetCurrentProcess(),code,page) || !write(true)) {
            VirtualFree(code,0,MEM_RELEASE);
            code=nullptr;
            return false;
        }
        return true;
    }

    bool write(bool enable) {
        constexpr size_t length = 3*stride+6;
        DWORD old;
        if (!VirtualProtect(sites,length,PAGE_EXECUTE_READWRITE,&old)) return false;
        for (int i=0;i<4;++i) {
            Byte* p = sites+i*stride;
            if (enable || !memcmp(p,jumps[i],6))
                memcpy(p,enable ? jumps[i] : original(i),6);
        }
        DWORD ignored;
        VirtualProtect(sites,length,old,&ignored);
        FlushInstructionCache(GetCurrentProcess(),sites,length);
        return true;
    }

    void restore() {
        if (!code) return;
        scale(false);
        write(false);
        // Keep the two self-contained pages valid for any in-flight game thread.
        code=nullptr;
    }
};
#ifndef WALK_TEST
class SlowWalk final : public RC::CppUserModBase {
    Walk walk;
public:
    SlowWalk() {
        ModName=STR("SlowWalk");
        ModVersion=STR("1.0.0");
        ModDescription=STR("Hold Alt to walk at 40% movement input.");
    }
    void on_unreal_init() override {
        if (!walk.install(reinterpret_cast<Byte*>(GetModuleHandleW(nullptr))))
            OutputDebugStringW(L"[SlowWalk] Unsupported or modified movement code; disabled.\n");
    }
    void on_update() override {
        if (!walk.code) return;
        DWORD pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        walk.scale(pid==GetCurrentProcessId() && (GetAsyncKeyState(VK_MENU)&0x8000));
    }
    ~SlowWalk() override { walk.restore(); }
};
#endif
}
#ifndef WALK_TEST
extern "C" __declspec(dllexport) RC::CppUserModBase* start_mod() { return new SlowWalk; }
extern "C" __declspec(dllexport) void uninstall_mod(RC::CppUserModBase* mod) { delete mod; }
#endif
