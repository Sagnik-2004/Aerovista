// Offline preparation only; no image libraries are required on the target machine.
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
int main(int argc,char** argv){if(argc!=66)return 2;constexpr int tile=256,pad=4,content=tile-pad*2,side=tile*8;std::vector<unsigned char> atlas(side*side*4,0);
 for(int frame=0;frame<64;++frame){int w,h,c;auto* p=stbi_load(argv[frame+2],&w,&h,&c,4);if(!p){std::fprintf(stderr,"Cannot decode %s\n",argv[frame+2]);return 1;}
  for(int y=0;y<content;++y)for(int x=0;x<content;++x){double sum[4]={0,0,0,0};const double left=x*double(w)/content,right=(x+1)*double(w)/content,top=y*double(h)/content,bottom=(y+1)*double(h)/content;
   for(int sy=int(top);sy<std::ceil(bottom);++sy)for(int sx=int(left);sx<std::ceil(right);++sx){const double weight=(std::min(right,double(sx+1))-std::max(left,double(sx)))*(std::min(bottom,double(sy+1))-std::max(top,double(sy)));const auto* q=p+4*(sy*w+sx);const double alpha=q[3]/255.;sum[3]+=alpha*weight;for(int k=0;k<3;++k)sum[k]+=std::pow(q[k]/255.,2.2)*alpha*weight;}
   const int dst=((frame/8*tile+pad+y)*side+frame%8*tile+pad+x)*4;for(int k=0;k<3;++k)atlas[dst+k]=sum[3]>1e-8?std::clamp(int(std::pow(sum[k]/sum[3],1/2.2)*255+.5),0,255):0;atlas[dst+3]=std::clamp(int(sum[3]/((right-left)*(bottom-top))*255+.5),0,255);
  }stbi_image_free(p);
 }return stbi_write_png(argv[1],side,side,4,atlas.data(),side*4)?0:1;}
