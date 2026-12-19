#include "../src/first_launch.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
  using namespace watch;
  auto defaults=parse(defaultConfig);
  assert(defaults.poll==10000&&defaults.worlds.size()==1&&defaults.worlds[0]=="mangosd.exe");
  assert(defaults.realm=="realmd.exe"&&defaults.show&&!defaults.collect&&defaults.lines==30);
  assert(defaults.log=="logs\\Server.log");
  std::ifstream f("restart.conf.example",std::ios::binary);
  auto example=std::string(std::istreambuf_iterator<char>(f),{});
  assert(example==defaultConfig);
  auto shown=consoleActions(true);assert(!shown.show&&shown.hide);
  auto hidden=consoleActions(false);assert(hidden.show&&!hidden.hide);
  std::cout<<"default template and exclusive console controls: passed\n";
}
