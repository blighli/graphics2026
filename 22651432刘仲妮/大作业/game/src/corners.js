// 停步点与模型中心分开，给居民和玩家留出交谈的空间。
const streetCorners = [
  ['clock', 2.55, 1.84, 4.48, '你轻轻一拉，钟楼响起了报时曲。'],
  ['books', 2.95, 1.26, 2.85, '在旧书页里捡到了一片银杏叶。'],
  ['telescope', 2.21, 1.71, 2.65, '镜头里，山脊上有一座小小的风车。'],
  ['flowers', 3.17, 1.59, 2.56, '给花车上的小雏菊喷了点水。'],
  ['picnic', 3.55, 2.25, 1.44, '篮子里飘出刚烤好的面包香。'],
  ['mail', 2.15, 1.17, 2.66, '给未来的自己寄出一张明信片。'],
  ['stand', 2.08, 1.25, 2.39, '在画布上添了一片蓝色的浪花。'],
  ['prints', 3.68, 1.14, 2.55, '风把三张小画吹得轻轻打转。'],
  ['tea', 3.36, 1.95, 2.92, '喝一口河畔的柠檬茶。'],
  ['ramp', 4.32, 1.96, 1.65, '小滑板沿着弧面滑了一个来回。'],
  ['show', 3.97, 2.21, 3.72, '试敲小鼓，听到一小段回声。'],
  ['kiosk', 2.82, 1.58, 3.52, '气泡噼噼啪啪，是橘子汽水呀！'],
].map(([key, width, depth, h, note]) => {
  const [name, x, z] = townStops[key];
  return { key, name, x, z, cz: z - 2, width, depth, h, note };
});

