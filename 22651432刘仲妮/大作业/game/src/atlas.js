// 将同一套三维模型从独立的正交相机画到透明背景上，供地图和头像复用。
function renderSticker(stage, cam, w, h) {
  const can=document.createElement('canvas');
  can.width=w;can.height=h;
  const ctx=can.getContext('2d'),image=ctx.createImageData(w,h);
  renderer.render(stage,cam,image);
  ctx.putImageData(image,0,0);
  return can.toDataURL();
}
// 导览图、四条住宅街与镇中心共用游戏中的导航坐标。图幅上给相邻的地点留足可点按的空间。
const destinations = [
  ['我的家', 'house', door.x, -2.25],
  ['农场', 'sprout', farmCenter.x, farmCenter.z],
  ['喷泉广场', 'pin', 4.93, 5.1],
  ['河畔码头', 'sun', 4.073, 10.946],
  ['麦穗面包屋', 'bread', bakeryDoor.x, bakeryDoor.z],
  ['河畔观星台', 'star', 4, 11.315],
  ...districts.map((d) => [d.name, d.icon, d.x, d.z]),
  ['湖心桥', 'pin', 0, -45],
];
const atlasWidth = 1600,
  atlasHeight = 800;
// 图标底部朝向入口。相邻的码头与观星台分别排在栈道两侧，保留独立点击范围。
const atlasSites = [
  [atlasPosition(door.x, door.z)[0], 481, 131, '布置屋子，点亮窗边的小星灯'],
  [atlasPosition(farmCenter.x, farmCenter.z)[0], 331, 149, '沿小屋右侧的小路去屋后农场，照料 24 块田'],
  [882, 566, 112, '听水声，和路过的邻居聊聊天'],
  [729, 702, 146, '去木栈道旁看看小船'],
  [atlasPosition(bakeryDoor.x, bakeryDoor.z)[0], 448, 142, '去茶座喝茶，学做九道料理'],
  [1006, 699, 134, '等月亮升起，在望远镜旁看流星'],
  ...districts.map((d) => {
    const [x, y] = atlasPosition(d.x, d.z);
    return [x, y - 41, 130, d.street + ' · ' + d.hint];
  }),
  [800, 187, 300, '穿过农场东侧的林间小路，去湖心桥看看睡莲'],
];
// 地标只生成一次。使用尚未合并进整座小镇的模型副本，避免重复维护房屋、喷泉等造型。
const atlasModels = [],
  landmarkStickers = [];
function keepLandmark(id, source) {
  const g = group(null);
  if (source) {
    const copy = source.clone(true);
    copy.position.set(0, 0, 0);
    // 缩略图相机已有侧向视角，保留一部分实际转角使正门始终可见。
    if (id >= 10 && id < 26) copy.rotation.y *= 0.53;
    g.add(copy);
  }
  if (id === 0 || id === 4) {
    for (const k of [-1, 1]) {
      shrub(g, k * 2.723, 0, 2.205, 0.796);
      if (id === 0) fence(g, k * 2.435 - 0.785, 3.093, 5, 0.393, 0.748);
      if (id === 4) bouquet(g, k * 2.358, 0, 2.798, 1.159, '#db6544', 1);
    }
    if (id === 0) {
      const m = group(g, 2.748, 0, 3.457);
      box(m, '#875331', 0, 0.61, 0, 0.139, 1.188, 0.169);
      box(m, '#ed5332', 0, 1.18, 0, 0.732, 0.546, 0.596);
      box(m, '#fff2d0', 0, 1.266, 0.304, 0.513, 0.063, 0.023);
    }
  }
  if (id === 1) {
    const barn = redBarn(g, 0, 0, -1.679);
    barn.scale.setScalar(0.976);
    for (let j = 0; j < 2; j++)
      for (let i = 0; i < 6; i++) {
        const x = (i - 2.5) * 1.128,
          z = 0.947 + 1.029 * j;
        box(g, '#95512f', x, 0.136, z, 1.095, 0.279, 0.972);
        const c = [2, 0, 1, 0, 1, 2][i];
        const model = plantMesh({ crop: c }, { x, z }, 4);
        model.position.y = 0.285;
        model.scale.set(0.91, 1.423, 0.989);
        g.add(model);
      }
    for (const d of [-1, 1]) {
      shrub(g, 3.36 * d, 0, -0.564, 0.751);
      fence(g, d * 3.184, -0.1, 5, 0.516, 0.683, -PI / 2);
    }
  }
  if (id === 2) {
    for (let d of [-1, 1]) {
      shrub(g, 1.997 * d, 0, -0.21, 0.562);
      for (let j = -1; j <= 1; j++)
        flower(g, 1.849 * d + 0.26 * j, 0.372, 0.261, j ? '#fff9ce' : '#ff8269', 1.536);
    }
  }
  if (id === 3) {
    riverBoat(g, 2.571, 0.311, 1.139, 1.076, 0.977);
  }
  if (id === 5) {
    for (let i = 0; i < 9; i++)
      box(g, i % 2 ? '#b87b4a' : '#9e5c39', 0, 0.214, -1.2 + i * 0.308, 4.003, 0.282, 0.292);
    for (const d of [-1, 1]) {
      tube(g, '#80442c', 1.896 * d, 0.498, -0.958, 0.126, 0.145, 1.311);
      tube(g, '#ffe291', 1.896 * d, 1.343, -0.958, 0.174, 0.155, 0.45, 6);
      tube(g, '#3a5a70', 1.896 * d, 1.644, -0.958, 0.046, 0.263, 0.209, 6);
      star(g, '#ffbe27', d * 1.489, 2.62 + d * 0.363, -0.881, d > 0 ? 0.167 : 0.259, 4);
    }
    const o = brassScope(g, 0, 0.346, -0.047);
    o.lens.rotation.y = 0.016;
    o.telescope.scale.setScalar(1.177);
  }
  atlasModels[id] = fuse(g);
}
function landmarkPicture(id) {
  if (landmarkStickers[id]) return landmarkStickers[id];
  const stage = new T.Scene(),
    model = atlasModels[id],
    cam = new T.OrthographicCamera(-1, 1, 1, -1, 0.1, 120);
  const key = new T.DirectionalLight('#fff1d9', 2.338);
  key.position.set(-4, 7, 4);
  stage.add(new T.HemisphereLight('#fff9ef', '#ffd6b7', 1.832), key, model);
  const [yaw, angle] =
    [
      [0.336, 0.429],
      [-0.213, 0.651],
      [-0.257, 0.442],
      [0.41, 0.738],
      [-0.316, 0.426],
      [0.177, 0.268],
      [0.28, 0.34],
      [-0.344, 0.366],
      [0.28, 0.296],
      [-0.239, 0.247],
    ][id] ?? (id === 26 ? [0, 0.98] : [id % 2 ? 0.358 : -0.358, 0.37]);
  cam.position.set(Math.sin(yaw) * 18, Math.tan(angle) * 18, Math.cos(yaw) * 18);
  cam.lookAt(0, 0, 0);
  cam.updateMatrixWorld();
  model.updateMatrixWorld(true);
  // 根据投影包围框自动取景，留出一圈透明像素供地图阴影使用。
  const screen=nativeBounds(model,cam.matrixWorldInverse),v=new T.Vector3();
  const c = screen.getCenter(v),
    w = Math.max(screen.max.x - c.x, (screen.max.y - c.y) * 1.31) * 1.027;
  Object.assign(cam, { left: c.x - w, right: c.x + w, top: c.y + w / 1.31, bottom: c.y - w / 1.31 });
  cam.updateProjectionMatrix();
  const url = renderSticker(stage, cam, 384, 294);
  landmarkStickers[id] = url;
  discard(model);
  atlasModels[id] = null;
  return url;
}

