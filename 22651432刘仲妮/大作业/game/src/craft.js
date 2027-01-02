// 共用的细部模型。所有物件都按局部坐标搭建，地图缩略图和实景可复用同一个模型。
function glowSprite(g, color, x, y, z, size, opacity = 0.55) {
  const m = new T.SpriteMaterial({
    map: lightMap,
    color,
    opacity,
    transparent: true,
    depthWrite: false,
    blending: T.AdditiveBlending,
  });
  m.userData.own = true;
  const o = new T.Sprite(m);
  o.position.set(x, y, z);
  o.scale.setScalar(size);
  g.add(o);
  return o;
}
function earOfWheat(g, x, y, z, s = 1, angle = 0) {
  const o = group(g, x, y, z);
  o.scale.setScalar(s);
  o.rotation.z = angle;
  rod(o, '#cb8537', [0, 0, 0], [0, 0.94, 0], 0.021, 0.014, 5);
  for (let j = 0; j < 4; j++)
    for (const d of [-1, 1])
      ball(
        o,
        j % 2 ? '#ffbe49' : '#ffdb73',
        d * 0.061,
        0.47 + j * 0.134 + d * 0.024,
        0,
        0.057,
        0.132,
        0.049,
        0,
        -d * 0.57
      );
  ball(o, '#ffce5c', 0, 1.033, 0, 0.055, 0.138, 0.042);
}
function bouquet(g, x, y, z, s, c = '#579389', type = 0) {
  const o = group(g, x, y, z);
  o.scale.setScalar(s);
  loft(
    o,
    c,
    [
      [0, 0.18],
      [0.07, 0.217],
      [0.34, 0.257],
      [0.39, 0.221],
      [0.45, 0.239],
    ],
    10
  );
  tube(o, '#fff2cd', 0, 0.368, 0, 0.261, 0.26, 0.045, 10);
  tube(o, '#755135', 0, 0.449, 0, 0.21, 0.216, 0.022, 10);
  for (let j = 0; j < 9; j++) {
    const rot = group(o, 0, 0.393, 0);
    rot.rotation.y = j * 2.396;
    const h = 0.287 + 0.114 * (j % 3);
    ball(
      rot,
      ['#569945', '#92ba47', '#498455'][j % 3],
      0.171,
      h * 0.64,
      0,
      0.113,
      h * 0.757,
      0.096,
      0,
      -0.731
    );
    if (type === 1 && j % 2 === 0) earOfWheat(rot, 0, 0.034, 0, 0.85 + 0.08 * (j % 3), -0.3);
    if (type === 0 && j < 7) {
      const top = 0.483 + (j % 3) * 0.124;
      rod(rot, '#548344', [0, 0.025, 0], [0.199, top, 0], 0.018);
      const f = petal(rot, ['#fff8d9', '#ff8978', '#ffd24e'][j % 3], 0.199, top, 0, 0.145, 6);
      f.rotation.order = 'YXZ';
      f.rotation.y = -rot.rotation.y;
      f.rotation.x = -0.41;
    }
  }
  return o;
}
function creeper(g, x, y, z, s = 1, length = 7) {
  const o = group(g, x, y, z);
  o.scale.setScalar(s);
  let p = [0, 0, 0];
  for (let j = 0; j < length; j++) {
    const xx = Math.sin(j * 1.3) * 0.085,
      d = j % 2 === 0 ? 1 : -1;
    const q = [xx, -0.173 * (j + 1), 0.036];
    rod(o, '#537547', p, q, 0.017, 0.014, 5);
    ball(
      o,
      ['#65a74c', '#89ba4c', '#3b8a5d'][j % 3],
      xx + d * 0.098,
      q[1],
      0.048,
      0.098,
      0.151,
      0.059,
      1,
      d * 0.81
    );
    p = q;
  }
}
// 用清晰的本地字体绘制立体木牌的表面，避免额外的图片和网络请求。
function boardFace(g, x, y, z, w, h, lines, background = '#205a50', ink = '#fff2ce') {
  const canvas = document.createElement('canvas');
  canvas.width = 768;
  canvas.height = Math.round((canvas.width * h) / w);
  const ctx = canvas.getContext('2d'),
    W = canvas.width,
    H = canvas.height;
  ctx.fillStyle = background;
  ctx.fillRect(0, 0, W, H);
  ctx.strokeStyle = '#efc07d';
  ctx.lineWidth = 4;
  ctx.strokeRect(9, 9, W - 18, H - 18);
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  lines.forEach(([s, v, f, fill]) => {
    ctx.fillStyle = fill || ink;
    ctx.font =
      'bold ' + Math.round(f * H) + 'px "ZCOOL KuaiLe","PingFang SC","Microsoft Yahei",sans-serif';
    ctx.fillText(s, W / 2, v * H, W * 0.88);
  });
  const texture = new T.CanvasTexture(canvas);
  texture.colorSpace = T.SRGBColorSpace;
  texture.anisotropy = 4;
  const m = unlit('white');
  m.map = texture;
  m.userData.ownMap = true;
  return solid(
    g,
    geom('panel', () => new T.PlaneGeometry()),
    m,
    x,
    y,
    z,
    w,
    h
  );
}
function bakeryLoaf(g, x, y, z, s = 1, kind = 0, angle = 0) {
  const o = group(g, x, y, z);
  o.scale.setScalar(s);
  o.rotation.y = angle;
  const crust = '#ce7029',
    top = '#f1a443',
    crumb = '#ffdd91',
    icing = '#fff4d3';
  if (kind === 0 || kind === 1) {
    if (kind === 1) o.scale.x *= 1.85;
    ball(o, crust, 0, 0.117, 0, 0.41, 0.161, 0.254, 1);
    ball(o, top, 0, 0.17, 0, 0.405, 0.187, 0.247, 1);
    for (let i = -1; i < 2; i++) {
      const k = group(o, i * 0.166, 0.316 - 0.017 * Math.abs(i), 0.021);
      k.rotation.z = -i * 0.27;
      k.rotation.y = -0.27;
      ball(k, crumb, 0, 0, 0, 0.043, 0.032, 0.177, 1).rotation.x = 0.218;
    }
  } else if (kind === 2) {
    // 逐节弯曲的可颂
    for (let i = -3; i <= 3; i++) {
      const u = Math.abs(i),
        r = 0.191 - 0.041 * u;
      const p = group(o, 0.115 * i, r * 0.88, 0.029 * i * i);
      p.rotation.y = -i * 0.29;
      ball(p, u % 2 ? '#ee9639' : '#dc7f30', 0, 0, 0, 0.144 - 0.011 * u, r, 0.229 - 0.04 * u, 1);
      ball(p, crumb, 0.057, r * 0.944, 0, 0.019, 0.017, 0.094 - 0.01 * u);
    }
  } else if (kind === 3) {
    ring(o, crust, 0, 0.083, 0, 0.196, 0.096, 14).rotation.x = PI / 2;
    ring(o, '#fa9d91', 0, 0.135, 0, 0.194, 0.093, 14).rotation.x = PI / 2;
    for (let i = 0; i < 10; i++)
      ball(
        o,
        i % 2 ? '#fff3b0' : '#bc4141',
        0.18 * Math.cos(i * 2.5),
        0.218,
        0.18 * Math.sin(i * 2.5),
        0.029,
        0.015,
        0.02
      );
  } else if (kind === 4) {
    for (let j = 0; j < 3; j++)
      tube(o, j % 2 ? '#ef9458' : icing, 0, 0.09 + j * 0.1, 0, 0.39, 0.394, 0.11, 24);
    for (let j = 0; j < 7; j++) {
      const a = (j * TAU) / 7;
      ball(o, '#d9453b', 0.244 * Math.sin(a), 0.406, 0.244 * Math.cos(a), 0.091, 0.132, 0.091, 1, -0.16);
      ball(
        o,
        '#ff9c7f',
        0.244 * Math.sin(a) + 0.025,
        0.447,
        0.244 * Math.cos(a) + 0.067,
        0.022,
        0.032,
        0.019
      );
    }
    ball(o, icing, 0, 0.389, 0, 0.111, 0.116, 0.114, 1);
  } else {
    tube(o, '#934631', 0, 0.139, 0, 0.184, 0.135, 0.277, 9);
    ball(o, '#6b3725', 0, 0.286, 0, 0.206, 0.153, 0.207, 1);
    ball(o, icing, 0, 0.394, 0, 0.123, 0.099, 0.126, 1);
    ball(o, '#ed5944', 0, 0.488, 0.02, 0.062, 0.075, 0.062, 1);
  }
  return o;
}
function bakerySign(g, x, y, z, s = 1) {
  const o = group(g, x, y, z);
  o.scale.setScalar(s);
  box(o, '#8b492f', 0, 0, 0, 2.07, 0.891, 0.185);
  for (const j of [-1, 1]) disc(o, '#8b492f', j * 0.988, 0, 0, 0.443, 0.184, 16);
  box(o, '#296559', 0, 0, 0.089, 2.028, 0.739, 0.063);
  for (const j of [-1, 1]) {
    disc(o, '#296559', j * 0.982, 0, 0.089, 0.37, 0.063, 16);
    earOfWheat(o, j * 0.784, -0.344, 0.17, 0.629, -j * 0.534);
  }
  const roll = bakeryLoaf(o, 0, -0.234, 0.232, 1.61);
  roll.rotation.x = 0.41;
  return o;
}
function riverBoat(g, x, y, z, s = 1, angle = 0) {
  const o = group(g, x, y, z);
  o.rotation.y = angle;
  o.scale.setScalar(s);
  // 木船的两端略向上翘，内外舷与船座相互独立。
  const point = (j, d, h) => [j * 0.306, h + 0.008 * j * j, d * (0.545 - 0.0141 * j * j)];
  for (let k = -6; k < 6; k++)
    for (const d of [-1, 1]) {
      rod(o, '#984b34', point(k, d, 0.051), point(k + 1, d, 0.051), 0.16, 0.16, 8);
      rod(o, '#238683', point(k, d, 0.161), point(k + 1, d, 0.161), 0.103, 0.103, 8);
      rod(o, '#ffe6ac', point(k, d, 0.239), point(k + 1, d, 0.239), 0.067, 0.067);
    }
  for (let j = -5; j <= 5; j++)
    box(o, '#d18a4c', j * 0.302, 0.015 + 0.008 * j * j, 0, 0.306, 0.09, 1.13 - 0.027 * j * j);
  for (let j = -1; j < 2; j++)
    box(o, '#f8be73', j * 0.801, 0.21 + 0.064 * j * j, 0, 0.272, 0.094, 1.088 - 0.14 * j * j);
  rod(o, '#885332', [-1, 0.31, -0.31], [1.322, 0.426, 0.448], 0.045);
  box(o, '#efaa52', 1.258, 0.435, 0.426, 0.64, 0.065, 0.214).rotation.y = -0.31;
  ring(o, '#e95840', -0.779, 0.412, 0.011, 0.267, 0.084, 16).rotation.x = -PI / 2;
  for (let i = 0; i < 4; i++) {
    const a = (i * PI) / 2;
    box(
      o,
      '#fff5d5',
      -0.779 + 0.262 * Math.sin(a),
      0.409,
      0.266 * Math.cos(a),
      0.097,
      0.161,
      0.168
    ).rotation.y = a;
  }
  return o;
}
function riverReeds(g, x, z, s = 1) {
  const o = group(g, x, 0, z);
  o.scale.setScalar(s);
  for (let i = -3; i <= 3; i++) {
    const d = Math.sin(i * 2.1),
      h = 0.44 + ((i + 5) % 3) * 0.124;
    ball(
      o,
      i % 2 ? '#86b847' : '#579751',
      i * 0.066,
      h * 0.397,
      d * 0.163,
      0.065,
      h * 0.784,
      0.07,
      0,
      -i * 0.194
    );
  }
  for (let j = 0; j < 3; j++) {
    const h = 0.603 + j * 0.191,
      x = (j - 1) * 0.16;
    rod(o, '#6d953b', [0, -0.097, 0], [x, h, 0.025], 0.018);
    ball(o, '#af6233', x, h, 0.025, 0.055, 0.17, 0.055, 1, -x);
  }
}

