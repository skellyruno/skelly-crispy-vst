"""Build the original Crispy skull sculpture in Blender 4.5; export a compact native mesh.
Run: blender -b --python tools/sculpt_celestial_skull.py -- Source/BlenderSkullMesh.h /tmp/CrispySkull.blend
Coordinates: x lateral, y inferior, z posterior; units match the native skeleton.
"""
import bpy, math, sys, pathlib
from mathutils import Vector
args=sys.argv[sys.argv.index('--')+1:]
header=pathlib.Path(args[0]); blend=pathlib.Path(args[1])
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
def ell(name,c,r,tilt=0):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=20,location=c)
    ob=bpy.context.object; ob.name=name; ob.scale=r; ob.rotation_euler.z=tilt
    bpy.ops.object.transform_apply(location=False,rotation=True,scale=True)
    return ob
def join(objects,name):
    bpy.ops.object.select_all(action='DESELECT')
    for ob in objects: ob.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]; bpy.ops.object.join(); ob=bpy.context.object; ob.name=name
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    return ob
def modifier(ob,kind,**settings):
    bpy.context.view_layer.objects.active=ob; m=ob.modifiers.new(kind,kind)
    for k,v in settings.items(): setattr(m,k,v)
    bpy.ops.object.modifier_apply(modifier=m.name)
def cut(ob,c,r,tilt=0):
    cutter=ell('cavity cutter',c,r,tilt)
    modifier(ob,'BOOLEAN',object=cutter,operation='DIFFERENCE',solver='EXACT')
    bpy.data.objects.remove(cutter,do_unlink=True)
# Compact adult skull: broad braincase, recessed temples, smaller tapering jaw.
parts=[ell('vault',(0,-6.2,2.2),(12.1,12.8,12.1)),ell('forehead',(0,-6.7,-3.9),(10.9,10.7,7.8)),ell('midface',(0,1.1,-4.9),(8.9,7.8,7.2)),ell('nasal bridge',(0,-2.7,-10.6),(2.05,4.35,2.2)),ell('maxilla',(0,6.9,-5.9),(6.35,3.05,5.0))]
for s in (-1,1):
    parts += [ell('orbital brow',(s*5.0,-4.8,-8.3),(5.2,2.05,3.1),s*.10),ell('zygomatic arch',(s*8.6,1.5,-5.8),(3.0,2.75,5.2),s*-.18),ell('cheek',(s*6.5,3.8,-7.0),(2.8,2.25,3.7),s*.25),ell('temple',(s*10.1,-2.8,1.5),(2.3,5.5,5.4))]
head=join(parts,'Crispy cranium')
modifier(head,'REMESH',mode='VOXEL',voxel_size=.26,use_smooth_shade=True)
modifier(head,'SMOOTH',factor=.65,iterations=5)
for s in (-1,1):
    cut(head,(s*4.9,-.75,-10.9),(4.05,3.7,7.5),s*-.13)
    cut(head,(s*9.7,5.7,-7.9),(2.5,2.2,4.2),s*.2)
    cut(head,(s*11.9,-.8,-.4),(1.9,4.1,3.8))
cut(head,(0,3.45,-11.8),(1.95,3.5,6.0)); cut(head,(0,5.25,-11.4),(2.25,1.45,5.3))
cut(head,(0,10.6,-10.6),(5.7,1.3,4.7))
# Mandible is distinct, slim and gently tapered, not a square grin.
jawparts=[ell('chin',(0,13.1,-6.5),(4.65,1.8,3.9))]
for s in (-1,1):
    jawparts += [ell('mandibular ramus',(s*6.8,8.8,-1.5),(2.0,5.3,3.5),s*.09),ell('mandibular body',(s*4.45,12.25,-4.7),(2.95,1.95,4.25),s*.21)]
jaw=join(jawparts,'Crispy mandible');modifier(jaw,'REMESH',mode='VOXEL',voxel_size=.25,use_smooth_shade=True);modifier(jaw,'SMOOTH',factor=.65,iterations=4)
cut(jaw,(0,10.6,-8.0),(4.9,1.3,4.8))
# Retopologize the curved surfaces after carving; bake only native triangles.
for ob,ratio in ((head,.032),(jaw,.043)):
    modifier(ob,'DECIMATE',ratio=ratio)
    for p in ob.data.polygons: p.use_smooth=True
