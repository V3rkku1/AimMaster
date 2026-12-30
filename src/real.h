// Quality "Realistic": photographed skies light the maps, scanned surfaces with relief and roughness, light in linear space. Included by main.c; pictures: assets/real/make.py
#include "sky.h"
#define REAL (S.quality == 4)
#define DECOR (S.quality >= 2) // doors, windows, roofs, wires: from Medium on
#define PALT (DECOR && VHUD) // the Valorant palettes
#define PAINT (REAL && VHUD) // the Valorant style at this level: painted surfaces (assets/real/paint.py), clear colours, bright violet shade. shc then holds shade, its change towards the sky, zenith, horizon, lit and shaded cloud
#define REAL_FN \
    "uniform float real; uniform sampler2D skyT; uniform vec3 sunD; uniform vec3 sunE; uniform vec3 shc[9]; uniform float wet; uniform float expo; uniform float camo; uniform float pnt; uniform sampler2D noiseT;\n"\
    "float cloud(vec2 p){ return texture(noiseT,p*0.07).r*0.65+texture(noiseT,p*0.31+0.4).r*0.35; }" /* soft blotches, about 0.2 .. 0.8 */ \
     \
    "vec3 skyL(vec3 d,float lod){ vec3 x=textureLod(skyT,vec2(atan(d.z,d.x)*0.1591549+0.5,clamp(asin(clamp(d.y,-1.0,1.0))*0.63662,0.002,0.998)),lod).rgb; if(pnt>0.5) return mix(mix(shc[3],shc[2],pow(max(d.y,0.0),0.55)),mix(shc[5],shc[4],x.g),x.r); x=pow(x,vec3(2.2)); return x/max(1.0-x,0.02); }" /* the photo: upper half of the sky, horizon at v 0, stored as c / (1 + c) */ \
    " vec3 shA(vec3 n){ if(pnt>0.5) return max(shc[0]+shc[1]*n.y,0.0); vec3 a=max(shc[0]+shc[1]*n.y+shc[2]*n.z+shc[3]*n.x+shc[4]*n.x*n.y+shc[5]*n.y*n.z+shc[6]*(3.0*n.z*n.z-1.0)+shc[7]*n.x*n.z+shc[8]*(n.x*n.x-n.y*n.y),0.0); return mix(vec3(dot(a,vec3(0.3,0.59,0.11))),a,0.55); }" /* ambient light on a surface facing n */ \
    " vec3 env(vec3 r,float ro){ return mix(shA(vec3(0.0,-1.0,0.0)),mix(skyL(vec3(r.x,max(r.y,0.0),r.z),2.0+ro*6.0),shA(r),ro*ro),smoothstep(-0.05-ro*0.6,0.05+ro*0.6,r.y)); }" \
    " vec3 mirror(vec3 p,vec3 r,float ro){ float t=60.0; vec3 hn=vec3(0.0); for(int i=0;i<nb;i++){ vec3 a=(bc[i]-p)/r,b=abs(bs[i]/r),q=a-b; float n=max(max(q.x,q.y),q.z),f=min(min(a.x+b.x,a.y+b.y),a.z+b.z);" /* smooth surfaces show the nearest walls, not only sky */ \
    "  if(n<f&&n>0.02&&n<t){ t=n; hn=-sign(r)*step(vec3(n),q); } } vec3 e=env(r,ro); return t<60.0?mix(e,vec3(0.34,0.32,0.29)*(shA(hn)*0.7+sunE*max(dot(hn,sunD),0.0)*0.22),smoothstep(60.0,45.0,t)):e; }" \
    " vec3 tone(vec3 x){ if(pnt>0.5){ x=min(x,0.7)+0.3*(1.0-exp(-max(x-0.7,0.0)/0.3)); x=pow(x,vec3(0.4545)); return clamp(mix(vec3(dot(x,vec3(0.3,0.59,0.11))),x,1.2),0.0,1.0); } x*=1.55*expo; x=(x*(2.51*x+0.03))/(x*(2.43*x+0.59)+0.14); return pow(clamp(x,0.0,1.0),vec3(0.4545)); }\n"
