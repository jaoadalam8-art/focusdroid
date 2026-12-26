#pragma once
static inline uint16_t ridgePixel(int style,int x,int y){
  const uint16_t colors[]={0xffda,0xfa49,0x77d4,0xb51f,0x4fdf,0xaff0};
  int u=x-68,v=y-72;
  int phase=style*15;
  if(y>151+abs((x+phase)%80-40)/2)return (y%8==0)?0x3186:0x0862;
  if(y>99+abs((x+phase)%100-50))return 0x2186;
  if(u*u+v*v<1540 && (v<0||y%6<4))return colors[style];
  return (x*7+y*31)%673==0?0xffff:0x0862;
}
