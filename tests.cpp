#include "main.cpp"
#include <cassert>
#include <iostream>
int main(){
 for(DWORD bg:{0x000000u,0xffffffu,0x123456u})for(int size:{5,11,101}){
  Image a;a.w=a.h=size;a.rgb.assign(size*size,bg);a.rgb[(size/2)*size+size/2]=0xffcc00;a.mask();assert(std::count(a.opaque.begin(),a.opaque.end(),1)==1);assert(a.fill==0xffcc00);
 }
 Image a;a.w=a.h=5;a.rgb.assign(25,0xffffff);for(int y=1;y<4;y++)for(int x=1;x<4;x++)a.rgb[y*5+x]=0xffcc00;a.rgb[12]=0xffffff;a.mask();assert(a.opaque[12]);assert(std::count(a.opaque.begin(),a.opaque.end(),1)==9);
 Image b;b.w=b.h=4;b.rgb.assign(16,123);bool rejected=false;try{b.mask();}catch(...){rejected=true;}assert(rejected);
 std::cout<<"11 mask tests passed: colors, sizes, enclosed region, empty image\n";
}