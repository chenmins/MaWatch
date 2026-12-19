#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <iostream>
#include <string>
int main(){
  wchar_t path[MAX_PATH]{};
  GetModuleFileNameW(nullptr,path,MAX_PATH);
  std::wstring name(path);
  const auto i=name.find_last_of(L"\\/");
  if(i!=name.npos)name=name.substr(i+1);
  const auto title=L"MaWatch SIMULATION - "+name;
  SetConsoleTitleW(title.c_str());
  std::wcout<<title<<L" | PID "<<GetCurrentProcessId()<<L"\nType exit then Enter to simulate a failure.\n";
  std::wstring line;
  while(std::getline(std::wcin,line))if(line==L"exit")return 1;
  return 0;
}
