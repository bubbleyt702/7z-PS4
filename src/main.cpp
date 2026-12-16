#include <SDL2/SDL.h>
#include <orbis/Pad.h>
#include <orbis/Sysmodule.h>
#include <orbis/libkernel.h>
#include <orbis/UserService.h>
#include <time.h>
#include "miniz.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include <vector>

static const char* ROOT="/data/7z";
static const char* OUT="/data/7z/extracted";
static const int W=1280,H=720;
static SDL_Renderer* g=nullptr;
static int gPad=-1; static uint32_t gPreviousButtons=0;
static float cursorX=640.0f,cursorY=360.0f;
static bool mouseClick=false,mouseDoubleClick=false,mouseRightClick=false;
static int mouseWheel=0;
static void logStage(const char* s);

// Native PS4 USB mouse support. SDL mouse events remain as a fallback.
struct UsbMouseData {
 uint64_t timestamp;
 bool connected;
 uint32_t buttons;
 int32_t x,y,wheel,tilt;
 uint8_t reserve[8];
};
struct UsbMouseOpenParam { uint8_t flag; uint8_t reserve[7]; };
static int gUsbMouse=-1;
static int32_t (*gMouseRead)(int32_t,UsbMouseData*,int32_t)=nullptr;
static uint32_t gUsbMouseButtons=0;
static uint32_t gLastUsbClick=0;
static void initUsbMouse(int user){
 int rc=sceSysmoduleLoadModule(ORBIS_SYSMODULE_MOUSE);
 const char* word=sceKernelGetFsSandboxRandomWord();
 char path[160]={0};
 int module=-1;
 if(word && *word){
  snprintf(path,sizeof(path),"/%s/common/lib/libSceMouse.sprx",word);
  module=(int)sceKernelLoadStartModule(path,0,nullptr,0,nullptr,nullptr);
  if(module<0){snprintf(path,sizeof(path),"/%s/priv/lib/libSceMouse.sprx",word);module=(int)sceKernelLoadStartModule(path,0,nullptr,0,nullptr,nullptr);}
 }
 if(module<0){snprintf(path,sizeof(path),"/system/common/lib/libSceMouse.sprx");module=(int)sceKernelLoadStartModule(path,0,nullptr,0,nullptr,nullptr);}
 void* initFn=nullptr;void* openFn=nullptr;void* readFn=nullptr;
 if(module>=0){
  sceKernelDlsym(module,"sceMouseInit",&initFn);
  sceKernelDlsym(module,"sceMouseOpen",&openFn);
  sceKernelDlsym(module,"sceMouseRead",&readFn);
 }
 if(!initFn||!openFn||!readFn){logStage("USB_MOUSE_API_UNAVAILABLE");return;}
 auto mouseInit=(int32_t(*)())initFn;
 auto mouseOpen=(int32_t(*)(int32_t,int32_t,int32_t,UsbMouseOpenParam*))openFn;
 gMouseRead=(int32_t(*)(int32_t,UsbMouseData*,int32_t))readFn;
 int initResult=mouseInit();
 UsbMouseOpenParam param{1,{0}};
 gUsbMouse=mouseOpen(user,0,0,&param);
 if(gUsbMouse<0){gMouseRead=nullptr;logStage("USB_MOUSE_OPEN_FAILED");return;}
 logStage("USB_MOUSE_READY");
 (void)rc;(void)initResult;
}
static void pollUsbMouse(){
 if(gUsbMouse<0||!gMouseRead)return;
 UsbMouseData samples[16]{};
 int got=gMouseRead(gUsbMouse,samples,16);
 if(got<0)return;
 if(got>16)got=16;
 for(int i=0;i<got;i++){
  const UsbMouseData&s=samples[i];
  if(!s.connected)continue;
  cursorX+=s.x;cursorY+=s.y;
  if(s.wheel)mouseWheel+=s.wheel;
  uint32_t changed=s.buttons^gUsbMouseButtons;
  if(changed&1u && (s.buttons&1u)){
   mouseClick=true;
   uint32_t now=SDL_GetTicks();
   if(gLastUsbClick && now-gLastUsbClick<350)mouseDoubleClick=true;
   gLastUsbClick=now;
  }
  if(changed&2u && (s.buttons&2u))mouseRightClick=true;
  gUsbMouseButtons=s.buttons;
 }
}
static void logStage(const char* s){FILE*f=fopen("/data/7z-PS4.log","a");if(f){fprintf(f,"%s\n",s);fclose(f);}}
static void color(Uint8 r,Uint8 gg,Uint8 b){SDL_SetRenderDrawColor(g,r,gg,b,255);}
static void rect(int x,int y,int w,int h,Uint8 r,Uint8 gg,Uint8 b){color(r,gg,b);SDL_Rect a{x,y,w,h};SDL_RenderFillRect(g,&a);}
static void outline(int x,int y,int w,int h,Uint8 r,Uint8 gg,Uint8 b){color(r,gg,b);SDL_Rect a{x,y,w,h};SDL_RenderDrawRect(g,&a);}
static void line(int x,int y,int x2,int y2,Uint8 r,Uint8 gg,Uint8 b){color(r,gg,b);SDL_RenderDrawLine(g,x,y,x2,y2);}
static void text(const std::string&s,int x,int y,int scale,Uint8 r=40,Uint8 gg=55,Uint8 b=75){
 // Compact built-in 5x7 bitmap font; no external font dependency.
 static const char* chars=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-_/:()%+";
 static const unsigned char glyph[][7]={
 {0,0,0,0,0,0,0},{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,4,4,0,4,4,0},{0,0,0,0,0,4,8},{0,0,0,0,0,0,31},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0},{0,0,0,0,0,0,0}};
 for(size_t i=0;i<s.size()&&i<90;i++){char c=s[i];if(c>='a'&&c<='z')c-=32;const char*p=strchr(chars,c);if(!p)continue;int n=(int)(p-chars);for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(glyph[n][yy]&(1<<(4-xx)))rect(x+(int)i*6*scale+xx*scale,y+yy*scale,scale,scale,r,gg,b);}
}
static bool ensureDir(const std::string&p){if(p.empty())return false;struct stat st{};if(stat(p.c_str(),&st)==0)return S_ISDIR(st.st_mode);if(mkdir(p.c_str(),0777)==0)return true;size_t n=p.find_last_of('/');if(n==std::string::npos)return false;if(!ensureDir(p.substr(0,n)))return false;return mkdir(p.c_str(),0777)==0||stat(p.c_str(),&st)==0;}
static std::string baseName(const std::string&p){size_t n=p.find_last_of('/');std::string s=n==std::string::npos?p:p.substr(n+1);size_t d=s.find_last_of('.');if(d!=std::string::npos)s.resize(d);return s;}
struct Archive{std::string name,path;uint64_t bytes=0;};
static std::vector<Archive> archives;
static void scan(){archives.clear();DIR*d=opendir(ROOT);if(!d)return;dirent*e;while((e=readdir(d))){std::string n=e->d_name;if(n=="."||n==".."||n=="extracted")continue;size_t z=n.find_last_of('.');if(z==std::string::npos)continue;std::string ext=n.substr(z);std::transform(ext.begin(),ext.end(),ext.begin(),::tolower);if(ext!=".zip")continue;std::string p=std::string(ROOT)+"/"+n;struct stat st{};if(stat(p.c_str(),&st)==0&&S_ISREG(st.st_mode))archives.push_back({n,p,(uint64_t)st.st_size});}closedir(d);std::sort(archives.begin(),archives.end(),[](const Archive&a,const Archive&b){return a.name<b.name;});}
static std::string sizeText(uint64_t n){char b[64];if(n>=1073741824ULL)snprintf(b,sizeof(b),"%.2f GB",n/1073741824.0);else if(n>=1048576)snprintf(b,sizeof(b),"%.2f MB",n/1048576.0);else if(n>=1024)snprintf(b,sizeof(b),"%.1f KB",n/1024.0);else snprintf(b,sizeof(b),"%llu B",(unsigned long long)n);return b;}

