"""Run with Blender in background mode. This is also a local exporter compatibility test."""
import bpy,math,sys
from pathlib import Path
out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
bpy.ops.wm.read_factory_settings(use_empty=True)
def material(name,c):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*c,1);m.use_nodes=True
    m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(*c,1)
    return m
mint=material('Mint',(.125,.759,.636))
shell=material('Porcelain',(.894,.949,.978))
ink=material('Screen',(.008,.024,.043))
dark=material('Rubber',(.036,.073,.106))
gold=material('Brass',(1,.444,.062))
light=material('Signal',(.61,1,.2))
# Small embedded PNG on the chest disc to exercise TEXCOORD_0 and baseColorTexture.
badge=material('Badge',(1,1,1))
im=bpy.data.images.new('stripe',64,64)
im.pixels=[v for i in range(4096) for v in ((1,.60,.04,1) if (i//64)//12%2 else (1,.30,.03,1))]
im.file_format='PNG';im.pack()
node=badge.node_tree.nodes.new('ShaderNodeTexImage');node.image=im
badge.node_tree.links.new(node.outputs[0],badge.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
def orb(name,o,scale,col):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=18,location=o)
    obj=bpy.context.object;obj.scale=scale;obj.name=name;obj.data.materials.append(col)
    for p in obj.data.polygons:p.use_smooth=True
    return obj
def part(name,o,size,radius,col):
    bpy.ops.mesh.primitive_cube_add(size=1,location=o)
    obj=bpy.context.object;obj.name=name;obj.scale=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    bevel=obj.modifiers.new('Round','BEVEL');bevel.segments=6;bevel.width=radius;bevel.harden_normals=True
    obj.data.materials.append(col)
    return obj
part('Backpack',(0,.26,.84),(.89,.53,.86),.17,gold)
part('Jacket',(0,0,.79),(.91,.68,.88),.265,mint)
part('Vest',(0,-.263,.76),(.68,.252,.57),.122,shell)
part('Collar',(0,0,1.19),(.78,.71,.20),.086,dark)
part('Radio',(0,0,1.78),(1.65,1.03,1.18),.399,shell)
part('Rim',(0,-.321,1.76),(1.53,.519,.98),.245,mint)
part('Visor',(0,-.422,1.761),(1.382,.45,.831),.224,ink)
for s in (-1,1):
    part('Boot',(s*.284,-.054,.201),(.466,.649,.393),.177,dark)
    part('Sole',(s*.284,-.074,.08),(.474,.617,.156),.075,mint)
    part('Arm',(s*.575,0,.874),(.265,.481,.445),.121,shell).rotation_euler[1]=-s*.344
    orb('Paw',(s*.666,-.162,.631),(.187,.219,.206),dark)
    orb('Ear',(s*.82,0,1.789),(.164,.291,.344),gold)
    orb('Eye',(s*.257,-.654,1.809),(.072,.028,.145),light)
    orb('Cheek',(s*.457,-.633,1.652),(.077,.021,.037),gold)
    orb('Collar screw',(s*.246,-.387,.776),(.042,.025,.042),dark)
for j in range(11):
    x=(j-5)*.019
    orb('Smile',(x,-.65,1.641+x*x*4),(.021,.015,.021),light)
orb('Brooch',(0,-.392,.77),(.167,.045,.167),badge)
part('Antenna',(.37,0,2.43),(.066,.066,.364),.026,dark).rotation_euler[1]=.245
orb('Beacon',(.419,0,2.618),(.124,.124,.124),gold)
bpy.ops.export_scene.gltf(filepath=str(out),export_format='GLB',export_apply=True,export_animations=False,export_draco_mesh_compression_enable=False)
