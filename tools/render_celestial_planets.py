"""Render original Crispy planet sprites using Blender 4.5+ (headless CPU Cycles).
Run: blender -b -t 4 -P tools/render_celestial_planets.py -- <output dir>
All color maps and geometry are procedural, no external assets or plugins.
The native editor embeds the resulting RGBA textures; Blender is authoring-only.
"""
import bpy, math, sys
from mathutils import Vector
from pathlib import Path
out=Path(sys.argv[sys.argv.index('--')+1]);out.mkdir(parents=True,exist_ok=True)
# sRGB values explicitly converted to linear material values.
def color(hexcode):
    values=[int(hexcode[i:i+2],16)/255 for i in (0,2,4)]
    return tuple(v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in values)+(1,)
def node(nodes,kind,name,x,y):
    n=nodes.new(kind);n.label=name;n.location=(x,y);return n
def ramp(nodes,stops,x,y):
    n=node(nodes,'ShaderNodeValToRGB','Spectral mineral layers',x,y)
    el=n.color_ramp.elements
    el[0].position,el[0].color=stops[0][0],color(stops[0][1]);el[1].position,el[1].color=stops[-1][0],color(stops[-1][1]);
    for pos,c in stops[1:-1]:el.new(pos).color=color(c)
    n.color_ramp.interpolation='EASE';return n
