"""Generate a local, original T-pose pilot and matching weight-painted GLB for the importer test."""
from pathlib import Path
import sys,math,bpy
from mathutils import Vector
out=Path(sys.argv[sys.argv.index('--')+1]).resolve()
bpy.ops.wm.read_factory_settings(use_empty=True)
def material(name,c):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*c,1);m.use_nodes=True
    m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(*c,1)
    return m
cream=material('Porcelain',(.966,.911,.798))
teal=material('Sea',(.021,.489,.457))
ink=material('Midnight',(.015,.032,.062))
gray=material('Slate',(.084,.125,.184))
ochre=material('Apricot',(1,.34,.038))
ice=material('Mint',(.29,1,.845))
shine=material('Spark',(1,.849,.247))
bones={'Hips':((0,0,2.21),(0,0,2.62),None),'Spine':((0,0,2.62),(0,0,3.72),'Hips'),'Head':((0,0,3.82),(0,0,4.74),'Spine')}
parts=[]
def part(bone,mat,pos,dims,bevel=None,roll=0):
    if bevel is None:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=14,location=pos)
        obj=bpy.context.object;obj.scale=[v*.5 for v in dims]
        for face in obj.data.polygons:face.use_smooth=True
    else:
        bpy.ops.mesh.primitive_cube_add(size=1,location=pos)
        obj=bpy.context.object;obj.scale=dims
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        mod=obj.modifiers.new('Soft','BEVEL');mod.segments=5;mod.width=bevel;mod.harden_normals=True
        bpy.ops.object.modifier_apply(modifier=mod.name)
    obj.name=bone+' '+mat.name;obj.rotation_euler[1]=roll
    obj.data.materials.append(mat);parts.append((obj,bone))
def box(bone,col,x,y,z,w,d,h,b=.06,r=0):part(bone,col,(x,y,z),(w,d,h),b,r)
def oval(bone,col,x,y,z,w,d,h):part(bone,col,(x,y,z),(w,d,h))
box('Hips',gray,0,.02,2.225,.877,.656,.55,.213)
box('Hips',ink,0,0,2.43,.916,.7,.217,.081)
box('Hips',shine,0,-.355,2.436,.237,.057,.152,.026)
box('Spine',gray,0,.319,3.097,.852,.402,1.024,.132)
box('Spine',ochre,0,.025,3.065,.957,.765,1.204,.225)
box('Spine',cream,0,-.233,3.191,.856,.376,.76,.141)
box('Spine',ink,0,-.424,3.195,.498,.059,.283,.044)
box('Spine',teal,0,-.455,3.209,.332,.026,.109,.011)
for i in range(3):box('Spine',shine if i==0 else ice,-.094+.094*i,-.472,3.209,.042,.015,.058,.005)
box('Spine',ink,0,0,3.703,.708,.697,.308,.12)
box('Spine',teal,0,-.01,3.787,.84,.755,.158,.072)
box('Head',cream,0,0,4.38,1.201,1.034,1.211,.44)
box('Head',teal,0,-.239,4.389,1.178,.704,.863,.341)
box('Head',ink,0,-.343,4.385,1.087,.61,.726,.29)
box('Head',ochre,0,-.132,4.955,.15,.453,.083,.04)
for i in range(-4,5):
    oval('Head',ice,.026*i,-.648,4.284+.003*i*i,.043,.016,.032)
