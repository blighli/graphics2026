// 造型工具。Y 轴朝上，角色面向局部 +Z，长度单位为米。
const T = THREE,
  TAU = Math.PI * 2,
  PI = Math.PI;
const clamp = (v, min, max) => Math.max(min, Math.min(v, max));
const materials = new Map(),
  shapes = new Map();
function group(parent, x = 0, y = 0, z = 0) {
  const o = new T.Group();
  o.position.set(x, y, z);
  if (parent) parent.add(o);
  return o;
}
function paint(color) {
  if (color?.isMaterial) return color;
  if (!materials.has(color))
    materials.set(color, new T.MeshLambertMaterial({ color, side: T.DoubleSide, flatShading: true }));
  return materials.get(color);
}
function geom(key, fn) {
  if (!shapes.has(key)) shapes.set(key, fn());
  return shapes.get(key);
}
function solid(g, geometry, c, x, y, z, w = 1, h = 1, d = 1) {
  const o = new T.Mesh(geometry, paint(c));
  o.position.set(x, y, z);
  o.scale.set(w, h, d);
  o.castShadow = o.receiveShadow = true;
  g.add(o);
  return o;
}
function box(g, c, x, y, z, w, h, d, rz = 0) {
  const o = solid(
    g,
    geom('b', () => shape3D(1)),
    c,
    x,
    y,
    z,
    w,
    h,
    d
  );
  o.rotation.z = rz;
  return o;
}
function ball(g, c, x, y, z, rx, ry = rx, rz = rx, detail = 0, angle = 0) {
  const o = solid(
    g,
    geom('i' + detail, () => shape3D(2,[detail])),
    c,
    x,
    y,
    z,
    rx,
    ry,
    rz
  );
  o.rotation.z = angle;
  return o;
}
function tube(g, c, x, y, z, rt, rb, h, n = 10) {
  const s = Math.max(rt, rb),
    ratio = (rt / s).toFixed(3) + ',' + (rb / s).toFixed(3);
  return solid(
    g,
    geom('c' + n + ':' + ratio, () => shape3D(3,[rt/s,rb/s,n])),
    c,
    x,
    y,
    z,
    s,
    h,
    s
  );
}
function disc(g, c, x, y, z, r, d, n = 16) {
  const o = tube(g, c, x, y, z, r, r, d, n);
  o.rotation.x = PI / 2;
  return o;
}
function ring(g, c, x, y, z, r, d, n = 20) {
  return solid(
    g,
    geom('r' + n + ':' + (d / r).toFixed(3), () => shape3D(4,[d/r,n])),
    c,
    x,
    y,
    z,
    r,
    r,
    r
  );
}
const UP = new T.Vector3(0, 1, 0);
function rod(g, c, a, b, r, r2 = r, n = 6, square = false) {
  const from = new T.Vector3(...a),
    to = new T.Vector3(...b),
    dir = to.clone().sub(from),
    mid = from.lerp(to, 0.5);
  const o = square
    ? box(g, c, ...mid.toArray(), r, dir.length(), r2)
    : tube(g, c, ...mid.toArray(), r2, r, dir.length(), n);
  o.quaternion.setFromUnitVectors(UP, dir.normalize());
  return o;
}
// 一系列椭圆截面沿高度放样，便于手工调整脸型、衣摆、发束和树冠轮廓。
// 每个截面为 [高度, X 半径, Z 半径, X 偏移, Z 偏移]，按高度升序排列。
function loft(g, c, rows, n = 12, phase = 0) {
  const profile=[n,phase];
  for(const [y,rx,rz=rx,ox=0,oz=0] of rows)profile.push(y,rx,rz,ox,oz);
  const geo=shape3D(5,profile);
  geo.userData.baked=true;
  return solid(g,geo,c,0,0,0);
}
function petal(g, c, x, y, z, r, n = 6, heart = '#ffb73b') {
  const o = group(g, x, y, z);
  for (let i = 0; i < n; i++) {
    const a = (TAU * i) / n;
    ball(o, c, -Math.sin(a) * r * 0.63, Math.cos(a) * r * 0.63, 0, r * 0.32, r * 0.55, r * 0.26, 0, a);
  }
  ball(o, heart, 0, 0, r * 0.2, r * 0.44, r * 0.44, r * 0.31, 1);
  return o;
}
function star(g, c, x, y, z, r, points = 5) {
  const s = new T.Shape();
  for (let i = 0; i < points * 2; i++) {
    const a = (i * PI) / points,
      p = i % 2 ? r * 0.5 : r;
    s[i ? 'lineTo' : 'moveTo'](Math.sin(a) * p, Math.cos(a) * p);
  }
  s.closePath();
  return solid(g, new T.ExtrudeGeometry(s, { depth: r * 0.2, bevelEnabled: false }), c, x, y, z);
}
const mergedMat = new T.MeshLambertMaterial({
  vertexColors: true,
  flatShading: true,
  side: T.DoubleSide,
});
// 把同一关节或同一建筑的静态零件合在一个顶点色网格中，减少每帧绘制次数。
function fuse(g, shared = null) {
  g.updateWorldMatrix(true, true);
  const inv = g.matrixWorld.clone().invert(), mat = new T.Matrix4();
  const parts=[], remove=[];
  g.traverse(o=>{
    if(!o.isMesh || (shared?o.material!==shared:!o.material.isMeshLambertMaterial)
        || o.material.transparent) return;
    const c=o.material.color;
    mat.multiplyMatrices(inv,o.matrixWorld);
    parts.push(handle(o.geometry),c.r,c.g,c.b,...mat.elements);
    remove.push(o);
  });
  if(!remove.length)return g;
  const geo=shape3D(6,parts);
  for(const o of remove)o.removeFromParent();
  geo.userData.baked=true;
  const baked=solid(g,geo,shared||mergedMat,0,0,0);
  if(shared?.isMeshBasicMaterial)baked.castShadow=baked.receiveShadow=false;
  return g;
}
function discard(g) {
  if (!g) return;
  g.removeFromParent();
  g.traverse((o) => {
    if (o.geometry?.userData.baked) o.geometry.dispose();
    if (o.material?.userData?.ownMap) o.material.map.dispose();
    if (o.material?.userData?.own) o.material.dispose();
  });
}
const shadowCanvas = document.createElement('canvas');
shadowCanvas.width = shadowCanvas.height = 64;
const sc = shadowCanvas.getContext('2d'),
  fade = sc.createRadialGradient(32, 32, 0, 32, 32, 32);
fade.addColorStop(0, '#473450a8');
fade.addColorStop(0.6, '#5945485a');
fade.addColorStop(1, '#59454800');
sc.fillStyle = fade;
sc.fillRect(0, 0, 64, 64);
const shadeMat = new T.MeshBasicMaterial({
  map: new T.CanvasTexture(shadowCanvas),
  transparent: true,
  opacity: 0.63,
  depthWrite: false,
});
function shadow(g, x, z, w, d, y = 0.018) {
  const mesh = solid(
    g,
    geom('s', () => new T.PlaneGeometry()),
    shadeMat,
    x,
    y,
    z,
    w,
    d,
    1
  );
  mesh.rotation.x = -PI / 2;
  mesh.castShadow = mesh.receiveShadow = false;
  return mesh;
}
function rng(seed) {
  return () => (seed = (Math.imul(1664525, seed) + 1013904223) >>> 0) / 4294967296;
}
