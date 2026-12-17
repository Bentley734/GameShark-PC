#pragma once
#include "art.hpp"
#include "menu.hpp"
namespace gs {
constexpr int W=864,H=1536;
constexpr int heroTop=148,heroHeight=360,homeTop=heroTop+heroHeight;
constexpr Ink gold=0xffdc98, pink=0xff9aca, white=0xfff9fc, muted=0xd2bddf;
constexpr Ink night=0x100924, midnight=0x0e0720, violet=0x271456;
constexpr Ink hues[]={0,0xffabdc,0xffb28c,0xd5aaff,0xbab8ff,0xffda8e};
constexpr Ink wells[]={0,0x992963,0x9e4538,0x692a9b,0x473199,0x95512e};

inline void text(Graphics& g,int x,int y,int w,int size,const wchar_t* s,Ink c,
                 bool bold=false,StringAlignment align=StringAlignmentNear) {
    FontFamily family(L"Segoe UI");
    Font f(&family,(REAL)size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
    SolidBrush ink(rgb(c));
    StringFormat format(StringFormat::GenericTypographic());
    format.SetFormatFlags(StringFormatFlagsNoWrap); format.SetTrimming(StringTrimmingEllipsisCharacter);
    format.SetAlignment(align); format.SetLineAlignment(StringAlignmentCenter);
    RectF area((float)x,(float)y-0.8f*size,(float)w,size*1.6f);
    g.DrawString(s,-1,&f,area,&format,&ink);
}
// Bake the full-width illustration into the home backdrop once at startup.
// The source is already phone-sized and stored in native Windows byte order.
inline void scene(Graphics& g) {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
    alignas(4) static uint8_t bgra[]={
#embed "../build/hero.bgra"
    };
#pragma clang diagnostic pop
    static_assert(sizeof bgra==W*heroHeight*4);
    Bitmap banner(W,heroHeight,W*4,PixelFormat32bppRGB,bgra);
    fade(g,0,0,W,heroTop,midnight,violet);
    g.DrawImage(&banner,0,heroTop,0,0,W,heroHeight,UnitPixel);

    // Soften only the sky and water at the edges, keeping the fin bright.
    constexpr int sky=42, water=56;
    LinearGradientBrush top(Point(0,heroTop),Point(0,heroTop+sky),rgb(violet),Color(violet));
    LinearGradientBrush bottom(Point(0,homeTop-water),Point(0,homeTop),Color(night),rgb(night));
    top.SetWrapMode(WrapModeTileFlipXY);
    bottom.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&top,0,heroTop,W,sky);
    g.FillRectangle(&bottom,0,homeTop-water,W,water);
}

// Reflect just the sun and palm trees into the right edge of each section.
// The left side stays dark underneath the name and subtitle.
inline void section_sky(Graphics& g,Bitmap& backdrop) {
    constexpr int top=36, span=392, height=400;
    GraphicsState saved=g.Save();
    g.TranslateTransform((REAL)W,0);
    g.ScaleTransform(-1,1);
    g.DrawImage(&backdrop,Rect(0,top,span,height),0,heroTop+70,284,heroHeight-70,UnitPixel);
    g.Restore(saved);
    LinearGradientBrush edge(Point(W-span,0),Point(W,0),rgb(night),Color(night));
    const Color colors[]={rgb(night),Color(240,16,9,36),Color(55,16,9,36),Color(night)};
    const REAL stops[]={0,.16f,.69f,1};
    edge.SetInterpolationColors(colors,stops,4);
    edge.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&edge,W-span-2,top,span+2,height);
    LinearGradientBrush dim(Point(0,0),Point(0,260),rgb(midnight),Color(violet));
    const Color sky[]={rgb(midnight),rgb(0x1b0c35),Color(0x1b0c35)};
    const REAL levels[]={0,.25f,1};
    dim.SetInterpolationColors(sky,levels,3);
    dim.SetWrapMode(WrapModeTileFlipXY);
    g.FillRectangle(&dim,0,0,W,260);
}