function buildCorners(root, rect) {
  const updates = [],
    ivory = '#fff0c6',
    wood = '#ad623e',
    gold = '#ffba3c',
    ocean = '#357d91',
    red = '#e85948',
    plum = '#805491';
  function gable(g, c, y, r, d) {
    for (const k of [-1, 1]) {
      box(g, c, r * 0.5 * k, y, 0, r * 1.21, 0.16, d, -k * 0.501);
      box(g, ivory, r * 0.5 * k, y, 0.5 * d, r * 1.206, 0.09, 0.051, -k * 0.501);
    }
  }
  function seaside(g, x, y, z, s, i) {
    const frame = group(g, x, y, z);
    frame.scale.setScalar(s);
    const sky = ['#ffb58f', '#8fdbe6', '#b8a0ed'][i];
    box(frame, ivory, 0, 0, 0, 1.76, 1.26, 0.09);
    box(frame, sky, 0, 0, 0.05, 1.57, 1.08, 0.03);
    disc(frame, '#ffe5a1', i === 1 ? -0.41 : 0.27, 0.22, 0.08, 0.171, 0.025);
    for (const k of [-1, 1])
      ball(
        frame,
        i === 2 ? '#9072c4' : '#54a69a',
        k * 0.4,
        -0.139,
        0.092,
        0.425,
        0.339 + k * 0.092,
        0.023,
        0,
        -k * 0.09
      );
    box(frame, i === 2 ? '#7167ab' : '#3da1b9', 0, -0.32, 0.129, 1.568, 0.44, 0.023);
    for (let j = 0; j < 4; j++)
      box(frame, '#ffdfb0', Math.sin(4 * j) * 0.48, -0.155 - 0.084 * j, 0.147, 0.177, 0.024, 0.016);
  }
  function drink(g, x, y, z, c) {
    tube(g, c, x, y + 0.151, z, 0.134, 0.098, 0.293);
    tube(g, ivory, x, y + 0.301, z, 0.143, 0.143, 0.049);
    rod(g, red, [x, y + 0.306, z], [x + 0.058, y + 0.507, z], 0.02);
    disc(g, gold, x - 0.089, y + 0.297, z + 0.059, 0.092, 0.044);
  }
  function book(g, x, y, z, c) {
    for (const k of [-1, 1]) box(g, c, x, y + 0.062 + k * 0.056, z, 0.51, 0.017, 0.341);
    box(g, ivory, x, y + 0.061, z, 0.48, 0.1, 0.324);
    box(g, c, x, y + 0.062, z + 0.165, 0.503, 0.12, 0.022);
    box(g, gold, x - 0.167, y + 0.062, z + 0.178, 0.033, 0.11, 0.007);
  }
  function cart(g, market) {
    const accent = market ? '#e86f7e' : '#40b2a9';
    for (const k of [-1, 1]) {
      const x = k * 1.051;
      box(g, wood, x, 1.21, -0.187, 0.126, 2.136, 0.14);
      for (const d of [-1, 1]) {
        ring(g, '#743d34', x, 0.438, d * 0.645, 0.362, 0.073);
        for (let i = 0; i < 4; i++) box(g, wood, x, 0.438, d * 0.645, 0.695, 0.055, 0.089, (i * PI) / 4);
        disc(g, gold, x, 0.438, d * 0.645, 0.113, 0.172);
      }
    }
    box(g, accent, 0, 0.79, 0, 2.48, 0.62, 1.123);
    for (const y of [0.52, 1.11]) box(g, ivory, 0, y, 0, 2.623, 0.089, 1.194);
    for (let i = -4; i <= 4; i++) {
      const c = i % 2 ? ivory : accent,
        x = i * 0.33;
      box(g, c, x, 2.397, 0, 0.33, 0.101, 1.862).rotation.x = 0.157;
      box(g, c, x, 2.188, 0.867, 0.33, 0.191, 0.081);
      disc(g, c, x, 2.109, 0.868, 0.165, 0.076);
    }
    if (market) {
      for (let j = -2; j <= 2; j++) {
        bouquet(
          g,
          j * 0.497,
          1.146,
          Math.abs(j) % 2 ? 0.206 : -0.216,
          0.859,
          j % 2 ? ocean : '#fff2d2',
          (j + 2) % 3
        );
        petal(g, ivory, j * 0.345, 0.813, 0.569, 0.103);
      }
      bouquet(g, 1.376, 0, 0.453, 1.207, wood, 0);
      for (let j = 0; j < 7; j++)
        petal(g, j % 2 ? '#ff7a6c' : '#fff0ce', -1.062 + j * 0.359, 1.323, 0.491, 0.167);
      creeper(g, -1.337, 2.117, 0.879, 0.862);
    } else {
      for (let i = 0; i < 6; i++)
        drink(g, -0.92 + i * 0.375, 1.167, i % 2 ? 0.221 : -0.079, [gold, '#d35452', '#62bfff'][i % 3]);
      disc(g, gold, 0, 0.812, 0.59, 0.252, 0.081);
      ring(g, ivory, 0, 0.812, 0.64, 0.19, 0.021);
      for (let i = 0; i < 3; i++) box(g, ivory, 0, 0.812, 0.648, 0.365, 0.027, 0.031, (i * PI) / 3);
      for (let k = -1; k <= 1; k++) {
        const x = 1.128 + k * 0.37,
          y = 3.779 - 0.611 * Math.abs(k);
        rod(g, ivory, [1.056, 1.43, -0.471], [x, y, -0.383], 0.014);
        ball(g, [gold, red, '#80caf7'][k + 1], x, y, -0.383, 0.328, 0.444, 0.334, 1, -k * 0.33);
        ball(g, ivory, x - 0.089, y + 0.165, -0.119, 0.069, 0.109, 0.037);
      }
    }
  }
  function makeCorner(c, g, model) {
    switch (c.key) {
      case 'clock': {
        for (const [color, y, w, h] of [
          [plum, 0.169, 1.944, 0.338],
          ['#f1c1a1', 1.79, 1.492, 3.077],
          [ivory, 1.929, 1.726, 0.167],
          [plum, 3.682, 1.923, 0.191],
        ]) {
          box(g, color, 0, y, 0, w, h, w * 0.893);
        }
        box(g, '#916297', 0, 1.063, 0.694, 0.88, 1.453, 0.086);
        for (const k of [-1, 1]) {
          box(g, ivory, k * 0.689, 1.94, 0.687, 0.115, 3.24, 0.12);
          bouquet(g, 1.034 * k, 0, 0.758, 1.114, plum, 0);
          creeper(g, 0.857 * k, 3.668, 0.859, 0.76, 11);
        }
        box(g, ivory, 0, 2.813, 0, 1.609, 1.61, 1.458);
        disc(g, '#fff4d2', 0, 2.823, 0.75, 0.697, 0.131);
        ring(g, '#594169', 0, 2.823, 0.804, 0.69, 0.065);
        for (let j = 0; j < 12; j++) {
          const a = (j * PI) / 6;
          box(
            g,
            plum,
            -0.553 * Math.sin(a),
            2.823 + 0.553 * Math.cos(a),
            0.833,
            0.046,
            j % 3 ? 0.081 : 0.181,
            0.052,
            a
          );
        }
        const hour = group(model, 0, 2.823, 0.877),
          minute = group(model, 0, 2.823, 0.907);
        box(hour, '#49375e', 0, 0.128, 0, 0.076, 0.411, 0.029);
        box(minute, '#aa4959', 0, 0.185, 0, 0.046, 0.554, 0.028);
        disc(g, gold, 0, 2.823, 0.955, 0.095, 0.068);
        const pendulum = group(model, 0, 1.805, 0.776);
        box(pendulum, gold, 0, -0.379, 0, 0.061, 0.857, 0.058);
        disc(pendulum, gold, 0, -0.877, 0, 0.193, 0.102);
        tube(g, '#764c95', 0, 4.231, 0, 0.099, 1.562, 1.038, 4).rotation.y = PI / 4;
        star(g, '#ffbd37', 0, 4.925, 0, 0.243);
        updates.push((t) => {
          hour.rotation.z = (-TAU * (state.minutes % 720)) / 720;
          minute.rotation.z = (-TAU * (state.minutes % 60)) / 60;
          pendulum.rotation.z = 0.281 * Math.sin(t * 3.37);
        });
        break;
      }
      case 'books': {
        box(g, '#597f89', 0, 1.233, 0, 2.351, 2.219, 0.63);
        for (const k of [-1, 1]) box(g, wood, 1.094 * k, 1.201, 0.315, 0.14, 2.347, 0.438);
        for (let j = 0; j < 3; j++) {
          const y = 0.258 + 0.628 * j;
          box(g, ivory, 0, y, 0.341, 2.426, 0.115, 0.42);
          for (let l = 0; l < 8; l++) {
            const h = 0.319 + 0.136 * Math.abs(Math.sin(l * 1.39 + j)),
              x = -0.911 + l * 0.188;
            box(
              g,
              [gold, '#b98de3', ocean, red, '#b8d77b', ivory][(l + 3 * j) % 6],
              x,
              y + 0.059 + h / 2,
              0.401,
              0.166,
              h,
              0.224,
              l === 7 ? -0.231 : 0
            );
            box(g, ivory, x, y + h * 0.782, 0.515, 0.13, 0.031, 0.016);
          }
          for (let l = 0; l <= j; l++) book(g, 0.756, y + 0.065 + l * 0.13, 0.409, [plum, red, gold][l]);
        }
        gable(g, '#8873bc', 2.554, 1.446, 1.41);
        box(g, wood, 0, 2.298, 0, 2.626, 0.163, 1.171);
        petal(g, ivory, 0, 2.591, 0.651, 0.261);
        creeper(g, -1.246, 2.331, 0.623, 1.008, 11);
        break;
      }
      case 'telescope': {
        tube(g, '#886a8d', 0, 0.113, 0, 1.13, 1.192, 0.226);
        tube(g, '#ecd3a9', 0, 0.241, 0, 1.138, 1.166, 0.099);
        const scope = brassScope(g, 0, 0.298, 0);
        scope.telescope.scale.setScalar(1.156);
        for (let j = 0; j < 3; j++)
          star(g, gold, 0.89 + 0.227 * j, 2.99 - 0.334 * j, -0.209, j === 1 ? 0.171 : 0.122, 4);
        book(g, -0.791, 0.292, 0.519, plum);
        book(g, -0.785, 0.419, 0.52, red);
        break;
      }
      case 'flowers':
      case 'kiosk':
        cart(g, c.key === 'flowers');
        break;
      case 'picnic': {
        const rug = group(g, 0, 0, 0);
        rug.rotation.y = 0.122;
        for (let i = -3; i <= 3; i++)
          for (let j = -2; j <= 2; j++)
            box(
              rug,
              i % 2 && j % 2 ? '#d95651' : (i + j) % 2 ? '#ffad95' : '#fff2d1',
              i * 0.481,
              0.063,
              j * 0.432,
              0.48,
              0.046,
              0.431
            );
        box(rug, '#d1884f', -0.727, 0.391, -0.143, 0.926, 0.567, 0.668);
        for (let i = 0; i < 3; i++)
          box(rug, '#f8bd6e', -0.727, 0.217 + i * 0.205, -0.143, 0.948, 0.072, 0.698);
        ring(rug, wood, -0.721, 0.712, -0.131, 0.344, 0.044);
        for (let i = 0; i < 3; i++) bakeryLoaf(rug, -0.919 + i * 0.181, 0.684, -0.147, 0.407, 0, 0.291);
        for (const x of [0.185, 1.011]) {
          tube(rug, ivory, x, 0.143, 0.319, 0.311, 0.269, 0.085);
          bakeryLoaf(rug, x, 0.185, 0.319, 0.454, 1);
          drink(rug, x, 0.092, -0.234, ocean);
        }
        bouquet(rug, 1.407, 0.097, -0.799, 1.019, plum, 1);
        break;
      }
      case 'mail': {
        for (const k of [-1, 1]) {
          box(g, wood, k * 0.9, 1.172, 0, 0.13, 2.351, 0.166);
          creeper(g, k * 0.9, 2.29, 0.166, 0.733, 10);
          flower(g, k * 0.671, 0, 0.355, '#ff8986', 1.601);
        }
        gable(g, '#439d81', 2.512, 1.18, 1.05);
        box(g, wood, 0, 2.255, 0, 2.089, 0.197, 0.307);
        tube(g, '#d7413d', 0, 0.961, 0, 0.51, 0.53, 1.676, 16);
        for (const y of [0.242, 1.746]) tube(g, red, 0, y, 0, 0.588, 0.588, 0.179);
        ball(g, red, 0, 1.799, 0, 0.565, 0.211, 0.571, 1);
        box(g, '#613b3f', 0, 1.414, 0.507, 0.693, 0.131, 0.073);
        box(g, ivory, 0, 0.911, 0.499, 0.519, 0.327, 0.042);
        for (const k of [-1, 1]) box(g, red, k * 0.114, 0.981, 0.536, 0.294, 0.031, 0.041, k * 0.635);
        break;
      }
      case 'stand': {
        for (const k of [-1, 1]) rod(g, wood, [0.751 * k, 0, 0.316], [0, 2.385, 0], 0.065, 0.063);
        rod(g, wood, [0, 0, -0.55], [0, 2.22, 0], 0.071);
        seaside(g, 0, 1.506, 0.258, 0.979, 0);
        box(g, wood, 0, 0.852, 0.318, 1.901, 0.1, 0.353);
        tube(g, ocean, 0.778, 0.191, 0.432, 0.18, 0.145, 0.362);
        for (let j = 0; j < 3; j++) {
          const x = 0.617 + j * 0.168;
          rod(g, ivory, [0.782, 0.132, 0.447], [x, 0.615, 0.44], 0.022);
          ball(g, [ocean, red, gold][j], x, 0.655, 0.44, 0.067, 0.092, 0.059);
        }
        break;
      }
      case 'prints': {
        for (const k of [-1, 1]) {
          tube(g, wood, k * 1.755, 1.16, 0, 0.072, 0.114, 2.32);
          ball(g, gold, k * 1.755, 2.377, 0, 0.145);
          bouquet(g, k * 1.476, 0, 0.317, 0.953, ocean, k + 1);
          rod(g, '#6c5344', [k * 1.742, 2.179, 0], [0, 1.896, 0], 0.03);
        }
        for (let j = -1; j <= 1; j++) {
          const paper = group(model, j * 1.071, 1.891 + 0.175 * Math.abs(j), 0);
          seaside(paper, 0, -0.389, 0, 0.565, j + 1);
          for (const k of [-1, 1]) box(paper, gold, 0.283 * k, -0.032, 0.059, 0.071, 0.244, 0.053);
          paper.rotation.z = j * 0.123;
          updates.push((t) => (paper.rotation.x = 0.198 + Math.sin(2.311 * t + j) * 0.235));
        }
        break;
      }
      case 'tea': {
        tube(g, wood, 0, 1.293, -0.335, 0.052, 0.072, 2.567);
        tube(g, '#52babb', 0, 2.594, -0.335, 0.205, 1.574, 0.627, 12);
        for (let i = 0; i < 12; i++) {
          const side = group(g, 0, 0, -0.335);
          side.rotation.y = ((i + 0.5) * PI) / 6;
          const color = i % 2 ? ivory : '#268ba1';
          box(side, color, 0, 2.182, 1.477, 0.791, 0.226, 0.092);
          rod(side, ivory, [0, 2.926, 0], [0, 2.276, 1.518], 0.029);
        }
        ball(g, gold, 0, 2.971, -0.335, 0.133);
        tube(g, wood, 0, 0.457, 0, 0.096, 0.189, 0.909);
        tube(g, ivory, 0, 0.857, 0, 0.763, 0.732, 0.161);
        for (const k of [-1, 1]) {
          drink(g, k * 0.431, 0.947, 0.122, k > 0 ? ocean : gold);
          const seat = group(g, k * 1.277, 0, 0.117);
          seat.rotation.y = -k * 1.216;
          for (const s of [-1, 1]) {
            box(seat, wood, 0.287 * s, 0.606, -0.255, 0.093, 1.214, 0.09);
            box(seat, wood, 0.287 * s, 0.271, 0.255, 0.092, 0.545, 0.089);
          }
          box(seat, ocean, 0, 0.992, -0.273, 0.717, 0.255, 0.088);
          box(seat, '#66c4c6', 0, 0.555, 0, 0.737, 0.136, 0.651);
        }
        break;
      }
      case 'ramp': {
        const height = (x) => 0.154 + 0.279 * x * x;
        for (let j = -9; j <= 9; j++) {
          const x = j * 0.226,
            y = height(x);
          box(g, j % 2 ? '#697da3' : '#557099', x, y / 2, 0, 0.226, y, 1.887);
          box(
            g,
            j % 2 ? '#edac5e' : '#fbcf7e',
            x,
            y,
            0,
            0.263 + Math.abs(x) * 0.045,
            0.091,
            1.975,
            Math.atan(0.558 * x)
          );
        }
        for (const k of [-1, 1]) {
          star(g, gold, k * 1.733, 0.414, 0.967, 0.245);
          box(g, '#9abbb9', k * 2.077, 1.371, 0, 0.155, 0.155, 2.01);
        }
        const board = group(model, 0, 0.418, 0.11);
        box(board, red, 0, 0, 0, 0.798, 0.086, 0.385);
        for (const k of [-1, 1]) {
          box(board, ocean, k * 0.453, 0.039, 0, 0.167, 0.081, 0.388, k * 0.5);
          for (const d of [-1, 1]) disc(board, '#313348', k * 0.283, -0.101, d * 0.174, 0.088, 0.101);
        }
        updates.push((t) => {
          const x = 1.543 * Math.sin(t * 1.611);
          board.position.set(x, height(x) + 0.299, 0.111);
          board.rotation.z = Math.atan(0.558 * x);
        });
        break;
      }
      case 'show': {
        tube(g, '#87444b', 0, 0.171, 0, 2.022, 2.055, 0.343, 12).scale.z *= 0.627;
        tube(g, '#ffcb82', 0, 0.355, 0, 2.058, 2.071, 0.114, 12).scale.z *= 0.629;
        for (const k of [-1, 1]) {
          tube(g, red, 1.693 * k, 1.666, -0.149, 0.097, 0.118, 2.836);
          box(g, '#4b4358', 1.171 * k, 0.874, 0, 0.456, 0.923, 0.587);
          for (const y of [0.649, 1.049]) {
            disc(g, '#292842', 1.171 * k, y, 0.303, 0.179, 0.062);
            disc(g, plum, 1.171 * k, y, 0.343, 0.099, 0.053);
          }
          tube(g, '#f4ae33', 0.738 * k, 1.641, 0, 0.35, 0.329, 0.074);
          tube(g, wood, 0.738 * k, 1.037, 0, 0.037, 0.036, 1.333);
          disc(g, red, 0.434 * k, 1.369, 0, 0.247, 0.477);
          disc(g, ivory, 0.434 * k, 1.369, 0.247, 0.225, 0.047);
          ring(g, gold, 0.441 * k, 1.368, 0.28, 0.237, 0.033);
          box(g, red, 1.469 * k, 2.804, 0.397, 0.649, 0.4, 0.089);
          star(g, ivory, k * 1.469, 2.804, 0.454, 0.14);
        }
        disc(g, red, 0, 0.917, 0.059, 0.498, 0.748);
        disc(g, ivory, 0, 0.917, 0.449, 0.465, 0.04);
        star(g, '#dd6148', 0, 0.927, 0.496, 0.242);
        gable(g, '#e65749', 3.221, 1.992, 2.415);
        star(g, gold, 0, 3.566, 1.134, 0.422);
        for (let j = -1; j <= 1; j++) {
          const n = group(model, j * 0.702, 2.169, 0.066);
          ball(n, gold, 0, 0, 0, 0.154, 0.094, 0.078, 1, 0.261);
          box(n, gold, 0.127, 0.221, 0, 0.056, 0.449, 0.069);
          box(n, gold, 0.225, 0.404, 0, 0.253, 0.074, 0.086, -0.321);
          updates.push((t) => (n.position.y = 2.026 + 0.161 * Math.sin(3.851 * t + j * 2)));
        }
        break;
      }
    }
  }
  const models = streetCorners.map((c, i) => {
    const model = group(root, c.x, 0, c.cz),
      g = group(model);
    rect(c.x, c.cz, c.width, c.depth);
    cornerGarden(root, c, i, updates);
    makeCorner(c, g, model);
    keepLandmark(27 + i, model);
    shadow(root, c.x, c.cz, c.width * 1.509, c.depth * 1.811);
    fuse(g);
    return model;
  });
  riverLife(root, updates);
  function tick(t, x, z, blocks) {
    for (const fn of updates) fn(t);
    models.forEach((model, i) => {
      const c = streetCorners[i];
      model.visible = !(c.cz > z + 0.311 && blocks(c.x, c.h / 2, c.cz, c.width / 2, c.h / 2 + 0.31));
    });
  }
  return { models, tick };
}
function riverLife(root, updates) {
  // 水鸭沿湖心桥两侧游动，不与桥墩相交。用游线的切线求朝向。
  for (let j = 0; j < 4; j++) {
    const duck = group(root),
      side = j < 2 ? -1 : 1;
    if (j % 2) duck.scale.setScalar(0.674);
    const c = j % 2 ? '#ffd76b' : '#fff4cc';
    ball(duck, c, 0, 0.189, 0, 0.311, 0.265, 0.438, 1);
    ball(duck, c, 0, 0.487, 0.244, 0.223, 0.212, 0.229, 1);
    ball(duck, '#f59926', 0, 0.449, 0.457, 0.133, 0.057, 0.133);
    for (const k of [-1, 1]) {
      ball(duck, '#473542', k * 0.148, 0.531, 0.386, 0.042);
      ball(duck, '#f6b952', k * 0.244, 0.205, 0, 0.122, 0.107, 0.259);
    }
    ring(duck, '#afece2', 0, 0.01, 0, 0.523, 0.019).rotation.x = PI / 2;
    fuse(duck);
    updates.push((t) => {
      const a = side * 0.207 * t - (j % 2) * side * 0.566;
      duck.position.set(
        side * 5 + 2.259 * Math.cos(a),
        0.05 + 0.009 * Math.sin(4 * t),
        -45 + 3.321 * Math.sin(a)
      );
      duck.rotation.y = Math.atan2(-side * 2.259 * Math.sin(a), side * 3.321 * Math.cos(a));
    });
  }
  const boat = riverBoat(root, 50, -0.129, 14.544, 0.879, 0.184);
  updates.push((t) => {
    boat.position.x = 45 + 9.887 * Math.cos(0.089 * t);
    boat.position.y = -0.119 + 0.029 * Math.cos(1.788 * t);
    boat.rotation.z = Math.sin(t * 1.47) * 0.043;
  });
}

