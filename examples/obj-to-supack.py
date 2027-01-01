"""Convert a small rigged OBJ with named local-space groups to SUPACK 1.
One name per group, material names in RGB_00BBAA form, triangulated faces.
All OBJ inputs stay local. See docs/ModelPacks.md.
"""
from pathlib import Path
import argparse
import math
import re

SLOTS = {"body", "head", "eyes", "front-l", "front-r", "back-l", "back-r"}

def convert(path, name, mode):
    if not name or name.strip()!=name or not name.isprintable() or len(name.encode())>96 or len(name.encode("utf-16-le"))>96:
        raise ValueError("Invalid display name")
    if path.stat().st_size>8*1024*1024:
        raise ValueError("Use a smaller OBJ")
    output=["SUPACK 1", "name "+name, "mode "+mode]
    vertices=[]
    seen=set()
    part=None
    color="C6B5EE"
    triangles=0
    for n,raw in enumerate(path.read_text(encoding="utf-8-sig").splitlines(),1):
        fields=raw.split("#",1)[0].split()
        if not fields:
            continue
        key,*values=fields
        if key in ("o","g"):
            part=values[0] if len(values)==1 else None
            if part in SLOTS:
                output.append("part "+part)
        elif key=="v":
            point=tuple(round(float(v),6) for v in values[:3])
            if len(point)!=3 or not all(math.isfinite(v) and abs(v)<=1.45 for v in point):
                raise ValueError(f"line {n}: vertex outside local coordinates")
            vertices.append(point)
        elif key=="usemtl":
            if not values or not re.fullmatch("RGB_[0-9A-Fa-f]{6}",values[0]):
                raise ValueError(f"line {n}: name the material RGB_RRGGBB")
            color=values[0][4:]
        elif key=="f":
            if part not in SLOTS or (mode=="outfit" and part=="eyes"):
                raise ValueError(f"line {n}: set a valid group before faces")
            if len(values)!=3:
                raise ValueError(f"line {n}: export triangulated faces")
            points=[]
            for f in values:
                i=int(f.split("/",1)[0])
                if not i or abs(i)>len(vertices):
                    raise ValueError(f"line {n}: invalid vertex")
                points.append(vertices[i-1 if i>0 else i])
            a,b,c=points
            u=[b[i]-a[i] for i in range(3)]
            v=[c[i]-a[i] for i in range(3)]
            if sum((u[i]*v[i-2]-u[i-2]*v[i])**2 for i in range(3))<1e-15:
                raise ValueError(f"line {n}: degenerate triangle")
            triangles+=1
            seen.add(part)
            output.append("tri #"+color+" "+" ".join(format(x,".6f") for p in points for x in p))
    if "body" not in seen or (mode=="fox" and "head" not in seen):
        raise ValueError("Expected a body group, and a head for fox mode")
    payload=("\n".join(output)+"\n").encode("utf8")
    if triangles>6000 or len(payload)>1048576:
        raise ValueError("Pack exceeds 6000 triangles or 1 MiB")
    return payload

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("obj",type=Path)
    parser.add_argument("output",type=Path)
    parser.add_argument("--mode",choices=["fox","outfit"],required=True)
    parser.add_argument("--name",required=True)
    args=parser.parse_args()
    if args.output.suffix.lower()!=".supack":
        parser.error("Use a .supack output")
    data=convert(args.obj,args.name,args.mode)
    with args.output.open("xb") as output:
        output.write(data)
    print(args.output, len(data), "bytes")
