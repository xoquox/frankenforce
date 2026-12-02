#!/usr/bin/env python3
"""OSM API importer: tiled bounds, deduplicated ways and complete land-use multipolygons."""
from .osm_land import land_code, multipolygon
import concurrent.futures, json, pathlib, urllib.request, xml.etree.ElementTree as ET, time
ROOT=pathlib.Path(__file__).resolve().parents[1]
CACHE=ROOT/'data/cache'

def download_osm():
    CACHE.mkdir(parents=True,exist_ok=True)
    cells=[]
    for y in range(4):
        for x in range(4):
            west=10.691+x*(10.758-10.691)/4;south=49.950+y*(49.992-49.950)/4
            east=10.691+(x+1)*(10.758-10.691)/4;north=49.950+(y+1)*(49.992-49.950)/4
            cells.append((f'https://api.openstreetmap.org/api/0.6/map?bbox={west:.6f},{south:.6f},{east:.6f},{north:.6f}',CACHE/f'osm-{y}-{x}.xml'))
    def fetch(args):
        url,path=args
        if path.exists():return path
        for attempt in range(3):
            try:
                request=urllib.request.Request(url,headers={'User-Agent':'Frankenforce/0.1 geodata importer'})
                with urllib.request.urlopen(request,timeout=100) as r:data=r.read()
                ET.fromstring(data)
                path.write_bytes(data);print('OSM',path.name,len(data),flush=True);return path
            except Exception:
                if attempt==2:raise
                time.sleep(3)
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:paths=list(pool.map(fetch,cells))
    nodes={};ways={};relations={};points={}
    for path in paths:
        tree=ET.parse(path)
        for e in tree.findall('node'):
            nodes[e.attrib['id']]={'lat':float(e.attrib['lat']),'lon':float(e.attrib['lon'])}
            tags={t.attrib['k']:t.attrib['v'] for t in e.findall('tag')}
            if tags.get('amenity')=='bench':points[e.attrib['id']]=tags
        for w in tree.findall('way'):ways[w.attrib['id']]=w
        for r in tree.findall('relation'):relations[r.attrib['id']]=r
    selected=[]
    for rid,r in sorted(relations.items(),key=lambda x:int(x[0])):
        tags={t.attrib['k']:t.attrib['v'] for t in r.findall('tag')}
        if tags.get('type')=='multipolygon' and land_code(tags) is not None:
            selected.append((rid,r,tags))
    extra=[]
    for rid,r,tags in selected:
        members=r.findall('member')
        missing=any(m.get('type')=='way' and (m.get('ref') not in ways or
                    any(n.get('ref') not in nodes for n in ways[m.get('ref')].findall('nd'))) for m in members)
        if missing:
            url=f'https://api.openstreetmap.org/api/0.6/relation/{rid}/full'
            path=fetch((url,CACHE/f'relation-{rid}.xml'));extra.append(url)
            tree=ET.parse(path)
            for n in tree.findall('node'):nodes[n.get('id')]={'lat':float(n.get('lat')),'lon':float(n.get('lon'))}
            for w in tree.findall('way'):ways[w.get('id')]=w
    elements=[];consumed={}
    refs={wid:[n.get('ref') for n in w.findall('nd')] for wid,w in ways.items()}
    for rid,r,tags in selected:
        members=[dict(m.attrib) for m in r.findall('member')]
        geometry=multipolygon(members,refs,nodes)
        elements.append({'type':'relation','id':int(rid),'tags':tags,'area':geometry})
        for m in members: consumed.setdefault(m['ref'],set()).add(land_code(tags))

    for wid,w in sorted(ways.items(),key=lambda x:int(x[0])):
        tags={t.attrib['k']:t.attrib['v'] for t in w.findall('tag')}
        if not any(k in tags for k in ('building','highway','railway','waterway','landuse','natural','water','barrier')):continue
        refs=[n.attrib['ref'] for n in w.findall('nd')]
        if any(n not in nodes for n in refs):continue
        elements.append({'type':'way','id':int(wid),'tags':tags,'geometry':[nodes[n] for n in refs],'area_member_codes':sorted(consumed.get(wid,set()))})
    for nid,tags in sorted(points.items(),key=lambda x:int(x[0])):
        elements.append({'type':'node','id':int(nid),'tags':tags,'geometry':[nodes[nid]]})
    out=CACHE/'osm.json';temporary=out.with_suffix('.json.tmp');temporary.write_text(json.dumps({'landuse_schema':4,'version':.6,'generator':'OSM API 0.6 / Frankenforce converter','sources':[u for u,p in cells]+extra,'elements':elements},separators=(',',':')))
    temporary.replace(out)
    print('OSM COMPLETE',len(elements),'features,',len(selected),'land-use relations',flush=True)
    return out
if __name__=='__main__':download_osm()