// 街角的地面与可点击模型分层，点草丛和铺路石依然能自由行走。
function cornerGarden(root, c, index, updates) {
  const g = group(root, c.x, 0, c.cz),
    rand = rng(7891 + index);
  const stone = (color, x, z, r, d, y = 0.022, n = 9) => {
    const tile = tube(g, color, x, y, z, r, r, 0.008, n);
    tile.scale.z *= d / r;
    return tile;
  };
  const cream = '#ffe4ae',
    blue = '#69b9b5',
    color = ['#af88d5', '#ef776a', '#52afc8', '#fa9c34'][Math.floor(index / 3)];
  function bed(x, z, plant, span = 1) {
    const base = group(g, x, 0, z);
    base.scale.set(span, 1, 1);
    for (let i = 0; i < 9; i++) {
      const v = i * 2.399,
        w = 0.174 * Math.sqrt(i);
      const u = Math.cos(v) * w,
        d = Math.sin(v) * w * 0.731;
      ball(base, i % 3 ? '#65a849' : '#94c449', u, 0.111, d, 0.272, 0.166 + rand() * 0.131, 0.225);
      if (plant === 'lilac') {
        const h = 0.417 + 0.387 * rand();
        tube(base, '#478d45', u, h / 2, d, 0.019, 0.028, h);
        for (let j = 0; j < 3; j++)
          ball(
            base,
            ['#9259ad', '#b486df', '#e0c4ef'][j],
            u,
            h - 0.114 + j * 0.12,
            d,
            0.102 - j * 0.019,
            0.141,
            0.085
          );
      } else if (plant === 'reed') {
        ball(
          base,
          i % 2 ? '#43987a' : '#85ba48',
          u,
          0.273,
          d,
          0.059,
          0.318 + rand() * 0.184,
          0.093,
          0,
          0.335 * Math.sin(v)
        );
        if (i % 2 === 0) ball(base, '#e6c881', u, 0.731, d, 0.051, 0.199, 0.041);
      } else {
        const hue = [plant, '#fff9dc', '#ffbf35'][i % 3];
        const p = petal(base, hue, u, 0.355 + rand() * 0.219, d, 0.127 + rand() * 0.029, 5);
        p.rotation.x = -0.579;
      }
    }
  }
  if (index <= 2) {
    const r = index === 0 ? 2.081 : 1.604;
    stone('#c6ac86', 0, 0.21, r, r * 0.795, 0.012, 16);
    stone('#f5dbac', 0, 0.21, r - 0.11, r * 0.795 - 0.117, 0.017, 16);
    for (let j = 0; j < 16; j++) {
      const a = (j * PI) / 8;
      stone(
        j % 2 ? '#fbeed3' : '#d7c3cc',
        (r - 0.24) * Math.sin(a),
        0.21 + (0.795 * r - 0.215) * Math.cos(a),
        0.122,
        0.117,
        0.022,
        6
      );
    }
    for (const side of [-1, 1]) bed((r - 0.069) * side, -0.04, 'lilac', 0.852);
    for (let j = 0; j < 3; j++)
      stone(
        j % 2 ? '#e8c79b' : '#ffe1af',
        j % 2 ? -0.221 : 0.183,
        0.66 + r * 0.795 + j * 0.591,
        0.471,
        0.248
      ).rotation.y = (j % 2 ? -1 : 1) * 0.143;
  } else if (index <= 5) {
    for (const k of [-1, 1]) {
      const edge = k * (0.337 + c.width / 2);
      bed(edge, -0.311, index === 4 ? '#ff9147' : '#ff7290');
      if (index === 3) bed(edge, 0.641, '#f1665c', 0.714);
      for (let j = 0; j < 7; j++)
        flower(
          g,
          edge + rand() * 0.88 - 0.44,
          0,
          0.788 + rand() * 1.131,
          j % 2 ? '#fffbe4' : '#ffa85e',
          1.227 + rand() * 0.358
        );
    }
    // 野花丛上的蝴蝶随日落隐去。
    for (const k of [-1, 1]) {
      const butterfly = group(root),
        wings = [];
      for (const side of [-1, 1]) {
        const wing = group(butterfly);
        wings.push(wing);
        ball(
          wing,
          k > 0 ? '#ffb42d' : '#fff3cf',
          side * 0.091,
          0.048,
          0,
          0.116,
          0.142,
          0.022,
          0,
          -side * 0.4
        );
        ball(wing, k > 0 ? '#f16d41' : '#e18ea5', side * 0.082, -0.065, 0, 0.084, 0.093, 0.024);
        fuse(wing);
      }
      updates.push((t) => {
        butterfly.visible = daylight.light > 0.41;
        const a = t * 0.821 + index + k;
        butterfly.position.set(
          c.x + k * c.width * 0.59 + Math.cos(a) * 0.591,
          1.019 + 0.286 * Math.sin(2 * a),
          c.cz + 0.289 + 0.752 * Math.sin(a)
        );
        butterfly.rotation.set(-0.57, 0.614 * Math.sin(a * 2.37), 0.32 * Math.cos(a));
        wings[0].rotation.y = 0.283 + 0.812 * Math.sin(t * 12 + index);
        wings[1].rotation.y = -wings[0].rotation.y;
      });
    }
  } else if (index <= 8) {
    // 河畔用漂白木板与贝壳镶边。
    const span = c.width + 0.465;
    for (let j = 0; j < 8; j++) {
      const x = ((j - 3.5) * span) / 8;
      box(g, ['#e9b573', '#ffd29a', '#f3c68d'][j % 3], x, 0.019, 0.404, span / 8 - 0.019, 0.013, 2.603);
      for (const k of [-1, 1]) stone('#967651', x, 0.407 + k * 1.142, 0.033, 0.033, 0.03, 5);
    }
    for (let j = -3; j <= 3; j++) {
      const dx = j * span * 0.14;
      stone(j % 2 ? cream : blue, dx, 1.949 + 0.107 * Math.cos(j * 2), 0.135, 0.135, 0.024, 6);
    }
    bed(-span / 2 - 0.247, 0.357, 'reed', 0.722);
    bed(span / 2 + 0.283, 0.724, '#7997ee', 0.867);
    const buoy = group(g, span / 2 - 0.102, 0, 1.078);
    tube(buoy, '#a06242', 0, 0.321, 0, 0.092, 0.12, 0.655, 7);
    ring(buoy, '#e85441', 0, 0.35, 0.068, 0.263, 0.067, 16);
    for (let j = 0; j < 4; j++)
      box(
        buoy,
        '#fff3d8',
        0.263 * Math.cos((j * PI) / 2),
        0.35 + 0.263 * Math.sin((j * PI) / 2),
        0.075,
        0.14,
        0.09,
        0.14,
        (j * PI) / 2
      );
  } else {
    if (c.key === 'ramp') {
      for (let j = -3; j <= 3; j++)
        for (let l = 0; l < 2; l++)
          box(g, (j + l) % 2 ? '#fff4dd' : blue, j * 0.539, 0.02, 1.24 + l * 0.54, 0.539, 0.01, 0.54);
    } else {
      const r = c.width * 0.594;
      stone('#ee9163', 0, 0.485, r + 0.158, 1.78, 0.019, 12);
      stone('#ffdda1', 0, 0.485, r, 1.636, 0.024, 12);
      for (let j = 0; j < 9; j++) {
        const a = ((j - 4) * PI) / 10;
        stone(
          j % 2 ? '#fff7d1' : color,
          (r - 0.073) * Math.sin(a),
          0.485 + 1.478 * Math.cos(a),
          0.121,
          0.114,
          0.029,
          6
        );
      }
    }
    for (const k of [-1, 1]) {
      const edge = k * (c.width / 2 + 0.184);
      bed(edge, -0.428, color, 0.924);
      if (c.key === 'show') {
        for (let j = 0; j < 3; j++) {
          const x = edge + 0.194 * (j - 1),
            y = 0.985 + 0.941 * Math.sin(j * 1.05 + 0.68);
          rod(g, cream, [edge, 0.196, -0.387], [x, y, -0.367], 0.013);
          star(g, ['#ff6438', cream, '#ffb523'][j], x, y, -0.359, 0.166);
        }
      }
    }
  }
  fuse(g);
}
