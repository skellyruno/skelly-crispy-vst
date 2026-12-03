#!/usr/bin/env python3
"""Offline 3D stable-fluid bake: velocity and density advection, spectral
pressure projection, buoyancy and driven vortices with absorbing boundaries.
Overlap-looped density frames are ray-integrated by the actual plugin editor.
"""
import json
from pathlib import Path
import numpy as np
from scipy.ndimage import map_coordinates, minimum_filter, maximum_filter
from PIL import Image
NX, NY, NZ, N = 56, 80, 44, 24
spacing=np.array([164/(NX-1),228/(NY-1),136/(NZ-1)])
z,y,x=np.meshgrid(np.linspace(-68,68,NZ),np.linspace(-112,116,NY),np.linspace(-82,82,NX),indexing='ij')
x,y,z=[a.astype(np.float32) for a in (x,y,z)]
zz,yy,xx=np.indices(x.shape,dtype=np.float32)
kz,ky,kx=np.meshgrid(2*np.pi*np.fft.fftfreq(NZ,d=spacing[2]),2*np.pi*np.fft.fftfreq(NY,d=spacing[1]),2*np.pi*np.fft.fftfreq(NX,d=spacing[0]),indexing='ij')
k2=kx*kx+ky*ky+kz*kz;k2[0,0,0]=1
mask=np.ones(x.shape,bool);mask[NZ//2,:,:]=False;mask[:,NY//2,:]=False;mask[:,:,NX//2]=False
ks=[kx,ky,kz]
def project(v):
    f=np.fft.fftn(v,axes=(1,2,3));f*=mask
    div=sum(f[i]*ks[i] for i in range(3));before=float(np.sqrt(np.mean(np.abs(div)**2)))
    f-=np.stack([k*div/k2 for k in ks]);after=float(np.sqrt(np.mean(np.abs(sum(f[i]*ks[i] for i in range(3)))**2)))
    return np.fft.ifftn(f,axes=(1,2,3)).real.astype(np.float32),before,after
edge=np.clip((1-np.maximum.reduce([abs(x)/82,abs(y-2)/114,abs(z)/68]))*5,0,1).astype(np.float32)
def force(t):
    c=.034*y+1.2*np.sin(t); cx=11*np.sin(c);cz=8*np.cos(c)
    swirl=np.exp(-(((x-cx)/48)**2+((z-cz)/43)**2))
    return np.stack([-(z-cz)*.29*swirl+3.2*np.sin(y*.076+z*.062+t),-10*swirl+3.6*np.cos(x*.09+z*.053-t),(x-cx)*.29*swirl+3.5*np.sin(x*.079-y*.048+t*1.2)]).astype(np.float32)
def emit(t):
    c=.049*y+t;cx=8*np.sin(y*.036);cz=6*np.sin(y*.051)
    rx=25+10*np.exp(-((y+32)/42)**2);rz=21+7*np.exp(-((y+25)/45)**2)
    u=(x-cx)/rx;w=(z-cz)/rz;theta=np.arctan2(w,u)
    r=np.sqrt(u*u+w*w);fold=.84+.13*np.sin(3*theta+c)+.09*np.sin(5*theta-c*1.6)
    sheet=np.exp(-((r-fold)/.058)**2)*(.18+.82*np.maximum(0,np.cos(theta-c))**3)*( .62+.38*np.sin(2.7*theta+y*.095-t)**2)
    line=13*np.sin(.042*y+t)+12*np.sin(.071*y-t*.7)
    tail=np.exp(-((x-line)/4.6)**2-((z-17*np.cos(.05*y+t))/4.6)**2)*np.exp(-((y-53)/50)**2)
    crown=np.exp(-((np.sqrt(((x+4)/25)**2+((z-2)/24)**2)-.93)/.12)**2-((y+80)/20)**2)
    return ((sheet*np.exp(-((y+6)/89)**4)*.84+tail*.61+crown*.47)*edge).astype(np.float32)
v=np.zeros((3,*x.shape),np.float32);d=np.zeros_like(x);frames=[];stats=[];dt=.24
for i in range(168):
    t=i*.057;coords=np.stack([zz-dt*v[2]/spacing[2],yy-dt*v[1]/spacing[1],xx-dt*v[0]/spacing[0]])
    adv=np.stack([map_coordinates(a,coords,order=1,mode='constant',cval=0,prefilter=False) for a in v])
    adv=adv*.89+force(t)*.11;adv[1]-=dt*2.1*d
    v,b,a=project(adv*edge[None]);stats.append([b,a])
    coords=np.stack([zz-dt*v[2]/spacing[2],yy-dt*v[1]/spacing[1],xx-dt*v[0]/spacing[0]])
    # MacCormack density transport: reverse the advection to recover lost
    # fine filaments, clamp to local source extrema to avoid overshoots.
    advected=map_coordinates(d,coords,order=1,mode='constant',cval=0,prefilter=False)
    reverse=np.stack([zz+dt*v[2]/spacing[2],yy+dt*v[1]/spacing[1],xx+dt*v[0]/spacing[0]])
    reconstructed=map_coordinates(advected,reverse,order=1,mode='constant',cval=0,prefilter=False)
    corrected=advected+.5*(d-reconstructed)
    lo=map_coordinates(minimum_filter(d,size=3),coords,order=1,mode='constant',cval=0,prefilter=False)
    hi=map_coordinates(maximum_filter(d,size=3),coords,order=1,mode='constant',cval=0,prefilter=False)
    d=(np.clip(corrected,lo,hi)*.954+emit(t)*dt*.31)*edge
    d=np.clip(d,0,2)
    if i>=72 and i%2==0:frames.append(d.copy())
frames=np.array(frames);assert len(frames)==48
out=[]
for i in range(N):
    t=i/(N-1);a=t*t*(3-2*t);out.append(frames[i+N]*(1-a)+frames[i]*a)
out=np.array(out);scale=max(.001,float(np.percentile(out,99.8)))
encoded=(np.sqrt(np.clip(out/scale,0,1))*255+.5).astype(np.uint8)
# Atlas rows: one y plane per row, depth slices horizontally.
atlas=encoded.transpose(0,2,1,3).reshape(N*NY,NZ*NX)
root=Path(__file__).resolve().parent.parent
Image.fromarray(atlas).save(root/'Assets/Spirit/flow.png',optimize=True)
report={'grid':[NX,NY,NZ],'frames':N,'steps':168,'dt':dt,'pressure_relative_divergence':max(a/max(b,1e-9) for b,a in stats),'density_scale':scale,'mean_frame_difference':float(np.mean(abs(out[0]-out[N//2]))),'edge_peak':float(out[:,:,:,0].max()),'loop':'density overlap blend + cyclic frame interpolation','method':'semi-Lagrangian velocity and limited MacCormack density advection, spectral pressure projection, buoyancy and driven vortices; offline bake'}
(root/'Assets/Spirit/flow.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
