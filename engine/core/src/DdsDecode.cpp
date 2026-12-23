#include "sdie/DdsDecode.hpp"
#include "sdie/ResourceSignature.hpp"
#include <algorithm>
#include <cstring>
#include <cstdlib>
namespace sdie {
namespace {
std::uint32_t le32(const std::uint8_t* p){return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);}
std::uint16_t le16(const std::uint8_t* p){return std::uint16_t(std::uint16_t(p[0])|(std::uint16_t(p[1])<<8));}
struct Rgba{std::uint8_t r,g,b,a;};
Rgba rgb565(std::uint16_t v){std::uint32_t r=(v>>11)&31,g=(v>>5)&63,b=v&31;return {std::uint8_t((r<<3)|(r>>2)),std::uint8_t((g<<2)|(g>>4)),std::uint8_t((b<<3)|(b>>2)),255};}
Rgba mix(Rgba a,Rgba b,int wa,int wb){int s=wa+wb;return {std::uint8_t((a.r*wa+b.r*wb)/s),std::uint8_t((a.g*wa+b.g*wb)/s),std::uint8_t((a.b*wa+b.b*wb)/s),255};}
void put(std::vector<std::uint8_t>& out,std::uint32_t w,std::uint32_t x,std::uint32_t y,Rgba c){std::size_t o=(std::size_t(y)*w+x)*4;out[o]=c.r;out[o+1]=c.g;out[o+2]=c.b;out[o+3]=c.a;}
DdsDecodeResult fail(std::string e){DdsDecodeResult r;r.error=std::move(e);return r;}
bool decodeBc(const std::uint8_t* src,std::size_t size,std::uint32_t w,std::uint32_t h,int mode,std::vector<std::uint8_t>& out,std::string& error,bool swapEndpointBytes=false){
 const std::size_t blockSize=(mode==1||mode==4)?8:16; const std::uint32_t bx=(w+3)/4,by=(h+3)/4;
 if(size<std::size_t(bx)*by*blockSize){error="DDS pixel data is truncated.";return false;}
 out.assign(std::size_t(w)*h*4,0);
 for(std::uint32_t yb=0;yb<by;++yb)for(std::uint32_t xb=0;xb<bx;++xb){
  const std::uint8_t* block=src+(std::size_t(yb)*bx+xb)*blockSize;
  std::uint8_t alpha[16]; std::fill(std::begin(alpha),std::end(alpha),255);
  const std::uint8_t* color=block;
  if(mode==4||mode==5){ // ATI1/BC4 and ATI2/BC5 (two BC4 blocks)
   auto bc4=[&](const std::uint8_t* b,std::uint8_t* vals){
    std::uint32_t a0=b[0],a1=b[1]; std::uint8_t table[8]; table[0]=std::uint8_t(a0); table[1]=std::uint8_t(a1);
    if(a0>a1)for(int i=1;i<7;++i)table[i+1]=std::uint8_t(((7-i)*a0+i*a1)/7);
    else{for(int i=1;i<5;++i)table[i+1]=std::uint8_t(((5-i)*a0+i*a1)/5);table[6]=0;table[7]=255;}
    std::uint64_t bits=0; for(int i=0;i<6;++i)bits|=std::uint64_t(b[2+i])<<(8*i);
    for(int i=0;i<16;++i)vals[i]=table[(bits>>(3*i))&7];};
   std::uint8_t red[16],green[16]; bc4(block,red);
   if(mode==5)bc4(block+8,green); else std::copy(std::begin(red),std::end(red),std::begin(green));
   for(int i=0;i<16;++i){std::uint32_t x=xb*4+i%4,y=yb*4+i/4;if(x>=w||y>=h)continue;
    put(out,w,x,y,{red[i],green[i],mode==5?std::uint8_t(128):red[i],255});}
   continue;
  }
  if(mode==2){for(int i=0;i<16;++i){std::uint8_t v=block[i/2];alpha[i]=(i%2? v>>4:v&15)*17;}color=block+8;}
  if(mode==3){std::uint32_t a0=block[0],a1=block[1];std::uint8_t table[8];table[0]=std::uint8_t(a0);table[1]=std::uint8_t(a1);
   if(a0>a1)for(int i=1;i<7;++i)table[i+1]=std::uint8_t(((7-i)*a0+i*a1)/7);
   else{for(int i=1;i<5;++i)table[i+1]=std::uint8_t(((5-i)*a0+i*a1)/5);table[6]=0;table[7]=255;}
   std::uint64_t bits=0;for(int i=0;i<6;++i)bits|=std::uint64_t(block[2+i])<<(8*i);
   for(int i=0;i<16;++i){alpha[i]=table[(bits>>(3*i))&7];}color=block+8;}
  std::uint16_t c0=le16(color),c1=le16(color+2);
  if(swapEndpointBytes){c0=std::uint16_t((c0<<8)|(c0>>8));c1=std::uint16_t((c1<<8)|(c1>>8));}Rgba colors[4];colors[0]=rgb565(c0);colors[1]=rgb565(c1);
  bool punch=(mode==1&&c0<=c1);
  if(!punch){colors[2]=mix(colors[0],colors[1],2,1);colors[3]=mix(colors[0],colors[1],1,2);}
  else{colors[2]=mix(colors[0],colors[1],1,1);colors[3]={0,0,0,0};}
  std::uint32_t indices=le32(color+4);
  for(int i=0;i<16;++i){std::uint32_t x=xb*4+i%4,y=yb*4+i/4;if(x>=w||y>=h)continue;Rgba c=colors[(indices>>(2*i))&3];if(mode!=1||!punch||((indices>>(2*i))&3)!=3)c.a=alpha[i];put(out,w,x,y,c);}
 }
 return true;
}
} // namespace
int imageSmoothnessScore(const std::uint8_t* rgba,std::uint32_t width,std::uint32_t height){
 if(!rgba||width<2||height<2)return 0;
 double diff=0; std::size_t samples=0; int transparent=0;
 const std::uint32_t stepX=std::max(1u,width/128), stepY=std::max(1u,height/128);
 for(std::uint32_t y=0;y+stepY<height;y+=stepY)for(std::uint32_t x=0;x+stepX<width;x+=stepX){
  const std::uint8_t* a=rgba+(std::size_t(y)*width+x)*4;
  const std::uint8_t* b=rgba+(std::size_t(y)*width+x+stepX)*4;
  const std::uint8_t* c=rgba+(std::size_t(y+stepY)*width+x)*4;
  for(int ch=0;ch<3;++ch){diff+=std::abs(int(a[ch])-int(b[ch]));diff+=std::abs(int(a[ch])-int(c[ch]));}
  if(a[3]<16)++transparent;
  samples+=6;
 }
 if(!samples)return 0;
 const double mean=diff/double(samples); // noise ~85, game texture ~5-30
 int score=int(100.0-std::min(100.0,mean*1.6));
 const double transparentRatio=double(transparent)/double(std::max<std::size_t>(1,samples/6));
 if(transparentRatio>0.9)score=std::min(score,20);
 return std::max(0,std::min(100,score));
}
DdsDecodeResult decodeBcTexture(const std::uint8_t* data,std::size_t dataSize,std::uint32_t width,std::uint32_t height,int mode,bool swapEndpointBytes){
 if(!data||width==0||height==0||width>8192||height>8192||mode<1||mode>5)return fail("Invalid BC texture parameters.");
 DdsDecodeResult result;result.texture.width=width;result.texture.height=height;
 result.texture.format=mode==1?"BC1/DXT1":mode==2?"BC2/DXT3":mode==3?"BC3/DXT5":mode==4?"ATI1/BC4":"ATI2/BC5";
 if(!decodeBc(data,dataSize,width,height,mode,result.texture.rgba,result.error,swapEndpointBytes))return result;
 result.success=true;return result;
}
DdsDecodeResult decodeDdsTexture(const std::uint8_t* data,std::size_t dataSize,std::uint32_t maxDimension){
 auto info=parseDdsHeader(data,dataSize); if(!info||!info->valid)return fail("Not a valid DDS texture.");
 if(info->width==0||info->height==0||info->width>maxDimension||info->height>maxDimension)return fail("DDS dimensions are unsupported.");
 std::size_t offset=info->hasDx10Header?148:128; if(dataSize<offset)return fail("DDS header is truncated.");
 DdsDecodeResult result; result.texture.width=info->width;result.texture.height=info->height;
 const std::uint8_t* src=data+offset; std::size_t srcSize=dataSize-offset;
 int bcMode=0;
 if(info->fourCc=="DXT1")bcMode=1; else if(info->fourCc=="DXT3"||info->fourCc=="DXT2")bcMode=2; else if(info->fourCc=="DXT5"||info->fourCc=="DXT4")bcMode=3;
 if(info->hasDx10Header){
   std::uint32_t f=info->dxgiFormat;
   if(f==71||f==72)bcMode=1; else if(f==74||f==75)bcMode=2; else if(f==77||f==78)bcMode=3;
   else if(f==98||f==99){
     std::size_t need=std::size_t((info->width+3)/4)*((info->height+3)/4)*16;
     if(srcSize<need)return fail("BC7 DDS pixel data is truncated.");
     result.success=true;result.texture.isBc7=true;result.texture.format=f==99?"BC7 sRGB":"BC7";
     result.texture.bc7Blocks.assign(src,src+need);return result;
   } else if(f==28||f==29||f==87||f==91){
     // handled as uncompressed below using DXGI channel order
   } else return fail("Unsupported DXGI DDS format "+std::to_string(f)+".");
 }
 if(bcMode){
   result.texture.format=bcMode==1?"BC1/DXT1":bcMode==2?"BC2/DXT3":"BC3/DXT5";
   if(!decodeBc(src,srcSize,info->width,info->height,bcMode,result.texture.rgba,result.error))return result;
   result.success=true;return result;
 }
 // Uncompressed: use pixel-format masks when present.
 std::uint32_t bitCount=info->rgbBitCount;
 std::uint32_t masks[4]={le32(data+92),le32(data+96),le32(data+100),le32(data+104)};
 if(info->hasDx10Header){bitCount=32;
   if(info->dxgiFormat==87||info->dxgiFormat==91){masks[0]=0x00ff0000;masks[1]=0x0000ff00;masks[2]=0x000000ff;masks[3]=0xff000000;}
   else{masks[0]=0x000000ff;masks[1]=0x0000ff00;masks[2]=0x00ff0000;masks[3]=0xff000000;}
 }
 if(bitCount!=32&&bitCount!=24)return fail("Unsupported uncompressed DDS bit depth.");
 if(masks[0]==0||masks[1]==0||masks[2]==0)return fail("Uncompressed DDS has no RGB masks.");
 std::size_t bytesPerPixel=bitCount/8;
 std::size_t pitch=info->pitchOrLinearSize;
 if(pitch<std::size_t(info->width)*bytesPerPixel)pitch=std::size_t(info->width)*bytesPerPixel;
 if(srcSize<pitch*(info->height-1)+std::size_t(info->width)*bytesPerPixel)return fail("DDS pixel data is truncated.");
 auto channel=[&](std::uint32_t value,std::uint32_t mask)->std::uint8_t{
   if(mask==0){return 255;} int shift=0;while(((mask>>shift)&1)==0)++shift;std::uint32_t max=mask>>shift;std::uint32_t v=(value&mask)>>shift;
   return max?std::uint8_t((v*255+max/2)/max):0;};
 result.texture.rgba.assign(std::size_t(info->width)*info->height*4,0);
 for(std::uint32_t y=0;y<info->height;++y)for(std::uint32_t x=0;x<info->width;++x){
   const std::uint8_t* p=src+std::size_t(y)*pitch+std::size_t(x)*bytesPerPixel;
   std::uint32_t v=p[0]|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16)|(bytesPerPixel==4?std::uint32_t(p[3])<<24:0);
   put(result.texture.rgba,info->width,x,y,{channel(v,masks[0]),channel(v,masks[1]),channel(v,masks[2]),channel(v,masks[3])});
 }
 result.texture.format=bitCount==32?"Uncompressed 32-bit":"Uncompressed 24-bit";
 result.success=true;return result;
}
} // namespace sdie
extern "C" int sdie_decode_dds(const std::uint8_t* data,std::size_t dataSize,std::uint8_t* output,std::size_t outputCapacity,std::size_t* outputSize,std::uint32_t* width,std::uint32_t* height,std::int32_t* isBc7,char* formatBuffer,std::size_t formatCapacity,char* errorBuffer,std::size_t errorCapacity){
 auto r=sdie::decodeDdsTexture(data,dataSize);
 auto copy=[&](const std::string& s,char* buf,std::size_t cap){if(buf&&cap){std::size_t n=std::min(s.size(),cap-1);std::memcpy(buf,s.data(),n);buf[n]=0;}};
 if(!r.success){copy(r.error,errorBuffer,errorCapacity);return 0;}
 const auto& bytes=r.texture.isBc7?r.texture.bc7Blocks:r.texture.rgba;
 if(outputSize){*outputSize=bytes.size();} if(width){*width=r.texture.width;} if(height){*height=r.texture.height;} if(isBc7){*isBc7=r.texture.isBc7?1:0;}
 copy(r.texture.format,formatBuffer,formatCapacity);
 if(output){if(outputCapacity<bytes.size()){copy("Output buffer too small.",errorBuffer,errorCapacity);return 0;}std::memcpy(output,bytes.data(),bytes.size());}
 return 1;
}
