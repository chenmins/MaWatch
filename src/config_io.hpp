#pragma once
#include <filesystem>
#include <fstream>
namespace configio {
inline std::string read(const std::wstring& path){
  std::ifstream f(std::filesystem::path(path),std::ios::binary);
  if(!f)throw std::runtime_error("Cannot read restart.conf");
  std::string bytes(65537,'\0');f.read(&bytes[0],static_cast<std::streamsize>(bytes.size()));
  if(f.bad()||f.gcount()>65536)throw std::runtime_error("Cannot read restart.conf or file exceeds 64 KiB");
  bytes.resize(static_cast<std::size_t>(f.gcount()));return bytes;
}
inline std::string utf8(const std::wstring& s){
  if(s.empty())return {};
  auto len=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
  if(!len)throw std::runtime_error("Cannot convert text to UTF-8");
  std::string out(static_cast<size_t>(len),'\0');
  if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),int(s.size()),&out[0],len,nullptr,nullptr))
    throw std::runtime_error("Cannot convert text to UTF-8");
  return out;
}
inline void replace(const std::wstring& home,const std::wstring& path,const std::string& bytes,bool overwrite=true){
  wchar_t temp[MAX_PATH]{};
  if(!GetTempFileNameW(home.c_str(),L"MAW",0,temp))throw std::runtime_error("Cannot create temporary config file");
  HANDLE h=CreateFileW(temp,GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
  DWORD written=0;
  bool ok=h!=INVALID_HANDLE_VALUE && WriteFile(h,bytes.data(),DWORD(bytes.size()),&written,nullptr)
    && written==bytes.size() && FlushFileBuffers(h);
  auto code=ok?ERROR_SUCCESS:GetLastError();
  if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
  if(ok&&!MoveFileExW(temp,path.c_str(),MOVEFILE_WRITE_THROUGH|(overwrite?MOVEFILE_REPLACE_EXISTING:0))){
    ok=false;code=GetLastError();
  }
  if(!ok){
    DeleteFileW(temp);
    if(!overwrite&&(code==ERROR_ALREADY_EXISTS||code==ERROR_FILE_EXISTS))return;
    throw std::runtime_error("Cannot replace restart.conf (Win32 "+std::to_string(code)+")");}
}
inline void ensure(const std::wstring& home,const std::wstring& path,const std::string& defaults){
  if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)return;
  const auto reason=GetLastError();
  if(reason==ERROR_FILE_NOT_FOUND)replace(home,path,defaults,false);
  else throw std::runtime_error("Cannot check restart.conf (Win32 "+std::to_string(reason)+")");
}
}