// 全镇共用一张插图。镇中心略微放大以容纳相邻的店铺，靠近河岸时增加纵向间距。
// 地标、道路与实时头像都走同一条连续曲线，跨过街区边界时不会跳位。
function atlasPosition(x, z) {
  const depth = z - townLimits.z1;
  const ratio = depth / (townLimits.z2 - townLimits.z1);
  return [atlasWidth / 2 + 9.2 * x + 126 * Math.tanh(x / 17), 90 + 7.58 * depth + 76 * ratio ** 3];
}
function illustratedMap() {
  const rand = rng(1387);
  const series = (n, fn) => Array.from({ length: n }, (_, i) => fn(i)).join('');
  const stamp = (id, x, y, s = 1, a = 0) =>
    `<g transform="translate(${Math.round(x)} ${Math.round(y)}) rotate(${a}) scale(${s.toFixed(2)})"><use class="mapStamp" href="#at-${id}"/></g>`;
  // 取样时把长直道也分段，避免小地图上的连线在投影后抄近道。
  const roads = townPaths
    .filter((p) => p.kind !== 'bridge')
    .map((road) => {
      const pts = [];
      eachSegment(road, (x, z, u, v) => {
        const count = Math.ceil(Math.hypot(u - x, v - z) / 2);
        for (let i = 0; i < count; i++)
          pts.push(atlasPosition(x + ((u - x) * i) / count, z + ((v - z) * i) / count));
      });
      pts.push(atlasPosition(...road.points.at(-1)));
      return {
        pts,
        width: road.width * 6.9,
        path: pts.map(([u, v]) => Math.round(u) + ',' + Math.round(v)).join(' '),
      };
    });
  // 先统一铺路肩，再铺路面。相交的道路自然接合，交界处没有竖线。
  function paving(color, extra) {
    return (
      `<g fill="none" stroke="${color}" stroke-linecap="round" stroke-linejoin="round">` +
      roads
        .map((r) => `<polyline stroke-width="${(r.width + extra).toFixed(1)}" points="${r.path}"/>`)
        .join('') +
      '</g>'
    );
  }
  const pathStones = roads
    .map((r) =>
      r.pts
        .map(([x, y]) => {
          if (rand() > 0.33) return '';
          return `<ellipse cx="${Math.round(x + rand() * 6 - 3)}" cy="${Math.round(y + rand() * 4 - 2)}" rx="${1 + Math.floor(rand() * 4)}" ry="1.6" fill="${rand() < 0.5 ? '#fff6d3' : '#dfb879'}"/>`;
        })
        .join('')
    )
    .join('');
  const trees = [];
  function plant(id, x, y, s) {
    // 林冠避开路心，门口和湖水留白。
    if (
      roads.some((r) =>
        r.pts.some(([u, v]) => Math.abs(u - x) < s * 18 + 8 && Math.abs(v - y + 21 * s) < s * 22 + 7)
      )
    )
      return;
    if (
      addresses.some((a) => {
        const [u, v] = atlasPosition(a.x, a.z);
        return Math.abs(u - x) < 43 && Math.abs(y - v + 5) < 30;
      })
    )
      return;
    if (atlasSites.some(([u, v, w]) => Math.abs(x - u) < w * 0.44 && Math.abs(y - v - s * 20) < w * 0.29))
      return;
    if (((x - 800) / 183) ** 2 + ((y - 191) / 66) ** 2 < 1) return;
    trees.push([id, x, y, s]);
  }
  // 一片连绵的山麓林带，四种林木在交界处交错。
  for (let i = 0; i < 73; i++) {
    const x = i * 22.4 + rand() * 11 - 8;
    plant(i % 7 === 3 ? 'elm' : 'pine', x, 98 + Math.sin(x / 62) * 12 + rand() * 22, 0.48 + rand() * 0.5);
  }
  for (const [cx, cy, w, h, count, tree] of [
    [26, 196, 74, 86, 19, 'lilac'],
    [328, 209, 80, 55, 12, 'lilac'],
    [534, 158, 68, 48, 12, 'pine'],
    [44, 330, 82, 62, 10, 'lilac'],
    [494, 323, 108, 58, 24, 'lilac'],
    [788, 332, 76, 40, 8, 'elm'],
    [1024, 173, 59, 53, 14, 'pine'],
    [1018, 320, 79, 57, 20, 'maple'],
    [1356, 255, 58, 46, 7, 'maple'],
    [1574, 317, 56, 190, 30, 'maple'],
    [1575, 550, 78, 90, 18, 'peach'],
    [1360, 406, 56, 61, 13, 'elm'],
    [1021, 479, 82, 68, 19, 'elm'],
    [538, 493, 58, 53, 14, 'peach'],
    [62, 550, 62, 111, 17, 'peach'],
    [235, 483, 59, 59, 12, 'peach'],
    [323, 646, 178, 31, 20, 'peach'],
    [1347, 629, 171, 34, 20, 'elm'],
  ]) {
    for (let j = 0; j < count; j++) {
      const a = rand() * Math.PI * 2,
        r = Math.sqrt(rand());
      plant(
        rand() < 0.47 ? 'pine' : tree,
        cx + r * w * Math.cos(a),
        cy + r * h * Math.sin(a),
        0.51 + rand() * 0.5
      );
    }
  }
  const forest = trees
    .sort((a, b) => a[2] - b[2])
    .map((t) => stamp(...t))
    .join('');
  const lawn = series(510, () =>
    stamp(rand() < 0.2 ? 'flowers' : 'grass', rand() * 1600, 111 + rand() * 570, 0.46 + rand() * 0.54)
  );
  const woods = series(58, () => {
    const x = Math.round(rand() * 1600),
      y = Math.round(100 + rand() * 577);
    return `<ellipse cx="${x}" cy="${y}" rx="${Math.floor(22 + rand() * 116)}" ry="${Math.floor(12 + rand() * 31)}" fill="${rand() < 0.49 ? '#96ca60' : '#e4f4a6'}" opacity=".26"/>`;
  });
  const shoreline =
    'M-14 682 Q104 639 270 685 T590 698 Q705 680 804 707 T1065 713 Q1215 682 1370 697 T1614 670';
  const wave = (x, y, w) =>
    `<path d="M${Math.round(x)} ${Math.round(y)}q${w} 6 ${w * 2} 0" fill="none" stroke="#f3ffe6" stroke-linecap="round" stroke-width="3" opacity=".68"/>`;
  return `<svg class="village" aria-hidden="true" viewBox="0 0 ${atlasWidth} ${atlasHeight}" preserveAspectRatio="none">
 <defs>
 <linearGradient id="at-sky" x2="0" y2="1"><stop stop-color="#85d9e5"/><stop offset="1" stop-color="#fff4c5"/></linearGradient>
 <linearGradient id="at-sea" x2=".1" y2="1"><stop stop-color="#88e2ce"/><stop offset=".78" stop-color="#5bc4d1"/><stop offset="1" stop-color="#62bdd1"/></linearGradient>
 <linearGradient id="at-land" x2="0" y2="1"><stop stop-color="#addb80"/><stop offset=".51" stop-color="#c6e78b"/><stop offset="1" stop-color="#a2d875"/></linearGradient>
 <g id="at-pine"><ellipse cx="3" cy="1" rx="17" ry="6" fill="#537b44" opacity=".26"/><path d="M0 0v-19" stroke="#875236" stroke-width="6"/>
  <path fill="#357c57" d="M0-56L20-12Q1 0-20-12Z"/><path fill="#4c9d5a" d="M0-56L-2-7-20-12Z"/>
  <path fill="#499e60" d="M0-65L18-25Q2-16-18-25Z"/><path fill="#69ae58" d="M0-65L-2-21-18-25Z"/>
  <path fill="#67b355" d="M0-69L14-39Q1-31-14-39Z"/><path fill="#95c955" d="M0-69L-2-35-14-39Z"/></g>
 <g id="at-elm"><ellipse cx="3" cy="0" rx="23" ry="7" fill="#48793f" opacity=".25"/>
  <path d="M0 0v-28m0 18L-9-21m9 9 9-10" stroke="#945b37" stroke-width="5" stroke-linecap="round"/>
  <path d="M-10-12L-23-22-24-39-13-53 1-58 18-51 25-35 23-21 11-13Z" fill="#50994b"/>
  <path d="M-19-24L-24-39-13-53 1-58 18-51 21-39 12-26-5-21Z" fill="#84bf46"/>
  <path d="M-15-39L-13-53 1-58 17-51 6-42Z" fill="#afcf4f"/>
  <g fill="#fba632"><circle cx="12" cy="-24" r="4.7"/><circle cx="-12" cy="-30" r="4"/><circle cx="5" cy="-43" r="4.5"/></g></g>
 <g id="at-peach"><ellipse cx="4" cy="1" rx="20" ry="6" fill="#48793f" opacity=".25"/><path d="M0 0v-22" stroke="#a25d45" stroke-width="5"/>
 <path d="M-10-12L-23-22-24-39-13-53 1-58 18-51 25-35 23-21 11-13Z" fill="#e47f69"/>
 <path d="M-19-24L-24-39-13-53 1-58 18-51 21-39 12-26-5-21Z" fill="#ffab8f"/>
 <path d="M-15-39L-13-53 1-58 17-51 6-42Z" fill="#ffd1ad"/>
 <g fill="#ffeaca"><circle cx="10" cy="-24" r="2.5"/><circle cx="-13" cy="-31" r="3"/><circle cx="7" cy="-43" r="3.1"/></g></g>
 <g id="at-lilac"><ellipse cx="4" cy="1" rx="20" ry="6" fill="#48793f" opacity=".25"/><path d="M0 0v-22" stroke="#a25d45" stroke-width="5"/>
 <path d="M-10-12L-23-22-24-39-13-53 1-58 18-51 25-35 23-21 11-13Z" fill="#8664b1"/>
 <path d="M-19-24L-24-39-13-53 1-58 18-51 21-39 12-26-5-21Z" fill="#b492da"/>
 <path d="M-15-39L-13-53 1-58 17-51 6-42Z" fill="#d5b2ed"/>
 <g fill="#ffeaca"><circle cx="10" cy="-24" r="2.5"/><circle cx="-13" cy="-31" r="3"/><circle cx="7" cy="-43" r="3.1"/></g></g>
 <g id="at-maple"><ellipse cx="4" cy="1" rx="20" ry="6" fill="#48793f" opacity=".25"/><path d="M0 0v-22" stroke="#a25d45" stroke-width="5"/>
 <path d="M-10-12L-23-22-24-39-13-53 1-58 18-51 25-35 23-21 11-13Z" fill="#d56330"/>
 <path d="M-19-24L-24-39-13-53 1-58 18-51 21-39 12-26-5-21Z" fill="#f69c31"/>
 <path d="M-15-39L-13-53 1-58 17-51 6-42Z" fill="#ffd065"/>
 <g fill="#ffeaca"><circle cx="10" cy="-24" r="2.5"/><circle cx="-13" cy="-31" r="3"/><circle cx="7" cy="-43" r="3.1"/></g></g>
 <g id="at-flowers"><path fill="#71b049" d="M0 0Q-8 0-13-8Q-4-10 0-3Q4-15 13-12Q11-3 0 0"/><g fill="#fffce1"><circle cx="1" cy="-6" r="3"/><circle cx="-3" cy="-9" r="3.3"/><circle cx="-1" cy="-13" r="3"/><circle cx="4" cy="-12" r="3.6"/><circle cx="6" cy="-7" r="3.2"/></g><circle cx="1" cy="-9" r="2.6" fill="#ffb134"/></g>
 <g id="at-grass"><path fill="#80ba50" d="M0 0Q-8 0-10-5L-2-2-3-9Q0-8 1-4L6-7 3 0"/></g>
 <g id="at-cloud"><path fill="#fffae7" d="M0 0 Q0-11 17-10 Q26-38 54-23 Q68-14 67-10 Q90-15 93 0Z"/></g>
 <g id="at-bird"><path stroke="#47898b" fill="none" stroke-width="2.5" stroke-linecap="round" d="M-10-5Q-4-5 0 0Q5-5 10-5"/></g>
 <g id="at-fence"><path d="M-1-6h76M0-12h75" stroke="#b4804a" stroke-width="5"/><path d="M-1-8h76M0-14h75" stroke="#ffe3a3" stroke-width="4"/>
 ${series(6, (i) => '<path transform="translate(' + i * 15 + ')" d="M-3 0v-19L0-22 3-19V0Z" fill="#fff2c3" stroke="#c99d61" stroke-width="1"/>')}</g>
 <g id="at-flags"><path d="M0 0v-49M100 0v-49" stroke="#986139" stroke-width="4"/><path d="M0-46Q50-16 100-46" fill="none" stroke="#875239" stroke-width="2"/>${series(7, (j) => '<path transform="translate(' + (7 + 14.3 * j) + ' ' + (-31 - (j - 3) ** 2 * 1.24) + ')" fill="' + ['#db6b45', '#fffce1', '#499c98', '#f8af36'][j % 4] + '" d="M-7 0L1 13 7 0Z"/>')}</g>
 </defs>
 <rect width="1600" height="150" fill="url(#at-sky)"/>
 <g transform="translate(1157 43)"><g class="mapStamp"><g class="atlasSun">
   <circle r="42" fill="#fff8bd" opacity=".4"/><circle r="30" fill="#ffdc81" stroke="#fff5c1" stroke-width="4"/>
 </g><path class="atlasMoon" fill="#fffcd6" d="M10-27A29 29 0 1 0 27 13A25 25 0 0 1 10-27Z"/></g></g>
 <g class="atlasMoon" fill="#fffddf">
   ${series(34, (i) => '<circle cx="' + (i * 48 + 9) + '" cy="' + Math.round(8 + rand() * 46) + '" r="' + (1 + rand() * 1.8).toFixed(1) + '"/>')}
 </g>
 <path fill="#83bda3" d="M0 60L70 47 171 82 349 32 436 75 570 54 684 77 774 24 823 50 875 36 1002 79 1103 53 1212 72 1396 34 1533 68 1600 30V142H0Z"/>
 <path fill="#e5f3cf" d="M279 52L349 32 400 58 350 46 334 51 321 46ZM713 60L774 24 823 50 778 40 765 47 749 43ZM1354 43L1396 34 1459 50 1391 42 1382 46Z"/>
 <path fill="#71b671" d="M0 87Q123 32 285 84T609 76Q684 51 825 85Q998 48 1120 73T1430 77T1600 89V136H0Z"/>
 ${stamp('cloud', 24, 39, 1.22)}${stamp('cloud', 415, 55, 0.75)}${stamp('cloud', 562, 31, 1.05)}${stamp('cloud', 912, 46, 0.91)}${stamp('cloud', 1169, 57, 1.33)}${stamp('cloud', 1440, 35, 0.88)}
 ${stamp('bird', 195, 33, 0.85)}${stamp('bird', 218, 24, 0.58)}${stamp('bird', 1056, 33, 0.98)}${stamp('bird', 1086, 44, 0.71)}
 <path fill="url(#at-land)" d="M0 102Q170 65 350 103T706 88Q857 70 984 98T1239 96Q1457 71 1600 97V800H0Z"/>
 ${woods}
 ${lawn}
 <path fill="url(#at-sea)" stroke="#ffdf9e" stroke-width="21" d="${shoreline}V825H-14Z"/>
 <path d="${shoreline}" fill="none" stroke="#fff3cf" stroke-width="8"/>
 <path d="${shoreline}" fill="none" stroke="#b3f5dd" stroke-width="5" transform="translate(0 17)" />
 ${series(40, () => wave(rand() * 1600, 730 + rand() * 71, Math.round(4 + rand() * 13)))}
 <g transform="translate(385 751)"><g class="mapStamp">
   <path d="M-38 0H38L21 13H-21Z" fill="#b36c42"/><path d="M-35 1H35" stroke="#ffe494" stroke-width="5"/>
   <path d="M-4-56V0" stroke="#975a3e" stroke-width="3"/><path fill="#fff9df" d="M0-53L28-6H0ZM-8-38L-30-6H-8Z"/>
   <path fill="#ff8663" d="M-3-56L-23-51-3-45Z"/>
 </g></g>
 ${paving('#a3c767', 7)}${paving('#eac684', 4)}${paving('#ffe5a8', 0)}
 <g opacity=".55">${pathStones}</g>
 <path d="M800 111V262" stroke="#ad6c43" stroke-width="24"/><path d="M800 111V262" stroke="#ffcd89" stroke-width="22" stroke-dasharray="7 2"/>
 ${forest}
 ${stamp('flags', 1324, 146, 0.78)}${stamp('flags', 782, 455, 0.62)}
 ${stamp('fence', 546, 365, 0.71)}${stamp('fence', 918, 365, 0.88)}${stamp('fence', 1044, 560, 0.77)}
 ${stamp('fence', 190, 651, 0.83, -5)}${stamp('fence', 1430, 665, 0.94, 5)}
 ${stamp('bird', 1262, 749, 1.12)}${stamp('bird', 1292, 764, 0.81)}${stamp('bird', 1306, 742, 0.62)}
 </svg>`;
}

