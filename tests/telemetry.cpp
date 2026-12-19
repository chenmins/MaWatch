#include "../src/telemetry.hpp"
#include <cassert>
#include <iostream>
int main(){
  using namespace watch;
  assert(duration(0)==L"0d 00:00:00"&&duration(90061)==L"1d 01:01:01");
  assert(elapsed(10000,20000)==0&&elapsed(3400,1000)==2);
  LaunchCount realm,world;
  assert(realm.value()==0&&world.value()==0);
  assert(world.success()==1&&world.success()==2&&realm.success()==1);
  EventLog log;
  for(int i=0;i<205;++i)log.add(std::to_wstring(i));
  assert(log.size()==200&&log.render().rfind(L"5\r\n",0)==0);
  assert(log.render().find(L"204\r\n")!=std::wstring::npos);
  log.add(std::wstring(4096,L'x'));
  assert(log.render().size()<=200*514);
  std::cout<<"uptime, independent counts, and bounded event history: passed\n";
}
