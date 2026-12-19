#include <windows.h>
#include <iostream>
#include <string>
int main(){
  std::cout<<"Disposable test process. PID "<<GetCurrentProcessId()<<"\nType exit then Enter to simulate a failure.\n";
  std::string s;
  while(std::getline(std::cin,s))if(s=="exit")return 1;
  return 0;
}
