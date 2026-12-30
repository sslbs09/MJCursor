from click_preview import *
p=Replay(stats=True)
bad=[]
count=0
for a in roles:
 for mode,n in [(11,64),(11,96),(11,320),(12,96),(13,96),(14,64),(14,96),(14,320)]:
  for sign in (1,-1):
   m=np.array([v for v,_ in p.run(a,n,166 if mode==12 else 92,mode,sign)])
   count+=len(m)
   assert np.isfinite(m).all()
   act=11 if a==4 else 2 if a%10==3 else 13
   assert m[12,10]==act and m[20,10]==act,(a,mode,n,m[12,10])
   if mode==12:assert m[55,10]==11 and m[-1,10]==0
   if mode==13:assert m[36,10]==act and m[42,10]==0
   if mode==11 and a!=4:assert m[-1,10]==0
   if m[:,9].max()>0:bad.append((a,mode,n,sign,np.nonzero(m[:,9])[0].tolist()))
p.close()
print(count,'responses frames. Cropping:',bad)
assert not bad
