"""Prepared standard-gauge rails, sleepers and ballast for each mapped track."""
import math
from .village import ribbon,pack
RAIL=15

def geometry(a,b,ground,chainage=0):
    length=math.dist(a,b)
    if length<.1:return None
    ux=(b[0]-a[0])/length;uz=(b[1]-a[1])/length;nx=-uz;nz=ux
    faces=[];low=1e9;high=-1e9
    def strip(p,q,width,lift,color):
        nonlocal low,high
        points=ribbon(p,q,width);v=[]
        for x,z in points:
            y=ground(x,z)+lift;low=min(low,y);high=max(high,y);v.append((x,y,z,x,z))
        for i,j,k in ((0,1,2),(0,2,3)):
            aa,bb,cc=v[i],v[j],v[k]
            if (bb[2]-aa[2])*(cc[0]-aa[0])-(bb[0]-aa[0])*(cc[2]-aa[2])<0:bb,cc=cc,bb
            faces.append((0x01000000|color,aa,bb,cc))
    steps=max(1,math.ceil(length/2))
    for i in range(steps):
        p=(a[0]+ux*length*i/steps,a[1]+uz*length*i/steps);q=(a[0]+ux*length*(i+1)/steps,a[1]+uz*length*(i+1)/steps)
        strip(p,q,3.3,.07,0x77776c)
        for side in (-1,1):strip((p[0]+nx*side*.7175,p[1]+nz*side*.7175),(q[0]+nx*side*.7175,q[1]+nz*side*.7175),.075,.19,0xa0a19a)
    at=math.ceil(chainage/.8)*.8-chainage
    while at<length:
        x=a[0]+ux*at;z=a[1]+uz*at
        strip((x-nx*1.25,z-nz*1.25),(x+nx*1.25,z+nz*1.25),.19,.12,0x514b3d);at+=.8
    return pack(ribbon(a,b,3.3),low,high,0,1,0,0,1,0x77776c,RAIL<<16,faces)