teeth=[]
for j in range(8):
    x=(j-3.5)*1.27; z=-10.2+.069*x*x; k=1-.24*abs(x)/4.5
    for y,rr,zz in ((9.6,.89,z),(11.1,.67,z+.3)):
        t=ell('individual tooth',(x,y,zz),(.58*k,rr*k,.95*k)); modifier(t,'DECIMATE',ratio=.035)
        for p in t.data.polygons:p.use_smooth=True
        teeth.append(t)
# Source .blend is intentionally kept, not a shipping dependency.
mat=bpy.data.materials.new('Spectral ivory');mat.diffuse_color=(.64,.73,.62,1)
for ob in [head,jaw]+teeth:ob.data.materials.append(mat)
bpy.ops.wm.save_as_mainfile(filepath=str(blend))
# Quantized mesh: positions in 1/100 unit, normal in 1/127. Decoded only by native renderer.
vertices=[]; triangles=[]
for ob in [head,jaw]+teeth:
    me=ob.data; me.calc_loop_triangles(); base=len(vertices)
    for v in me.vertices:
        p=ob.matrix_world@v.co; n=(ob.matrix_world.to_3x3()@v.normal).normalized()
        vertices.append(tuple(round(float(k)*100) for k in p)+tuple(round(float(k)*127) for k in n))
    for t in me.loop_triangles:triangles.append(tuple(base+i for i in t.vertices))
assert len(vertices)<65536
# Bake short-range hemispherical occlusion and soft directional visibility
# from the actual sculpted geometry. Deep sockets stay dark under key light.
from mathutils.bvhtree import BVHTree
positions=[Vector(tuple(k*.01 for k in v[:3])) for v in vertices]
normals=[Vector(tuple(k/127 for k in v[3:])).normalized() for v in vertices]
bvh=BVHTree.FromPolygons(positions,triangles,all_triangles=True)
key=Vector((-.53,-.62,-.58)).normalized()
baked=[]
for i,(p,n) in enumerate(zip(positions,normals)):
    tangent=n.cross(Vector((0,1,0)) if abs(n.y)<.92 else Vector((1,0,0))).normalized(); bitangent=n.cross(tangent)
    origin=p+n*.12
    occ=0.
    for k in range(16):
        z=(k+.5)/16; r=math.sqrt(1-z*z); a=k*2.39996323
        ray=n*z+tangent*(r*math.cos(a))+bitangent*(r*math.sin(a))
        hit,_,_,dist=bvh.ray_cast(origin,ray,12.)
        if hit is not None: occ+=max(0.,1.-dist/12.)
    vis=0.
    for j in range(5):
        a=j*2.39996323; ray=(key+tangent*(.15*math.cos(a))+bitangent*(.15*math.sin(a))).normalized()
        hit,_,_,dist=bvh.ray_cast(origin,ray,40.)
        if hit is None:vis+=.2
    baked.append(vertices[i]+(round(255*(1-occ/16)),round(255*vis)))
vertices=baked
import base64,struct
vdata=base64.b64encode(b''.join(struct.pack('<hhhbbbBB',*v) for v in vertices)).decode();fdata=base64.b64encode(b''.join(struct.pack('<HHH',*t) for t in triangles)).decode()
def literal(data): return '\n'.join('    "'+data[i:i+100]+'"' for i in range(0,len(data),100))
header.write_text('#pragma once\n// Original Blender sculpture; regenerated by tools/sculpt_celestial_skull.py.\nnamespace crispy::skullmesh {\ninline constexpr int vertexCount='+str(len(vertices))+', faceCount='+str(len(triangles))+';\ninline constexpr const char* vertices =\n'+literal(vdata)+';\ninline constexpr const char* faces =\n'+literal(fdata)+';\n}\n')
print('SKULL MESH:',len(vertices),'vertices',len(triangles),'triangles',flush=True)