# Each world has a distinct material and shared light direction.
palettes=[['143b26','3b6846','82a26a','cad9ab','f7efd6'],['152f35','315b5a','759c96','d0dfd5','f7eee1'],['463627','78603f','bc975f','e1c9a0','f3e3c1'],['123b42','276571','66a7ae','a0d6d3','dcece3'],['293b2a','546647','8c9a65','c4d0a2','e0e9ce']]
for typ,palette in enumerate(palettes):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=80 if typ in (1,2) else 64;scene.cycles.use_denoising=True
    scene.render.resolution_x=512;scene.render.resolution_y=512;scene.render.resolution_percentage=100;scene.render.film_transparent=True
    scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA';scene.render.image_settings.color_depth='8'
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast';scene.view_settings.exposure=.02
    scene.world=bpy.data.worlds.new('Deep jade starlight');scene.world.use_nodes=True;bg=scene.world.node_tree.nodes.get('Background');bg.inputs[0].default_value=(.025,.037,.031,1);bg.inputs[1].default_value=.16
    def area(name,pos,energy,rgb,size):
        d=bpy.data.lights.new(name,'AREA');d.energy=energy;d.color=rgb;d.shape='DISK';d.size=size
        o=bpy.data.objects.new(name,d);scene.collection.objects.link(o);o.location=pos;o.rotation_euler=(-o.location).to_track_quat('-Z','Y').to_euler()
    area('Key • warm starlight',(-3.8,4.5,4.0),825,(1,.95,.85),1.9)
    area('Rim • jade nebula',(2.2,1.4,-3.5),610,(.58,.94,.82),2.1)
    area('Bounce • dark jade',(3.3,-3.1,3.5),29,(.66,.92,.83),4.0)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=96,ring_count=64,radius=1)
    obj=bpy.context.object;obj.name='Planet';bpy.ops.object.shade_smooth()
    mat=bpy.data.materials.new('Procedural celestial surface');mat.use_nodes=True;obj.data.materials.append(mat);nodes=mat.node_tree.nodes;links=mat.node_tree.links;nodes.clear()
    tex=node(nodes,'ShaderNodeTexCoord','Spherical 3D coordinates',-950,100)
    noise=node(nodes,'ShaderNodeTexNoise','Large-scale storms',-730,150);noise.inputs['Scale'].default_value=5.6+typ*.47;noise.inputs['Detail'].default_value=5.2;noise.inputs['Roughness'].default_value=.60;noise.inputs['Distortion'].default_value=1.28
    # Local differential rotation creates distinct cyclonic eyes and curved
    # cloud streams, with Gaussian falloff into surrounding atmosphere.
    current=tex.outputs['Generated']
    storms=[((.30,.62,.86),3.35,46.0),((.66,.36,.84),-2.75,74.0),((.75,.69,.78),2.2,114.0),((.48,.48,.97),-1.9,160.0)]
    if typ not in (0,2):storms=[((.34,.59,.87),3.0,40.),((.65,.34,.86),-2.8,68.),((.68,.70,.80),2.1,112.),((.49,.47,.97),-2.4,175.)]
    for j,(center,rotation,falloff) in enumerate(storms):
        dist=node(nodes,'ShaderNodeVectorMath',f'Cyclone {j}: radial distance',-1500,400-j*180);dist.operation='DISTANCE';dist.inputs[1].default_value=center;links.new(current,dist.inputs[0])
        sq=node(nodes,'ShaderNodeMath','Distance squared',-1320,400-j*180);sq.operation='MULTIPLY';links.new(dist.outputs['Value'],sq.inputs[0]);links.new(dist.outputs['Value'],sq.inputs[1])
        mul=node(nodes,'ShaderNodeMath','Gaussian circulation falloff',-1150,400-j*180);mul.operation='MULTIPLY';mul.inputs[1].default_value=-falloff;links.new(sq.outputs[0],mul.inputs[0]);exp=node(nodes,'ShaderNodeMath','Local circulation',-1000,400-j*180);exp.operation='EXPONENT';links.new(mul.outputs[0],exp.inputs[0]);angle=node(nodes,'ShaderNodeMath','Differential rotation',-850,400-j*180);angle.operation='MULTIPLY';angle.inputs[1].default_value=rotation;links.new(exp.outputs[0],angle.inputs[0])
        twist=node(nodes,'ShaderNodeVectorRotate',f'Storm {j}: advected clouds',-670,400-j*180);twist.rotation_type='AXIS_ANGLE';twist.inputs['Axis'].default_value=(0,0,1);twist.inputs['Center'].default_value=center;links.new(current,twist.inputs['Vector']);links.new(angle.outputs[0],twist.inputs['Angle']);current=twist.outputs['Vector']
    links.new(current,noise.inputs['Vector'])
    wave=node(nodes,'ShaderNodeTexWave','Curved atmospheric bands',-710,-130);wave.wave_type='BANDS';wave.bands_direction='Y';wave.inputs['Scale'].default_value=2.25 if typ in (0,2) else 1.40;wave.inputs['Distortion'].default_value=8.1 if typ in (0,2) else 9.1;wave.inputs['Detail'].default_value=5;wave.inputs['Detail Scale'].default_value=1.05;wave.inputs['Detail Roughness'].default_value=.63;mapping=node(nodes,'ShaderNodeVectorRotate','Tilted planetary axis',-930,-160);mapping.rotation_type='AXIS_ANGLE';mapping.inputs['Axis'].default_value=(0,0,1);mapping.inputs['Angle'].default_value=.24;mapping.inputs['Center'].default_value=(.5,.5,.5);links.new(current,mapping.inputs['Vector']);links.new(mapping.outputs['Vector'],wave.inputs['Vector'])
    mix=node(nodes,'ShaderNodeMixRGB','Turbulent cloud / band blend',-440,80);mix.blend_type='MIX';mix.inputs[0].default_value=.47 if typ in (0,2) else .25;links.new(noise.outputs['Fac'],mix.inputs[1]);links.new(wave.outputs['Fac'],mix.inputs[2])
    # Fine turbulent filament structure, distinct from broad atmospheric bands.
    fine=node(nodes,'ShaderNodeTexNoise','Cloud filaments',-750,410);fine.inputs['Scale'].default_value=24;fine.inputs['Detail'].default_value=5.0;fine.inputs['Roughness'].default_value=.66;fine.inputs['Distortion'].default_value=3.1;links.new(current,fine.inputs['Vector'])
    layers=node(nodes,'ShaderNodeMixRGB','Filament and storm blend',-420,350);layers.blend_type='MIX';layers.inputs[0].default_value=.31;links.new(mix.outputs[0],layers.inputs[1]);links.new(fine.outputs['Fac'],layers.inputs[2]);
    # Thin cloud fronts at a second spatial scale, distinct from the giant storm fields.
    filaments=node(nodes,'ShaderNodeTexNoise','Fine sheared cloud fronts',-690,630);filaments.inputs['Scale'].default_value=43;filaments.inputs['Detail'].default_value=3.2;filaments.inputs['Roughness'].default_value=.62;filaments.inputs['Distortion'].default_value=1.4;links.new(current,filaments.inputs['Vector'])
    fronts=node(nodes,'ShaderNodeMixRGB','Multiscale atmospheric detail',-420,580);fronts.blend_type='MIX';fronts.inputs[0].default_value=.17;links.new(layers.outputs[0],fronts.inputs[1]);links.new(filaments.outputs['Fac'],fronts.inputs[2]);
    cr=ramp(nodes,list(zip([.17,.34,.49,.65,.84],palette)),-210,140);links.new(fronts.outputs[0],cr.inputs[0])
    micro=node(nodes,'ShaderNodeTexNoise','Fine atmospheric filaments',-470,-270);micro.inputs['Scale'].default_value=28 if typ!=4 else 41;micro.inputs['Detail'].default_value=2;micro.inputs['Roughness'].default_value=.62;links.new(tex.outputs['Generated'],micro.inputs['Vector'])
    bump=node(nodes,'ShaderNodeBump','Micro relief',-190,-220);bump.inputs['Strength'].default_value=.08 if typ!=4 else .19;bump.inputs['Distance'].default_value=.024;links.new(micro.outputs['Fac'],bump.inputs['Height'])
    bs=node(nodes,'ShaderNodeBsdfPrincipled','Layered matte atmosphere',110,110);bs.inputs['Roughness'].default_value=.78 if typ in (0,2) else .62;bs.inputs['Specular IOR Level'].default_value=.28;links.new(cr.outputs['Color'],bs.inputs['Base Color']);links.new(bump.outputs['Normal'],bs.inputs['Normal']);o=node(nodes,'ShaderNodeOutputMaterial','Output',410,110);links.new(bs.outputs[0],o.inputs[0])
    # Thin physically layered ice bands with empty divisions. Solid geometry
    # provides true near/far occlusion and casts real shadows on the sphere.
    ringed=typ in (1,2);extent=1.37 if ringed else 1.08
    if ringed:
        normal=Vector((.19,-.78,.60)).normalized();rotation=Vector((0,0,1)).rotation_difference(normal)
        rings=[(1.035,1.063,.26),(1.071,1.110,.68),(1.115,1.169,.91),(1.177,1.193,.43),(1.218,1.245,.99),(1.251,1.289,.85),(1.295,1.321,.58),(1.329,1.347,.35)]
        for k,(r0,r1,strength) in enumerate(rings):
            vertices=[];faces=[];steps=256
            for j in range(steps):
                a=j*math.tau/steps
                for r in (r0,r1): vertices.append(rotation@Vector((r*math.cos(a),r*math.sin(a),0)))
            for j in range(steps):a=2*j;b=2*((j+1)%steps);faces.append((a,b,b+1,a+1))
            mesh=bpy.data.meshes.new(f'Ring {k}');mesh.from_pydata(vertices,[],faces);mesh.update();ob=bpy.data.objects.new(f'Ice division {k}',mesh);scene.collection.objects.link(ob)
            rm=bpy.data.materials.new(f'Ice ring {k}');rm.use_nodes=True;ob.data.materials.append(rm);rn=rm.node_tree.nodes;rl=rm.node_tree.links;rn.clear()
            shader=rn.new('ShaderNodeBsdfPrincipled');shader.inputs['Base Color'].default_value=color((['c3cfc5','cfdcc8','e4ecda','8d9f98','eaf2df','c9d5c7','a8bcad','788d81'] if typ==1 else ['a89776','d6bd94','f2dbac','a48a63','f5e2bb','dfcba4','bdab8b','8b785c'])[k]);shader.inputs['Roughness'].default_value=.88
            shader.inputs['Emission Color'].default_value=color('bdcfbf' if typ==1 else 'cdb890');shader.inputs['Emission Strength'].default_value=.29+.27*strength
            # True annular optical-density microstructure (object-space radial distance).
            coord=rn.new('ShaderNodeTexCoord');length=rn.new('ShaderNodeVectorMath');length.operation='LENGTH';rl.new(coord.outputs['Object'],length.inputs[0]);
            bands=rn.new('ShaderNodeMath');bands.operation='MULTIPLY';bands.inputs[1].default_value=178;rl.new(length.outputs['Value'],bands.inputs[0]);wave2=rn.new('ShaderNodeMath');wave2.operation='SINE';rl.new(bands.outputs[0],wave2.inputs[0]);
            density=rn.new('ShaderNodeMapRange');density.inputs['From Min'].default_value=-1;density.inputs['From Max'].default_value=1;density.inputs['To Min'].default_value=strength*.40;density.inputs['To Max'].default_value=strength;rl.new(wave2.outputs[0],density.inputs['Value']);
            tr=rn.new('ShaderNodeBsdfTransparent');mx=rn.new('ShaderNodeMixShader');rl.new(density.outputs[0],mx.inputs[0]);rl.new(tr.outputs[0],mx.inputs[1]);rl.new(shader.outputs[0],mx.inputs[2]);o=rn.new('ShaderNodeOutputMaterial');rl.new(mx.outputs[0],o.inputs[0])
    cam=bpy.data.cameras.new('Orthographic control camera');cam.type='ORTHO';cam.ortho_scale=2*extent;c=bpy.data.objects.new('Camera',cam);scene.collection.objects.link(c);c.location=(0,0,8);c.rotation_euler=(0,0,0);scene.camera=c
    scene.render.filepath=str(out/f'planet-{typ}.png');bpy.ops.render.render(write_still=True)
    print(f'CRISPY_PLANET_DONE {typ}',flush=True)
