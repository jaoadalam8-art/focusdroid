#pragma once
#include "FaceArt.h"
#include "DialFont.h"
#include "Portraits.h"
// One 640-byte scanline. The same renderer also builds the dashboard sample images.
namespace dial15 {
struct State {
  bool synced,fmt24;
  int hour,minute,second,day,month,weekday;
  unsigned focusMin,sessions,goal;
};
struct Needle { float dx,dy,len,half,tail; uint16_t color; };
class Renderer {
  int y;
  uint16_t line[320];
  Needle hands[3];
  void bar(int x,int v,int w,int h,uint16_t c){
    if(y<v||y>=v+h)return;
    for(int i=x<0?0:x;i<x+w && i<320;i++)line[i]=c;
  }
  void textAt(int x,int v,const char *t,uint16_t c,int scale=1){
    if(y<v||y>=v+14*scale)return;
    int row=(y-v)/scale;
    while(*t){
      unsigned char ch=*t++;if(ch<32||ch>127)ch=32;
      int bits=dialType[ch-32][row];
      for(int j=0;j<8;j++)if(bits&(1<<j))bar(x+j*scale,y,scale,1,c);
      x+=8*scale;
    }
  }
  void digit(int x,int v,int d,uint16_t c){
    static const uint8_t segments[]={63,6,91,79,102,109,125,7,127,111,64};
    int m=segments[d];
    for(int j=0;j<3;j++){
      int z=abs(y-v-3-j*19);
      if(z<=2&&(m&(j==0?1:j==1?64:8)))bar(x+3+z,y,20-2*z,1,c);
    }
    for(int j=0;j<2;j++){
      int z=abs(2*(y-v-13-19*j)+1);
      if(z>15)continue;
      int gap=z>13?2:z>11?1:0;
      if(m&(j?16:32))bar(x+gap,y,5-2*gap,1,c);
      if(m&(j?4:2))bar(x+21+gap,y,5-2*gap,1,c);
    }
  }
  void digital(int x,int v,const State& s,uint16_t col){
    int h=s.fmt24?s.hour:(s.hour+11)%12+1;
    digit(x,v,s.synced?h/10:10,col);digit(x+31,v,s.synced?h%10:10,col);
    digit(x+74,v,s.synced?s.minute/10:10,col);digit(x+105,v,s.synced?s.minute%10:10,col);
    bar(x+62,v+12,6,6,col);bar(x+62,v+28,6,6,col);
  }
  void needle(int index,float turns,float len,float half,float tail,uint16_t col){
    float angle=turns*6.2831853f;
    hands[index]={sinf(angle),-cosf(angle),len,half,tail,col};
  }
  void analog(){
    int v=y-104;
    for(int j=0;j<3;j++){
      const Needle& n=hands[j];
      for(int u=-90;u<=90;u++){
        float along=u*n.dx+v*n.dy;
        if(along < -n.tail||along>n.len)continue;
        float w=n.half;
        if(along>n.len-7)w*=1-(along-n.len+7)*.115f;
        float dist=fabsf(v*n.dx-u*n.dy);
        if(dist<=w+1.1f)line[104+u]=dist<=w?n.color:0x1082;
      }
    }
    for(int i=-6;i<=6;i++){int r=i*i+v*v;if(r<=36)line[104+i]=r<=9?0xff86:0x1082;}
  }
public:
  template<class Sink> void draw(int k,const State& s,bool full,Sink sink){
    if(k<0||k>10)return;
    const uint16_t accent[11]={0xfec8,0xfde6,0x56ff,0xfe66,0xc76e,0xffda,0xfa49,0x77d4,0xb51f,0x4fdf,0xaff0};
    const uint16_t a=accent[k];
    const char *days[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
    const char *months[]={"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
    char date[20]="SET CLOCK",sec[8]="--",focus[16],goal[16],tm[14]="--:--";
    const char *mer=s.fmt24?"24H":s.hour<12?"AM":"PM";
    if(s.synced){
      snprintf(date,sizeof(date),"%s %02d %s",days[s.weekday%7],s.day,months[s.month%12]);
      snprintf(tm,sizeof(tm),"%02d:%02d",s.fmt24?s.hour:(s.hour+11)%12+1,s.minute);
      snprintf(sec,sizeof(sec),"%02d",s.second);
    }
    snprintf(focus,sizeof(focus),"%um",s.focusMin);
    snprintf(goal,sizeof(goal),"%u/%u",s.sessions,s.goal);
    if(k==3||k==4){
      needle(0,(s.hour%12+s.minute/60.f)/12,51,3.8f,10,0xff38);
      needle(1,(s.minute+s.second/60.f)/60,78,2.4f,12,0xffff);
      needle(2,s.second/60.f,86,.78f,19,k==3?0xb025:0xfb88);
    }
    for(y=0;y<(full?240:208);y++){
      if(k>=5){
        int q=k-5;
        const char* titles[]={"MOONFALL","RED KNIGHT","MONARCH","INFINITY","SYMBIOTE","OMNI"};
        for(int x=0;x<320;x++)line[x]=0x0862;
        if(y<208){
          int edge=143-abs(y-103)/5;
          for(int x=0;x<edge;x++)line[x]=ridgePixel(q,x,y);
          bar(edge,y,2,1,a);bar(edge+4,y,1,1,0x4208);
          if(y>=6&&y<14)bar(128+y,y,183-2*(y-6),1,a);
          if(y>=18&&y<21)bar(145+y,y,58-2*(y-18),1,0xffff);
          digital(150,31,s,q==0?0xffff:a);
          textAt(289,34,mer,a);textAt(289,57,sec,0xffff);textAt(150,78,date,0xffff);
          bar(150,94,158,1,0x4208);
          textAt(151,104,"FOCUS TIME",a);textAt(151,118,focus,0xffff);
          textAt(151,139,"SESSIONS",a);textAt(151,153,goal,0xffff);
          for(int j=0;j<10;j++)bar(151+j*15,182,12,5,s.goal&&s.sessions*10>=unsigned(j+1)*s.goal?a:0x3186);
        }else{
          int w=70-(y-208)/3;
          bar(0,208,320,1,a);bar(0,y,w,1,a);bar(320-w,y,w,1,a);
          textAt(24,211,"<",0,2);textAt(280,211,">",0,2);
          textAt(160-4*strlen(titles[q]),217,titles[q],a);
        }
        sink(y,line);continue;
      }
      bar(0,y,320,1,0x0862);
      if(k==0){
        int w=abs(119-y);
        if(w<48)for(int x=0;x<320;x++)if(abs(x-160)+w*2<135)line[x]=ridgePixel(0,x/2,y-50);
        textAt(12,177,"FOCUS",a);textAt(210,177,"GOAL",a);
      }else if(k<3){
        for(int x=0;x<144;x++)line[x]=ridgePixel(k,x,y);
        textAt(151,103,"FOCUS TIME",a);textAt(151,137,"SESSIONS",a);
      }else{
        for(int x=0;x<208;x++){
          int d=(x-104)*(x-104)+(y-104)*(y-104);
          if(d<10000)line[x]=d>9300?a:0x2945;
        }
        textAt(214,96,"FOCUS",a);textAt(214,150,"SESSIONS",a);
      }
      if(y>=208){
        const char* labels[]={"NIGHT SIGNAL","REACTOR","WEB STRIKE","CRIMSON","VICTORY"};
        bar(0,y,64,1,a);bar(256,y,64,1,a);
        textAt(25,212,"<",0,2);textAt(280,212,">",0,2);
        textAt(160-4*strlen(labels[k]),217,labels[k],a);
      }
      if(k==0){
        digital(94,5,s,0xffff);textAt(234,9,mer,a);textAt(234,26,sec,0xffff);
        textAt(120,53,date,a);textAt(63,177,focus,0xffff);textAt(255,177,goal,0xffff);
        bar(16,198,288,3,0x3186);if(s.goal)bar(16,198,s.sessions>=s.goal?288:s.sessions*288/s.goal,3,a);
      }else if(k<3){
        digital(150,31,s,k==1?0xbfff:0xffff);textAt(289,34,mer,a);textAt(289,57,sec,0xffff);
        textAt(150,78,date,0xffff);textAt(151,120,focus,0xffff);textAt(151,154,goal,0xffff);
        for(int j=0;j<10;j++)if(s.goal&&s.sessions*10>=unsigned(j+1)*s.goal)bar(151+j*15,182,12,5,a);
      }else{
        if(s.synced)analog();else textAt(68,96,"SET CLOCK",0);
        textAt(215,23,tm,0xffff,2);textAt(215,51,mer,a);textAt(278,51,sec,a);
        textAt(215,66,date,0xffff);
        textAt(214,115,focus,0xffff,strlen(focus)<=5?2:1);
        textAt(214,167,goal,0xffff,strlen(goal)<=5?2:1);
      }
      sink(y,line);
    }
  }
};
}
