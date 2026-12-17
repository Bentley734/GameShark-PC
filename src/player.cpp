// Single-player GameShark for the shared VODKA phone.
#include <initializer_list>
#include <cstring>
#include "view.hpp"
#include <xinput.h>
extern "C" void gameshark_pad(int visible);

namespace gs {
using namespace Gdiplus;
static Menu menu;
static uint32_t pixels[W*H];
static ULONG_PTR token=0;
static Bitmap* backdrop=nullptr;

template<class Fn,class... Args>
static int plugin_call(const char* name,Args... args) {
    // Only call an already active Menyoo plugin. No loading plugins ourselves.
    HMODULE bridge=nullptr;
    if(!GetModuleHandleExW(0,L"ifruit_gameshark.dll",&bridge)) return -5;
    auto call=reinterpret_cast<Fn>(GetProcAddress(bridge,name));
    int rc=call?call(args...):-1;
    FreeLibrary(bridge);
    return rc;
}
static int invoke(int action,int arg,float* out) {
    return plugin_call<gameshark_command_fn_v1>("gameshark_command_v1",action,arg,out);
}
static int spawn_vehicle(uint64_t hash,int warp) {
    return plugin_call<gameshark_spawn_vehicle_fn_v1>("gameshark_spawn_vehicle_v1",hash,warp);
}
static bool start() {
    if(backdrop) return true;
    GdiplusStartupInput input;
    if(!token && GdiplusStartup(&token,&input,nullptr)!=Ok)return false;
    Bitmap* image=new Bitmap(W,homeTop,PixelFormat32bppPARGB);
    if(!image || image->GetLastStatus()!=Ok){delete image;return false;}
    {
        Graphics g(image);scene(g);
    }
    backdrop=image;return true;
}
static bool paint() {
    if(!start())return false;
    Bitmap image(W,H,W*4,PixelFormat32bppRGB,(BYTE*)pixels);
    Graphics g(&image);
    if(g.GetLastStatus()!=Ok)return false;
    draw(g,menu,*backdrop);
    g.Flush(FlushIntentionSync);
    return true;
}
static unsigned controls(bool& controller) {
    unsigned keyboard=0,pad=0;
    const int keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_RETURN,VK_BACK};
    for(int i=0;i<6;++i) if(GetAsyncKeyState(keys[i])<0)keyboard|=1u<<i;
    if(GetAsyncKeyState(VK_ESCAPE)<0)keyboard|=BACK;
    if(GetAsyncKeyState(VK_SPACE)<0)keyboard|=SELECT;
    for(DWORD i=0;i<XUSER_MAX_COUNT;i++) {
        XINPUT_STATE s{};
        if(XInputGetState(i,&s)!=ERROR_SUCCESS)continue;
        WORD b=s.Gamepad.wButtons;
        pad|=b&15;
        if(b&XINPUT_GAMEPAD_A)pad|=SELECT;
        if(b&XINPUT_GAMEPAD_B)pad|=BACK;
    }
    controller=pad!=0;
    return pad|keyboard;
}
} // namespace gs

extern "C" __declspec(dllexport) int gameshark_update(int show,const uint8_t** frame) {
    using namespace gs;
    if(frame) *frame=nullptr;
    if(!show||!frame){gameshark_pad(0);menu.visible=false;return 0;}
    gameshark_pad(1);
    bool controller=false;
    unsigned keys=controls(controller);
    if(!menu.tick(GetTickCount64(),keys,controller,invoke,spawn_vehicle)){gameshark_pad(0);return -1;}
    if(!menu.dirty)return 0;
    if(!paint()){gameshark_pad(0);menu.visible=false;return -1;}
    menu.dirty=false;*frame=(const uint8_t*)pixels;
    return 2; // Retain the phone's controller lock until dismissal.
}