// The active row carries the same champagne to hot pink rim as the fin.
inline void menu_row(Graphics& g,int y,bool selected,int height=136) {
    GraphicsPath path;
    rounded(path,49,y,766,height,32);
    if(!selected) {
        LinearGradientBrush fill(Point(47,y),Point(818,y+120),rgb(0x291840),rgb(0x1a112f));
        Pen border(rgb(0x47305f),2);
        g.FillPath(&fill,&path);
        g.DrawPath(&border,&path);
        return;
    }
    Pen glow(Color(56,244,74,173),11);
    g.DrawPath(&glow,&path);
    LinearGradientBrush fill(Point(42,y),Point(821,y+125),rgb(0x6a245e),rgb(0x381c72));
    g.FillPath(&fill,&path);
    LinearGradientBrush edge(Point(44,y),Point(821,y),rgb(gold),rgb(pink));
    const Color colors[]={rgb(0xff9b58),rgb(0xffefb3),rgb(0xff84c1),rgb(0xe868fa),rgb(0xba96ff)};
    const REAL positions[]={0,.16f,.52f,.78f,1};
    edge.SetInterpolationColors(colors,positions,5);
    Pen rim(&edge,4);
    g.DrawPath(&rim,&path);
}
inline void glyph(Graphics&g,int page,int x,int y,Ink c) {
    auto save=g.Save();g.TranslateTransform((REAL)x,(REAL)y);
    Pen p(rgb(c),5); p.SetLineJoin(LineJoinRound);
    switch(page) {
    case PLAYER:
        g.DrawEllipse(&p,-11,-25,22,22);
        curve(g,-23,23,-22,-2,22,-2,23,23,c,5);
        line(g,-23,23,23,23,c,5);break;
    case VEHICLE:{
        GraphicsPath hood;rounded(hood,-28,-6,56,23,7);g.DrawPath(&p,&hood);
        line(g,-23,-5,-16,-21,c,5);line(g,-16,-21,16,-21,c,5);line(g,16,-21,23,-5,c,5);
        for(int side:{-1,1}){dot(g,side*18,5,3,c);line(g,side*21,17,side*21,23,c,6);}
        break;
    }
    case TELEPORT:{
        GraphicsPath pin;pin.AddBezier(0,27,-8,17,-21,4,-21,-6);
        pin.AddBezier(-21,-6,-21,-34,21,-34,21,-6);pin.AddBezier(21,-6,21,4,8,17,0,27);
        g.DrawPath(&p,&pin);g.DrawEllipse(&p,-7,-13,14,14);break;
    }
    case TIME:
        g.DrawEllipse(&p,-25,-25,50,50);
        line(g,0,-14,0,1,c,5);line(g,0,1,12,9,c,5);break;
    case WEATHER:
        g.DrawEllipse(&p,-14,-14,28,28);
        for(int i=0;i<8;i++){line(g,0,-23,0,-29,c,4);g.RotateTransform(45);}
        break;
    }
    g.Restore(save);
}
inline void chevron(Graphics&g,int x,int y,int dir,Ink c) {
    line(g,x-dir*5,y-11,x+dir*5,y,c,4); line(g,x+dir*5,y,x-dir*5,y+11,c,4);
}
inline int vehicle_name_size(Graphics& g,const wchar_t* name) {
    FontFamily family(L"Segoe UI");
    for(int size=48;size>=28;size-=2) {
        Font font(&family,(REAL)size,FontStyleBold,UnitPixel);
        RectF bounds;
        if(g.MeasureString(name,-1,&font,PointF(0,0),StringFormat::GenericTypographic(),&bounds)==Ok
           && bounds.Width<=606)return size;
    }
    return 26;
}
inline void vehicle_picker(Graphics& g,const Menu& m,int index,int y,bool selected) {
    bool model=index==1;
    const wchar_t* name=model?m.selectedModel().name:m.group().name;
    int current=model?m.model:m.vehicleClass, count=model?m.group().count:classCount;
    int height=model?188:158;
    menu_row(g,y,selected,height);
    Ink color=selected?gold:hues[VEHICLE];
    wchar_t counter[48];
    swprintf(counter,48,L"%ls   %d / %d",pages[SPAWNER][index].label,current+1,count);
    text(g,126,y+height/2-32,612,29,counter,color,true,StringAlignmentCenter);
    text(g,126,y+height/2+23,612,vehicle_name_size(g,name),name,white,true,StringAlignmentCenter);
    chevron(g,95,y+height/2,-1,color);
    chevron(g,W-95,y+height/2,1,color);
}
inline void medallion(Graphics& g,int page,int x,int y,bool selected,bool large=false) {
    const int r=large?56:45;
    const Ink accent=selected?gold:hues[page];
    LinearGradientBrush enamel(Point(x,y-r-1),Point(x,y+r+1),
                               rgb(selected?0x99386b:wells[page]),rgb(0x231137));
    g.FillEllipse(&enamel,x-r,y-r,r*2,r*2);
    LinearGradientBrush edge(Point(x-r,y-r),Point(x+r,y+r),rgb(accent),rgb(wells[page]));
    Pen rim(&edge,selected?3.f:2.f);
    g.DrawEllipse(&rim,x-r,y-r,r*2,r*2);
    GraphicsState save=g.Save();
    g.TranslateTransform((REAL)x,(REAL)y);
    const float scale=large?1.18f:0.94f;
    g.ScaleTransform(scale,scale);
    glyph(g,page,0,0,accent);
    g.Restore(save);
}
inline void prompt_key(Graphics& g,int x,bool pad,bool back) {
    int radius=pad?31:18, w=pad?62:158;
    GraphicsPath path;
    rounded(path,x-w/2,1410,w,62,radius);
    LinearGradientBrush fill(Point(0,1408),Point(0,1474),
                             rgb(back?0xffd2f2:0xfff8db),rgb(back?0xff69af:0xffad5a));
    g.FillPath(&fill,&path);
    Pen edge(rgb(back?0xffabd8:0xffebaa),2);
    g.DrawPath(&edge,&path);
    const wchar_t* key=pad?(back?L"B":L"A"):(back?L"Backspace":L"Enter");
    text(g,x-w/2,1439,w,pad?35:26,key,midnight,true,StringAlignmentCenter);
}
inline void clock_label(int time,wchar_t* out) {
    int hour=time/60;
    swprintf(out,32,L"%d:%02d %ls",hour%12?hour%12:12,time%60,hour<12?L"AM":L"PM");
}
// Use the phone's baked RGBA texture, including its circular edge, everywhere.
// GDI+ expects BGRA on Windows. Do the swizzle once on the phone worker.
inline void header_icon(Graphics& g) {
    // The bundled toolchain supports #embed in C++17 as a Clang extension.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
    static constexpr uint8_t rgba[]={
#embed "../phone/assets/gameshark.rgba"
    };
#pragma clang diagnostic pop
    static_assert(sizeof rgba==256*256*4);
    static uint32_t bgra[256*256];
    static bool ready=false;
    if(!ready) {
        for(int i=0;i<256*256;++i) {
            bgra[i]=(uint32_t(rgba[i*4+3])<<24)|(rgba[i*4]<<16)|(rgba[i*4+1]<<8)|rgba[i*4+2];
        }
        ready=true;
    }
    Bitmap icon(256,256,256*4,PixelFormat32bppARGB,(BYTE*)bgra);
    GraphicsState state=g.Save();
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.DrawImage(&icon,45,47,92,92);
    g.Restore(state);
}
inline void draw(Graphics&g,const Menu&m,Bitmap& backdrop) {
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.Clear(rgb(night));
    if(!m.page) g.DrawImage(&backdrop,0,0);
    else section_sky(g,backdrop);
    fade(g,0,homeTop,W,H-homeTop,night,midnight);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    header_icon(g);
    text(g,155,92,410,64,L"GameShark",0x872b83,true);
    text(g,155,89,410,64,L"GameShark",0xfff4df,true);
    bool ready=m.connection==0;
    Ink status=ready?gold:pink;
    panel(g,581,61,233,63,31,ready?0x341836:0x411738,ready?0x955263:0xba4c8b);
    dot(g,611,93,12,ready?0x704037:0x802755);
    dot(g,611,93,7,status);
    text(g,628,91,176,28,ready?L"Story mode":m.connection==-5?L"Plugin off":L"Waiting",status,true,StringAlignmentCenter);
    const bool spawner=m.page==SPAWNER;
    int top=homeTop;
    if(m.page) {
        medallion(g,spawner?VEHICLE:m.page,107,261,false,true);
        text(g,190,254,400,73,spawner?L"Spawner":pages[0][m.page-1].label,0xfff4df,true);
        const wchar_t* subtitles[]={L"",L"Character controls",L"Spawn and maintain vehicles",L"Travel and bookmarks",
                                     L"World clock and simulation",L"World conditions"};
        wchar_t total[60];
        if(spawner)swprintf(total,60,L"%d vehicles across %d classes",modelCount,classCount);
        text(g,53,375,757,37,spawner?total:subtitles[m.page],muted);
        top=443;
    }
    for(int i=0;i<sizes[m.page];++i) {
        int y=top+155*i;bool selected=m.row==i;
        const Row&r=pages[m.page][i];
        if(spawner && i<2) {
            vehicle_picker(g,m,i,top+178*i,selected);
            continue;
        }
        if(spawner)y+=100;
        int cat=spawner?VEHICLE:m.page?m.page:r.action;
        Ink color=hues[cat];
        menu_row(g,y,selected);
        int left=m.page?88:185;
        if(!m.page) {
            medallion(g,cat,119,y+68,selected);
        }
        wchar_t value[32]={};
        const wchar_t* hint=r.detail;
        bool choice=false;
        if(m.page) {
            switch(r.action) {
            case GOD: swprintf(value,32,L"%ls",m.god<0?L"Unavailable":m.god?L"On":L"Off");break;
            case SAVE: case GO:
                swprintf(value,32,L"Slot %d",m.slot+1);choice=true;
                hint=m.places[m.slot].valid?(r.action==SAVE?L"Replace saved location":L"Travel to this location"):L"Empty slot";
                break;
            case CLOCK: clock_label(m.time,value);choice=true;break;
            case SKY: if(!m.weather)swprintf(value,32,L"Sunny");else swprintf(value,32,L"%02d",m.weather);choice=true;break;
            case SPEED: swprintf(value,32,L"%d%%",m.speed);choice=true;break;
            }
        }
        int width=(*value?551:748)-left;
        text(g,left,y+44,width,44,r.label,selected?0xfff4df:white,true);
        text(g,left,y+96,width,29,hint,selected?0xffebfb:muted);
        if(*value) {
            Ink accent=selected?gold:color;
            text(g,choice?560:537,y+66,choice?196:242,33,value,accent,true,StringAlignmentCenter);
            if(choice){chevron(g,552,y+69,-1,accent);chevron(g,770,y+69,1,accent);}
        } else chevron(g,766,y+69,1,selected?gold:0xbc9bdc);
    }
    if(m.message || !ready) {
        const wchar_t* info=m.message?m.message:Menu::error(m.connection);
        text(g,26,1312,812,34,info,(m.message?m.bad:true)?pink:gold,true,StringAlignmentCenter);
    } else if(m.page && m.adjustable()) {
        const wchar_t* hint=spawner?(m.row?L"Left or right to browse models":L"Left or right to browse classes")
                                   :L"Use left or right to change the value";
        text(g,30,1312,804,31,hint,muted,false,StringAlignmentCenter);
    } else if(spawner) {
        const wchar_t* tip=!wcscmp(m.group().name,L"Watercraft")?L"Move near open water first"
            :!wcscmp(m.group().name,L"Planes")?L"Choose a clear runway first":L"Leave room around you for the vehicle";
        text(g,30,1312,804,31,tip,muted,false,StringAlignmentCenter);
    }
    LinearGradientBrush rule(Point(48,0),Point(816,0),rgb(0x9a436e),rgb(0x512f8a));
    g.FillRectangle(&rule,49,1363,766,2);
    const wchar_t* accept=spawner?(m.adjustable()?L"Next":L"Spawn"):
                          (m.page && m.action()!=OPEN_SPAWNER)?L"Apply":L"Open";
    const wchar_t* back=m.page?L"Back":L"Close";
    for(int i=0;i<2;i++) {
        int x=(m.pad?166:136)+383*i;
        prompt_key(g,x,m.pad,i!=0);
        text(g,x+(m.pad?51:99),1438,195,36,i?back:accept,white,true);
    }
}
} // namespace gs
