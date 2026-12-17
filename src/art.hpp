// GameShark drawing primitives.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
using namespace Gdiplus;
using Ink = unsigned;
inline Color rgb(Ink c) { return Color(0xff000000u | c); }
inline void fade(Graphics& g, int x,int y,int w,int h,Ink a,Ink b) {
    LinearGradientBrush fill(Point(x,y),Point(x,y+h+1),rgb(a),rgb(b));
    g.FillRectangle(&fill,x,y,w,h);
}
inline void dot(Graphics& g, int x, int y, int r, Ink c) {
    SolidBrush fill(rgb(c)); g.FillEllipse(&fill,x-r,y-r,2*r,2*r);
}
inline void line(Graphics& g, int x, int y, int u, int v, Ink c, float w) {
    Pen pen(rgb(c),w); pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    g.DrawLine(&pen,x,y,u,v);
}
inline void curve(Graphics& g,int x,int y,int u,int v,int p,int q,int a,int b,Ink c,float w) {
    Pen pen(rgb(c),w); pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    g.DrawBezier(&pen,x,y,u,v,p,q,a,b);
}
inline void rounded(GraphicsPath& p,int x,int y,int w,int h,int r) {
    int d=2*r;
    p.AddArc(x,y,d,d,180,90); p.AddArc(x+w-d,y,d,d,270,90);
    p.AddArc(x+w-d,y+h-d,d,d,0,90); p.AddArc(x,y+h-d,d,d,90,90); p.CloseFigure();
}
inline void panel(Graphics& g, int x,int y,int w,int h,int r,Ink fill,Ink edge=0,float weight=2) {
    GraphicsPath p; rounded(p,x,y,w,h,r);
    SolidBrush bg(rgb(fill)); g.FillPath(&bg,&p);
    if(edge) { Pen border(rgb(edge),weight); g.DrawPath(&border,&p); }
}

#ifdef GAMESHARK_ART
inline bool png(Bitmap& b, const wchar_t* name) {
    CLSID enc={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    return b.Save(name,&enc,nullptr)==Ok;
}
#endif
