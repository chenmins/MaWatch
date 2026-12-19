#include "../src/core.hpp"
#include <cassert>
#include <sstream>
#include <iostream>
int main() {
  using namespace watch;
  auto c=parse("\xef\xbb\xbf# interval\r\n10000\n1\n1\nmangosd.exe\nrealmd.exe\n1\n30\n0\nlogs\\Server.log\n");
  assert(c.poll==10000 && c.realm=="realmd.exe" && c.worlds.size()==1 && c.show && !c.collect);
  auto m=parse("10000\n2\n0\na.exe\nb.exe\n0\n30\n1\nlogs\\Server.log");
  assert(m.worlds.size()==2 && m.realm.empty() && !m.collect);
  auto fails=[](const char* s){try{parse(s);return false;}catch(...){return true;}};
  assert(fails("10000\n2\n0\na.exe\nA.exe\n1\n30\n0\nlog"));
  assert(fails("10000\n1\n1\n..\\a.exe\nb.exe\n1\n30\n0\nlog"));
  assert(fails("0\n1\n0\na.exe\n1\n30\n0\nlog"));
  assert(fails("10000\n1\n0\na.exe\n1\n30\n0\n..\\log"));
  assert(fails("10000\n1\n0\na.exe\n1\n30\n0\nlog\nextra"));
  {std::istringstream s("old\r\n1\r\n2\n");assert(tail(s,2,32)=="1\r\n2\n");}
  {std::istringstream s(std::string(9999,'X')+"\nlast\n");assert(tail(s,30,128)=="last\n");}
  {std::istringstream s(std::string(9999,'X'));assert(tail(s,30,128).size()<=128);}
  Retry r;
  assert(r.ready(0));r.failed(0);assert(!r.ready(4999)&&r.ready(5000));
  r.failed(5000); assert(!r.ready(14999)&&r.ready(15000));
  r.failed(15000);assert(!r.ready(999999));r.reset();assert(r.ready(0));
  std::cout<<"configuration, bounded tail, and backoff: passed\n";
}