function brassScope(parent, x, y, z) {
  const wood = '#a95837',
    brass = '#ffb742',
    barrel = '#31688a',
    metal = '#203e5d';
  const telescope = group(parent, x, y, z);
  for (let j = 0; j < 3; j++)
    rod(
      telescope,
      wood,
      [Math.cos((j * TAU) / 3) * 0.69, 0, Math.sin((j * TAU) / 3) * 0.751],
      [0, 1.462, 0],
      0.083,
      0.054,
      7
    );
  tube(telescope, brass, 0, 1.441, 0, 0.196, 0.196, 0.271);
  const lens = group(telescope, 0, 1.703, 0);
  for (const [a, b, r, c] of [
    [-0.932, -0.45, 0.108, metal],
    [-0.591, 0.06, 0.156, brass],
    [-0.305, 0.941, 0.229, barrel],
    [0.141, 0.232, 0.239, brass],
    [0.814, 0.994, 0.27, brass],
    [0.998, 1.029, 0.214, '#a3dbeb'],
  ]) {
    rod(lens, c, [a, 0, 0], [b, 0, 0], r, r, 12);
  }
  lens.rotation.order = 'YXZ';
  lens.rotation.y = 0.587;
  lens.rotation.z = 0.481;

  for (let j = 0; j < 3; j++) {
    const a = (j * TAU) / 3;
    tube(telescope, metal, Math.cos(a) * 0.692, 0.073, Math.sin(a) * 0.75, 0.103, 0.116, 0.154);
    rod(telescope, brass, [Math.cos(a) * 0.416, 0.581, Math.sin(a) * 0.438], [0, 0.531, 0], 0.021);
  }
  for (const d of [-1, 1]) {
    disc(telescope, brass, 0, 1.656, d * 0.225, 0.118, 0.095, 12);
    disc(telescope, metal, 0, 1.656, d * 0.289, 0.076, 0.062);
    tube(telescope, brass, d * 0.132, 1.593, 0, 0.032, 0.049, 0.26);
  }
  rod(lens, metal, [-0.46, 0.251, 0], [0.26, 0.251, 0], 0.063, 0.078, 10);
  rod(lens, brass, [0.186, 0.251, 0], [0.306, 0.251, 0], 0.085, 0.085, 12);
  rod(lens, brass, [0.722, 0, 0], [0.739, 0, 0], 0.242, 0.242, 14);
  return { telescope, lens };
}
