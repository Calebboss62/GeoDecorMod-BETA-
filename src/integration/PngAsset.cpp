#include "PngAsset.hpp"
#include <algorithm>
#include <array>
#include <cctype>
namespace geodecor { namespace {
constexpr std::size_t kMaxPngBytes=8u*1024u*1024u;
constexpr std::uint32_t kMaxDimension=4096;
constexpr std::uint64_t kMaxPixels=16u*1024u*1024u;
std::uint32_t be32(const unsigned char* p) {
 return (std::uint32_t(p[0])<<24)|(std::uint32_t(p[1])<<16)|(std::uint32_t(p[2])<<8)|std::uint32_t(p[3]);
}
std::uint32_t crc32(const unsigned char* p,std::size_t n) {
 std::uint32_t crc=0xffffffffu;
 for(std::size_t i=0;i<n;++i) { crc^=p[i]; for(int b=0;b<8;++b) { const auto mask=static_cast<std::uint32_t>(-static_cast<std::int32_t>(crc&1u)); crc=(crc>>1)^(0xedb88320u&mask); } }
 return ~crc;
}
bool validDepth(std::uint8_t type,std::uint8_t depth) {
 switch(type) {
 case 0:return depth==1||depth==2||depth==4||depth==8||depth==16;
 case 2:return depth==8||depth==16;
 case 3:return depth==1||depth==2||depth==4||depth==8;
 case 4:case 6:return depth==8||depth==16;
 default:return false;
 }
}
}
PngValidationResult inspectPngHeader(std::string_view bytes) {
 constexpr std::array<unsigned char,8> sig{0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a};
 auto fail=[](const char* s){return PngValidationResult{false,{},s};};
 if(bytes.size()<33) return fail("PNG is truncated before its complete IHDR chunk.");
 if(bytes.size()>kMaxPngBytes) return fail("PNG exceeds the 8 MiB asset limit.");
 const auto* p=reinterpret_cast<const unsigned char*>(bytes.data());
 if(!std::equal(sig.begin(),sig.end(),p)) return fail("Invalid PNG signature.");
 if(be32(p+8)!=13||p[12]!='I'||p[13]!='H'||p[14]!='D'||p[15]!='R') return fail("PNG must begin with a 13-byte IHDR chunk.");
 if(crc32(p+12,17)!=be32(p+29)) return fail("PNG IHDR checksum is invalid.");
 PngAssetInfo info;
 info.width=be32(p+16); info.height=be32(p+20); info.bitDepth=p[24]; info.colorType=p[25];
 info.hasAlpha=info.colorType==4||info.colorType==6;
 if(!info.width||!info.height||info.width>kMaxDimension||info.height>kMaxDimension||std::uint64_t(info.width)*info.height>kMaxPixels) return fail("PNG dimensions exceed the 4096-pixel or 16-megapixel limit.");
 if(!validDepth(info.colorType,info.bitDepth)) return fail("Invalid PNG color type and bit depth combination.");
 if(p[26]!=0||p[27]!=0||p[28]>1) return fail("Unsupported PNG compression, filtering, or interlace value.");
 return {true,info,{}};
}
bool isSafePngAssetPath(std::string_view path) {
 if(path.empty()||path.size()>240||path.front()=='/'||path.front()=='\\'||path.find('\\')!=std::string_view::npos||path.find(':')!=std::string_view::npos) return false;
 std::size_t start=0;
 while(start<path.size()) {
  const auto end=path.find('/',start);
  const auto segment=path.substr(start,end==std::string_view::npos?path.size()-start:end-start);
  if(segment.empty()||segment=="."||segment=="..") return false;
  if(end==std::string_view::npos) break;
  start=end+1;
 }
 const auto dot=path.find_last_of('.');
 if(dot==std::string_view::npos) return false;
 std::string ext(path.substr(dot));
 std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
 return ext==".png";
}
}