#pragma once
#include <cstdint>
#include <cwchar>
#include "../bridge/gameshark.h"

namespace gs {
enum Page { HOME, PLAYER, VEHICLE, TELEPORT, TIME, WEATHER, SPAWNER };
enum Key { UP=1, DOWN=2, LEFT=4, RIGHT=8, SELECT=16, BACK=32 };
enum Command {
    STATUS, HEAL, WASH, CLEAR, READ_GOD, GOD, REPAIR, CLEAN, FLIP, REFUEL,
    WAYPOINT, SAVE, GO, CLOCK, SKY, SPEED, RETURN, NORMAL, SUN, DAWN, DUSK, NOON,
    OPEN_SPAWNER, PICK_CLASS, PICK_MODEL, SPAWN_NEARBY, SPAWN_DRIVE
};
struct VehicleModel { uint64_t hash; const wchar_t* name; };
struct VehicleClass { const wchar_t* name; int first, count; };
#include "../build/vehicles.inc"
constexpr int classCount=sizeof(classes)/sizeof(classes[0]);
constexpr int modelCount=sizeof(models)/sizeof(models[0]);
struct Row {
    const wchar_t* label;
    const wchar_t* detail;
    int action;
};
const Row pages[][5]={
    {
        {L"Player",L"Health, wanted level and god mode",PLAYER},
        {L"Vehicle",L"Spawn, repair, wash, flip and refuel",VEHICLE},
        {L"Teleport",L"Waypoint and saved locations",TELEPORT},
        {L"Time",L"Set the clock and game speed",TIME},
        {L"Weather",L"Sunshine and weather presets",WEATHER},
    },{
        {L"Restore health",L"Heal your character",HEAL},
        {L"Clear wanted level",L"Remove wanted stars",CLEAR},
        {L"Clean up",L"Clean your character",WASH},
        {L"God mode",L"Toggle invincibility",GOD},
    },{
        {L"Vehicle spawner",L"Browse by class and model",OPEN_SPAWNER},
        {L"Repair",L"Fix the current vehicle",REPAIR},
        {L"Wash",L"Remove dirt and grime",CLEAN},
        {L"Flip upright",L"Put it back on its wheels",FLIP},
        {L"Refuel",L"Fill the tank",REFUEL},
    },{
        {L"Go to waypoint",L"Set a marker on the map first",WAYPOINT},
        {L"Save this spot",L"Keep it for this session",SAVE},
        {L"Go to saved spot",L"Choose a slot with left or right",GO},
        {L"Go back",L"Return to your last departure point",RETURN},
    },{
        {L"Set clock",L"Adjust in 15-minute steps",CLOCK},
        {L"Morning",L"Start the day at 7:00 AM",DAWN},
        {L"Golden hour",L"Jump to 6:30 PM",DUSK},
        {L"Game speed",L"Choose a speed to apply",SPEED},
        {L"Normal speed",L"Return to real time",NORMAL},
    },{
        {L"Sunny skies",L"Bring back clear weather",SUN},
        {L"Weather preset",L"Select a Menyoo weather ID",SKY},
        {L"Sunny noon",L"Set a clear sky and 12:00 PM",NOON},
    },{
        {L"Class",L"",PICK_CLASS},
        {L"Model",L"",PICK_MODEL},
        {L"Spawn nearby",L"Stay where you are",SPAWN_NEARBY},
        {L"Spawn and drive",L"Take the driver's seat",SPAWN_DRIVE},
    }
};
constexpr int sizes[]={5,4,5,4,5,3,4};
struct Spot { float xyz[3]{}; bool valid=false; };
struct Menu {
    int page=HOME, row=0, connection=-5, god=-1;
    int time=720, weather=1, speed=50, slot=0;
    int vehicleClass=0, model=0;
    const VehicleClass& group() const { return classes[vehicleClass]; }
    const VehicleModel& selectedModel() const { return models[group().first+model]; }
    Spot places[3]{}, previous{};
    bool pad=true, visible=false, dirty=false, armed=false, bad=false;
    unsigned held=0;
    uint64_t next_repeat=0, next_status=0, until=0;
    const wchar_t* message=nullptr;
    int action()const { return pages[page][row].action; }
    bool adjustable()const {
        if(page==HOME) return false;
        int a=action();
        return a==CLOCK || a==SPEED || a==SKY || a==SAVE || a==GO || a==PICK_CLASS || a==PICK_MODEL;
    }
    void show(uint64_t now,const wchar_t* msg,bool error=false) {
        message=msg; bad=error; until=now+2600; dirty=true;
    }
    static const wchar_t* error(int status) {
        switch(status) {
        case -1: return L"Update Menyoo to use this action";
        case -2: return L"Unavailable right now";
        case -3: return L"Use Menyoo in trainer mode";
        case -4: return L"Try another value";
        case -5: return L"Enable GameShark in Menyoo plugins";
        case -6: return L"Get in a vehicle first";
        default: return L"Action unavailable";
        }
    }
    void status(uint64_t now,gameshark_command_fn_v1 call) {
        float v[3]={};
        int code=call(STATUS,0,v);
        int state=-1;
        if(page==PLAYER && code==0 && call(READ_GOD,0,v)==0) state=v[0]>0.5f;
        dirty|=(code!=connection || state!=god);
        connection=code; god=state; next_status=now+1500;
    }
    void adjust(int d) {
        switch(action()) {
        case CLOCK: time=(time+d*15+1440)%1440; break;
        case SPEED: speed=(speed-25+d*25+100)%100+25; break;
        case SKY: weather=(weather+d+10)%10; break;
        case GO: case SAVE: slot=(slot+d+3)%3; break;
        case PICK_CLASS: vehicleClass=(vehicleClass+d+classCount)%classCount;model=0;break;
        case PICK_MODEL: model=(model+d+group().count)%group().count;break;
        }
    }
    void apply(uint64_t now,gameshark_command_fn_v1 call,gameshark_spawn_vehicle_fn_v1 spawn) {
        int cmd=action(), arg=0;
        // Browsing stays available even while the trainer is starting up.
        if(cmd==OPEN_SPAWNER) {page=SPAWNER;row=0;return;}
        if(cmd==PICK_CLASS || cmd==PICK_MODEL) {++row;return;}
        float v[3]={};
        const wchar_t* msg=L"Applied";
        if(connection!=0) {
            status(now,call);
            if(connection!=0){show(now,error(connection),true);return;}
        }
        switch(cmd) {
        case SPAWN_NEARBY: case SPAWN_DRIVE:{
            const int rc=spawn(selectedModel().hash,cmd==SPAWN_DRIVE);
            if(rc==-1)show(now,L"Update the GameShark plugin",true);
            else if(rc==-4)show(now,L"Model unavailable in this plugin",true);
            else if(rc<0)show(now,error(rc),true);
            else show(now,rc==1?L"Vehicle spawn queued":L"Vehicle spawned");
            return;
        }
        case HEAL: msg=L"Health restored"; break;
        case WASH: msg=L"Character cleaned"; break;
        case CLEAR: msg=L"Wanted level cleared"; break;
        case GOD:{
            int rc=call(READ_GOD,0,v);
            if(rc!=0){show(now,error(rc),true);return;}
            arg=v[0]<=0.5f; msg=arg?L"God mode on":L"God mode off";break;
        }
        case REPAIR: msg=L"Vehicle repaired"; break;
        case CLEAN: msg=L"Vehicle washed"; break;
        case FLIP: msg=L"Vehicle flipped"; break;
        case REFUEL: msg=L"Tank refilled"; break;
        case SAVE:{
            int rc=call(SAVE,0,v);
            if(rc!=0){show(now,error(rc),true);return;}
            places[slot]={{v[0],v[1],v[2]},true};
            show(now,L"Spot saved for this session");return;
        }
        case RETURN: case GO: case WAYPOINT:{
            Spot target=cmd==RETURN?previous:places[slot];
            if(cmd!=WAYPOINT && !target.valid) {
                show(now,cmd==RETURN?L"No previous location":L"Save a spot in this slot first",true);return;
            }
            Spot from;
            int rc=call(SAVE,0,from.xyz);
            if(rc!=0){show(now,error(rc),true);return;}
            rc=cmd==WAYPOINT?call(WAYPOINT,0,v):call(GO,0,target.xyz);
            if(rc>=0) {from.valid=true; previous=from;}
            show(now,rc<0?error(rc):rc?L"Teleport queued":L"Teleported",rc<0);return;
        }
        case DAWN: case DUSK: case CLOCK:
            arg=cmd==DAWN?420:cmd==DUSK?1110:time;
            cmd=CLOCK; msg=L"Clock set";break;
        case NOON:{
            int rc=call(SKY,0,v);
            if(rc<0){show(now,error(rc),true);return;}
            rc=call(CLOCK,720,v);
            if(rc<0){show(now,L"Sky set, clock unavailable",true);return;}
            time=720;weather=0;show(now,L"Sunny noon set");return;
        }
        case SUN: case SKY: arg=cmd==SUN?0:weather;cmd=SKY;msg=L"Weather applied";break;
        case NORMAL: case SPEED: arg=cmd==NORMAL?100:speed;cmd=SPEED;msg=L"Game speed set";break;
        default: return;
        }
        int rc=call(cmd,arg,v);
        if(rc>=0) {
            if(cmd==CLOCK) time=arg;
            if(cmd==SKY) weather=arg;
            if(cmd==SPEED) speed=arg;
            if(cmd==GOD) god=arg;
        }
        show(now,rc<0?error(rc):rc?L"Action queued":msg,rc<0);
    }
    // Returns false only when the current app should dismiss to the phone.
    bool tick(uint64_t now,unsigned keys,bool controller,gameshark_command_fn_v1 call,
              gameshark_spawn_vehicle_fn_v1 spawn) {
        if(!visible) {
            visible=true; page=HOME;row=0;armed=false;held=0;dirty=true;
            message=nullptr;next_status=0;
        }
        if(now>=next_status) status(now,call);
        if(message && now>=until){message=nullptr;dirty=true;}
        if(keys && controller!=pad){pad=controller;dirty=true;}
        // Swallow the launch press, and release each action before rearming.
        if(!armed){armed=!keys;return true;}
        unsigned hit=keys & ~held;
        if(keys!=held) next_repeat=now+410;
        else if(keys && now>=next_repeat) {hit|=keys&15; next_repeat=now+130;}
        held=keys;
        if(!hit) return true;
        if(hit&(BACK|SELECT)){armed=false;held=0;}
        message=nullptr;dirty=true;
        if(hit&BACK) {
            if(!page){visible=false;return false;}
            if(page==SPAWNER){page=VEHICLE;row=0;return true;}
            row=page-1;page=HOME;return true;
        }
        if(hit&SELECT) {
            if(!page){page=action();row=0;status(now,call);}
            else apply(now,call,spawn);
            return true;
        }
        if(hit&(UP|DOWN)) row=(row+sizes[page]+(hit&UP?-1:1))%sizes[page];
        else if(adjustable()) adjust(hit&LEFT?-1:1);
        return true;
    }
};
} // namespace gs
