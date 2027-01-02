// 每道料理用同一套立体造型，既能摆上面包屋的展示盘，也能在食谱、烤箱和装盘步骤里俯拍。
function makeDish(g, id) {
  const crust = '#d67430',
    cream = '#fff4cf',
    jam = '#d3343e',
    gold = '#ffb736',
    leaf = '#478246';
  const layer = (y, h, r, c, base = r) => tube(g, c, 0, y, 0, r, base, h, 24);
  const berry = (x, y, z) => {
    ball(g, '#ed413d', x, y, z, 0.072, 0.087, 0.072, 1);
    ball(g, leaf, x, y + 0.08, z, 0.065, 0.019, 0.041, 0, 0.29);
  };
  const wheel = (n, r, fn) => {
    for (let i = 0; i < n; i++) {
      const a = (i * TAU) / n;
      fn(Math.sin(a) * r, Math.cos(a) * r, a, i);
    }
  };
  if (id === 0) {
    ball(g, crust, 0, 0.153, 0, 0.44, 0.2, 0.34, 2);
    for (const x of [-0.21, 0, 0.21])
      ball(g, '#ffd684', x, x ? 0.279 : 0.321, 0, 0.048, 0.04, 0.148, 1).rotation.y = -0.38;
    ball(g, '#f77d32', 0.18, 0.32, 0.02, 0.064, 0.051, 0.126, 1);
    for (let j = -1; j <= 1; j++)
      ball(g, leaf, 0.18 + j * 0.036, 0.359, -0.094, 0.03, 0.028, 0.079, 1).rotation.y = j * 0.65;
  } else if (id === 1 || id === 7) {
    layer(0.09, 0.171, 0.41, crust, 0.338);
    layer(0.166, 0.06, 0.366, id === 1 ? jam : gold);
    wheel(18, 0.373, (x, z) => ball(g, '#ffb746', x, 0.164, z, 0.083, 0.073, 0.083));
    if (id === 1) {
      wheel(8, 0.215, (x, z, a, i) =>
        i % 2 ? berry(x, 0.256, z) : ball(g, cream, x, 0.219, z, 0.078, 0.072, 0.078, 1)
      );
      berry(0, 0.276, 0);
    } else {
      wheel(9, 0.189, (x, z, a) => {
        const q = group(g, x, 0.22, z);
        q.rotation.y = a + 0.63;
        ball(q, '#d23c2d', 0, 0, 0, 0.076, 0.054, 0.138, 1);
        ball(q, '#ffdfa1', -0.018, 0.017, 0, 0.06, 0.05, 0.13, 1);
      });
    }
  } else if (id === 2) {
    for (let i = 0; i < 4; i++) {
      const o = group(g, Math.sin(i * 1.6) * 0.044, i * 0.078, 0);
      tube(o, '#ed9839', 0, 0.062, 0, 0.332, 0.324, 0.099, 16);
      wheel(8, 0.208, (x, z, a) => (ball(o, '#714423', x, 0.111, z, 0.03, 0.016, 0.061, 1).rotation.y = a));
      ball(o, '#97522a', 0, 0.111, 0, 0.092, 0.019, 0.092, 1);
    }
  } else if (id === 3) {
    box(g, crust, 0, 0.067, 0, 0.708, 0.122, 0.665);
    box(g, '#fbce5b', 0, 0.126, 0, 0.623, 0.045, 0.586);
    for (const x of [-0.19, 0, 0.19])
      for (const z of [-0.19, 0, 0.19]) {
        tube(g, '#e74729', x, 0.157, z, 0.081, 0.081, 0.044, 12);
        ball(g, '#ff9252', x, 0.177, z, 0.053, 0.012, 0.053);
        ball(g, leaf, x + 0.051, 0.198, z + 0.038, 0.037, 0.022, 0.076, 1).rotation.y = 0.74;
      }
  } else if (id === 4) {
    layer(0.174, 0.339, 0.272, '#faa733', 0.373);
    layer(0.354, 0.052, 0.282, '#a64623');
    wheel(7, 0.084, (x, z) => ball(g, cream, x, 0.416, z, 0.078, 0.081, 0.08, 1));
    berry(0, 0.495, 0);
  } else if (id === 5) {
    for (let i = 0; i < 3; i++) {
      layer(0.068 + 0.093 * i, 0.1, 0.375, crust);
      layer(0.086 + 0.093 * i, 0.035, 0.381, '#ffcc72');
    }
    layer(0.308, 0.02, 0.26, '#b65523');
    wheel(7, 0.163, (x, z) => ball(g, '#ffcc3e', x, 0.338, z, 0.05, 0.049, 0.046, 1));
    box(g, '#ffec8a', 0, 0.356, 0, 0.166, 0.078, 0.157).rotation.y = 0.46;
  } else if (id === 6) {
    ball(g, '#da7534', 0.046, 0.138, 0, 0.362, 0.13, 0.192, 2);
    for (const sign of [-1, 1]) {
      ball(g, '#b0502a', -0.34, 0.125, sign * 0.089, 0.133, 0.04, 0.06, 1).rotation.y = sign * 0.64;
      ball(g, leaf, 0, 0.085, sign * 0.249, 0.168, 0.029, 0.066, 1).rotation.y = sign * 0.36;
    }
    ball(g, '#52341e', 0.291, 0.235, 0, 0.034);
    for (let x of [-0.125, 0, 0.115])
      ball(g, '#ffdf8e', x, 0.255, 0, 0.025, 0.023, 0.099, 1).rotation.y = -0.34;
    for (let x of [-0.21, 0.24]) {
      const z = x > 0 ? 0.206 : -0.216;
      tube(g, '#fff1aa', x, 0.101, z, 0.107, 0.104, 0.05, 14);
      tube(g, '#ffc72c', x, 0.134, z, 0.082, 0.082, 0.022, 14);
    }
  } else {
    layer(0.18, 0.327, 0.351, '#ffe195');
    layer(0.17, 0.089, 0.356, '#f9978b');
    layer(0.34, 0.096, 0.374, cream);
    wheel(12, 0.299, (x, z, a, i) =>
      i % 2 ? berry(x, 0.43, z) : ball(g, cream, x, 0.413, z, 0.097, 0.086, 0.097, 1)
    );
    ball(g, cream, 0, 0.407, 0, 0.152, 0.125, 0.151, 1);
    berry(0, 0.516, 0);
  }
  return g;
}
const dishPhotos = [];
function dishPicture(i) {
  if (dishPhotos[i]) return dishPhotos[i];
  const stage = new T.Scene(),
    food = makeDish(group(stage), i),
    c = new T.OrthographicCamera(-0.61, 0.61, 0.61, -0.61, 0.1, 10);
  c.position.set(0.85, 3, 2);
  c.lookAt(0, 0.19, 0);
  const key = new T.DirectionalLight('#fff5e3', 2.1);
  key.position.set(-2, 5, 3);
  stage.add(key, new T.HemisphereLight('#fffbf1', '#ffd1c0', 1.81));
  dishPhotos[i] = renderSticker(stage, c, 322, 322);
  discard(food);
  return dishPhotos[i];
}
