#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdlib>
int main(int argc,char** argv){if(argc!=4)return 2;int w,h,c;auto* p=stbi_load(argv[1],&w,&h,&c,4);if(!p)return 1;const int cap=std::atoi(argv[3]);float scale=std::min(1.f,float(cap)/std::max(w,h));int dw=std::max(1,int(w*scale)),dh=std::max(1,int(h*scale));std::vector<unsigned char> out(dw*dh*4);
 for(int y=0;y<dh;++y)for(int x=0;x<dw;++x){double a=x*double(w)/dw,b=(x+1)*double(w)/dw,c=y*double(h)/dh,d=(y+1)*double(h)/dh;double sums[4]={0,0,0,0};
  for(int sy=int(c);sy<std::ceil(d);++sy)for(int sx=int(a);sx<std::ceil(b);++sx){double k=(std::min(b,double(sx+1))-std::max(a,double(sx)))*(std::min(d,double(sy+1))-std::max(c,double(sy)));for(int channel=0;channel<4;++channel)sums[channel]+=p[(sy*w+sx)*4+channel]*k;}
  for(int channel=0;channel<4;++channel)out[(y*dw+x)*4+channel]=std::clamp(int(sums[channel]/((b-a)*(d-c))+.5),0,255);
 }stbi_image_free(p);return stbi_write_png(argv[2],dw,dh,4,out.data(),dw*4)?0:1;}