#ifdef GAMESHARK_ART
#include <cassert>
namespace gs {
static int last_action=-1,last_arg=0,writes=0,mode=0;
static uint64_t last_model=0;
static int spawns=0;
static int fake_spawn(uint64_t hash,int warp) {
    if(mode)return mode;
    ++spawns;last_model=hash;last_arg=warp;return 1;
}
static int fake(int cmd,int arg,float* out){
    if(mode)return mode;
    if(cmd==STATUS)return 0;
    if(cmd==READ_GOD){out[0]=0;return 0;}
    if(cmd==SAVE){out[0]=10;out[1]=20;out[2]=30;return 0;}
    if(cmd==GO)assert(out[0]==10 && out[1]==20 && out[2]==30);
    last_action=cmd;last_arg=arg;writes++;return 0;
}
static void checks(){
    Menu m;
    uint64_t t=0;
    auto tick=[&](unsigned key){return m.tick(t+=60,key,true,fake,fake_spawn);};
    auto press=[&](unsigned key){assert(tick(key));assert(tick(0));};
    assert(tick(SELECT));assert(tick(SELECT));assert(m.page==HOME && writes==0);
    assert(tick(0));press(SELECT);assert(m.page==PLAYER && writes==0);
    assert(tick(SELECT));for(int i=0;i<12;++i)assert(tick(SELECT));
    assert(writes==1 && last_action==HEAL);assert(tick(0));
    press(UP);press(SELECT);assert(last_action==GOD && last_arg==1);
    press(BACK);press(DOWN);press(SELECT);press(SELECT);
    assert(m.page==SPAWNER && m.action()==PICK_CLASS);
    press(LEFT);assert(m.vehicleClass==classCount-1);
    press(RIGHT);assert(m.vehicleClass==0);
    int visited=0;
    for(int c=0;c<classCount;++c) {
        assert(m.vehicleClass==c && m.model==0);
        press(DOWN);press(LEFT);assert(m.model==m.group().count-1);
        press(RIGHT);
        for(int i=0;i<m.group().count;++i) {
            assert(m.model==i && m.selectedModel().hash==models[visited++].hash);
            press(RIGHT);
        }
        assert(m.model==0);press(LEFT);press(UP);press(RIGHT);
    }
    assert(visited==modelCount && m.vehicleClass==0 && m.model==0);
    press(SELECT);press(SELECT);assert(m.action()==SPAWN_NEARBY && !spawns);
    assert(tick(SELECT));for(int i=0;i<16;++i)assert(tick(SELECT));
    assert(spawns==1 && last_model==models[0].hash && last_arg==0);
    assert(!wcscmp(m.message,L"Vehicle spawn queued"));assert(tick(0));
    press(UP);press(RIGHT);press(DOWN);press(DOWN);press(SELECT);
    assert(spawns==2 && last_model==models[1].hash && last_arg==1);
    mode=-3;press(SELECT);assert(m.bad && spawns==2);
    mode=-1;press(SELECT);assert(m.bad && !wcscmp(m.message,L"Update the GameShark plugin"));
    mode=0;press(BACK);assert(m.page==VEHICLE && m.action()==OPEN_SPAWNER);
    press(SELECT);assert(m.page==SPAWNER && m.selectedModel().hash==models[1].hash);
    press(BACK);press(DOWN);press(SELECT);assert(last_action==REPAIR);
    press(BACK);press(DOWN);press(SELECT);assert(m.page==TELEPORT);
    press(DOWN);press(RIGHT);press(SELECT);assert(m.places[1].valid);
    press(DOWN);press(SELECT);assert(last_action==GO && m.previous.valid);
    press(DOWN);press(SELECT);assert(last_action==GO);
    press(BACK);press(DOWN);press(SELECT);press(LEFT);press(SELECT);
    assert(last_action==CLOCK && last_arg==705);
    press(UP);press(SELECT);assert(last_action==SPEED&&last_arg==100);
    press(BACK);press(DOWN);press(SELECT);press(DOWN);press(RIGHT);press(SELECT);
    assert(last_action==SKY && last_arg==2);
    int saved=writes;
    mode=-3;press(SELECT);assert(m.bad && saved==writes);
    mode=0;press(BACK);assert(!tick(BACK));assert(!m.visible);
    const uint8_t* image=nullptr;assert(gameshark_update(1,&image)==2 && image);
    assert(gameshark_update(0,&image)==0 && !image);
    assert(gameshark_update(1,&image)==2 && image);
    assert(gameshark_update(0,&image)==0);
    puts("Passed launch, held keys, five sections, vehicle browsing and spawning, teleport, unsupported mode, dismissal and reopen.");
}
static void preview(const wchar_t* name) {
    assert(paint());
    Bitmap full(W,H,W*4,PixelFormat32bppRGB,(BYTE*)pixels);
    Bitmap half(W/2,H/2,PixelFormat32bppRGB);
    {Graphics g(&half);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.DrawImage(&full,0,0,W/2,H/2);}
    assert(png(half,name));
}
}
int main() {
    using namespace gs;
    checks(); menu=Menu{};menu.connection=0;menu.god=0;
    const wchar_t* out[]={L"build/Home.png",L"build/Player.png",L"build/Vehicle.png",L"build/Teleport.png",L"build/Time.png",L"build/Weather.png"};
    for(int i=0;i<6;++i){menu.page=i;menu.row=(i==3||i==5)?1:0;preview(out[i]);}
    menu.connection=-5;menu.pad=false;menu.row=0;menu.page=HOME;
    preview(L"build/Disconnected.png");
    menu=Menu{};menu.connection=-2;menu.pad=false;
    menu.page=PLAYER;menu.row=sizes[PLAYER]-1;
    preview(L"build/PlayerWaiting.png");
    menu=Menu{};menu.connection=0;menu.page=TELEPORT;menu.row=1;menu.slot=2;
    menu.apply(0,fake,fake_spawn);
    assert(menu.places[2].valid && menu.message && !menu.bad);
    preview(L"build/TeleportSaved.png");
    menu=Menu{};menu.connection=0;menu.row=sizes[HOME]-1;
    preview(L"build/HomeLast.png");
    menu=Menu{};menu.connection=0;menu.page=SPAWNER;menu.row=1;
    preview(L"build/Spawner.png");
    int longest=0;
    for(int i=1;i<modelCount;++i)if(wcslen(models[i].name)>wcslen(models[longest].name))longest=i;
    while(menu.group().first+menu.group().count<=longest)++menu.vehicleClass;
    menu.model=longest-menu.group().first;menu.pad=false;menu.row=3;
    menu.apply(0,fake,fake_spawn);
    preview(L"build/SpawnerQueued.png");
    delete backdrop;GdiplusShutdown(token);
}
#endif
