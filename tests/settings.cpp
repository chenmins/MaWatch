#include "../src/settings.hpp"
#include <cassert>
#include <iostream>
int main(){
  using namespace watch;
  const std::string original="10000\r\n1\r\n1\r\nmangosd.exe\r\nrealmd.exe\r\n1\r\n30\r\n0\r\nlogs\\Server.log\r\n";
  assert(languageOf(original)==Language::automatic);
  assert(chineseLocale(L"zh-Hant")&&chineseLocale(L"ZH-cn")&&!chineseLocale(L"ja-JP")&&!chineseLocale(L"zhx"));
  assert(isChinese(Language::automatic,true)&&!isChinese(Language::english,true)&&isChinese(Language::chinese,false));
  auto cn=withLanguage(original,Language::chinese);assert(languageOf(cn)==Language::chinese&&parse(cn).poll==10000);
  auto en=withLanguage(cn,Language::english);
  assert(languageOf(en)==Language::english&&en.find("zh-CN")==en.npos);
  assert(withLanguage(en,Language::automatic)==original);
  assert(languageOf("\xef\xbb\xbf"+en)==Language::english);
  std::cout<<"language precedence and comment-compatible configuration: passed\n";
}
