#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <vector>
#include <map>
#include <algorithm>
#include <string>
#include <stdexcept>
struct Image {
 int w=0,h=0; std::vector<DWORD> rgb; std::vector<unsigned char> opaque, fillMask;
 RECT bounds{}; DWORD fill=0;
 void mask(){
  std::map<DWORD,size_t> counts;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(x==0||y==0||x==w-1||y==h-1)counts[rgb[y*w+x]]++;
  DWORD bg=std::max_element(counts.begin(),counts.end(),[](auto a,auto b){return a.second<b.second;})->first;
  opaque.assign(rgb.size(),1);std::vector<size_t> q;
  auto visit=[&](size_t i){if(opaque[i]&&rgb[i]==bg){opaque[i]=0;q.push_back(i);}};
  for(int y=0;y<h;y++){visit(y*w);visit(y*w+w-1);}for(int x=0;x<w;x++){visit(x);visit((h-1)*w+x);}
  for(size_t k=0;k<q.size();k++){auto i=q[k];int x=int(i%w),y=int(i/w);if(x)visit(i-1);if(x+1<w)visit(i+1);if(y)visit(i-w);if(y+1<h)visit(i+w);}
  bounds={w,h,0,0};counts.clear();
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(opaque[y*w+x]){bounds.left=std::min(bounds.left,LONG(x));bounds.top=std::min(bounds.top,LONG(y));bounds.right=std::max(bounds.right,LONG(x+1));bounds.bottom=std::max(bounds.bottom,LONG(y+1));counts[rgb[y*w+x]]++;}
  if(counts.empty())throw std::runtime_error("empty");
  fill=std::max_element(counts.begin(),counts.end(),[](auto a,auto b){return a.second<b.second;})->first;
  fillMask.resize(rgb.size());for(size_t i=0;i<rgb.size();i++)fillMask[i]=opaque[i]&&rgb[i]==fill;
 }
};
Image img;int dx=0,dy=0;bool dragging=false;POINT last{};std::wstring filename;
POINT origin(HWND win){RECT r;GetClientRect(win,&r);return {20+dx,r.bottom-20-(img.bounds.bottom-img.bounds.top)+dy};}
void load(HWND win,const wchar_t* path){
 HBITMAP bm=(HBITMAP)LoadImageW(nullptr,path,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
 if(!bm){MessageBoxW(win,L"Не удалось прочитать BMP. Выберите корректное растровое изображение.",L"Ошибка файла",MB_ICONERROR);return;}
 BITMAP b{};GetObject(bm,sizeof b,&b);Image next;next.w=b.bmWidth;next.h=b.bmHeight;
 if(next.w<=0||next.h<=0||static_cast<unsigned long long>(next.w)*next.h>32000000){DeleteObject(bm);MessageBoxW(win,L"Размер изображения не поддерживается (максимум 32 млн пикселей).",L"Ошибка",MB_OK);return;}
 next.rgb.resize(size_t(next.w)*next.h);BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),next.w,-next.h,1,32,BI_RGB};
 HDC dc=GetDC(win);int lines=GetDIBits(dc,bm,0,next.h,next.rgb.data(),&bi,DIB_RGB_COLORS);ReleaseDC(win,dc);DeleteObject(bm);
 if(lines!=next.h){MessageBoxW(win,L"Ошибка чтения пикселей.",L"Ошибка",MB_OK);return;}
 for(auto& c:next.rgb)c&=0xffffff;
 try{next.mask();}catch(...){MessageBoxW(win,L"На изображении нет фигуры, отличной от внешнего фона.",L"Пустое изображение",MB_OK);return;}
 img=std::move(next);filename=path;dx=dy=0;InvalidateRect(win,nullptr,FALSE);
}
void open(HWND w){wchar_t file[32768]{};OPENFILENAMEW of{sizeof of};of.hwndOwner=w;of.lpstrFilter=L"Изображение BMP\0*.bmp\0\0";of.lpstrFile=file;of.nMaxFile=32768;of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;if(GetOpenFileNameW(&of))load(w,file);}
bool hit(HWND w,int x,int y){if(img.rgb.empty())return false;POINT p=origin(w);x=x-p.x+img.bounds.left;y=y-p.y+img.bounds.top;return x>=0&&y>=0&&x<img.w&&y<img.h&&img.opaque[y*img.w+x];}
void color(HWND w){static COLORREF custom[16]{};CHOOSECOLORW c{sizeof c};c.hwndOwner=w;c.lpCustColors=custom;c.Flags=CC_FULLOPEN|CC_RGBINIT;c.rgbResult=RGB((img.fill>>16)&255,(img.fill>>8)&255,img.fill&255);if(ChooseColorW(&c)){DWORD newColor=(GetRValue(c.rgbResult)<<16)|(GetGValue(c.rgbResult)<<8)|GetBValue(c.rgbResult);for(size_t i=0;i<img.rgb.size();i++)if(img.fillMask[i])img.rgb[i]=newColor;img.fill=newColor;InvalidateRect(w,nullptr,FALSE);}}
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){switch(m){
 case WM_COMMAND:if(LOWORD(a)==1)open(w);if(LOWORD(a)==2){dx=dy=0;InvalidateRect(w,nullptr,FALSE);}return 0;
 case WM_KEYDOWN:if(a=='O'&&(GetKeyState(VK_CONTROL)&0x8000))open(w);if(a==VK_HOME){dx=dy=0;InvalidateRect(w,nullptr,FALSE);}return 0;
 case WM_LBUTTONDOWN:if(hit(w,GET_X_LPARAM(b),GET_Y_LPARAM(b))){dragging=true;last={GET_X_LPARAM(b),GET_Y_LPARAM(b)};SetCapture(w);}return 0;
 case WM_MOUSEMOVE:if(dragging){POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)};dx+=p.x-last.x;dy+=p.y-last.y;last=p;InvalidateRect(w,nullptr,FALSE);}return 0;
 case WM_LBUTTONUP:dragging=false;ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:dragging=false;return 0;
 case WM_RBUTTONUP:if(hit(w,GET_X_LPARAM(b),GET_Y_LPARAM(b)))color(w);return 0;
 case WM_SIZE:InvalidateRect(w,nullptr,FALSE);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);int cw=r.right,ch=r.bottom;if(cw>0&&ch>0){std::vector<DWORD> screen(size_t(cw)*ch,0xf5f7fa);POINT p=origin(w);
  for(int y=img.bounds.top;y<img.bounds.bottom;y++)for(int x=img.bounds.left;x<img.bounds.right;x++){int tx=p.x+x-img.bounds.left,ty=p.y+y-img.bounds.top;if(tx>=0&&ty>=0&&tx<cw&&ty<ch&&img.opaque[y*img.w+x])screen[ty*cw+tx]=img.rgb[y*img.w+x];}
  BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),cw,-ch,1,32,BI_RGB};SetDIBitsToDevice(dc,0,0,cw,ch,0,0,0,ch,screen.data(),&bi,DIB_RGB_COLORS);
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(45,55,70));RECT text{20,15,cw-15,100};DrawTextW(dc,L"Вариант 8 — слева внизу\nОткрыть BMP: Ctrl+O   |   Перемещение: левая кнопка мыши\nЦвет фигуры: правая кнопка   |   Вернуть положение: Home",-1,&text,DT_LEFT);
 }EndPaint(w,&ps);return 0;}
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(w,m,a,b);}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int show){WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=h;c.lpszClassName=L"Practice2Bitmap";c.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&c);HMENU menu=CreateMenu();AppendMenuW(menu,MF_STRING,1,L"Открыть BMP…");AppendMenuW(menu,MF_STRING,2,L"Сброс положения");HWND w=CreateWindowW(c.lpszClassName,L"Практика 2 — Докаев Егор — вариант 8",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,960,700,nullptr,menu,h,nullptr);
 wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);std::wstring file=path;file=file.substr(0,file.find_last_of(L"\\/")+1)+L"figure.bmp";load(w,file.c_str());ShowWindow(w,show);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;}
