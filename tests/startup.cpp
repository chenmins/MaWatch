#include "../src/core.hpp"
#include <cassert>
#include <iostream>
int main(){
  using namespace watch;
  const std::wstring path=L"C:\\My Game\\监控.exe";
  assert(startupCommand(path)==L"\"C:\\My Game\\监控.exe\" /startup");
  assert(isLoginLaunch(L"/startup")&&isLoginLaunch(L"  /tray \t"));
  assert(!isLoginLaunch(L"")&&!isLoginLaunch(L"/tray foo"));
  assert(matchesStartup(path,startupCommand(path)));
  assert(matchesStartup(path,L"\"C:\\My Game\\监控.exe\" /tray"));
  assert(!matchesStartup(path,L"\"D:\\My Game\\监控.exe\" /tray"));
  for(auto p:{L"",L"relative.exe",L"C:\\x\"y.exe"}){
    bool rejected=false;try{startupCommand(p);}catch(const std::runtime_error&){rejected=true;}
    assert(rejected);
  }
  bool rejected=false;try{startupCommand(L"C:\\"+std::wstring(260,L'x'));}catch(const std::runtime_error&){rejected=true;}
  assert(rejected);
  std::cout<<"startup path quoting, legacy entry and arguments: passed\n";
}