function mapResidents(residents) {
  return residents.map(({ x, z, visit }, index) => {
    let [u, v] = atlasPosition(x, z);
    // 在室内时头像指向建筑本身，而非透过墙壁寻找一个街道坐标。
    if (visit.inside === 'bakery') [u, v] = atlasSites[4];
    if (visit.key === 'pal' && visit.anchor != null) [u, v] = atlasSites[visit.anchor];
    return {
      index,
      x: u,
      y: v,
      area: visit.place,
      status: visit.status,
      activity: visit.activity,
      home: visit.inside === 'home',
      moving: !!visit.moving,
    };
  });
}
function atlasTabs(selected) {
  const tabs = [
    ['map', '找居民 16'],
    ['homes', '居民住宅'],
    ['corners', '街角手账'],
  ];
  $('.atlas header').insertAdjacentHTML(
    'beforeend',
    '<div class="residentFilters" role="group" aria-label="地图图层">' +
      tabs
        .map(
          ([id, name]) =>
            '<button data-act="' + id + '" aria-pressed="' + (id === selected) + '">' + name + '</button>'
        )
        .join('') +
      '</div>'
  );
}
function cornerMenu() {
  const rows = districts.map((d, k) => {
    const cards = streetCorners.slice(k * 3, k * 3 + 3).map((c, j) => {
      const i = k * 3 + j,
        stamped = state.stamps[i];
      return (
        '<button data-act="corner:' +
        i +
        '" aria-label="前往' +
        c.name +
        (stamped ? '，已收集' : '') +
        '">' +
        '<img src="' +
        landmarkPicture(27 + i) +
        '" draggable="false" alt=""><b>' +
        c.name +
        '</b>' +
        (stamped ? '<em>' + icon('check', 16) + '</em>' : '') +
        '</button>'
      );
    });
    return (
      '<section class="g' +
      k +
      '"><h3>' +
      addresses[k * 4].street +
      '</h3><div>' +
      cards.join('') +
      '</div></section>'
    );
  });
  dialog(
    '小镇地图',
    '<div class="cornerGrid">' +
      rows.join('') +
      '</div><div class="atlasFoot"><span id="mapNote">点图片走到街角，收集一枚印章</span><strong>已收集 ' +
      state.stamps.filter(Boolean).length +
      ' / ' +
      streetCorners.length +
      '</strong></div>',
    'atlas scrapbook',
    'map'
  );
  atlasTabs('corners');
}
function homeMap() {
  const streets = districts
    .map((d, i) => {
      const row = people
        .slice(i * 4, i * 4 + 4)
        .map((p, k) => {
          const id = i * 4 + k,
            a = addresses[id],
            b = relation(p);
          const status = b.friend ? '去做客' : '好感 ' + b.score + '/' + friendAt;
          return (
            '<button class="housePin ' +
            (b.friend ? 'unlocked' : '') +
            '" data-act="knock:' +
            id +
            '" aria-label="' +
            p.name +
            '的家，' +
            a.street +
            a.number +
            '号，' +
            status +
            '">' +
            '<div><img class="roof" alt="' +
            a.title +
            '" src="' +
            landmarkPicture(10 + id) +
            '"><img class="host" alt="" src="' +
            portrait(p) +
            '"><i class="houseStatus"></i></div>' +
            '<span><b>' +
            p.name +
            ' <small>' +
            p.id +
            '</small></b><em>' +
            a.number +
            ' 号 · ' +
            a.title +
            '</em><strong>' +
            icon(b.friend ? 'house' : 'lock', 14) +
            status +
            '</strong></span></button>'
          );
        })
        .join('');
      return '<section class="houseRow g' + i + '"><h3>' + d.street + '</h3>' + row + '</section>';
    })
    .join('');
  const count = people.filter((p) => relation(p).friend).length;
  dialog(
    '小镇地图',
    '<div class="addressGrid">' +
      streets +
      '</div><div class="atlasFoot"><span id="mapNote">聊天 +1，送礼 +2。好感满 ' +
      friendAt +
      ' 点就能进屋。</span><button data-act="book">' +
      icon('book', 20) +
      '居民手册 <strong>朋友 ' +
      count +
      ' / 16</strong></button></div>',
    'atlas homes',
    'map'
  );
  atlasTabs('homes');
  refreshScheduleView(true);
}
function mapMenu() {
  const point = (x, y) => `left:${(x * 100) / atlasWidth}%;top:${(y * 100) / atlasHeight}%;`;
  const sites = atlasSites
    .map(([x, y, w], i) => {
      const title = destinations[i][0];
      return `<button type="button" class="landmark site${i}" style="${point(x, y)}--w:${(w * 100) / atlasWidth}%;" data-act="travel:${i}" aria-label="${title}"><img src="${landmarkPicture(i === 10 ? 26 : i)}" alt="${title}缩略图" draggable="false"><span>${title}</span></button>`;
    })
    .join('');
  const rooftops = addresses
    .map((a, i) => {
      const [u, v] = atlasPosition(a.x, a.z);
      return `<button type="button" class="roofMarker" data-act="knock:${i}" aria-label="拜访${people[i].name}的家" style="${point(u, v - 19)}"><img src="${landmarkPicture(10 + i)}" alt="" draggable="false"></button>`;
    })
    .join('');
  const captions = districts
    .map((d, i) => {
      const [u, v] = [
        [98, 98],
        [103, 365],
        [1442, 342],
        [1308, 94],
      ][i];
      return `<span class="streetName g${i}" style="${point(u, v)}">${d.street}</span>`;
    })
    .join('');
  const art = illustratedMap() + sites + rooftops + captions;
  const faces = people
    .map(
      (p, i) =>
        `<button type="button" class="dot resident g${p.group}" data-act="meet:${i}">
     <i class="tether"></i><img src="${portrait(p)}" alt="" draggable="false"><b>${p.name} · ${p.id}<small></small></b>
     <span class="where"></span></button>`
    )
    .join('');
  const here = '<div aria-label="我的位置" class="youAreHere"><span>我</span></div>';
  const known = people.filter((p) => state.bonds[p.id]?.visits).length;
  const label = icon('book', 20) + ' 居民手册 <strong>已认识 ' + known + ' / 16</strong>';
  dialog(
    '小镇地图',
    '<div class="mapview">' +
      art +
      here +
      faces +
      '</div><div class="atlasFoot"><span id="mapNote" aria-live="polite"></span><button data-act="book">' +
      label +
      '</button></div>',
    'atlas',
    'map'
  );
  atlasTabs('map');
  $('.atlas header').insertAdjacentHTML('beforeend', '<div class="liveTime"></div>');
  const view = $('.mapview');
  view.querySelectorAll('button').forEach((node) => {
    const on = () => {
      view.selected = node.dataset.act;
      refreshScheduleView(true);
    };
    const off = () => {
      view.selected = null;
      refreshScheduleView(true);
    };
    node.addEventListener('pointerenter', on);
    node.addEventListener('focus', on);
    node.addEventListener('pointerleave', off);
    node.addEventListener('blur', off);
  });
  placeAtlasMarker();
}

