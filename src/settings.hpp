#pragma once
#include "core.hpp"
namespace watch {
enum class Language { automatic, chinese, english };
inline bool chineseLocale(const std::wstring& s){
  return s.size()>=2&&(s[0]==L'z'||s[0]==L'Z')&&(s[1]==L'h'||s[1]==L'H')&&(s.size()==2||s[2]==L'-'||s[2]==L'_');
}
inline bool isChinese(Language l,bool system){return l==Language::chinese||(l==Language::automatic&&system);}
inline const std::string langPrefix="# MAWatchLanguage=";
inline std::size_t bomSize(const std::string& s){return s.compare(0,3,"\xef\xbb\xbf")==0?3:0;}
inline Language languageOf(const std::string& raw){
  std::istringstream in(raw.substr(bomSize(raw)));std::string line;
  Language lang=Language::automatic;
  while(std::getline(in,line)) {
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    if(line.rfind(langPrefix,0)!=0)continue;
    auto value=line.substr(langPrefix.size());
    lang=value=="zh-CN"?Language::chinese:value=="en"?Language::english:Language::automatic;
  }
  return lang;
}
inline std::string withLanguage(const std::string& raw,Language lang){
  auto head=bomSize(raw);std::string out=raw.substr(0,head);
  if(lang!=Language::automatic)out+=langPrefix+(lang==Language::chinese?"zh-CN":"en")+"\r\n";
  for(auto i=head;i<raw.size();){
    auto e=raw.find('\n',i);
    auto end=e==raw.npos?raw.size():e+1;
    if(raw.compare(i,langPrefix.size(),langPrefix)!=0)out.append(raw,i,end-i);
    i=end;
  }
  return out;
}
}
