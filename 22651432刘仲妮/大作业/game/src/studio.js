// 画坊。手绘使用固定的画布坐标系，在画架、室外陈列与家中画框间共享。
// 每条笔迹只含颜色、笔宽和点坐标，存档不写入大张位图。
function paintRiver(canvas, sky, lines) {
  const ctx = canvas.getContext('2d');
  const [top, bottom, water, far, near, orb] = [
    ['#88cedc', '#ffeab5', '#53b8c4', '#85af9c', '#328780', '#fff3a1'],
    ['#fb8970', '#ffcf83', '#df7673', '#aa6271', '#793c63', '#fff3b4'],
    ['#242853', '#7766a3', '#355e94', '#4c4879', '#233962', '#fff3cc'],
  ][sky];
  const skyColor = ctx.createLinearGradient(0, 0, 0, 380);
  skyColor.addColorStop(0, top);
  skyColor.addColorStop(1, bottom);
  ctx.fillStyle = skyColor;
  ctx.fillRect(0, 0, 900, 600);
  function poly(c, coords) {
    ctx.fillStyle = c;
    ctx.beginPath();
    ctx.moveTo(...coords[0]);
    coords.slice(1).forEach((a) => ctx.lineTo(...a));
    ctx.closePath();
    ctx.fill();
  }
  ctx.fillStyle = orb;
  ctx.beginPath();
  ctx.arc(671, 156, sky === 2 ? 63 : 81, 0, TAU);
  ctx.fill();
  const rand = rng(4811);
  if (sky === 2)
    for (let j = 0; j < 65; j++) {
      const x = rand() * 900,
        y = rand() * 259,
        r = rand() * 4.7 + 1;
      poly('#fff5d6', [
        [x - r, y],
        [x, y - r * 2],
        [x + r, y],
        [x, y + 2 * r],
      ]);
    }
  else
    for (let j = 0; j < 7; j++) {
      const x = rand() * 901,
        y = 157 * rand() + 61;
      poly('#fff0cfad', [
        [x - 84, y],
        [x - 23, y - 11],
        [x + 34, y - 8],
        [x + 76, y],
      ]);
    }
  poly(far, [
    [0, 321],
    [143, 155],
    [236, 243],
    [402, 99],
    [576, 267],
    [779, 150],
    [900, 221],
    [900, 387],
    [0, 387],
  ]);
  poly('#fff6df9c', [
    [344, 151],
    [402, 99],
    [472, 166],
    [412, 139],
    [403, 151],
    [392, 133],
  ]);
  poly(near, [
    [0, 174],
    [93, 206],
    [245, 321],
    [344, 291],
    [457, 362],
    [596, 349],
    [763, 262],
    [900, 192],
    [900, 390],
    [0, 390],
  ]);
  for (let j = 0; j < 42; j++) {
    const x = rand() * 900,
      h = 23 + Math.abs(x - 470) * 0.19 + rand() * 58;
    poly(near, [
      [x - 27, 380],
      [x, 380 - h],
      [x + 31, 381],
    ]);
  }
  ctx.fillStyle = water;
  ctx.fillRect(0, 378, 900, 222);
  for (let j = 0; j < 92; j++) {
    const x = rand() * 900,
      y = rand() * 215 + 381;
    ctx.fillStyle = j % 2 ? '#ffffd650' : '#214a6c3a';
    ctx.fillRect(x, y, 18 + rand() * 96, 2 + rand() * 5);
  }
  for (let j = 0; j < 11; j++) {
    const r = 89 - j * 5 + rand() * 29;
    ctx.fillStyle = '#ffe5aca8';
    ctx.fillRect(673 - r + rand() * 25, 393 + j * 19, r * 1.809, 6);
  }
  poly('#6a3641', [
    [215, 463],
    [464, 463],
    [423, 501],
    [248, 501],
  ]);
  poly('#fff1ce', [
    [344, 215],
    [344, 448],
    [225, 448],
  ]);
  poly('#ffac56', [
    [357, 273],
    [357, 450],
    [448, 450],
  ]);
  for (const [color, size, ...pts] of lines) {
    ctx.strokeStyle = brushColors[color];
    ctx.lineCap = ctx.lineJoin = 'round';
    ctx.lineWidth = size;
    ctx.beginPath();
    ctx.moveTo(pts[0], pts[1]);
    ctx.lineTo(pts[0] + 0.01, pts[1]);
    for (let j = 2; j < pts.length; j += 2) ctx.lineTo(pts[j], pts[j + 1]);
    ctx.stroke();
  }
}
function picturePlane(parent, x, y, z, w, h, art) {
  const canvas = document.createElement('canvas');
  canvas.width = 900;
  canvas.height = 600;
  const texture = new T.CanvasTexture(canvas);
  texture.colorSpace = T.SRGBColorSpace;
  texture.anisotropy = 4;
  const mat = unlit('white');
  mat.map = texture;
  mat.userData.ownMap = true;
  const plane = solid(
    parent,
    geom('panel', () => new T.PlaneGeometry()),
    mat,
    x,
    y,
    z,
    w,
    h
  );
  plane.castShadow = plane.receiveShadow = false;
  const draw = ({ sky, strokes }) => {
    paintRiver(canvas, sky, strokes);
    texture.needsUpdate = true;
  };
  draw(art);
  return draw;
}
function paintingEditor(sky, onFinish) {
  let strokes = state.trips.strokes.map((a) => a.slice()),
    pen = 0,
    size = 13,
    pointer = null;
  dialog(
    '河畔写生',
    '<canvas id="artPaper" width="900" height="600" aria-label="按住鼠标或用手指在画布上绘画"></canvas><div class="artPalette"></div>' +
      '<div class="artActions"><button id="undoMark">撤销</button><button id="clearMarks">清空笔迹</button><button id="keepArt">画好了</button></div>',
    'painting',
    'edit'
  );
  const paper = el('artPaper'),
    names = ['米白', '金黄', '日橙', '莓红', '紫藤', '湖绿', '深蓝', '栗棕'];
  const refresh = () => {
    paintRiver(paper, sky, strokes);
    el('undoMark').disabled = el('clearMarks').disabled = !strokes.length;
  };
  const colors = $('.artPalette');
  for (let i = 0; i < brushColors.length + 3; i++) {
    const choice = document.createElement('button'),
      width = [5, 13, 28][i - 8];
    const label = i < 8 ? names[i] : ['细笔', '中笔', '粗笔'][i - 8];
    choice.setAttribute('aria-label', label);
    choice.title = label;
    choice.className = i < 8 ? 'pigment' : 'brushSize';
    if (i < 8) choice.style.background = brushColors[i];
    else choice.innerHTML = '<i style="width:' + (4 + width * 0.529) + 'px"></i>';
    choice.setAttribute('aria-pressed', i === pen || width === size);
    choice.onclick = () => {
      for (const other of colors.querySelectorAll('.' + choice.className))
        other.setAttribute('aria-pressed', other === choice);
      if (i < 8) pen = i;
      else size = width;
    };
    colors.appendChild(choice);
  }
  const point = (e) => {
    const r = paper.getBoundingClientRect(),
      line = strokes.at(-1);
    const x = Math.round(clamp(((e.clientX - r.left) * 900) / r.width, 0, 900)),
      y = Math.round(clamp(((e.clientY - r.top) * 600) / r.height, 0, 600));
    if (line.length > 2 && Math.hypot(x - line.at(-2), y - line.at(-1)) < 2.7) return;
    if (line.length >= 602) {
      // 长笔画抽样，保留起笔位置和最新线段。
      const compact = line.slice(0, 2);
      for (let k = 2; k < line.length; k += 4) compact.push(line[k], line[k + 1]);
      strokes[strokes.length - 1] = compact;
    }
    strokes.at(-1).push(x, y);
    refresh();
  };
  paper.onpointerdown = (e) => {
    if (pointer != null || e.button !== 0) return;
    if (strokes.length >= 100) {
      el('undoMark').textContent = '已满 · 撤销';
      return;
    }
    pointer = e.pointerId;
    paper.setPointerCapture(pointer);
    strokes.push([pen, size]);
    point(e);
  };
  paper.onpointermove = (e) => {
    if (pointer === e.pointerId) point(e);
  };
  paper.onlostpointercapture =
    paper.onpointercancel =
    paper.onpointerup =
      (e) => {
        if (e.pointerId === pointer) pointer = null;
      };
  el('undoMark').onclick = () => {
    pointer = null;
    strokes.pop();
    el('undoMark').textContent = '撤销';
    refresh();
  };
  el('clearMarks').onclick = () => {
    pointer = null;
    strokes = [];
    el('undoMark').textContent = '撤销';
    refresh();
  };
  el('keepArt').onclick = () => {
    state.trips.strokes = strokes;
    state.excursions[2] = sky;
    save();
    closeDialog();
    onFinish();
    chime(440, 554, 659);
    toast('画作已留在画架上，点「装裱」就能挂回自己家。', 2900);
  };
  refresh();
}
function artHall({ root, shell, block, station, selected, choices }) {
  const cream = '#fff2ce',
    wood = '#965332',
    gold = '#f3b94b',
    blue = '#377e89',
    red = '#d8543d';
  hallBase(shell, 2);
  const supply = station('选风景', 'sun', -4.563, 0.432, () =>
    choices('调色台', '挑一个时段的河景。已经画好的笔迹会保留。')
  );
  const easel = station('画几笔', 'edit', -0.15, 0.552, () => paintingEditor(selected(), refresh));
  const frames = station('装裱', 'house', 4.891, 0.448, showcase);
  const glass = unlit('#b5e6ef'),
    water = unlit('#59b4b8');
  // 大幅河景窗和蓝色百叶，两侧是画具和作品墙。
  const win = group(shell, -2.396, 2.932, -4.091);
  box(win, blue, 0, 0, 0, 8.89, 3.617, 0.215);
  box(win, glass, 0, 0, 0.135, 8.514, 3.32, 0.045);
  box(win, water, 0, -1.102, 0.181, 8.514, 1.206, 0.036);
  disc(win, unlit('#fff7cb'), -2.16, 0.759, 0.194, 0.522, 0.081);
  for (let j = -4; j <= 4; j++)
    ball(win, '#81ad66', j * 0.922, -0.373, 0.232, 0.574, 0.435 + 0.231 * Math.sin(1.677 * j), 0.092);
  for (let j = -3; j <= 3; j++) box(win, cream, j * 1.433, 0, 0.356, 0.106, 3.4, 0.106);
  box(win, cream, 0, 0.209, 0.363, 8.566, 0.093, 0.115);
  box(win, wood, 0, -1.765, 0.239, 9.114, 0.127, 0.576);
  for (let j = -8; j <= 8; j++) {
    const x = j * 0.543,
      c = j % 2 ? cream : red;
    box(win, c, x, 1.979, 0.474, 0.548, 0.105, 1.31).rotation.x = 0.42;
    ball(win, c, x, 1.641, 1.074, 0.293, 0.229, 0.094, 1);
  }
  for (let s of [-1, 1]) creeper(win, s * 4.026, 1.735, 1.095, 1.031, 9);
  for (let k = 0; k < 3; k++) {
    const x = -5.683 + 1.107 * k;
    bouquet(shell, x, 1.233, -3.756, 0.815, k % 2 ? blue : '#df784e');
  }
  // 横向画具架、调色桌和成排瓶罐。
  const rack = group(supply, -7.249, 0, -0.017);
  rack.rotation.y = PI / 2;
  for (let s of [-1, 1]) box(rack, wood, s * 2.979, 1.978, 0, 0.144, 3.998, 0.795);
  for (let row = 0; row < 4; row++) {
    const y = 0.523 + row * 0.958;
    box(rack, wood, 0, y, 0, 6, 0.13, 0.826);
    for (let k = 0; k < 9; k++) {
      const x = k * 0.652 - 2.612;
      tube(rack, brushColors[(k + 2 * row) % 8], x, y + 0.328, 0, 0.229, 0.219, 0.509, 9);
      tube(rack, cream, x, y + 0.589, 0, 0.244, 0.245, 0.077);
      box(rack, cream, x, y + 0.344, 0.221, 0.285, 0.136, 0.037);
    }
  }
  block(-7.22, 0, 1.02, 6.137);
  const counter = hallTable(supply, -4.831, -1.218, 3.432, 1.91);
  block(-4.831, -1.218, 3.432, 1.91);
  function brushes(g, x, y, z) {
    const cup = group(g, x, y, z);
    tube(cup, blue, 0, 0.31, 0, 0.329, 0.239, 0.636);
    tube(cup, cream, 0, 0.54, 0, 0.348, 0.339, 0.071);
    for (let j = -2; j <= 2; j++) {
      const b = group(cup, j * 0.054, 0.328, j * 0.061);
      b.rotation.z = -j * 0.214;
      tube(b, wood, 0, 0.468, 0, 0.033, 0.044, 0.986);
      tube(b, gold, 0, 0.974, 0, 0.067, 0.049, 0.146);
      ball(b, brushColors[2 + j + 1], 0, 1.173, 0, 0.088, 0.172, 0.089);
    }
  }
  brushes(counter, -1.067, 1.073, -0.421);
  const palette = group(counter, 0.24, 1.204, 0.183);
  palette.rotation.x = 0.146;
  tube(palette, '#ffd59a', 0, 0, 0, 0.952, 0.954, 0.093, 14).scale.z *= 0.632;
  for (let j = 0; j < 8; j++) {
    const a = 0.139 + (TAU * j) / 8;
    ball(palette, brushColors[j], 0.678 * Math.sin(a), 0.074, 0.357 * Math.cos(a), 0.142, 0.071, 0.121, 1);
  }
  disc(palette, wood, -0.26, 0.061, 0, 0.104, 0.033).rotation.x = 0;
  for (let k = 0; k < 3; k++) {
    const c = group(counter, 1.26, 1.262, 0.607 - 0.516 * k);
    tube(c, brushColors[2 + k], 0, 0, 0, 0.237, 0.221, 0.352);
    tube(c, cream, 0, 0.181, 0, 0.244, 0.231, 0.056);
  }
  // 画架与可重绘画布。
  roundCarpet(shell, 0.038, 0.163, 2.858, ['#307683', cream, gold, '#7caeb0']);
  const stand = group(easel, 0, 0, -1.814);
  for (let s of [-1, 1])
    rod(stand, wood, [1.754 * s, 0, 0.428], [0.723 * s, 4.179, -0.189], 0.159, 0.166, 6, true);
  box(stand, wood, 0, 2.353, -0.151, 0.206, 4.681, 0.235);
  box(stand, wood, 0, 2.698, 0.223, 4.739, 3.215, 0.194);
  box(stand, cream, 0, 2.698, 0.34, 4.531, 3.105, 0.071);
  const current = () => ({ sky: selected(), strokes: state.trips.strokes });
  const draw = picturePlane(stand, 0, 2.698, 0.391, 4.361, 2.906, current());
  box(stand, wood, 0, 1.018, 0.393, 5.021, 0.176, 0.615);
  box(stand, gold, 0, 4.293, 0.357, 0.887, 0.207, 0.199);
  brushes(stand, 1.951, 1.135, 0.62);
  block(0, -1.719, 4.953, 1.229);
  // 画廊的第一幅画展示最近一次装裱的版本。
  const gallery = group(frames, 4.837, 0, -4.019);
  boardFace(gallery, 0, 4.264, 0, 3.564, 0.924, [['河畔画坊', 0.5, 0.576]], blue);
  function frame(x, y, size, art) {
    box(gallery, wood, x, y, 0.069, size + 0.236, size / 1.5 + 0.258, 0.184);
    box(gallery, cream, x, y, 0.137, size + 0.167, size / 1.5 + 0.166, 0.09);
    return picturePlane(gallery, x, y, 0.206, size, size / 1.5, art);
  }
  const galleryDraw = frame(-0.958, 2.439, 2.763, state.trips.framed || { sky: 2, strokes: [] });
  for (let k = 0; k < 2; k++) frame(1.624, 1.886 + 1.224 * k, 1.441, { sky: k, strokes: [] });
  const frameDesk = hallTable(frames, 4.904, -1.729, 3.976, 1.97);
  block(4.904, -1.729, 3.976, 1.97);
  for (let j = -2; j <= 2; j++) {
    const x = j * 0.611;
    box(frameDesk, wood, x, 1.419, -0.162, 0.139, 0.701, 0.139);
    box(frameDesk, j % 2 ? cream : '#c3835d', x, 1.306, 0.333, 0.537, 0.183, 1.477).rotation.x = -0.114;
  }
  box(frameDesk, blue, 0, 1.67, -0.361, 3.319, 0.199, 1.136);
  box(frameDesk, cream, 0, 1.802, -0.361, 3.426, 0.075, 1.115);
  for (const s of [-1, 1]) bouquet(frameDesk, 1.493 * s, 1.843, -0.268, 0.862, s < 0 ? red : blue);
  for (const s of [-1, 1]) {
    const basket = group(shell, 5.236 * s, 0, 2.578);
    tube(basket, wood, 0, 0.469, 0, 0.713, 0.562, 0.943);
    for (let k = 0; k < 3; k++)
      tube(basket, gold, 0, 0.19 + 0.326 * k, 0, 0.608 + 0.067 * k, 0.6 + 0.067 * k, 0.063);
    for (let j = -2; j <= 2; j++) {
      const roll = group(basket, 0.223 * j, 0.785, (j % 2) * 0.216);
      roll.rotation.z = -0.263 * j;
      tube(roll, j % 2 ? '#fdf0c1' : '#ffe3b4', 0, 0.398, 0, 0.139, 0.139, 1.261 + j * 0.115);
      tube(roll, red, 0, 0.369, 0, 0.147, 0.147, 0.101);
    }
    block(5.236 * s, 2.578, 1.666, 1.429);
    hallLamp(shell, s * 3.348, 3.867, -1.028, red, 0.92);
  }
  const refresh = () => draw(current());
  function showcase() {
    sharedMoment('art');
    state.trips.framed = { sky: selected(), strokes: cleanStrokes(state.trips.strokes) };
    save();
    galleryDraw(state.trips.framed);
    chime(523, 659, 784, 1046);
    toast('已装裱！画坊和自己家床边的墙上各挂了一幅。', 3150);
  }
  for (let o of [supply, easel, frames]) fuse(o);
  return {
    choose() {
      refresh();
      toast('底画换好了，来画几笔吧。');
    },
    sky() {
      tint(glass.color, '#a3dfe9', '#394a70', '#ffb28a');
      tint(water.color, '#61c5d1', '#376489', '#da8977');
    },
  };
}
