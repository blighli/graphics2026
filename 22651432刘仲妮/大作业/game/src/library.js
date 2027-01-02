const shelfStories = [
  [
    '邮筒里有一封没写地址的信，里面只有一片枫叶。青葵把它夹在了书的第一页。',
    '第二年秋天，书页间多了一枚小小的翅果。她拿到窗前，翅果就转着圈飞走了。',
    '第三年，小满从河对岸捎来一张画。画上有棵刚发芽的小枫树，旁边写着「来信收到」。',
  ],
  [
    '旧钟总慢三分钟。知远带着一把小扳手，爬了八十级台阶，准备去校准它。',
    '他刚伸手去拨分针，就看见桥上有个孩子在跑。等那孩子跳上最后一班船，钟才响起来。',
    '知远收起了扳手，在维修簿上添了一行小字。「这三分钟就留给赶船的人吧。」',
  ],
  [
    '小满说，月亮有个口袋，装着没来得及说出的愿望。她往里塞了一句话，谁也没告诉。',
    '月圆那晚，河水把口袋里的星星一颗颗送回岸上。有一颗停在她鞋尖，一闪一闪。',
    '「明天还一起散步吗？」小满终于说出了口。桥下立刻传来栗子的声音，「好呀，明天也在这儿等你！」',
  ],
];
// 森林书屋。书架、阅读桌与壁炉有各自的碰撞范围和停步点。
function libraryHall({ root, shell, actor, block, station, selected, choices, d }) {
  const wood = '#8e5031',
    cream = '#fff1c7',
    brass = '#f9bd53',
    dark = '#5b3629',
    green = '#287369';
  const covers = ['#ac4646', '#e1a540', '#3e8083', '#778bc1', '#99af69', '#e88f63', '#90658d'];
  const glass = unlit('#a8ded8'),
    globe = unlit('#fff4b3');
  const rand = rng(408);
  hallBase(shell, 0);
  const shelf = station('选书', 'book', -4.142, -0.832, () =>
    choices('林间书架', '挑一本放到阅读桌上。读完最后一页，就能收藏它的书签。')
  );
  const desk = station('读故事', 'edit', 0, 0.593, readBook);
  const hearth = station('添柴', 'sun', 4.917, -0.504, stoke);
  function caseOfBooks(x, z, angle, width) {
    const g = group(shelf, x, 0, z);
    g.rotation.y = angle;
    box(g, dark, 0, 2.354, -0.385, width, 4.711, 0.161);
    for (const s of [-1, 1]) box(g, wood, (s * width) / 2, 2.35, 0, 0.146, 4.697, 0.986);
    for (let row = 0; row <= 5; row++) {
      const y = 0.267 + row * 0.856;
      box(g, wood, 0, y, 0, width + 0.136, 0.132, 1.056);
      box(g, '#ce864a', 0, y + 0.044, 0.518, width + 0.132, 0.061, 0.04);
      if (row === 5) break;
      const n = Math.floor(width / 0.221) - 1;
      for (let k = 0; k < n; k++) {
        const bx = (k - (n - 1) * 0.5) * 0.221,
          h = 0.368 + rand() * 0.321;
        if (row === 2 && k < 4) {
          box(g, covers[k], -width * 0.5 + 0.572, y + 0.146 + k * 0.146, 0.078, 0.796, 0.126, 0.553);
          box(g, cream, -width * 0.5 + 0.562, y + 0.146 + k * 0.146, 0.357, 0.692, 0.081, 0.013);
        } else {
          box(g, covers[Math.floor(rand() * covers.length)], bx, y + 0.065 + h / 2, 0.073, 0.206, h, 0.589);
          for (const offset of [0.157, 0.066 + h - 0.089])
            box(g, k % 2 ? cream : brass, bx, y + offset, 0.375, 0.147, 0.03, 0.018);
        }
      }
    }
    box(g, wood, 0, 4.727, 0, width + 0.339, 0.19, 1.143);
    box(g, brass, 0, 4.581, 0.565, width + 0.127, 0.051, 0.048);
  }
  for (let j = 0; j < 2; j++) caseOfBooks(-6.021 + 2.733 * j, -3.587, 0, 2.591);
  for (let j = 0; j < 2; j++) caseOfBooks(-6.992, -1.331 + j * 2.928, PI / 2, 2.719);
  block(-4.615, -3.502, 5.744, 1.137);
  block(-6.938, 0.12, 1.28, 5.96);
  const ladder = group(shelf, -4.462, 0, -1.644);
  ladder.rotation.x = -0.299;
  for (const s of [-1, 1]) box(ladder, '#eaac6b', 0.508 * s, 2.151, 0, 0.121, 4.533, 0.156);
  for (let j = 0; j < 8; j++) box(ladder, '#ffc880', 0, 0.38 + j * 0.514, 0, 1.097, 0.102, 0.218);
  block(-4.463, -2.193, 1.215, 1.55);
  creeper(shelf, -6.73, 4.871, -2.856, 1.074, 10);
  for (let k = 0; k < 2; k++) bouquet(shelf, -3.182 + k * 0.555, 4.867, -3.441, 0.735, green);
  // 圆窗、松林剪影、窗下坐榻
  const win = group(shell, 0.143, 3.07, -4.048);
  disc(win, wood, 0, 0, 0, 1.718, 0.209, 40);
  disc(win, glass, 0, 0, 0.139, 1.56, 0.089, 40);
  disc(win, globe, 0.708, 0.613, 0.202, 0.348, 0.037, 20);
  for (let j = -2; j <= 2; j++) {
    const tree = group(win, 0.493 * j, -1.189 + Math.abs(j) * 0.128, 0.228);
    tree.scale.set(0.31, 0.38 + (j % 2) * 0.079, 0.018);
    pine(tree, 0, 0, 1.13);
  }
  ring(win, brass, 0, 0, 0.253, 1.554, 0.068, 40);
  box(win, cream, 0, 0, 0.288, 3.073, 0.081, 0.053);
  box(win, cream, 0, 0, 0.288, 0.081, 3.066, 0.053);
  for (const s of [-1, 1]) creeper(win, s * 1.541, 0.727, 0.37, 0.76, 8);
  box(shell, wood, 0.116, 0.394, -3.38, 3.982, 0.862, 1.34);
  box(shell, '#78ad89', 0.116, 0.888, -3.368, 4.094, 0.271, 1.388);
  for (const s of [-1, 1])
    box(
      shell,
      s < 0 ? '#f19b5e' : brass,
      0.116 + s * 1.2,
      1.222,
      -3.58,
      0.75,
      0.691,
      0.46,
      0.174 * s
    ).rotation.x = -0.22;
  block(0.116, -3.381, 4.073, 1.322);
  roundCarpet(shell, 0, 0.426, 3.032, ['#184e51', brass, cream, green]);
  const table = hallTable(desk, 0, -1.197, 3.754, 1.644, 1.087);
  block(0, -1.197, 3.75, 1.645);
  box(table, green, 0, 1.092, 0, 1.973, 0.021, 1.655);
  for (let k = 0; k < 3; k++) {
    const book = group(table, -1.36, 1.177 + k * 0.139, -0.1);
    book.rotation.y = 0.18 * k;
    box(book, covers[k], 0, 0, 0, 0.678, 0.136, 0.837);
    box(book, cream, 0, 0, 0.01, 0.622, 0.092, 0.837);
  }
  bouquet(table, 1.363, 1.104, -0.346, 0.688, '#eb9e48');
  tube(table, cream, 1.291, 1.268, 0.366, 0.196, 0.137, 0.341);
  tube(table, wood, 1.291, 1.442, 0.366, 0.173, 0.176, 0.021);
  ring(table, cream, 1.489, 1.301, 0.369, 0.106, 0.028);
  const bookBase = group(root, 0, 1.31, -1.08);
  bookBase.rotation.x = 0.24;
  const cover = unlit(covers[selected()]);
  for (const s of [-1, 1]) {
    const half = group(bookBase, 0.409 * s, 0, 0);
    half.rotation.z = 0.176 * s;
    box(half, cover, 0, -0.114, 0, 0.85, 0.065, 1.104);
    box(half, cream, 0, -0.031, 0, 0.816, 0.134, 1.036);
    for (let k = 0; k < 6; k++)
      box(
        half,
        k === 0 ? wood : '#bf8f61',
        0,
        0.043,
        k * 0.13 - 0.374,
        0.588 - (k === 5 ? 0.203 : 0),
        0.008,
        0.025
      );
  }
  const page = group(root, 0, 1.311, -1.073);
  box(page, cream, 0.401, 0.037, 0, 0.794, 0.021, 1.021);
  let flip = 0,
    heat = 0;
  function readBook() {
    const id = selected(),
      pages = shelfStories[id],
      title = d.options[id];
    function open(n) {
      const last = n === pages.length - 1;
      if (last) sharedMoment('read');
      if (last && !state.trips.read[id]) {
        state.trips.read[id] = true;
        state.excursions[0] = id;
        save();
        chime(523, 659, 784);
      }
      const card =
        '<article class="bookPage"><div>第 ' +
        (n + 1) +
        ' / ' +
        pages.length +
        ' 页</div><p>' +
        pages[n] +
        '</p><small>' +
        (last
          ? '已收藏「' + title + '」书签　' + state.trips.read.filter(Boolean).length + ' / 3'
          : '森林书屋 · 小镇手记') +
        '</small></article>';
      dialog(
        title,
        card +
          '<div class="visitChoices"><button id="prevPage" ' +
          (n ? '' : 'disabled') +
          '>上一页</button><button class="tripSelected" id="nextPage">' +
          (last ? '合上书' : '下一页') +
          '</button></div>',
        'reading',
        'book'
      );
      el('prevPage').onclick = () => open(n - 1);
      el('nextPage').onclick = () => {
        chime(587);
        if (!last) open(n + 1);
        else {
          closeDialog();
          flip = 0.81;
        }
      };
    }
    open(0);
  }
  // 右侧石砌壁炉与木柴、摇椅和地球仪。
  const fire = group(hearth, 4.989, 0, -3.244);
  box(fire, '#a95636', 0, 2.533, -0.278, 3.791, 5.063, 1.167);
  for (let row = 0; row < 5; row++)
    for (let j = -2; j <= 2; j++)
      box(
        fire,
        (row + j) % 2 ? '#c46743' : '#da7f51',
        j * 0.739,
        3.015 + row * 0.432,
        0.321,
        0.707,
        0.414,
        0.137
      );
  box(fire, dark, 0, 1.132, 0.341, 2.578, 2.215, 0.168);
  for (let s of [-1, 1])
    for (let j = 0; j < 5; j++)
      box(fire, j % 2 ? '#edbc8a' : '#ffd997', s * 1.602, j * 0.47 + 0.242, 0.493, 0.715, 0.441, 0.887);
  box(fire, wood, 0, 2.564, 0.414, 4.298, 0.417, 1.474);
  box(fire, '#f9b559', 0, 2.788, 0.424, 4.389, 0.089, 1.489);
  box(fire, '#a1573b', 0, 0.184, 0.856, 4.229, 0.364, 1.534);
  for (let j = 0; j < 3; j++)
    tube(fire, wood, 0, 0.523 + j * 0.116, 0.913 + 0.178 * j, 0.156, 0.156, 1.993, 10).rotation.z = PI / 2;
  boardFace(
    fire,
    0,
    3.826,
    0.445,
    3.436,
    1.401,
    [
      ['森林书屋', 0.389, 0.405],
      ['F O R E S T    B O O K S', 0.775, 0.145],
    ],
    green
  );
  bouquet(fire, -1.596, 2.833, 0.884, 0.772, '#e0a255');
  emblem(fire, 0, 1.461, 3.22, 0.848, 0.705);
  block(4.962, -2.994, 4.369, 2.867);
  const flame = group(root, 4.988, 0.641, -2.132),
    embers = [];
  for (let j = -3; j <= 3; j++) {
    const f = group(flame, j * 0.295, 0, 0);
    ball(f, unlit('#ff8a31'), 0, 0.423, 0, 0.259, 0.651, 0.249, 0, 0.18 * j);
    ball(f, unlit('#ffe762'), 0, 0.264, 0.201, 0.18, 0.402, 0.119);
    embers.push(f);
  }
  const blaze = new T.PointLight('#ff8927', 3, 4.83);
  blaze.position.set(0, 0.864, 0.613);
  flame.add(blaze);
  glowSprite(flame, '#ff8a36', 0, 0.497, 0.33, 3.21, 0.552);
  function stoke() {
    heat = 12;
    chime(349, 440, 523);
    toast('新添的柴烧起来了，火光暖烘烘的。');
  }
  const chair = group(hearth, 5.013, 0, 1.69);
  chair.rotation.y = -0.608;
  box(chair, wood, 0, 0.342, 0, 2.136, 0.627, 1.754);
  box(chair, '#d57145', 0, 0.749, 0, 2.128, 0.375, 1.769);
  box(chair, '#ac4439', 0, 1.248, -0.711, 2.167, 1.858, 0.461).rotation.x = -0.161;
  for (let s of [-1, 1]) box(chair, '#b94938', s * 0.939, 0.867, 0, 0.396, 1.153, 1.814);
  box(chair, brass, -0.214, 1.353, -0.442, 0.888, 0.833, 0.268, 0.238);
  block(5.011, 1.7, 2.6, 2.418);
  hallTable(shelf, -4.856, 1.774, 2.399, 1.205);
  block(-4.86, 1.774, 2.399, 1.205);
  const earth = group(root, -4.911, 1.948, 1.793);
  ball(earth, '#54a3b7', 0, 0, 0, 0.652, 0.652, 0.652, 1);
  for (let k = 0; k < 9; k++)
    ball(
      earth,
      k % 2 ? '#8cb55e' : '#5b965f',
      0.539 * Math.sin(2.389 * k),
      0.241 * ((k % 3) - 1),
      0.539 * Math.cos(2.389 * k),
      0.223,
      0.302,
      0.238
    );
  ring(shelf, brass, -4.911, 1.948, 1.793, 0.842, 0.039).rotation.z = 0.479;
  tube(shelf, wood, -4.911, 1.128, 1.793, 0.241, 0.425, 0.115);
  for (let s of [-1, 1]) hallLamp(shell, s * 2.618, 3.916, -1.059, green, 0.984);
  for (const item of [shelf, desk, hearth, earth, bookBase]) fuse(item);
  // 动画零件合批后再挂回相应的交互点，以便点书页、地球仪和火焰也能操作。
  desk.add(bookBase, page);
  shelf.add(earth);
  hearth.add(flame);
  return {
    choose(k) {
      cover.color.set(covers[k]);
      flip = 0.888;
      toast('《' + d.options[k] + '》已放上阅读桌，点「读故事」翻开。');
    },
    sky() {
      tint(glass.color, '#96dadd', '#3b4977', '#ffc270');
      tint(globe.color, '#fff0b3', '#fffbd9', '#ffecad');
    },
    tick(t, dt) {
      heat = Math.max(0, heat - dt);
      flip = Math.max(0, flip - dt);
      page.visible = flip > 0;
      page.rotation.z = 0.22 + (1 - flip / 0.888) * 2.701;
      earth.rotation.y = t * 0.175;
      blaze.intensity = 2.238 + heat * 0.581 + 0.731 * Math.cos(t * 12);
      embers.forEach(
        (f, i) =>
          (f.scale.y =
            0.826 +
            heat * 0.046 +
            0.168 * Math.sin(t * 7.18 + i * 3.48) +
            0.146 * Math.sin(t * 11.11 + i * 0.85))
      );
    },
  };
}