// 用实际标签和头像的边界微调指针，地图旋转或缩小时也不遮住地名。
function placeAtlasMarker() {
  const view = $('.mapview');
  if (!view) return;
  const marker = view.querySelector('.youAreHere');
  let [u, v] = atlasPosition(state.x, state.z);
  const roomSlot = mode === 'venue' ? 6 + home.index : { room: 0, bakery: 4, lookout: 5 }[mode];
  if (roomSlot != null) [u, v] = atlasSites[roomSlot];
  if (mode === 'guest') {
    const a = addresses[home.ownerIndex];
    [u, v] = atlasPosition(a.x, a.z);
  }
  const map = view.getBoundingClientRect();
  const w = marker.offsetWidth / 2 + 4,
    h = marker.offsetHeight + 4;
  const obstacles = Array.from(
    view.querySelectorAll('.landmark span,.landmark img,.roofMarker img,.streetName'),
    (el) => el.getBoundingClientRect()
  );
  const x = map.left + (u / atlasWidth) * map.width,
    y = map.top + (v / atlasHeight) * map.height;
  // 先试真实位置，再从近到远找相邻的留白。
  for (let r = 0; r < map.width; r += 5) {
    for (let i = 0; i < 12; i++) {
      const a = clamp(x + r * Math.cos((i * PI) / 6), map.left + w, map.right - w);
      const b = clamp(y + r * Math.sin((i * PI) / 6), map.top + h, map.bottom - 10);
      if (obstacles.some((o) => a + w > o.left && a - w < o.right && b + 8 > o.top && b - h < o.bottom))
        continue;
      marker.style.left = ((a - map.left) * 100) / map.width + '%';
      marker.style.top = ((b - map.top) * 100) / map.height + '%';
      refreshScheduleView(true);
      return;
    }
  }
}

