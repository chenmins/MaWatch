#pragma once
#include <cstdint>
#include <deque>
#include <string>
#include <utility>
namespace watch {
inline std::uint64_t elapsed(std::uint64_t now,std::uint64_t start) {
  return now>=start?(now-start)/1000:0;
}
inline std::wstring two(std::uint64_t n) {return (n<10?L"0":L"")+std::to_wstring(n);}
inline std::wstring duration(std::uint64_t seconds) {
  return std::to_wstring(seconds/86400)+L"d "+two(seconds/3600%24)+L":"+two(seconds/60%60)+L":"+two(seconds%60);
}
class LaunchCount {
  std::uint64_t total=0;
public:
  std::uint64_t success(){return ++total;}
  std::uint64_t value() const{return total;}
};
class EventLog {
  std::deque<std::wstring> rows;
public:
  void add(std::wstring s){
    if(s.size()>512)s.resize(512);
    if(rows.size()==200)rows.pop_front();
    rows.push_back(std::move(s));
  }
  std::size_t size() const{return rows.size();}
  std::wstring render(bool newestFirst=false) const {
    std::wstring out;
    if(newestFirst)for(auto i=rows.rbegin();i!=rows.rend();++i)out+=*i+L"\r\n";
    else for(const auto& s:rows)out+=s+L"\r\n";
    return out;
  }
};
}
