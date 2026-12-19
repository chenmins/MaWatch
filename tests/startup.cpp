#include "../src/core.hpp"
#include <cassert>
#include <iostream>
int main(){
  using namespace watch;
  assert(startupCommand(L"C:\\My Game\\监控.exe")==L"\"C:\\My Game\\监控.exe\" /tray");
  assert(startHidden(L"/tray")&&startHidden(L"  /tray \t"));
  assert(!startHidden(L"")&&!startHidden(L"/tray foo"));
  for(auto p:{L"",L"relative.exe",L"C:\\x\"y.exe"}){
    bool rejected=false;try{startupCommand(p);}catch(const std::runtime_error&){rejected=true;}
    assert(rejected);
  }
  bool rejected=false;try{startupCommand(L"C:\\"+std::wstring(260,L'x'));}catch(const std::runtime_error&){rejected=true;}
  assert(rejected);
  std::cout<<"startup path quoting, arguments, and length: passed\n";
}
