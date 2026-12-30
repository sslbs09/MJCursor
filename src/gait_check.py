from audit import Replay
import numpy as np
p=Replay(stats=True)
for a in (0,1,2,3,4,5,6,13,23):
    for mode,speed,n in [(0,36,96),(5,36,96),(0,160,96),(5,160,96),(0,72,192),(6,140,96),(7,140,96),(1,465,96),(2,75,96),(3,0,192)]:
        frames=336 if mode==1 else 190
        raw=np.array([v for v,img in p.run(a,n,frames,mode,speed)])
        assert np.isfinite(raw).all()
        m=raw[54:]
        assert raw[:,9].max()==0,('edge',a,n,mode,speed,np.where(raw[:,9]>0)[0])
        if mode in (0,5):
            z=m[:,[14,20]]
            # Same ankle is planted at both ends of the interval. Exclude air
            # and contact changes. Coordinates are continuous before DPI rounding.
            planted=z<=z.min(axis=0)+.0002
            same=planted[:-1]&planted[1:]
            delta=np.diff(m[:,[12,18]]+m[:,4:5],axis=0)
            movement=abs(60*delta[same])
            assert len(movement)>25,(a,n,speed,len(movement))
            print('contact',a,mode,n,speed,len(movement),np.round(np.percentile(movement,[50,95,100]),2),flush=True)
            assert np.median(movement)<1.5 and np.percentile(movement,95)<3.1
        if mode in (6,7):
            assert np.ptp(m[:,14])>.01 and np.ptp(m[:,20])>.01 and abs(m[-1,5]-m[0,5])>200
        if mode==1:
            assert raw[72,8]>.85 and raw[146,8]<-.85 and raw[-1,7]<.02
        if mode==2:
            assert m[1,7]>.86 and m[-1,7]<.002
        if mode==3:
            assert np.count_nonzero(raw[:,10]==11)==135
            hands=raw[31:128,16]-raw[31:128,22]
            cross=np.count_nonzero(np.signbit(hands[:-1])!=np.signbit(hands[1:]))
            extent=np.ptp(hands)/n
            print('67',a,cross,'changes, amplitude',round(extent,3),flush=True)
            assert cross>=5 and extent>.18
p.close()
