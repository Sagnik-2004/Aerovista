uniform sampler2D uHeightField;
uniform int uTerrainCells,uCoreCells,uOuterCells;
uniform float uCoreHalf;
float terrainCoordinate(float x,float extent){
    if(uOuterCells==0)return (x/extent+.5)*float(uTerrainCells);
    float step=2*uCoreHalf/float(uCoreCells),a=abs(x);
    if(a<=uCoreHalf)return float(uOuterCells)+(x+uCoreHalf)/step;
    float count=float(uOuterCells),curve=(extent*.5-uCoreHalf-step*count)/(count*count);
    float distance=a-uCoreHalf;
    float k=2*distance/(step+sqrt(step*step+4*curve*distance));
    float i=clamp(floor(k),0,count-1),lo=step*i+curve*i*i,hi=step*(i+1)+curve*(i+1)*(i+1);
    float at=i+(distance-lo)/(hi-lo);
    return x>=0?float(uOuterCells+uCoreCells)+at:float(uOuterCells)-at;
}
float terrainHeight(vec2 xz,float extent){
    if(any(greaterThan(abs(xz),vec2(extent*.5))))return -1000.;
    vec2 g=vec2(terrainCoordinate(xz.x,extent),terrainCoordinate(xz.y,extent));
    ivec2 p=clamp(ivec2(floor(g)),ivec2(0),ivec2(uTerrainCells-1));vec2 t=g-vec2(p);
    float a=texelFetch(uHeightField,p,0).r,b=texelFetch(uHeightField,p+ivec2(1,0),0).r;
    float c=texelFetch(uHeightField,p+ivec2(0,1),0).r,d=texelFetch(uHeightField,p+ivec2(1,1),0).r;
    float h=t.x+t.y<=1?a+t.x*(b-a)+t.y*(c-a):d+(1-t.y)*(b-d)+(1-t.x)*(c-d);
    return h;
}

bool dryLand(vec2 xz,float extent,float waterLevel){return terrainHeight(xz,extent)>waterLevel+.12;}
