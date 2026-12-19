#pragma once
#include <shellapi.h>
#include "core.hpp"

namespace desktop {
constexpr UINT trayMessage=WM_APP+1, trayId=1;
constexpr int openId=1010, exitId=1011, startupId=1012;
constexpr wchar_t runKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t runName[]=L"MA Watch";
constexpr wchar_t prefsKey[]=L"Software\\MA Watch";
constexpr wchar_t initName[]=L"StartupInitialized";
struct Key {
  HKEY h=nullptr;
  ~Key(){if(h)RegCloseKey(h);}
};
inline LSTATUS setStartup(const std::wstring& exe,bool enable) {
  const auto command=watch::startupCommand(exe);
  Key k;
  if(!enable){
    auto rc=RegOpenKeyExW(HKEY_CURRENT_USER,runKey,0,KEY_SET_VALUE,&k.h);
    if(rc==ERROR_FILE_NOT_FOUND)return ERROR_SUCCESS;
    if(rc!=ERROR_SUCCESS)return rc;
    rc=RegDeleteValueW(k.h,runName);
    return rc==ERROR_FILE_NOT_FOUND?ERROR_SUCCESS:rc;
  }
  auto rc=RegCreateKeyExW(HKEY_CURRENT_USER,runKey,0,nullptr,REG_OPTION_NON_VOLATILE,KEY_SET_VALUE,nullptr,&k.h,nullptr);
  if(rc!=ERROR_SUCCESS)return rc;
  return RegSetValueExW(k.h,runName,0,REG_SZ,reinterpret_cast<const BYTE*>(command.c_str()),
    DWORD((command.size()+1)*sizeof(wchar_t)));
}
inline bool startupEnabled(const std::wstring& exe) {
  wchar_t value[261]{};
  DWORD size=sizeof(value);
  auto rc=RegGetValueW(HKEY_CURRENT_USER,runKey,runName,RRF_RT_REG_SZ,nullptr,value,&size);
  if(rc!=ERROR_SUCCESS)return false;
  return watch::startupCommand(exe)==value;
}
inline bool firstRun() {
  Key k;
  if(RegCreateKeyExW(HKEY_CURRENT_USER,prefsKey,0,nullptr,REG_OPTION_NON_VOLATILE,
        KEY_QUERY_VALUE|KEY_SET_VALUE,nullptr,&k.h,nullptr)!=ERROR_SUCCESS)return false;
  DWORD value=0,size=sizeof(value);
  auto rc=RegGetValueW(k.h,nullptr,initName,RRF_RT_REG_DWORD,nullptr,&value,&size);
  if(rc!=ERROR_FILE_NOT_FOUND)return false;
  value=1; // Record once, not on every run: an unchecked box stays unchecked.
  return RegSetValueExW(k.h,initName,0,REG_DWORD,reinterpret_cast<const BYTE*>(&value),sizeof(value))==ERROR_SUCCESS;
}
inline NOTIFYICONDATAW data(HWND w) {
  NOTIFYICONDATAW d{};d.cbSize=sizeof(d);d.hWnd=w;d.uID=trayId;return d;
}
inline bool addTray(HWND w,HICON icon) {
  auto d=data(w);d.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;d.uCallbackMessage=trayMessage;d.hIcon=icon;
  const wchar_t label[]=L"MA Watch";
  for(unsigned i=0;i<sizeof(label)/sizeof(label[0]);++i)d.szTip[i]=label[i];
  return Shell_NotifyIconW(NIM_ADD,&d)!=FALSE;
}
inline void deleteTray(HWND w){auto d=data(w);Shell_NotifyIconW(NIM_DELETE,&d);}
inline void restore(HWND w) {
  ShowWindow(w,IsIconic(w)?SW_RESTORE:SW_SHOW);SetForegroundWindow(w);
}
inline UINT trayMenu(HWND w,bool chinese){
  auto menu=CreatePopupMenu();if(!menu)return 0;
  AppendMenuW(menu,MF_STRING,openId,chinese?L"打开 MA Watch":L"Open MA Watch");
  SetMenuDefaultItem(menu,openId,FALSE);
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  AppendMenuW(menu,MF_STRING,exitId,chinese?L"退出":L"Exit");
  POINT cursor{};GetCursorPos(&cursor);SetForegroundWindow(w);
  const auto cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,cursor.x,cursor.y,0,w,nullptr);
  PostMessageW(w,WM_NULL,0,0);DestroyMenu(menu);
  return cmd;
}
}