for sign in (-1,1):
    s=sign
    side='Left' if s>0 else 'Right'
    arm=side+'Arm';fore=side+'ForeArm';hand=side+'Hand'
    thigh=side+'UpLeg';calf=side+'Leg';boot=side+'Foot'
    bones.update({arm:((s*.508,0,3.544),(s*1.206,0,3.544),'Spine'),
                  fore:((s*1.206,0,3.544),(s*1.884,0,3.544),arm),
                  hand:((s*1.884,0,3.544),(s*2.242,0,3.544),fore),
                  thigh:((s*.261,0,2.218),(s*.272,-.042,1.214),'Hips'),
                  calf:((s*.272,-.042,1.214),(s*.278,.04,.278),thigh),
                  boot:((s*.278,.04,.278),(s*.278,-.408,.165),calf)})
    oval('Head',ochre,s*.602,0,4.38,.207,.515,.56)
    oval('Head',ink,s*.693,0,4.38,.047,.32,.324)
    oval('Head',ice,s*.714,0,4.38,.028,.153,.157)
    oval('Head',ice,s*.211,-.648,4.443,.108,.032,.184)
    oval('Head',shine,s*.33,-.624,4.303,.108,.033,.046)
    box('Hips',teal,s*.377,-.271,2.351,.165,.244,.232,.049)
    oval(arm,gray,s*.516,0,3.543,.417,.426,.411)
    box(arm,cream,s*.661,0,3.545,.359,.534,.513,.161)
    box(arm,ochre,s*.969,0,3.544,.411,.354,.346,.128)
    box(arm,teal,s*.884,0,3.544,.095,.383,.388,.046)
    oval(fore,ink,s*1.206,0,3.544,.329,.344,.336)
    box(fore,cream,s*1.532,0,3.544,.536,.422,.42,.132)
    box(fore,teal,s*1.734,0,3.544,.122,.451,.451,.053)
    box(fore,ink,s*1.844,0,3.544,.135,.322,.324,.052)
    oval(hand,gray,s*2.047,-.011,3.544,.451,.31,.348)
    oval(hand,gray,s*2.003,-.132,3.46,.197,.156,.174)
    box(hand,ochre,s*2.053,.125,3.544,.17,.063,.207,.031)
    box(thigh,gray,s*.262,0,1.756,.41,.49,.963,.188)
    box(thigh,cream,s*.266,-.081,1.752,.385,.444,.613,.136)
    oval(calf,ink,s*.272,-.041,1.219,.441,.496,.453)
    box(calf,ochre,s*.272,-.241,1.215,.328,.148,.307,.068)
    box(calf,cream,s*.28,.02,.788,.398,.485,.775,.151)
    box(calf,teal,s*.28,.016,.65,.419,.51,.15,.056)
    box(boot,gray,s*.282,-.09,.294,.466,.825,.5,.167)
    box(boot,ink,s*.282,-.103,.089,.474,.841,.175,.071)
    box(boot,ochre,s*.282,-.392,.204,.428,.239,.237,.102)
def export(name):
    bpy.ops.export_scene.gltf(filepath=str(out/name),export_format='GLB',export_animations=False,export_draco_mesh_compression_enable=False)
export('星航员.glb')
for obj,key in parts:
    if key.endswith(('Arm','Hand')):
        s=1 if key.startswith('Left') else -1
        from mathutils import Matrix
        p=Vector((.508*s,0,3.544))
        obj.matrix_world=Matrix.Translation(p)@Matrix.Rotation(.72*s,4,'Y')@Matrix.Translation(-p)@obj.matrix_world
export('pose-a.glb')
for obj,key in parts:
    if key.endswith(('Arm','Hand')):
        s=1 if key.startswith('Left') else -1
        p=Vector((.508*s,0,3.544))
        obj.matrix_world=Matrix.Translation(p)@Matrix.Rotation(-.72*s,4,'Y')@Matrix.Translation(-p)@obj.matrix_world
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
for obj,key in parts:obj.vertex_groups.new(name=key).add(list(range(len(obj.data.vertices))),1,'REPLACE')
bpy.context.view_layer.objects.active=parts[0][0];bpy.ops.object.join()
mesh=bpy.context.object
arm=bpy.data.armatures.new('Skeleton');rig=bpy.data.objects.new('Rig',arm)
bpy.context.collection.objects.link(rig);bpy.context.view_layer.objects.active=rig
bpy.ops.object.mode_set(mode='EDIT')
for n,(head,tail,parent) in bones.items():
    item=arm.edit_bones.new(n);item.head=head;item.tail=tail
    if parent:item.parent=arm.edit_bones[parent]
bpy.ops.object.mode_set(mode='OBJECT')
mesh.parent=rig;mesh.modifiers.new('Rig','ARMATURE').object=rig
export('星航员-已绑骨.glb')
