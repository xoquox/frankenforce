"""Deterministic, inferred garden decoration beside buildings, with open access."""
import math
import random


def layout(houses, clear, green, centre=(2048,2048), radius=650, street_distance=None):
    plants=[];walls=[];occupied=[]
    def free(x,z,size):
        return clear(x,z,size) and all(math.hypot(x-a,z-b)>size+r+1 for a,b,r in occupied)
    for points,seed in houses:
        cx=sum(x for x,z in points)/len(points);cz=sum(z for x,z in points)/len(points)
        if math.hypot(cx-centre[0],cz-centre[1])>radius:continue
        rng=random.Random(seed)
        edges=[(a,b) for a,b in zip(points,points[1:]+points[:1]) if math.dist(a,b)>4]
        rng.shuffle(edges)
        if street_distance and rng.random()<.75:
            for a,b in sorted(edges,key=lambda edge:street_distance((edge[0][0]+edge[1][0])*.5,(edge[0][1]+edge[1][1])*.5)):
                length=math.dist(a,b);nx=(b[1]-a[1])/length;nz=-(b[0]-a[0])/length
                x=(a[0]+b[0])*.5+nx*2.1;z=(a[1]+b[1])*.5+nz*2.1
                if free(x,z,.85) and 1<street_distance(x,z)<6 and (green(x,z) or rng.random()<.2):
                    plants.append((x,z,1.05,rng.randrange(3,6)));occupied.append((x,z,.85));break
        placed=0
        for a,b in edges:
            length=math.dist(a,b);nx=(b[1]-a[1])/length;nz=-(b[0]-a[0])/length
            # Open strips parallel to a facade, not closed parcel enclosures.
            for along in (.30,.70):
                offset=rng.uniform(3.2,6)
                x=a[0]+(b[0]-a[0])*along+nx*offset
                z=a[1]+(b[1]-a[1])*along+nz*offset
                is_tree=rng.random()<.22
                clearance=2.2 if is_tree else 1.25
                if not free(x,z,clearance) or not green(x,z):continue
                size=rng.uniform(4.5,7) if is_tree else rng.uniform(1,1.65)
                variant=rng.choice((7,8)) if is_tree else rng.randrange(3,6)
                plants.append((x,z,size,variant));occupied.append((x,z,clearance))
                placed+=1
            if placed and rng.random()<.28:
                offset=3.0
                middle=((a[0]+b[0])*.5+nx*offset,(a[1]+b[1])*.5+nz*offset)
                half=min(3,length*.3)
                ux=(b[0]-a[0])/length;uz=(b[1]-a[1])/length
                p=(middle[0]-ux*half,middle[1]-uz*half)
                q=(middle[0]+ux*half,middle[1]+uz*half)
                if all(clear(p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t,1.25) for t in (0,.25,.5,.75,1)):
                    walls.append([p,q])
            if placed>=2:break
    return plants,walls


def street_gardens(houses, roads, clear, green, existing, centre=(2048,2048), radius=650):
    """Sparse planting in clear strips beside residential streets and nearby homes."""
    centres=[(sum(x for x,z in p)/len(p),sum(z for x,z in p)/len(p)) for p,seed in houses]
    result=[];rng=random.Random(6317)
    occupied=[(x,z,2.2 if variant>=6 else 1.25) for x,z,size,variant in existing]
    for points,width in roads:
        for a,b in zip(points,points[1:]):
            length=math.dist(a,b)
            if length<1:continue
            steps=max(1,int(length/20));nx=-(b[1]-a[1])/length;nz=(b[0]-a[0])/length
            for i in range(steps):
                t=(i+.5)/steps
                for side in (-1,1):
                    offset=side*(width*.5+2.6)
                    x=a[0]+(b[0]-a[0])*t+nx*offset;z=a[1]+(b[1]-a[1])*t+nz*offset
                    if math.hypot(x-centre[0],z-centre[1])>radius:continue
                    if not centres or min(math.hypot(x-cx,z-cz) for cx,cz in centres)>24:continue
                    tree=rng.random()<.14;space=2.2 if tree else .95
                    if not clear(x,z,space) or not (green(x,z) or rng.random()<.22):continue
                    if any(math.hypot(x-p,z-q)<space+r+1.4 for p,q,r in occupied):continue
                    size=rng.uniform(4.5,6.5) if tree else rng.uniform(1,1.3)
                    result.append((x,z,size,rng.choice((7,8)) if tree else rng.randrange(3,6)))
                    occupied.append((x,z,space))
    return result
