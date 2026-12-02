"""Offline construction of compact software-rendered building surfaces."""
import math

def cross(a,b,c):return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])

def outline(points):
    out=[]
    for p in points:
        p=tuple(map(float,p))
        if not out or math.dist(p,out[-1])>0.001:out.append(p)
    if len(out)>1 and math.dist(out[0],out[-1])<.001:out.pop()
    changed=True
    while changed and len(out)>3:
        changed=False
        for i in range(len(out)):
            if abs(cross(out[i-1],out[i],out[(i+1)%len(out)]))<.00001:
                out.pop(i);changed=True;break
    if sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(out,out[1:]+out[:1]))<0:out.reverse()
    return out

def triangulate(points):
    remaining=list(range(len(points)));triangles=[]
    while len(remaining)>3:
        for k,b in enumerate(remaining):
            a,c=remaining[k-1],remaining[(k+1)%len(remaining)]
            if cross(points[a],points[b],points[c])<=1e-7:continue
            if any(j not in (a,b,c) and cross(points[a],points[b],points[j])>=-1e-7 and
                   cross(points[b],points[c],points[j])>=-1e-7 and
                   cross(points[c],points[a],points[j])>=-1e-7 for j in remaining):continue
            triangles.append((points[a],points[b],points[c]));remaining.pop(k);break
        else:raise ValueError('Non-simple building outline')
    if len(remaining)==3:triangles.append(tuple(points[i] for i in remaining))
    return triangles

def surfaces(points,base,eaves,rise,ux,uz,middle,half,period=3):
    faces=[]
    def height(p):return eaves+rise*max(0,1-abs(-p[0]*uz+p[1]*ux-middle)/half)
    def vertex(p,y,u,v):return (p[0],y,p[1],u,v)
    def triangle(material,a,b,c):
        ab=[b[i]-a[i] for i in range(3)];ac=[c[i]-a[i] for i in range(3)]
        normal=(ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0])
        if sum(n*n for n in normal)<1e-10:return
        if material==1 and normal[1]<0:b,c=c,b
        faces.append((material,a,b,c))
    def clip(poly,sign):
        out=[]
        for a,b in zip(poly,poly[1:]+poly[:1]):
            da=sign*(-a[0]*uz+a[1]*ux-middle);db=sign*(-b[0]*uz+b[1]*ux-middle)
            if da>=-1e-6:out.append(a)
            if (da<0)!=(db<0):
                t=da/(da-db);out.append((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t))
        return out
    for a,b in zip(points,points[1:]+points[:1]):
        length=math.dist(a,b)
        # Whole bays begin and end at blank facade margins.
        span=max(1,int(length/5.6))*5.6
        floors=max(1,int((eaves-base+.05)/period))
        a0=vertex(a,base,0,0);b0=vertex(b,base,span,0)
        a1=vertex(a,eaves,0,floors*period);b1=vertex(b,eaves,span,floors*period)
        triangle(0,a0,a1,b1);triangle(0,a0,b1,b0)
        splits=[(a,0),(b,length)]
        da=-a[0]*uz+a[1]*ux-middle;db=-b[0]*uz+b[1]*ux-middle
        if da*db<0:
            t=da/(da-db);splits.insert(1,((a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t),length*t))
        for (p,u),(q,v) in zip(splits,splits[1:]):
            p0=vertex(p,eaves,u,eaves-base);q0=vertex(q,eaves,v,eaves-base)
            p1=vertex(p,height(p),u,height(p)-base);q1=vertex(q,height(q),v,height(q)-base)
            triangle(2,p0,p1,q1);triangle(2,p0,q1,q0)
    for tri in triangulate(points):
        for sign in (-1,1):
            poly=clip(list(tri),sign)
            if len(poly)<3:continue
            verts=[vertex(p,height(p),p[0]*ux+p[1]*uz,-p[0]*uz+p[1]*ux) for p in poly]
            for i in range(1,len(verts)-1):triangle(1,verts[0],verts[i],verts[i+1])
    return faces