struct FMEntry{std::string name,path;bool directory=false;uint64_t bytes=0;};
static std::vector<FMEntry> fmEntries;
static std::string fmPath="/data",fmClipboard;
static bool fmCut=false,fmReturn=false;
static void scanFM(){
 fmEntries.clear();
 DIR*d=opendir(fmPath.c_str());
 if(!d){
  char msg[160];
  snprintf(msg,sizeof(msg),"FM_OPEN_FAILED errno=%d path=%s",errno,fmPath.c_str());
  logStage(msg);
  return;
 }
 dirent*e;
 while((e=readdir(d))){
  std::string n=e->d_name;
  if(n=="."||n=="..")continue;
  std::string p=fmPath=="/"?"/"+n:fmPath+"/"+n;
  struct stat st{};
  // Match Xplorer's browser behaviour: resolve accessible links with stat()
  // rather than silently hiding every symbolic link with lstat().
  if(stat(p.c_str(),&st)!=0)continue;
  bool dir=S_ISDIR(st.st_mode);
  if(!dir&&!S_ISREG(st.st_mode))continue;
  fmEntries.push_back({n,p,dir,dir?0:(uint64_t)st.st_size});
 }
 closedir(d);
 std::sort(fmEntries.begin(),fmEntries.end(),[](const FMEntry&a,const FMEntry&b){
  if(a.directory!=b.directory)return a.directory>b.directory;
  return a.name<b.name;
 });
 char msg[128];
 snprintf(msg,sizeof(msg),"FM_SCAN_OK path=%s entries=%d",fmPath.c_str(),(int)fmEntries.size());
 logStage(msg);
}
static std::string parentPath(const std::string&p){if(p=="/"||p=="/data")return "/data";size_t n=p.find_last_of('/');if(n==0)return "/";return p.substr(0,n);}
static bool copyNode(const std::string&src,const std::string&dst){struct stat st{};if(lstat(src.c_str(),&st)!=0||S_ISLNK(st.st_mode)||access(dst.c_str(),F_OK)==0)return false;if(S_ISDIR(st.st_mode)){if(mkdir(dst.c_str(),0777)!=0)return false;DIR*d=opendir(src.c_str());if(!d)return false;dirent*e;bool ok=true;while((e=readdir(d))){std::string n=e->d_name;if(n=="."||n=="..")continue;if(!copyNode(src+"/"+n,dst+"/"+n)){ok=false;break;}}closedir(d);return ok;}if(!S_ISREG(st.st_mode))return false;FILE*in=fopen(src.c_str(),"rb");if(!in)return false;FILE*out=fopen(dst.c_str(),"wb");if(!out){fclose(in);return false;}char b[65536];bool ok=true;size_t n;while((n=fread(b,1,sizeof(b),in))>0)if(fwrite(b,1,n,out)!=n){ok=false;break;}if(ferror(in))ok=false;fclose(in);fclose(out);return ok;}
static bool removeNode(const std::string&p){struct stat st{};if(lstat(p.c_str(),&st)!=0||S_ISLNK(st.st_mode))return false;if(S_ISDIR(st.st_mode)){DIR*d=opendir(p.c_str());if(!d)return false;dirent*e;bool ok=true;while((e=readdir(d))){std::string n=e->d_name;if(n=="."||n=="..")continue;if(!removeNode(p+"/"+n)){ok=false;break;}}closedir(d);return ok&&rmdir(p.c_str())==0;}return unlink(p.c_str())==0;}
static void frame(const std::string&title,const std::string&sub);
static bool pasteFM(){if(fmClipboard.empty())return false;size_t n=fmClipboard.find_last_of('/');std::string name=fmClipboard.substr(n==std::string::npos?0:n+1);std::string dst=fmPath+"/"+name;if(dst==fmClipboard||dst.find(fmClipboard+"/")==0)return false;if(fmCut){if(rename(fmClipboard.c_str(),dst.c_str())!=0){if(!copyNode(fmClipboard,dst)||!removeNode(fmClipboard))return false;}}else if(!copyNode(fmClipboard,dst))return false;if(fmCut)fmClipboard.clear();scanFM();return true;}
static void drawFM(int selected,int scroll,const std::string&status){frame("FILE MANAGER",fmPath);text(std::to_string(fmEntries.size())+" ITEMS",48,145,1,95,112,135);for(int i=scroll;i<(int)fmEntries.size()&&i<scroll+8;i++){int y=180+(i-scroll)*52;bool active=i==selected;rect(48,y,1184,44,active?224:255,active?239:249,active?252:255);if(active)rect(48,y,5,44,38,126,211);text((fmEntries[i].directory?"[DIR] ":"      ")+fmEntries[i].name,72,y+14,2,active?24:55,active?91:69,active?151:88);if(!fmEntries[i].directory)text(sizeText(fmEntries[i].bytes),1030,y+15,1,120,132,148);}rect(48,610,1184,36,232,237,244);text("COPY",65,622,1,35,93,155);text("CUT",190,622,1,35,93,155);text("PASTE",300,622,1,35,93,155);text("REFRESH",430,622,1,35,93,155);text("CIRCLE: UP   CROSS: OPEN",600,622,1,90,105,125);if(!status.empty())text(status.substr(0,75),48,655,1,165,90,65);}
static bool safeName(std::string n){std::replace(n.begin(),n.end(),'\\','/');if(n.empty()||n[0]=='/'||n.find(':')!=std::string::npos)return false;size_t p=0;while(p<=n.size()){size_t q=n.find('/',p);std::string part=n.substr(p,q==std::string::npos?std::string::npos:q-p);if(part==".."||part==".")return false;if(q==std::string::npos)break;p=q+1;}return true;}
static void frame(const std::string&title,const std::string&sub){rect(0,0,1280,720,244,247,251);rect(0,0,W,76,255,255,255);rect(0,74,W,2,222,228,236);text("7-ZIP",48,24,4,30,92,170);text(title,300,27,2,42,56,75);text(sub,48,105,2,112,126,144);rect(48,660,1184,1,220,226,234);text("L CLICK SELECT  DOUBLE CLICK OPEN  R CLICK BACK  WHEEL SCROLL",48,680,1,105,118,135);}
static void drawCursor(){
 // Windows-style white arrow with a dark outline, rendered by SDL.
 static const SDL_Point outlinePts[]={{0,0},{0,23},{6,17},{10,26},{14,24},{10,15},{19,15},{0,0}};
 color(18,24,32);
 SDL_Point p[8];
 for(int i=0;i<8;i++){p[i].x=(int)cursorX+outlinePts[i].x;p[i].y=(int)cursorY+outlinePts[i].y;}
 SDL_RenderDrawLines(g,p,8);
 // White interior, leaving a one-pixel dark border.
 for(int y=2;y<=21;y++){
  int width=(y<=14)?(y+1):((y<=16)?(16-(y-14)*4):7);
  if(width>1) {color(255,255,255);SDL_RenderDrawLine(g,(int)cursorX+1,(int)cursorY+y,(int)cursorX+width-1,(int)cursorY+y);}
 }
 color(18,24,32);
 SDL_RenderDrawLine(g,(int)cursorX+6,(int)cursorY+18,(int)cursorX+10,(int)cursorY+25);
 SDL_RenderDrawLine(g,(int)cursorX+9,(int)cursorY+16,(int)cursorX+13,(int)cursorY+24);
}
static void drawList(int selected,int scroll){frame("ARCHIVE BROWSER","/DATA/7Z  -  ZIP ARCHIVES");text(std::to_string(archives.size())+" ARCHIVE(S) FOUND",48,145,1,95,112,135);if(archives.empty()){text("NO ZIP FILES FOUND",80,300,3,75,91,112);text("PLACE .ZIP FILES IN /DATA/7Z",80,345,2,120,133,150);}for(int i=scroll;i<(int)archives.size()&&i<scroll+8;i++){int y=180+(i-scroll)*56;bool active=i==selected;rect(48,y,1184,46,active?224:255,active?239:249,active?252:255);if(active)rect(48,y,5,46,38,126,211);text(archives[i].name,72,y+15,2,active?24:55,active?91:69,active?151:88);text(sizeText(archives[i].bytes),1030,y+16,1,120,132,148);}}
static void drawInfo(const Archive&a,mz_zip_archive_file_stat*dummy,int count,uint64_t total){(void)dummy;frame("ARCHIVE DETAILS",a.name);text("FILE SIZE",80,230,1,115,128,145);text(sizeText(a.bytes),80,260,3,35,87,150);text("ENTRIES",500,230,1,115,128,145);text(std::to_string(count),500,260,3,35,87,150);text("UNCOMPRESSED SIZE",80,350,1,115,128,145);text(sizeText(total),80,380,3,35,87,150);text("OUTPUT: /DATA/7Z/EXTRACTED/"+baseName(a.name),80,475,1,80,97,117);text("X EXTRACT     O BACK",80,570,2,30,104,180);}
static bool inspect(const Archive&a,int&count,uint64_t&total){mz_zip_archive z{};if(!mz_zip_reader_init_file(&z,a.path.c_str(),0))return false;count=(int)mz_zip_reader_get_num_files(&z);total=0;for(int i=0;i<count;i++){mz_zip_archive_file_stat st{};if(mz_zip_reader_file_stat(&z,i,&st))total+=st.m_uncomp_size;}mz_zip_reader_end(&z);return true;}
static bool extractArchive(const Archive&a,bool&cancelled,uint64_t&done,uint64_t&total,int&fileDone,int fileCount){
 mz_zip_archive z{};if(!mz_zip_reader_init_file(&z,a.path.c_str(),0))return false;
 std::string dest=std::string(OUT)+"/"+baseName(a.name);if(access(dest.c_str(),F_OK)==0){mz_zip_reader_end(&z);return false;}if(!ensureDir(dest)){mz_zip_reader_end(&z);return false;}
 std::vector<char> buf(64*1024);
 for(mz_uint i=0;i<mz_zip_reader_get_num_files(&z);i++){
  mz_zip_archive_file_stat st{};if(!mz_zip_reader_file_stat(&z,i,&st)){mz_zip_reader_end(&z);return false;}
  std::string name=st.m_filename;std::replace(name.begin(),name.end(),'\\','/');
  if(!safeName(name)){mz_zip_reader_end(&z);return false;}
  bool isDir=!name.empty()&&name.back()=='/';std::string out=dest+"/"+name;
  if(isDir){if(!ensureDir(out)){mz_zip_reader_end(&z);return false;}fileDone++;continue;}
  // Reject symbolic links and any pre-existing destination file.
  if((st.m_external_attr>>16 & 0170000)==0120000){mz_zip_reader_end(&z);return false;}
  size_t slash=out.find_last_of('/');if(slash!=std::string::npos&&!ensureDir(out.substr(0,slash))){mz_zip_reader_end(&z);return false;}
  if(access(out.c_str(),F_OK)==0){mz_zip_reader_end(&z);return false;}
  FILE*f=fopen(out.c_str(),"wb");if(!f){mz_zip_reader_end(&z);return false;}
  mz_zip_reader_extract_iter_state*it=mz_zip_reader_extract_iter_new(&z,i,0);if(!it){fclose(f);mz_zip_reader_end(&z);return false;}
  for(;;){size_t n=mz_zip_reader_extract_iter_read(it,buf.data(),buf.size());if(n==0)break;if(fwrite(buf.data(),1,n,f)!=n){mz_zip_reader_extract_iter_free(it);fclose(f);mz_zip_reader_end(&z);return false;}done+=n;
   frame("EXTRACTING",a.name);text("FILE "+std::to_string(fileDone+1)+" / "+std::to_string(fileCount),80,210,2);text(name.substr(0,80),80,270,1,80,96,116);rect(80,350,1120,20,224,230,237);int pct=total?int((done*100)/total):100;rect(80,350,1120*pct/100,20,48,139,218);text(std::to_string(pct)+"%",80,395,2,35,91,150);text("O CANCEL EXTRACTION",80,570,2,170,87,65);SDL_RenderPresent(g);
   SDL_Event ev;while(SDL_PollEvent(&ev)){if(ev.type==SDL_QUIT)cancelled=true;if(ev.type==SDL_MOUSEBUTTONDOWN&&ev.button.button==SDL_BUTTON_RIGHT)cancelled=true;}
   OrbisPadData pd{}; if(gPad>=0 && scePadReadState(gPad,&pd)==0){uint32_t hit=pd.buttons & ~gPreviousButtons;gPreviousButtons=pd.buttons;if(hit & ORBIS_PAD_BUTTON_CIRCLE)cancelled=true;}
   if(cancelled)break;
  }
  mz_zip_reader_extract_iter_free(it);fclose(f);if(cancelled){mz_zip_reader_end(&z);return false;}fileDone++;
 }
 mz_zip_reader_end(&z);return true;
}
int main(int argc,char**argv){(void)argc;(void)argv;logStage("ENTRY");if(SDL_Init(SDL_INIT_VIDEO)!=0){logStage("SDL_VIDEO_INIT_FAILED");for(;;)SDL_Delay(1000);}OrbisUserServiceInitializeParams up{};up.priority=ORBIS_KERNEL_PRIO_FIFO_LOWEST;int uid=-1;sceUserServiceInitialize(&up);sceUserServiceGetInitialUser(&uid);scePadInit();int pad=uid>=0?scePadOpen(uid,ORBIS_PAD_PORT_TYPE_STANDARD,0,nullptr):-1;gPad=pad;initUsbMouse(uid);SDL_Window*w=SDL_CreateWindow("7-Zip PS4",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_FULLSCREEN_DESKTOP);if(!w)w=SDL_CreateWindow("7-Zip PS4",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_SHOWN);if(!w){logStage("WINDOW_FAILED");for(;;)SDL_Delay(1000);}g=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!g)g=SDL_CreateRenderer(w,-1,0);if(!g){logStage("RENDERER_FAILED");for(;;)SDL_Delay(1000);}SDL_RenderSetLogicalSize(g,W,H);SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1");bool storageReady=ensureDir(ROOT)&&ensureDir(OUT);if(storageReady){DIR*check=opendir(ROOT);if(check)closedir(check);else storageReady=false;}if(!storageReady)logStage("STORAGE_DIRECTORY_CREATE_FAILED");else{logStage("STORAGE_DIRECTORIES_READY");scan();}int sel=0,scroll=0,mode=4,fmSel=0,fmScroll=0;bool running=true;std::string fmStatus="READY";scanFM();uint32_t prev=0;std::string status="READY";while(running){SDL_Event ev;mouseClick=false;mouseDoubleClick=false;mouseRightClick=false;mouseWheel=0;while(SDL_PollEvent(&ev)){
  if(ev.type==SDL_QUIT)running=false;
  else if(ev.type==SDL_MOUSEMOTION){int ww=W,wh=H;SDL_GetWindowSize(w,&ww,&wh);if(ww>0&&wh>0){cursorX=(float)ev.motion.x*W/ww;cursorY=(float)ev.motion.y*H/wh;}}
  else if(ev.type==SDL_MOUSEBUTTONDOWN&&(ev.button.button==SDL_BUTTON_LEFT||ev.button.button==SDL_BUTTON_RIGHT)){int ww=W,wh=H;SDL_GetWindowSize(w,&ww,&wh);if(ww>0&&wh>0){cursorX=(float)ev.button.x*W/ww;cursorY=(float)ev.button.y*H/wh;}if(ev.button.button==SDL_BUTTON_LEFT){mouseClick=true;if(ev.button.clicks>=2)mouseDoubleClick=true;}else mouseRightClick=true;}
  else if(ev.type==SDL_MOUSEWHEEL)mouseWheel=ev.wheel.y;
 }uint32_t buttons=0;OrbisPadData pd{};if(pad>=0&&scePadReadState(pad,&pd)==0){buttons=pd.buttons;
  // DualShock 4 touch surface: map its 1920x942 coordinate space to the app.
  if(pd.touch.fingers>0){cursorX=(float)pd.touch.touch[0].x*W/1920.0f;cursorY=(float)pd.touch.touch[0].y*H/942.0f;}
 
  int sx=(int)pd.leftStick.x-128,sy=(int)pd.leftStick.y-128;
  if(sx>12||sx< -12)cursorX+=((float)sx/128.0f)*8.0f;
  if(sy>12||sy< -12)cursorY+=((float)sy/128.0f)*8.0f;
  if(cursorX<0)cursorX=0;if(cursorX>W-20)cursorX=W-20;
  if(cursorY<0)cursorY=0;if(cursorY>H-28)cursorY=H-28;
 }pollUsbMouse();if(cursorX<0)cursorX=0;if(cursorX>W-20)cursorX=W-20;if(cursorY<0)cursorY=0;if(cursorY>H-28)cursorY=H-28;uint32_t pressed=buttons&~prev;prev=buttons;
 if(mode==4){
  if(pressed&ORBIS_PAD_BUTTON_DOWN){if(fmSel<(int)fmEntries.size()-1)fmSel++;}if(pressed&ORBIS_PAD_BUTTON_UP){if(fmSel>0)fmSel--;}
  if(cursorY>=180&&cursorY<180+(int)fmEntries.size()*52&&cursorX>=48&&cursorX<=1232){int h=(int)((cursorY-180)/52)+fmScroll;if(h>=0&&h<(int)fmEntries.size())fmSel=h;}
  if(mouseWheel<0&&fmSel<(int)fmEntries.size()-1)fmSel=std::min((int)fmEntries.size()-1,fmSel+std::max(1,-mouseWheel));if(mouseWheel>0&&fmSel>0)fmSel=std::max(0,fmSel-mouseWheel);
  if(((pressed&ORBIS_PAD_BUTTON_CROSS)||mouseDoubleClick)&&!fmEntries.empty()&&fmSel<(int)fmEntries.size()){FMEntry item=fmEntries[fmSel];if(item.directory){fmPath=item.path;fmSel=fmScroll=0;scanFM();fmStatus="OPENED "+item.name;}else{std::string ext=item.name;size_t dot=ext.find_last_of('.');if(dot!=std::string::npos)ext=ext.substr(dot);std::transform(ext.begin(),ext.end(),ext.begin(),::tolower);if(ext==".zip"){archives.clear();archives.push_back({item.name,item.path,item.bytes});sel=0;mode=1;fmReturn=true;}}}
  if((pressed&ORBIS_PAD_BUTTON_CIRCLE)||mouseRightClick){if(fmPath!="/data"){fmPath=parentPath(fmPath);fmSel=fmScroll=0;scanFM();}}
  if(pressed&ORBIS_PAD_BUTTON_TRIANGLE){scanFM();fmStatus="REFRESHED";}
  if(mouseClick&&cursorY>=610&&cursorY<=650){if(cursorX<165&&!fmEntries.empty()&&fmSel<(int)fmEntries.size()){fmClipboard=fmEntries[fmSel].path;fmCut=false;fmStatus="COPIED: "+fmEntries[fmSel].name;}else if(cursorX<285&&!fmEntries.empty()&&fmSel<(int)fmEntries.size()){fmClipboard=fmEntries[fmSel].path;fmCut=true;fmStatus="CUT: "+fmEntries[fmSel].name;}else if(cursorX<410){fmStatus=pasteFM()?"PASTE COMPLETE":"PASTE FAILED";}else if(cursorX<560){scanFM();fmStatus="REFRESHED";}}
  if(fmSel<fmScroll)fmScroll=fmSel;if(fmSel>=fmScroll+8)fmScroll=fmSel-7;if(pressed&(ORBIS_PAD_BUTTON_UP|ORBIS_PAD_BUTTON_DOWN)){cursorX=90;cursorY=201+(fmSel-fmScroll)*52;}if(pressed&ORBIS_PAD_BUTTON_OPTIONS)running=false;drawFM(fmSel,fmScroll,fmStatus);
 } else if(mode==0){if(pressed&ORBIS_PAD_BUTTON_DOWN){if(sel<(int)archives.size()-1)sel++;}if(pressed&ORBIS_PAD_BUTTON_UP){if(sel>0)sel--;}
  if(cursorX>=48&&cursorX<=1232&&cursorY>=180&&cursorY<180+(int)archives.size()*56){
   int hover=(int)((cursorY-180)/56)+scroll;
   if(hover>=0&&hover<(int)archives.size())sel=hover;
  }
  if(mouseWheel<0&&sel<(int)archives.size()-1)sel=std::min((int)archives.size()-1,sel+std::max(1,-mouseWheel));
  if(mouseWheel>0&&sel>0)sel=std::max(0,sel-mouseWheel);
  if(mouseDoubleClick&&cursorX>=48&&cursorX<=1232&&cursorY>=180&&cursorY<180+8*56&&!archives.empty()){int hit=(int)((cursorY-180)/56)+scroll;if(hit>=0&&hit<(int)archives.size()){sel=hit;mode=1;}}
  if(sel<scroll)scroll=sel;if(sel>=scroll+8)scroll=sel-7;if(pressed&(ORBIS_PAD_BUTTON_UP|ORBIS_PAD_BUTTON_DOWN)){cursorX=90;cursorY=203+(sel-scroll)*56;}if(pressed&ORBIS_PAD_BUTTON_TRIANGLE){storageReady=ensureDir(ROOT)&&ensureDir(OUT);if(storageReady){DIR*check=opendir(ROOT);if(check)closedir(check);else storageReady=false;}if(storageReady){scan();sel=scroll=0;status="READY";}else status="CANNOT CREATE /DATA/7Z";}if(pressed&ORBIS_PAD_BUTTON_CROSS&& !archives.empty())mode=1;if(pressed&ORBIS_PAD_BUTTON_OPTIONS)running=false;if(storageReady)drawList(sel,scroll);else{frame("STORAGE SETUP FAILED","THE APP COULD NOT CREATE ITS DATA FOLDERS");text("EXPECTED FOLDER: /DATA/7Z",80,270,2,170,75,65);text("OUTPUT FOLDER: /DATA/7Z/EXTRACTED",80,325,2,100,112,130);text("CHECK STORAGE ACCESS THEN PRESS TRIANGLE TO RETRY",80,410,1,100,112,130);}}
 else if(mode==1){int c=0;uint64_t t=0;if(inspect(archives[sel],c,t))drawInfo(archives[sel],nullptr,c,t);else{frame("ARCHIVE ERROR","Could not read ZIP central directory.");text("O BACK",80,570,2);}if((pressed&ORBIS_PAD_BUTTON_CIRCLE)||mouseRightClick)mode=fmReturn?4:0;if((pressed&ORBIS_PAD_BUTTON_CROSS)||(mouseClick&&cursorY>=535&&cursorY<=635&&cursorX>=40&&cursorX<=500))mode=2;}
 else if(mode==2){bool cancelled=false;uint64_t done=0,total=0;int count=0;inspect(archives[sel],count,total);int fileDone=0;gPreviousButtons=buttons;bool ok=extractArchive(archives[sel],cancelled,done,total,fileDone,count);status=ok?"EXTRACTION COMPLETE":(cancelled?"EXTRACTION CANCELLED":"EXTRACTION FAILED / DESTINATION EXISTS");mode=3;}
 else {frame("EXTRACTION RESULT",archives[sel].name);text(status,80,300,2,status=="EXTRACTION COMPLETE"?35:170,status=="EXTRACTION COMPLETE"?130:80,70);text("OUTPUT: /DATA/7Z/EXTRACTED/"+baseName(archives[sel].name),80,380,1,90,105,125);text("X OR O TO CONTINUE",80,570,2,35,100,170);if((pressed&(ORBIS_PAD_BUTTON_CROSS|ORBIS_PAD_BUTTON_CIRCLE))||mouseClick||mouseRightClick)mode=fmReturn?4:0;}
 drawCursor();SDL_RenderPresent(g);SDL_Delay(16);}
 if(pad>=0)scePadClose(pad);SDL_DestroyRenderer(g);SDL_DestroyWindow(w);SDL_Quit();for(;;)SDL_Delay(1000);return 0;}
