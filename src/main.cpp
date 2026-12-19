#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include "core.hpp"
#include "desktop.hpp"
#include "telemetry.hpp"
#include "settings.hpp"
#include "config_io.hpp"
#include "first_launch.hpp"
#include "build-info.hpp"

namespace {
struct Handle {
  HANDLE h;
  explicit Handle(HANDLE value=nullptr):h(value){}
  ~Handle(){if(h&&h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
  Handle(const Handle&)=delete;
  Handle& operator=(const Handle&)=delete;
  explicit operator bool() const{return h&&h!=INVALID_HANDLE_VALUE;}
};
struct Target {
  std::wstring name,path; DWORD pid=0; ULONGLONG seen=0; bool reached=false;
  watch::Retry retry; watch::LaunchCount launches; std::wstring status;
};
std::vector<Target> targets;
watch::Config config;
std::wstring home, ownPath, configPath;
std::string editingOriginal;
watch::Language language=watch::Language::automatic;
bool chinese=false,systemChinese=false;
UINT_PTR pollTimer=1;
const wchar_t* tr(const wchar_t* en,const wchar_t* zh){return chinese?zh:en;}
bool prefersChinese(){
  ULONG num=0,chars=0;
  if(GetUserPreferredUILanguages(MUI_LANGUAGE_NAME,&num,nullptr,&chars)&&chars){
    std::vector<wchar_t> names(chars);
    if(GetUserPreferredUILanguages(MUI_LANGUAGE_NAME,&num,names.data(),&chars)){
      for(const wchar_t* p=names.data();*p;p+=std::char_traits<wchar_t>::length(p)+1)
        if(watch::chineseLocale(p))return true;
      return false;
    }
  }
  return PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_CHINESE;
}
HWND statusBox=nullptr,startupBox=nullptr,uptimeBox=nullptr,logBox=nullptr;
ULONGLONG monitorStarted=0;
watch::EventLog events;
HICON appIcon=nullptr;
UINT taskbarCreated=0, activateMessage=0;
constexpr wchar_t appClass[]=L"MAWatchNative";
constexpr wchar_t activationName[]=L"MAWatch.Native.ActivateWindow.v1";
bool trayReady=false,simulationMode=false;
bool showConsoles=true;
constexpr int showId=1,hideId=2,retryId=3,settingsId=4,authorId=5;
constexpr wchar_t authorUrl[]=L"https://github.com/chenmins";
bool equal(const std::wstring& a,const std::wstring& b) {
  return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL;
}
std::wstring fromConfig(const std::string& s) {
  if(s.empty()) return {};
  UINT cp=CP_UTF8; DWORD flags=MB_ERR_INVALID_CHARS;
  int n=MultiByteToWideChar(cp,flags,s.data(),int(s.size()),nullptr,0);
  if(!n){cp=CP_ACP;flags=0;n=MultiByteToWideChar(cp,flags,s.data(),int(s.size()),nullptr,0);}
  if(!n)throw std::runtime_error("Invalid path encoding");
  std::wstring out(static_cast<size_t>(n),L'\0');
  if(!MultiByteToWideChar(cp,flags,s.data(),int(s.size()),&out[0],n))throw std::runtime_error("Invalid path encoding");
  return out;
}
std::vector<Target> prepareTargets(const watch::Config& cfg){
  std::vector<Target> list;
  auto add=[&](const std::string& s){
    auto n=fromConfig(s);
    for(const auto& t:list)if(equal(t.name,n))throw std::runtime_error("Executable names must be distinct");
    auto path=(std::filesystem::path(home)/n).wstring();
    if(equal(path,ownPath))throw std::runtime_error("Cannot monitor this executable");
    for(const auto& previous:targets)if(equal(previous.path,path)){list.push_back(previous);return;}
    Target t;t.name=n;t.path=path;list.push_back(std::move(t));
  };
  if(!cfg.realm.empty())add(cfg.realm);
  for(const auto& s:cfg.worlds)add(s);
  return list;
}
struct Match { DWORD pid=0; unsigned exact=0; bool uncertain=false; };
Match findTarget(const Target& t,const std::vector<PROCESSENTRY32W>& list) {
  Match m;
  for(const auto& p:list) {
    if(!equal(p.szExeFile,t.name))continue;
    Handle h(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,p.th32ProcessID));
    if(!h){m.uncertain=true;continue;}
    std::wstring b(32768,L'\0'); DWORD n=DWORD(b.size());
    if(!QueryFullProcessImageNameW(h.h,0,&b[0],&n)){m.uncertain=true;continue;}
    b.resize(n);
    if(equal(b,t.path)){++m.exact;m.pid=p.th32ProcessID;}
    else m.uncertain=true; // a name collision must not launch a duplicate world
  }
  return m;
}
bool snapshot(std::vector<PROCESSENTRY32W>& out) {
  Handle h(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
  PROCESSENTRY32W e{};e.dwSize=sizeof(e);
  if(!h||!Process32FirstW(h.h,&e))return false;
  do{out.push_back(e);}while(Process32NextW(h.h,&e));
  return GetLastError()==ERROR_NO_MORE_FILES;
}
bool visible(DWORD pid,bool show) {
  DWORD session=0,ours=0;
  if(!pid||!ProcessIdToSessionId(pid,&session)||!ProcessIdToSessionId(GetCurrentProcessId(),&ours)||session!=ours)return false;
  if(!AttachConsole(pid))return false;
  HWND console=GetConsoleWindow();
  FreeConsole();
  if(!console)return false;
  if(bool(IsWindowVisible(console))!=show)ShowWindowAsync(console,show?SW_SHOWNA:SW_HIDE);
  return true;
}
void recordCrash() {
  if(!config.collect)return;
  try{
    auto path=std::filesystem::path(home)/fromConfig(config.log);
    std::ifstream f(path,std::ios::binary);
    if(!f)return;
    auto body=watch::tail(f,config.lines,65536);
    auto dest=std::filesystem::path(home)/L"ma-watch.last-crash.log";
    std::ofstream output(dest,std::ios::binary|std::ios::trunc);
    if(output)output.write(body.data(),static_cast<std::streamsize>(body.size()));
  }catch(const std::exception&){/* log access must not block restart */}
}
void renderUptime() {
  auto text=tr(L"Monitor uptime: ",L"监控器运行时长：")+watch::duration(watch::elapsed(GetTickCount64(),monitorStarted));
  SetWindowTextW(uptimeBox,text.c_str());
}
void renderLog() {
  std::wstring text=tr(L"Successful launches this session:\r\n",L"本次成功启动次数：\r\n");
  for(const auto& t:targets)text+=L"  "+t.name+L": "+std::to_wstring(t.launches.value())+L"\r\n";
  text+=tr(L"\r\nRecent events (newest first):\r\n",L"\r\n最近记录（最新在上）：\r\n")+events.render(true);
  SetWindowTextW(logBox,text.c_str());
}
void logEvent(const std::wstring& text) {
  SYSTEMTIME now{}; GetLocalTime(&now);
  events.add(L"["+watch::two(now.wHour)+L":"+watch::two(now.wMinute)+L":"+watch::two(now.wSecond)+L"] "+text);
}
void scan(bool adjust=false) {
  std::vector<PROCESSENTRY32W> list;
  if(!snapshot(list)){SetWindowTextW(statusBox,tr(L"Process snapshot failed. No launches attempted.",L"无法读取进程列表，未尝试启动。"));return;}
  std::wstring labels;
  bool logChanged=false;
  auto now=GetTickCount64();
  for(auto& t:targets){
    auto m=findTarget(t,list);
    if(m.exact>1||m.uncertain) {
      t.status=tr(L"Name conflict or cannot verify path. No action.",L"进程重名或路径无法核实，未执行。");
    }else if(m.exact==1){
      const bool newTarget=t.pid!=m.pid||!t.reached;
      if(newTarget){t.seen=now;t.pid=m.pid;t.reached=true;}
      auto seconds=(now-t.seen)/1000;
      if(seconds>=60)t.retry.reset();
      t.status=tr(L"Running | PID ",L"运行中 | PID ")+std::to_wstring(t.pid);
      if(config.show)t.status+=L" | "+std::to_wstring(seconds)+L" s";
      if((adjust||(newTarget&&!showConsoles))&&!visible(t.pid,showConsoles))t.status+=tr(L" | console unavailable",L" | 无法显示或隐藏控制台");
    }else{
      if(adjust){t.status=tr(L"Not running",L"未运行"); labels+=t.name+L": "+t.status+L"\r\n";continue;}
      if(t.pid){
        if(t.reached&&equal(t.name,config.worlds.empty()?L"":fromConfig(config.worlds.front())))recordCrash();
        t.pid=0;t.reached=false;t.retry.failed(now);
      }
      if(t.retry.count>=3)t.status=tr(L"Stopped after repeated failures; click Retry.",L"连续失败，已暂停重启；可点重试。");
      else if(!t.retry.ready(now))t.status=tr(L"Waiting before restart.",L"等待重启。");
      else{
        auto flags=GetFileAttributesW(t.path.c_str());
        if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_DIRECTORY)){
          t.status=tr(L"Executable not found next to this program.",L"在监控器目录找不到可执行文件。");
          t.retry.failed(now);
          logEvent(t.name+tr(L": start skipped (EXE not found)",L"：未启动（找不到 EXE）"));logChanged=true;
        } else {
          STARTUPINFOW s{};s.cb=sizeof(s);s.dwFlags=STARTF_USESHOWWINDOW;s.wShowWindow=showConsoles?SW_SHOWNORMAL:SW_HIDE;
          PROCESS_INFORMATION p{};
          std::wstring cmd=L"\""+t.path+L"\"";
          if(CreateProcessW(t.path.c_str(),&cmd[0],nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,nullptr,home.c_str(),&s,&p)){
            Handle child(p.hProcess),thread(p.hThread);
            t.pid=p.dwProcessId;t.seen=now;t.reached=true;
            t.status=tr(L"Started | PID ",L"已启动 | PID ")+std::to_wstring(t.pid);
            const auto count=t.launches.success();
            logEvent(t.name+tr(L" launched #",L" 启动次数 #")+std::to_wstring(count)+L" | PID "+std::to_wstring(t.pid));
            logChanged=true;
          }else{
            DWORD error=GetLastError();
            t.status=tr(L"Start failed | Win32 ",L"启动失败 | Win32 ")+std::to_wstring(error);t.retry.failed(now);
            logEvent(t.name+L": "+t.status);logChanged=true;
          }
        }
      }
    }
    labels+=t.name+L": "+t.status+L"\r\n";
  }
  SetWindowTextW(statusBox,labels.c_str());
  if(logChanged)renderLog();
}
void guarded(HWND w,bool adjust) {
  try{scan(adjust);}
  catch(const std::exception&){
    KillTimer(w,pollTimer);
    SetWindowTextW(statusBox,tr(L"Monitoring paused: internal error. See system resources, then restart MA Watch.",L"监控已暂停：内部错误。请检查系统资源，再重新启动监控器。"));
  }
}
void initStartup(HWND w,bool initial) {
  try{
    if(initial){
      if(desktop::firstRun()&&!desktop::startupEnabled(ownPath)){
        const auto rc=desktop::setStartup(ownPath,true);
        if(rc!=ERROR_SUCCESS)MessageBoxW(w,(tr(L"Could not enable startup. Windows error ",L"无法开启登录自启。Windows 错误 ")+std::to_wstring(rc)).c_str(),L"MA Watch",MB_ICONWARNING);
      }
    }else{
      bool desired=SendMessageW(startupBox,BM_GETCHECK,0,0)==BST_CHECKED;
      auto rc=desktop::setStartup(ownPath,desired);
      if(rc!=ERROR_SUCCESS)MessageBoxW(w,(tr(L"Could not save startup setting. Windows error ",L"无法保存自启设置。Windows 错误 ")+std::to_wstring(rc)).c_str(),L"MA Watch",MB_ICONWARNING);
    }
    SendMessageW(startupBox,BM_SETCHECK,desktop::startupEnabled(ownPath)?BST_CHECKED:BST_UNCHECKED,0);
  }catch(const std::exception& e){
    SendMessageW(startupBox,BM_SETCHECK,BST_UNCHECKED,0);
    EnableWindow(startupBox,FALSE);
    if(!initial)MessageBoxA(w,e.what(),"MA Watch startup unavailable",MB_ICONWARNING);
  }
}
void updateConsoleButtons(HWND w){
  const auto actions=watch::consoleActions(showConsoles);
  EnableWindow(GetDlgItem(w,showId),actions.show);
  EnableWindow(GetDlgItem(w,hideId),actions.hide);
}
bool activateExisting(bool wait){
  const auto attempts=wait?40:1;
  for(int i=0;i<attempts;++i){
    HWND existing=FindWindowW(appClass,nullptr);
    if(existing){
      DWORD pid=0;GetWindowThreadProcessId(existing,&pid);
      if(pid)AllowSetForegroundWindow(pid);
      ShowWindowAsync(existing,IsIconic(existing)?SW_RESTORE:SW_SHOW);
      SetForegroundWindow(existing);
      if(activateMessage)PostMessageW(existing,activateMessage,0,0);
      return true;
    }
    if(i+1<attempts)Sleep(50);
  }
  return false;
}
void refreshLabels(HWND w){
  const auto title=std::wstring(simulationMode?tr(L"MaWatch [SIMULATION] | Git ",L"MaWatch [模拟] | Git "):L"MaWatch | Git ")+MAWATCH_GIT+L" | "+MAWATCH_BUILD_UTC;
  SetWindowTextW(w,title.c_str());
  const int ids[]={showId,hideId,retryId,settingsId,authorId,desktop::startupId};
  const wchar_t* labels[]={tr(L"Show",L"显示控制台"),tr(L"Hide",L"隐藏控制台"),tr(L"Retry",L"重试"),tr(L"Settings",L"设置"),tr(L"Author GitHub",L"作者 GitHub"),tr(L"Start with Windows (after sign-in)",L"登录 Windows 后自动启动")};
  for(unsigned k=0;k<6;++k)SetDlgItemTextW(w,ids[k],labels[k]);
  if(simulationMode)SetDlgItemTextW(w,desktop::startupId,tr(L"Startup off in simulation mode",L"模拟模式不设置登录自启"));
  updateConsoleButtons(w);renderUptime();renderLog();
}
void apply(HWND owner,std::string raw,watch::Language newLang){
  auto bytes=watch::withLanguage(raw,newLang);
  auto next=watch::parse(bytes);
  auto list=prepareTargets(next);
  auto nextTimer=pollTimer==1?3:1;
  if(!SetTimer(owner,static_cast<UINT_PTR>(nextTimer),next.poll,nullptr))
    throw std::runtime_error("Cannot update monitoring timer");
  try{
    if(configio::read(configPath)!=editingOriginal)
      throw std::runtime_error("Config changed on disk; reopen Settings before saving");
    configio::replace(home,configPath,bytes);
  }catch(...){KillTimer(owner,static_cast<UINT_PTR>(nextTimer));throw;}
  KillTimer(owner,pollTimer);pollTimer=static_cast<UINT_PTR>(nextTimer);
  config=std::move(next);targets=std::move(list);language=newLang;chinese=watch::isChinese(language,systemChinese);
  logEvent(tr(L"Configuration saved and applied",L"配置已保存并生效"));
  refreshLabels(owner);guarded(owner,false);
}
INT_PTR CALLBACK settings(HWND d,UINT msg,WPARAM wp,LPARAM){
  if(msg==WM_INITDIALOG){
    try{
      editingOriginal=configio::read(configPath);
      SetWindowTextW(d,tr(L"MA Watch settings",L"MA Watch 设置"));
      SetDlgItemTextW(d,1101,tr(L"Display language",L"界面语言"));
      SetDlgItemTextW(d,1103,tr(L"Edit restart.conf below. Save to apply; removed targets keep running.",L"编辑下方 restart.conf；保存即生效。移除的目标不会被结束。"));
      SetDlgItemTextW(d,IDOK,tr(L"Save and apply",L"保存并生效"));SetDlgItemTextW(d,IDCANCEL,tr(L"Cancel",L"取消"));
      for(const auto* label:{tr(L"System default",L"跟随系统"),L"简体中文",L"English"})
        SendDlgItemMessageW(d,1102,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
      SendDlgItemMessageW(d,1102,CB_SETCURSEL,static_cast<WPARAM>(language),0);
      SendDlgItemMessageW(d,1104,EM_SETLIMITTEXT,65536,0);
      auto actual=watch::withLanguage(editingOriginal,watch::Language::automatic);
      auto plain=fromConfig(actual.substr(watch::bomSize(actual)));
      std::wstring lines;
      for(size_t i=0;i<plain.size();++i){
        if(plain[i]==L'\n'&&(i==0||plain[i-1]!=L'\r'))lines+=L'\r';
        lines+=plain[i];
      }
      SetDlgItemTextW(d,1104,lines.c_str());
      return TRUE;
    }catch(const std::exception& e){
      MessageBoxW(d,fromConfig(e.what()).c_str(),tr(L"Settings unavailable",L"无法打开设置"),MB_ICONERROR);EndDialog(d,0);return TRUE;
    }
  }
  if(msg==WM_COMMAND&&LOWORD(wp)==IDOK){
    try{
      HWND edit=GetDlgItem(d,1104);const auto length=GetWindowTextLengthW(edit);
      if(length>65536)throw std::runtime_error("Configuration is too large");
      std::wstring value(static_cast<size_t>(length)+1,L'\0');
      auto n=GetWindowTextW(edit,&value[0],length+1);value.resize(static_cast<size_t>(n));
      auto selected=SendDlgItemMessageW(d,1102,CB_GETCURSEL,0,0);
      if(selected<0||selected>2)throw std::runtime_error("No display language selected");
      apply(GetParent(d),configio::utf8(value),static_cast<watch::Language>(selected));
      EndDialog(d,IDOK);
    }catch(const std::exception& e){
      auto why=tr(L"Not saved; monitoring settings unchanged.\r\n",L"未保存，当前监控配置不变。\r\n")+fromConfig(e.what());
      MessageBoxW(d,why.c_str(),tr(L"Cannot apply configuration",L"无法应用配置"),MB_ICONERROR);
    }
    return TRUE;
  }
  if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(wp)==IDCANCEL)){EndDialog(d,0);return TRUE;}
  return FALSE;
}
LRESULT CALLBACK ui(HWND w,UINT msg,WPARAM wp,LPARAM lp){
  if(activateMessage&&msg==activateMessage){
    desktop::restore(w);
    HWND popup=GetLastActivePopup(w);
    if(popup&&popup!=w&&IsWindowVisible(popup))SetForegroundWindow(popup);
    return 0;
  }
  if(taskbarCreated&&msg==taskbarCreated){
    trayReady=desktop::addTray(w,appIcon);
    if(!trayReady&&!IsWindowVisible(w))desktop::restore(w);
    return 0;
  }
  if(msg==desktop::trayMessage&&wp==desktop::trayId){
    if(lp==WM_LBUTTONDBLCLK)desktop::restore(w);
    else if(lp==WM_RBUTTONUP||lp==WM_CONTEXTMENU){
      auto cmd=desktop::trayMenu(w,chinese);
      if(cmd==desktop::openId)desktop::restore(w);
      if(cmd==desktop::exitId)DestroyWindow(w);
    }
    return 0;
  }
  switch(msg){
  case WM_CREATE:{
    statusBox=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_READONLY|WS_VSCROLL,14,42,588,132,w,nullptr,nullptr,nullptr);
    if(!statusBox)return -1;
    auto font=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
    SendMessageW(statusBox,WM_SETFONT,(WPARAM)font,TRUE);
    for(auto i:{showId,hideId,retryId,settingsId,authorId}){
      auto h=CreateWindowExW(0,L"BUTTON",i==showId?L"Show":i==hideId?L"Hide":L"Retry",WS_CHILD|WS_VISIBLE|WS_TABSTOP,14+(i-1)*116,184,106,28,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(i)),nullptr,nullptr);
      SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);
    }
    startupBox=CreateWindowExW(0,L"BUTTON",L"Start with Windows (after sign-in)",
      WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_AUTOCHECKBOX,14,220,350,24,w,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(desktop::startupId)),nullptr,nullptr);
    uptimeBox=CreateWindowExW(0,L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_LEFT,
      14,14,580,19,w,nullptr,nullptr,nullptr);
    logBox=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_MULTILINE|ES_READONLY|WS_VSCROLL,
      14,254,588,189,w,nullptr,nullptr,nullptr);
    if(!startupBox||!uptimeBox||!logBox)return -1;
    SendMessageW(uptimeBox,WM_SETFONT,(WPARAM)font,TRUE);
    SendMessageW(logBox,WM_SETFONT,(WPARAM)font,TRUE);
    SendMessageW(logBox,EM_SETLIMITTEXT,140000,0);
    renderUptime();
    renderLog();
    SendMessageW(startupBox,WM_SETFONT,(WPARAM)font,TRUE);
    if(!SetTimer(w,pollTimer,config.poll,nullptr)||!SetTimer(w,2,1000,nullptr))return -1;
    trayReady=desktop::addTray(w,appIcon);
    if(simulationMode)EnableWindow(startupBox,FALSE);else initStartup(w,true);
    refreshLabels(w);
    guarded(w,false);return 0;
  }
  case WM_CLOSE:
    if(!trayReady)trayReady=desktop::addTray(w,appIcon);
    if(trayReady)ShowWindow(w,SW_HIDE);
    else MessageBoxW(w,tr(L"Windows notification area is not available. MA Watch is still running.",L"系统托盘不可用，监控器仍在运行。"),L"MA Watch",MB_ICONWARNING);
    return 0;
  case WM_COMMAND:
    if(LOWORD(wp)==authorId){
      if(reinterpret_cast<INT_PTR>(ShellExecuteW(w,L"open",authorUrl,nullptr,nullptr,SW_SHOWNORMAL))<=32)
        MessageBoxW(w,authorUrl,tr(L"Author GitHub",L"作者 GitHub"),MB_ICONINFORMATION);
    }
    else if(LOWORD(wp)==settingsId){
      if(DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(102),w,settings,0)==-1)MessageBoxW(w,tr(L"Cannot open Settings",L"无法打开设置"),L"MA Watch",MB_ICONERROR);
    }
    else if(LOWORD(wp)==desktop::startupId&&HIWORD(wp)==BN_CLICKED&&!simulationMode)initStartup(w,false);
    else if(LOWORD(wp)==showId||LOWORD(wp)==hideId){
      const bool desired=LOWORD(wp)==showId;
      if(desired!=showConsoles){showConsoles=desired;updateConsoleButtons(w);guarded(w,true);}
    }
    else if(LOWORD(wp)==retryId){for(auto& t:targets)t.retry.reset();guarded(w,false);}
    return 0;
  case WM_TIMER:
    if(wp==pollTimer){if(!trayReady)trayReady=desktop::addTray(w,appIcon);guarded(w,false);}
    else if(wp==2&&IsWindowVisible(w))renderUptime();
    return 0;
  case WM_DESTROY:KillTimer(w,pollTimer);KillTimer(w,2);desktop::deleteTray(w);PostQuitMessage(0);return 0;
  default:return DefWindowProcW(w,msg,wp,lp);
  }
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
  monitorStarted=GetTickCount64();
  systemChinese=prefersChinese();chinese=systemChinese;
  activateMessage=RegisterWindowMessageW(activationName);
  const bool loginLaunch=watch::isLoginLaunch(args?args:L"");
  Handle singleton(CreateMutexW(nullptr,FALSE,L"Local\\MaWatch.Native.Desktop.v1"));
  const auto mutexError=GetLastError();
  if(singleton&&mutexError==ERROR_ALREADY_EXISTS){
    if(!loginLaunch)activateExisting(true);
    return 0;
  }
  if(!singleton){
    if(activateExisting(false))return 0;
    MessageBoxW(nullptr,tr(L"Cannot start monitoring: Windows did not grant the single-instance lock.",L"无法启动监控：Windows 未授予单实例锁。"),L"MA Watch",MB_ICONERROR);
    return 1;
  }
  try{
    std::wstring own(32768,L'\0'); DWORD length=GetModuleFileNameW(nullptr,&own[0],DWORD(own.size()));
    if(length==0||length>=own.size())throw std::runtime_error("Cannot identify program directory");
    own.resize(length);ownPath=own;home=std::filesystem::path(own).parent_path().wstring();
    const auto marker=(std::filesystem::path(home)/L"MaWatch.simulation").wstring();
    const auto attr=GetFileAttributesW(marker.c_str());
    simulationMode=attr!=INVALID_FILE_ATTRIBUTES&&!(attr&FILE_ATTRIBUTE_DIRECTORY);
    configPath=(std::filesystem::path(home)/L"restart.conf").wstring();
    configio::ensure(home,configPath,watch::defaultConfig);
    const auto raw=configio::read(configPath);
    language=watch::languageOf(raw);chinese=watch::isChinese(language,systemChinese);
    config=watch::parse(raw);
    targets=prepareTargets(config);
    appIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    if(!appIcon)throw std::runtime_error("Application icon not embedded");
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW c{};c.hIcon=appIcon;c.lpfnWndProc=ui;c.hInstance=instance;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);c.lpszClassName=appClass;
    if(!RegisterClassW(&c))throw std::runtime_error("Cannot register window");
    auto w=CreateWindowExW(0,c.lpszClassName,L"MA Watch",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,635,493,nullptr,nullptr,instance,nullptr);
    if(!w)throw std::runtime_error("Cannot create window or start timer");
    ShowWindow(w,SW_SHOWNORMAL);
    if(IsIconic(w)||!IsWindowVisible(w))ShowWindow(w,SW_RESTORE);
    UpdateWindow(w);
    MSG msg;int result;
    while((result=GetMessageW(&msg,nullptr,0,0))>0){if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
    return result<0?1:0;
  }catch(const std::exception& e){ MessageBoxW(nullptr,fromConfig(e.what()).c_str(),tr(L"MA Watch: cannot start",L"MA Watch：无法启动"),MB_ICONERROR);return 1;}
}
