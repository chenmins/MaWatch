#pragma once
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace watch {
struct Config { unsigned poll{}, lines{}; bool show{},collect{}; std::vector<std::string> worlds; std::string realm, log; };
inline std::string lower(std::string s) {
  for(char& c:s) if(c>='A'&&c<='Z') c=char(c-'A'+'a');
  return s;
}
inline unsigned number(const std::string& s,unsigned lo,unsigned hi) {
  if(s.empty()||s.size()>9||s.find_first_not_of("0123456789")!=s.npos) throw std::runtime_error("Invalid number");
  auto n=std::stoul(s); if(n<lo||n>hi) throw std::runtime_error("Number outside allowed range");
  return static_cast<unsigned>(n);
}
inline bool safeName(const std::string& name) {
  if(name.empty()||name=="."||name==".."||name.front()==' '||name.back()==' '||name.back()=='.') return false;
  if(name.find_first_of("<>:/\\|\"?*")!=name.npos) return false;
  if(std::any_of(name.begin(),name.end(),[](unsigned char c){return c<32;})) return false;
  auto stem=lower(name.substr(0,name.find('.')));
  if(stem=="con"||stem=="prn"||stem=="aux"||stem=="nul") return false;
  if(stem.size()==4&&(stem.compare(0,3,"com")==0||stem.compare(0,3,"lpt")==0)&&stem[3]>='1'&&stem[3]<='9')return false;
  return true;
}
inline Config parse(std::string s) {
  if(s.size()>65536||s.find('\0')!=s.npos) throw std::runtime_error("Unsupported configuration file");
  if(s.compare(0,3,"\xef\xbb\xbf")==0) s.erase(0,3);
  std::istringstream in(s); std::vector<std::string> fields; std::string line;
  while(std::getline(in,line)){
    auto p=line.find_first_not_of(" \t\r");
    if(p==line.npos||line[p]=='#') continue;
    fields.push_back(line.substr(p,line.find_last_not_of(" \t\r")-p+1));
  }
  size_t i=0;
  auto next=[&]()->const std::string&{if(i==fields.size())throw std::runtime_error("Missing configuration value");return fields[i++];};
  Config c; c.poll=number(next(),500,3600000);
  auto worlds=number(next(),0,5), realm=number(next(),0,1);
  std::vector<std::string> names;
  auto exe=[&] {
    auto n=next(); auto k=lower(n);
    if(!safeName(n)||k.size()<5||k.substr(k.size()-4)!=".exe"||std::find(names.begin(),names.end(),k)!=names.end())
      throw std::runtime_error("Use different .exe basenames, without paths");
    names.push_back(k); return n;
  };
  for(unsigned j=0;j<worlds;++j)c.worlds.push_back(exe());
  if(realm)c.realm=exe();
  c.show=number(next(),0,1)!=0; c.lines=number(next(),10,1000);
  c.collect=number(next(),0,1)!=0&&worlds==1; c.log=next();
  std::istringstream path(c.log); std::string part;
  while(std::getline(path,part,'\\'))if(!safeName(part))throw std::runtime_error("Use a relative server log path");
  if(c.log.empty()||c.log.back()=='\\'||i!=fields.size()||names.empty())throw std::runtime_error("Invalid or extra configuration fields");
  return c;
}
inline std::string tail(std::istream& in, unsigned lines, std::size_t cap) {
  if(!cap||!lines)return {};
  in.seekg(0,std::ios::end); auto end=in.tellg();
  if(end<=0)return {};
  auto n=std::min<std::streamoff>(end,static_cast<std::streamoff>(cap));
  std::string s(static_cast<size_t>(n),'\0');in.seekg(end-n);in.read(&s[0],n);s.resize(static_cast<size_t>(in.gcount()));
  auto i=s.size(); if(i&&s[i-1]=='\n')--i;
  while(i){--i;if(s[i]=='\n'&&!--lines)return s.substr(i+1);}
  if(end>n){auto newline=s.find('\n');if(newline!=s.npos)return s.substr(newline+1);}
  return s;
}
inline bool isLoginLaunch(const std::wstring& arg){
  auto begin=arg.find_first_not_of(L" \t"),end=arg.find_last_not_of(L" \t");
  if(begin==arg.npos)return false;
  const auto mode=arg.substr(begin,end-begin+1);
  return mode==L"/startup"||mode==L"/tray";
}
inline std::wstring startupCommand(const std::wstring& exe){
  if(exe.size()<4 || exe[1]!=L':' || exe[2]!=L'\\' ||
     !((exe[0]>=L'A'&&exe[0]<=L'Z')||(exe[0]>=L'a'&&exe[0]<=L'z')) ||
     exe.find_first_of(L"\"\r\n")!=exe.npos || exe.find(L'\0')!=exe.npos)
    throw std::runtime_error("Startup requires an absolute drive path");
  auto command=L"\""+exe+L"\" /startup";
  if(command.size()>=260)throw std::runtime_error("Startup path is too long");
  return command;
}
inline bool matchesStartup(const std::wstring& path,const std::wstring& command){
  return startupCommand(path)==command||L"\""+path+L"\" /tray"==command;
}
struct Retry {
  unsigned count=0; std::uint64_t after=0;
  bool ready(std::uint64_t now) const {return count<3&&now>=after;}
  void failed(std::uint64_t now) {if(count<3){after=now+(5000ULL<<count);++count;}}
  void reset(){count=0;after=0;}
};
}