// surfaces: grain of the ground softened, or it flickers in the distance; laid along each face (up stays up on walls), relief, worn colour, dirt at the foot of walls, puddles
#define REAL_SURF \
    " vec3 Ng=N; if(real<0.5&&camo>0.0) col.rgb*=1.9; if(real>0.5) col.rgb=pow(col.rgb,vec3(2.2)); if(real>0.5&&camo>0.0) col.rgb*=camo>0.9?4.4*mix(mix(vec3(1.2,1.12,0.95),vec3(0.62,0.6,0.52),smoothstep(0.5,0.53,cloud(vec2(op.x+op.z*0.7,op.y*1.5)*14.0))),vec3(0.3,0.3,0.28),smoothstep(0.56,0.59,cloud(vec2(op.x-op.z*0.7,op.y*1.4)*16.0+31.0))):vec3(4.4); if(real>0.5&&surf>0.5&&alb>=0.0){ float big=cloud(vec2(dot(wp.xz,vec2(0.8,0.6)),wp.y+wp.x*0.3)); col.rgb=pow(colDiffuse.rgb,vec3(2.2)); ro0=0.8;" \
    "  if(alb>0.0){ vec3 T=A.y>0.5?vec3(1.0,0.0,0.0):normalize(vec3(N.z,0.0,-N.x)),B=cross(N,T); vec2 q=vec2(dot(wp,T),-dot(wp,B))*alb; float pl=pnt*(1.0-A.y)*smoothstep(0.66,0.55,cloud(vec2(dot(wp.xz,vec2(0.8,0.6)),wp.y*1.3)*0.9+11.0));" /* painted walls: the pattern shows in places, the rest is plain */ \
    " float bi=A.y>0.5?1.0-pnt:0.0; vec3 x=mix(texture(texture0,q,bi).rgb,textureLod(texture0,q,9.0).rgb,max(bi*0.4,pl*0.8)); col.rgb*=pow(x,vec3(2.2))*1.25; vec3 m=texture(texture2,q,bi).rgb; m.xy=(m.xy*2.0-1.0)*(1.0-max(bi*0.4,pl*0.7)); ro0=max(m.b,bi*0.62); N=normalize(T*m.x+B*m.y+N*sqrt(max(1.0-dot(m.xy,m.xy),0.05))); }" \
    "  col.rgb*=mix(0.72+0.56*big,0.92+0.16*big,pnt); if(A.y<0.5) col.rgb*=mix(mix(vec3(0.62,0.56,0.5),vec3(0.88,0.84,0.82),pnt),vec3(1.0),smoothstep(0.0,0.5+big*1.6,wp.y));" \
    "  if(wet>0.0&&Ng.y>0.9){ float pd=smoothstep(0.56,0.62,cloud(wp.xz*0.4+7.0))*wet; col.rgb*=1.0-0.5*pd; ro0=mix(ro0,0.05,pd); N=normalize(mix(N,Ng,pd*0.97)); } if(camo<0.0) ro0=0.06; }"
#define REAL_LIGHT \
    " if(real>0.5){ vec3 S=sunD; float nl=max(dot(N,S),0.0),nv=max(dot(N,V),0.02),me=0.0,ro=ro0; if(wpn>0.0) me=step(0.5,pm.b),ro=pm.g; ro=clamp(ro,0.05,1.0);" \
    "  float sf=sunlit(Ng,S),ao=1.0; if(nb>0){ ao=1.0-0.45*(1.0-min(scene(wp+(Ng+vec3(0.0,0.7,0.0))*2.2)/2.2,1.0)); if(surf>0.5) ao*=(1.0-0.35*(1.0-min(scene(wp+Ng*0.25)/0.25,1.0)))*(1.0-0.35*(1.0-min(scene(wp+Ng*1.1)/1.1,1.0))); }" \
    "  vec3 F0=mix(vec3(camo<0.0?0.16:0.04),col.rgb,me),R=reflect(-V,N),H=normalize(S+V); float a=ro*ro,nh=max(dot(N,H),0.0),q=nh*nh*(a*a-1.0)+1.0,k=a*0.5,vis=0.25/((nl*(1.0-k)+k)*(nv*(1.0-k)+k)+1e-3);" \
    "  vec3 F=F0+(1.0-F0)*pow(1.0-max(dot(H,V),0.0),5.0); vec2 ab=vec2(-1.04,1.04)*(min((1.0-ro)*(1.0-ro),exp2(-9.28*nv))*(1.0-ro)+0.0425-ro*0.0275)+vec2(1.04-ro*0.572,ro*0.022-0.04);" \
    "  float dl=pnt>0.5?mix(min(nl*1.45,1.0),smoothstep(0.02,0.4,nl),0.6):nl; vec3 at=pnt>0.5?mix(vec3(0.66,0.47,0.45),vec3(1.0),clamp(ao*1.25-0.25,0.0,1.0)):vec3(ao); float gl=pnt>0.5&&surf>0.5?0.35:1.0;" /* painted: two clean tones, corners tinted instead of black */ \
    "  vec3 c=col.rgb*(1.0-me)*(sunE*dl*sf*0.3183+shA(N)*at*1.6)+gl*(sunE*nl*sf*F*min(a*a/(3.1416*q*q)*vis,40.0)+(ro<0.25&&nb>0?mirror(wp+Ng*0.02,R,ro):env(R,ro)*ao)*(F0*ab.x+max(ab.y,0.0)));" \
    "  if(flash.w>0.0){ vec3 fd=flash.xyz-wp; c+=col.rgb*vec3(1.0,0.62,0.3)*flash.w*max(dot(N,normalize(fd)),0.0)/(1.0+dot(fd,fd)*0.6); }" \
    "  c+=col.rgb*emissive*0.8; float ds=length(camPos-wp); c=mix(c,skyL(normalize(vec3(-V.x,0.06,-V.z)),6.0),(0.55-0.13*pnt)*(1.0-exp(-max(ds-6.0-8.0*pnt,0.0)*(0.0075+0.002*pnt))));" \
    "  float hot=max(max(c.r,max(c.g,c.b))-2.5,0.0); c=tone(c)*(1.0+hdr*min(hot*0.12,1.5))+pow(col.rgb,vec3(0.4545))*max(emissive-0.75,0.0)*6.0*hdr;" \
    "  if(headLine>0.5&&abs(Ng.y)<0.5&&emissive<0.5&&surf>0.5){ float hd=abs(wp.y-camPos.y)/fwidth(wp.y); c=mix(c,vec3(1.0,0.85,0.2),(1.0-min(hd/1.5,1.0))*0.8); }" \
    "  o=vec4(c,col.a); return; }"