// 地图打开时复用头像节点。原点用细线指向真实坐标，相邻的头像只在必要时错开。
function refreshScheduleView(force = false) {
  const view = $('.mapview'),
    bookList = $('.booklist');
  const homes = $('.addressGrid');
  const panel = view || bookList || homes;
  if (!panel || (!force && Math.abs(state.minutes - panel.lastTick) < 0.102)) return;
  panel.lastTick = state.minutes;
  if (homes) {
    homes.querySelectorAll('.houseStatus').forEach((badge, i) => {
      const v = play.residents[i].visit,
        atHome = v.inside === 'home';
      const status = atHome ? '在家' : v.moving && v.key === 'home' ? '回家中' : '外出';
      if (badge.textContent !== status) {
        badge.textContent = status;
        badge.classList.toggle('atHome', atHome);
        const button = badge.closest('button');
        button.dataset.label ??= button.getAttribute('aria-label');
        button.setAttribute('aria-label', button.dataset.label + '，' + status);
      }
    });
    return;
  }
  if (bookList) {
    bookList.querySelectorAll('button[data-act^="meet:"]').forEach((btn, i) => {
      const visit = play.residents[i].visit;
      const label = btn.querySelector('i span');
      if (label.textContent !== visit.status) label.textContent = visit.status;
      btn.title = visit.moving ? visit.activity : visit.place + ' · ' + visit.activity;
    });
    return;
  }
  const pins = mapResidents(play.residents);
  const hour = wholeHour(state.minutes),
    night = hour >= 19 || hour < 6;
  const away = pins.filter((r) => !r.home).length;
  const timer = $('.liveTime');
  const badge = clockText(state.minutes) + (state.paused ? ' Ⅱ' : '');
  const key = badge + '-' + away;
  if (timer.dataset.key !== key) {
    timer.dataset.key = key;
    timer.innerHTML =
      icon(night ? 'moon' : 'sun', 17) +
      badge +
      '<span>' +
      (away ? away + ' 人在外' : '大家都回家了') +
      '</span>';
    timer.classList.toggle('night', night);
    view.classList.toggle('night', night);
  }
  const [type, n] = (view.selected || '').split(':');
  const note = el('mapNote');
  let line = '点地标立即传送，点头像找人';
  if (type === 'travel') line = '点击传送 · ' + atlasSites[n][3];
  if (type === 'knock')
    line =
      addresses[n].street +
      ' · ' +
      people[n].name +
      '的家　' +
      (pins[n].home ? '在家' : '外出中') +
      ' · ' +
      (relation(people[n]).friend ? '去做客' : '好感 ' + relation(people[n]).score + ' / ' + friendAt);
  if (type === 'meet') {
    const pin = pins[n];
    line =
      (pin.moving ? pin.activity : pin.area + ' · ' + pin.activity) +
      '　' +
      (relation(people[n]).friend ? '朋友' : '好感 ' + relation(people[n]).score + ' / ' + friendAt);
  }
  if (note.textContent !== line) note.textContent = line;

  const map = view.getBoundingClientRect(),
    width = view.clientWidth,
    height = view.clientHeight,
    sx = map.width / width,
    sy = map.height / height;
  if (!(sx > 0 && sy > 0)) return;
  function bounds(o, shrink = 1) {
    const r = o.getBoundingClientRect();
    return {
      x: (r.left + r.width / 2 - map.left) / sx,
      y: (r.top + r.height / 2 - map.top) / sy,
      w: (r.width * shrink) / (sx * 2),
      h: (r.height * shrink) / (sy * 2),
    };
  }
  const blocks = Array.from(view.querySelectorAll('.landmark span,.streetName,.youAreHere'), (o) =>
    bounds(o)
  );
  for (const img of view.querySelectorAll('.landmark img,.roofMarker img')) blocks.push(bounds(img, 0.69));
  const faces = view.querySelectorAll('.resident');
  const radius = faces[0].offsetWidth / 2;
  const margin = radius + 3;
  const free = (x, y) =>
    !blocks.some((b) => Math.abs(b.x - x) < b.w + radius + 1 && Math.abs(b.y - y) < b.h + radius + 2);
  // 手指或指针正在点选时优先排该头像，不让相邻图标抢走点击。
  if (type === 'meet') pins.unshift(pins.splice(Number(n), 1)[0]);
  for (const pin of pins) {
    const { index: i, x: u, y: v, home, moving } = pin;
    const face = faces[i],
      tx = (u / atlasWidth) * width,
      ty = (v / atlasHeight) * height;
    let x = tx,
      y = ty,
      best = Infinity;
    const consider = (px, py) => {
      const a = clamp(px, margin, width - margin);
      const b = clamp(py, margin, height - margin - 2);
      const dx = a - tx,
        dy = b - ty;
      const drift = face.offsetPin ? Math.hypot(dx - face.offsetPin.x, dy - face.offsetPin.y) : 0;
      const score =
        Math.hypot(dx, dy) + Math.min(drift * 0.52, radius * 0.78) + (home && dy < 0 ? radius : 0);
      if (score < best && free(a, b)) {
        best = score;
        x = a;
        y = b;
      }
    };
    if (face.offsetPin) {
      consider(tx + face.offsetPin.x, ty + face.offsetPin.y);
      // 指向被挤开的头像时，保留它原来的偏移，避免指针刚移上去它就跳开。
      if (type === 'meet' && i === Number(n) && Number.isFinite(best)) best = -1;
    }
    for (let ring = 0; ring <= 12; ring++) {
      const r = ring * radius * 0.52;
      if (r > best + 1) break;
      const count = ring ? 24 : 1;
      for (let j = 0; j < count; j++) {
        const angle = (j * TAU) / count + Math.PI / 2;
        consider(tx + Math.cos(angle) * r, ty + Math.sin(angle) * r);
      }
    }
    blocks.push({ x, y, w: radius + 1, h: radius + 1 });
    face.offsetPin = { x: x - tx, y: y - ty };
    face.style.left = x + 'px';
    face.style.top = y + 'px';
    const tether = face.querySelector('.tether');
    const len = Math.hypot(tx - x, ty - y);
    tether.hidden = len < radius + 3;
    tether.style.width = len + 'px';
    tether.style.transform = 'rotate(' + Math.atan2(ty - y, tx - x) + 'rad)';
    const mode = home ? 'home' : moving ? 'walk' : 'busy';
    if (face.dataset.mode !== mode) {
      face.dataset.mode = mode;
      face.classList.toggle('outside', !home);
      face.querySelector('.where').innerHTML =
        mode === 'home' ? icon('moon', 12) : mode === 'walk' ? icon('steps', 11) : '';
    }
    const label = pin.moving ? pin.activity : pin.area + ' · ' + pin.activity;
    const small = face.querySelector('small');
    if (small.textContent !== label) {
      small.textContent = label;
      face.setAttribute('aria-label', '寻找' + people[i].name + ' ' + people[i].id + '，' + label);
    }
    face.classList.toggle('leftTip', x < 128);
    face.classList.toggle('rightTip', x > width - 128);
    face.classList.toggle('below', y < 88);
  }
}
