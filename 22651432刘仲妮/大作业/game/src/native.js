// Local scene authoring API. Mesh IDs reference threepp buffers in the host.
// No WebGL context is created, including for maps, portraits and the camera.
window.addEventListener('error', e=>nativeError(e.message+' '+e.filename+':'+e.lineno+' '+(e.error?.stack||'')));
window.addEventListener('unhandledrejection',e=>nativeError(String(e.reason)));
document.addEventListener('click',event=>{
  const a=event.target.closest?.('a[download]');
  if(!a)return;
  event.preventDefault();
  nativeExport(a.download,a.getAttribute('href'));
},true);
const desktopStore={
  getItem(k){return nativeRead(k);},
  setItem(k,data){if(!nativeWrite(k,data))throw Error("无法保存");},
  get length(){return nativeKeys().length;},
  key(i){return nativeKeys()[i];}
};
const emptyFloats=new Float32Array(),emptyIndex=new Uint32Array();
const freeGeometry=new FinalizationRegistry(id=>nativeScene(2,id));
const freeTexture=new FinalizationRegistry(id=>nativeScene(4,id));
const freePaths=new FinalizationRegistry(id=>nativeFreeMap(id));
function trackShape(g){
  g._native=true;
  freeGeometry.register(g,g.id,g);
  return g;
}
function shape3D(kind,data=emptyFloats){
  const g=new THREE.BufferGeometry();
  nativeScene(0,g.id,kind,data instanceof Float32Array?data:new Float32Array(data));
  return trackShape(g);
}
function handle(g){
  if(g._native)return g.id;
  const a=g.attributes;
  nativeScene(1,g.id,a.position.array,a.color?.array||emptyFloats,a.uv?.array||emptyFloats,
              g.index?new Uint32Array(g.index.array):emptyIndex);
  trackShape(g);
  return g.id;
}
function nativeBounds(obj,view=null){
  const result=new THREE.Box3(), m=new THREE.Matrix4(), scratch=new Float32Array(6), v=new THREE.Vector3();
  obj.updateWorldMatrix(true,true);
  obj.traverse(o=>{
    if(!o.isMesh)return;
    if(view)m.multiplyMatrices(view,o.matrixWorld); else m.copy(o.matrixWorld);
    nativeScene(7,handle(o.geometry),new Float32Array(m.elements),scratch);
    result.expandByPoint(v.fromArray(scratch,0));result.expandByPoint(v.fromArray(scratch,3));
  });
  return result;
}
THREE.Mesh.prototype.raycast=function(query,hits){
  const q=new Float32Array(22);
  q.set(this.matrixWorld.elements);query.ray.origin.toArray(q,16);query.ray.direction.toArray(q,19);
  const distance=nativeScene(6,handle(this.geometry),q);
  if(Number.isFinite(distance) && distance>=query.near && distance<=query.far)
    hits.push({distance,object:this,point:query.ray.at(distance,new THREE.Vector3())});
};
function textureHandle(t){
  if(!t)return 0;
  const id=t.id+1;
  if(t._nativeVersion===t.version)return id;
  const img=t.image;
  if(!img || !img.width || !img.height)return 0;
  let canvas=img;
  if(!img.getContext){
    canvas=document.createElement('canvas');canvas.width=img.width;canvas.height=img.height;
    canvas.getContext('2d').drawImage(img,0,0);
  }
  const pixels=canvas.getContext('2d').getImageData(0,0,canvas.width,canvas.height);
  nativeScene(3,id,canvas.width,canvas.height,pixels.data,+(t.colorSpace===THREE.SRGBColorSpace));
  if(t._nativeVersion==null)freeTexture.register(t,id);
  t._nativeVersion=t.version;
  return id;
}
// The first 128 floats describe the camera, fog, lights and render target.
// Each visible object contributes 32 more: geometry ID, material flags, map,
// order, RGBA, time, culling, weather, padding, then a column-major 4x4 matrix.
// Stage::Impl::render uses the same offsets. Only the CPU image returns to the UI.
class DesktopStage {
  constructor(canvas){
    this.domElement=canvas;this.ctx=canvas.getContext('2d');
    this.packet=new Float32Array(128+32*2048);
    this.sprite=shape3D(7);this.ratio=1;
  }
  setPixelRatio(v){ this.ratio=nativeTest?1:Math.min(v,1.65); }
  setSize(w,h){
    const c=this.domElement, scale=Math.min(this.ratio,1920/w,1250/h);
    c.width=Math.max(1,Math.round(w*scale)); c.height=Math.max(1,Math.round(h*scale));
    this.buffer=this.ctx.createImageData(c.width,c.height);
  }
  render(stage,cam,target=null){
    const image=target||this.buffer;
    stage.updateMatrixWorld();
    if(!cam.parent)cam.updateMatrixWorld();
    let data=this.packet;
    data.fill(0,0,128);
    const tint=(at,c,level=1)=>{data[at]=c.r*level;data[at+1]=c.g*level;data[at+2]=c.b*level;};
    const lens=(i,c)=>data.set([c.left,c.right,c.top,c.bottom,c.near,c.far],i);
    lens(1,cam); data[7]=cam.zoom; data.set(cam.matrixWorld.elements,8);
    if(stage.background?.isColor){tint(24,stage.background);data[27]=1;}
    if(stage.fog){tint(28,stage.fog.color);data[31]=stage.fog.near;data[32]=stage.fog.far;}
    let count=0,spots=0,key=false;
    const submit=(o,g,m,world)=>{
      const i=128+32*count++;
      if(i+32>data.length){
        const larger=new Float32Array(data.length*2);
        larger.set(data); data=this.packet=larger;
      }
      data[i]=g;
      data[i+1]=(m.isMeshBasicMaterial||o.isSprite?1:0)|(o.castShadow?2:0)|(o.receiveShadow?4:0)
        |(m.transparent?8:0)|(m.depthWrite?0:16)|(m.blending===THREE.AdditiveBlending?32:0)
        |(m.isShaderMaterial?64:0)|(o.isSprite?128:0)|(m.isMeshPhongMaterial?256:0)
        |(m.vertexColors?512:0)|(m.side===THREE.DoubleSide?1024:0)|(m.fog===false?2048:0)|(m.depthTest?0:4096);
      data[i+2]=textureHandle(m.map);data[i+3]=o.renderOrder;
      tint(i+4,m.color||m.uniforms.tint.value);
      data[i+7]=m.opacity;data[i+8]=m.uniforms?.clock?.value||0;data[i+9]=+o.frustumCulled;
      if(o.air)data.set(o.air,i+10);
      data.set(world.elements,i+16);
    };
    stage.traverseVisible(o=>{
      if(o.isMesh||o.isSprite){
        if(!o.material.visible || o.material.opacity<=0)return;
        const g=o.isSprite?this.sprite.id:handle(o.geometry);
        submit(o,g,o.material,o.matrixWorld);
      }else if(o.isHemisphereLight){
        tint(33,o.color,o.intensity);tint(36,o.groundColor,o.intensity);
      }else if(o.isDirectionalLight){
        const pos=new THREE.Vector3().setFromMatrixPosition(o.matrixWorld);
        if(!key){
          tint(39,o.color,o.intensity);
          pos.toArray(data,42);o.target.position.toArray(data,45);
          lens(48,o.shadow.camera);data[54]=o.shadow.bias;data[55]=o.shadow.normalBias;
          data[63]=+o.castShadow;key=true;
        }else{
          tint(56,o.color,o.intensity);pos.sub(o.target.position).normalize().toArray(data,59);
        }
      }else if(o.isPointLight && o.intensity>0 && spots<8){
        const off=spots++*4;
        new THREE.Vector3().setFromMatrixPosition(o.matrixWorld).toArray(data,64+off);
        data[67+off]=o.distance;tint(96+off,o.color,o.intensity);data[99+off]=o.decay;
      }
    });
    data[0]=count;data[62]=spots;if(target)data[63]+=2;
    nativeScene(5,image.width,image.height,data,image.data);
    if(!target)this.ctx.putImageData(image,0,0);
  }
}

if(nativeTest){
  // A detached view has no display clock for CSS transitions.
  const style=document.createElement('style');
  style.textContent='*,*::before,*::after{animation:none!important;transition:none!important}';
  document.head.appendChild(style);
}
