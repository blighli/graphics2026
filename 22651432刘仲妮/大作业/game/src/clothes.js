// 与头部建模解耦。上衣和裙摆固定在躯干，袖子、裤腿和鞋子随各自关节运动。
function dressActor(torso, spec, gender, index, skin) {
  const [, model] = suitDesign(spec, gender, index);
  const suit = model
    ? tailoredSuit(torso, spec, model, skin)
    : classicSuit(torso, spec, gender, index, skin);
  const drawSleeve = suit.sleeve;
  suit.sleeve = (arm, side) => {
    drawSleeve(arm, side);
    if (side === 1) sewBadge(arm, spec, suit.badgeRadius);
  };
  return suit;
}
// 旧版的四套通用服装、居民原有职业装与组内男装。
function classicSuit(torso, spec, gender, index, skin) {
  const id = spec.id,
    customSuit = index === wardrobe.outfit.signature;
  const [deep, main, light, , , , accent] = spec.colors,
    shoe = '#653f34',
    belt = '#924f31',
    gold = '#ffca59',
    cream = '#fff3d7';
  const groupSuit = index === wardrobe.outfit.groupStart + spec.group;
  const outfit = customSuit
    ? ['INTJ', 'ENTJ', 'ENFJ', 'ENTP', 'ISTJ', 'ESTJ', 'ESFJ', 'ESFP', 'ISFJ'].includes(id)
      ? 1
      : ['ENFP', 'ISFP', 'ISTP'].includes(id)
        ? 2
        : id === 'INFP'
          ? 0
          : 5
    : index;
  // 衣服、口袋、鞋带、衣领
  const waist = gender ? 0.235 : 0.211;
  tube(torso, skin, 0, 1.249, 0, 0.124, 0.135, 0.19);
  loft(
    torso,
    outfit === 2 ? cream : main,
    [
      [0.52, 0.252, 0.18],
      [0.76, waist, 0.164],
      [1.088, 0.273, 0.178],
      [1.148, 0.224, 0.143],
      [1.19, 0.12, 0.116],
    ],
    10
  );
  const skirt = !gender && (outfit === 0 || outfit === 1 || (customSuit && id === 'INTP'));
  if (skirt) {
    tube(torso, cream, 0, 0.479, 0, 0.36, 0.381, 0.09, 14).scale.z *= 0.87;
    tube(torso, outfit === 1 ? deep : main, 0, 0.644, 0, 0.231, 0.406, 0.31, 14).scale.z *= 0.847;
    tube(torso, light, 0, 0.55, 0, 0.36, 0.384, 0.034, 14).scale.z *= 0.87;
  } else {
    tube(torso, deep, 0, 0.603, 0, 0.248, 0.246, 0.205);
    if (outfit !== 2) box(torso, belt, 0, 0.737, 0, 0.464, 0.069, 0.341);
    if (outfit !== 2) box(torso, gold, 0, 0.737, 0.18, 0.094, 0.068, 0.016);
  }
  if (outfit === 0) {
    const cape = loft(
      torso,
      light,
      [
        [0.849, 0.472, 0.283],
        [1.075, 0.369, 0.244],
        [1.21, 0.186, 0.156],
      ],
      12
    );
    cape.rotation.z = -0.029;
    tube(torso, cream, 0, 0.858, 0, 0.456, 0.482, 0.043, 12).scale.z *= 0.624;
    tube(torso, deep, 0, 1.196, 0, 0.162, 0.221, 0.119);
    for (let s of [-1, 1]) box(torso, deep, s * 0.042, 1.006, 0.249, 0.081, 0.221, 0.037, s * 0.258);
    disc(torso, gold, 0, 1.105, 0.247, 0.074, 0.05);
    disc(torso, deep, 0, 1.105, 0.277, 0.037, 0.012);
    // 披风包住袖口，把相同图案放在领扣上。
    if (!customSuit) makeEmblem(torso, spec, 0, 1.105, 0.285);
    rod(torso, belt, [0.24, 1.132, 0.253], [-0.279, 0.715, 0.312], 0.047, 0.035, 4, true);
    const bag = group(torso, -0.296, 0.684, 0.223);
    bag.rotation.set(-0.08, -0.36, -0.15);
    box(bag, belt, 0, 0, 0, 0.233, 0.213, 0.127);
    box(bag, '#cb783e', 0, 0.044, 0.015, 0.242, 0.104, 0.128);
    box(bag, gold, 0, 0, 0.091, 0.049, 0.049, 0.017);
  } else if (outfit === 1) {
    for (let s of [-1, 1]) box(torso, cream, s * 0.064, 1.071, 0.167, 0.097, 0.216, 0.033, -s * 0.64);
    box(torso, deep, 0, 0.997, 0.189, 0.059, 0.212, 0.05);
    box(torso, accent, 0, 1.085, 0.207, 0.075, 0.075, 0.033, 0.78);
    for (let i = 0; i < 2; i++) disc(torso, gold, 0, 0.858 - i * 0.081, 0.172, 0.021, 0.02);
  } else if (outfit === 2) {
    box(torso, main, 0, 0.743, 0.012, 0.468, 0.445, 0.364);
    box(torso, deep, 0, 0.826, 0.199, 0.209, 0.129, 0.023);
    for (const s of [-1, 1]) {
      box(torso, main, 0.15 * s, 1.046, 0.118, 0.079, 0.284, 0.082, -s * 0.087);
      disc(torso, gold, 0.148 * s, 0.923, 0.19, 0.029, 0.035);
    }
    tube(torso, accent, 0, 1.187, 0, 0.155, 0.222, 0.084);
  } else if (outfit === 3) {
    tube(torso, main, 0, 0.623, 0, 0.249, 0.331, 0.295).scale.z *= 0.795;
    for (let j = 0; j < 4; j++)
      disc(torso, gold, 0, 0.954 - j * 0.124, 0.178 + (j > 1 ? 0.065 : 0), 0.031, 0.027);
    tube(torso, accent, 0, 1.143, 0, 0.233, 0.286, 0.162);
    box(torso, accent, 0.125, 0.95, 0.212, 0.128, 0.385, 0.09, 0.148);
    box(torso, cream, 0.15, 0.79, 0.215, 0.131, 0.048, 0.101, 0.148);
  }
  if (customSuit) costume(torso, spec, gender);
  if (groupSuit) sharedSuit(torso, spec);

  function armPart(arm) {
    const sleeve = groupSuit
      ? [main, cream, main, deep][spec.group]
      : customSuit && id === 'INTP'
        ? '#eeeff4'
        : customSuit && id === 'ISTP'
          ? '#4c4341'
          : outfit === 0 || outfit === 2
            ? cream
            : main;
    tube(arm, sleeve, 0, -0.194, 0, 0.113, 0.099, 0.401, 9);
    ball(arm, sleeve, 0, 0, 0, 0.11, 0.108, 0.11, 1);
    tube(arm, outfit === 2 ? accent : deep, 0, -0.393, 0, 0.102, 0.106, 0.078);
  }
  function legPart(leg, s) {
    tube(leg, skirt ? skin : deep, 0, -0.157, 0, 0.119, 0.09, 0.335, 8);
    tube(leg, cream, 0, -0.313, 0, 0.096, 0.081, 0.168, 8);
    tube(leg, shoe, 0, -0.448, 0.022, 0.111, 0.116, 0.182, 10);
    tube(leg, belt, 0, -0.37, 0.016, 0.12, 0.119, 0.054);
    ball(leg, shoe, 0, -0.461, 0.096, 0.119, 0.091, 0.154, 1);
    box(leg, '#4a3030', 0, -0.532, 0.059, 0.212, 0.051, 0.303);
    box(leg, gold, s * 0.081, -0.387, 0.101, 0.037, 0.035, 0.021);
  }
  return { sleeve: armPart, leg: legPart, stride: 0.69, spread: 0.203, badgeRadius: 0.113 };
}

// 袖章与人格绑定，换成日常款也能看到居民自己的图案。
function sewBadge(arm, p, r) {
  makeEmblem(arm, p, 0.032, -0.092, r - 0.006).rotation.y = 0.283;
}
function makeEmblem(parent, p, x, y, z) {
  const [deep, , , pale] = p.colors;
  const badge = group(parent, x, y, z);
  badge.scale.setScalar(0.062);
  const bright = '#ffd368';
  disc(badge, bright, 0, 0, 0, 1.032, 0.18, 12);
  disc(badge, deep, 0, 0, 0.112, 0.881, 0.12, 12);
  const stitch = (x1, y1, x2, y2, c = pale, w = 0.089) =>
    rod(badge, c, [x1, y1, 0.241], [x2, y2, 0.241], w);
  const dot = (x, y, sz, c = bright) => disc(badge, c, x, y, 0.252, sz, 0.089, 10);
  switch (p.id) {
    case 'INTJ':
      box(badge, bright, 0, 0, 0.205, 0.846, 0.846, 0.068, PI / 4);
      dot(0, 0, 0.172, deep);
      break;
    case 'INTP':
      for (const d of [-1, 1]) {
        const orbit = ring(badge, pale, 0, 0, 0.199, 0.658, 0.064);
        orbit.scale.y *= 0.47;
        orbit.rotation.z = d * 0.788;
      }
      dot(0, 0, 0.174);
      break;
    case 'ENTJ':
      for (let j = 0; j < 2; j++)
        for (const d of [-1, 1])
          stitch(0, 0.496 - j * 0.451, d * 0.508, 0.085 - j * 0.451, bright, 0.114);
      break;
    case 'ENTP':
      stitch(0.144, 0.589, -0.245, 0, bright, 0.142);
      stitch(-0.245, 0, 0.26, 0, bright, 0.141);
      stitch(0.26, 0, -0.124, -0.57, bright, 0.139);
      break;
    case 'INFJ':
      box(badge, pale, 0, 0, 0.192, 1.166, 0.828, 0.073);
      for (const d of [-1, 1]) stitch(d * 0.552, 0.378, 0, -0.062, deep, 0.058);
      break;
    case 'INFP':
      petal(badge, pale, 0, 0, 0.188, 0.592, 6);
      break;
    case 'ENFJ':
      for (const d of [-1, 1])
        for (let j = 0; j < 3; j++)
          ball(
            badge,
            bright,
            d * (0.201 + j * 0.126),
            -0.372 + j * 0.319,
            0.217,
            0.114,
            0.215,
            0.08,
            0,
            d * -0.684
          );
      break;
    case 'ENFP':
      star(badge, bright, 0, 0, 0.192, 0.728);
      break;
    case 'ISTJ':
      ring(badge, pale, 0, 0, 0.226, 0.604, 0.081);
      stitch(0, 0.48, 0, 0);
      stitch(0, 0, 0.29, -0.226);
      break;
    case 'ISFJ':
      for (let j = -1; j <= 1; j++)
        ball(badge, bright, j * 0.313, 0.012, 0.217, 0.26, 0.394, 0.079, 1, -j * 0.321);
      break;
    case 'ESTJ':
      stitch(-0.529, 0, -0.158, -0.331, pale, 0.124);
      stitch(-0.158, -0.331, 0.551, 0.429, pale, 0.126);
      break;
    case 'ESFJ':
      for (const d of [-1, 1])
        ball(badge, '#ff9580', 0.215 * d, 0.021, 0.211, 0.334, 0.551, 0.082, 1, -d * 0.651);
      break;
    case 'ISTP':
      stitch(-0.442, -0.452, 0.235, 0.285, pale, 0.142);
      stitch(-0.08, 0.584, 0.51, 0.028, bright, 0.193);
      break;
    case 'ISFP':
      dot(-0.259, -0.219, 0.24, '#7fe1cb');
      dot(0.279, -0.157, 0.247, '#ff9580');
      dot(0, 0.367, 0.226);
      break;
    case 'ESTP':
      for (const d of [-1, 1]) stitch(-0.334, 0.481 * d, 0.382, 0, bright, 0.163);
      break;
    case 'ESFP':
      dot(-0.196, -0.271, 0.291);
      stitch(0.06, -0.276, 0.06, 0.51, bright, 0.094);
      stitch(0.06, 0.51, 0.492, 0.348, bright, 0.114);
      break;
  }
  return badge;
}

// 用两圈截面形成布褶。相邻顶点交替内收，裙摆和腰间的褶皱连续对齐。
function stitchedHem(g, c, y0, y1, bottom, top, folds = 0, depth = 0.829) {
  if (!folds) {
    tube(g, c, 0, (y0 + y1) / 2, 0, top, bottom, y1 - y0, 20).scale.z *= depth;
    return;
  }
  const pts = [],
    idx = [],
    n = folds * 2;
  for (const [y, r] of [
    [y0, bottom],
    [y1, top],
  ]) {
    for (let i = 0; i < n; i++) {
      const a = (i * TAU) / n,
        radius = i % 2 ? r * 0.93 : r;
      pts.push(Math.sin(a) * radius, y, Math.cos(a) * radius * depth);
    }
  }
  for (let i = 0; i < n; i++) {
    const k = (i + 1) % n;
    idx.push(i, k, i + n, k, k + n, i + n);
    if (i > 0 && k > 0) idx.push(0, k, i, n, n + i, n + k);
  }
  const geo = new T.BufferGeometry();
  geo.setAttribute('position', new T.Float32BufferAttribute(pts, 3));
  geo.setIndex(idx);
  solid(g, geo, c, 0, 0, 0);
}

// 每套衣服单独定义轮廓、配件、袖型与鞋靴。衣服的主色直接读取当前人格色板。
function tailoredSuit(g, p, model, skin) {
  const [deep, main, light, pale, , , accent] = p.colors;
  const cream = '#fff6dc',
    white = '#fffdfa',
    gold = '#ffc456',
    leather = '#905236',
    boot = '#563633',
    ink = '#414155',
    teal = '#62c5c5';
  const sides = [-1, 1];
  let jacket = main,
    sleeve = main,
    cuff = deep,
    armType = 'fitted',
    trousers = deep,
    legType = 'pants',
    shoe = boot,
    foot = 'ankle',
    sock = cream;
  let stride = 0.675,
    spread = 0.223;
  tube(g, skin, 0, 1.249, 0, 0.124, 0.135, 0.19);
  const stripe = (color, y, h, rad = 0.265, depth = 0.741) =>
    stitchedHem(g, color, y - h / 2, y + h / 2, rad + 0.005, rad, 0, depth);
  function sash(c, y = 0.755, h = 0.086, buckle = false) {
    stripe(c, y, h, 0.263);
    if (buckle) {
      box(g, gold, 0, y, 0.209, 0.124, h * 0.898, 0.031);
      box(g, c, 0, y, 0.226, 0.077, h * 0.48, 0.012);
    }
  }
  function skirt(c, hem, r, edge = cream, pleats = 0) {
    legType = 'skirt';
    foot = 'flat';
    shoe = deep;
    stride = hem < 0.32 ? 0.355 : hem < 0.42 ? 0.496 : 0.621;
    spread = Math.max(0.237, r * 0.73);
    stitchedHem(g, c, hem, 0.808, r, 0.236, pleats);
    const width = (h) => r + ((0.236 - r) * (h - hem)) / (0.808 - hem);
    if (edge)
      stitchedHem(g, edge, hem - 0.014, hem + 0.046, r + 0.013, width(hem + 0.046) + 0.009, pleats);
    if (pleats)
      stitchedHem(
        g,
        c,
        hem + 0.077,
        hem + 0.098,
        width(hem + 0.077) + 0.011,
        width(hem + 0.098) + 0.011,
        pleats
      );
    return width;
  }
  function lapels(c, wide = 0.092, length = 0.326, inner = cream) {
    box(g, inner, 0, 1.049, 0.163, 0.182, 0.238, 0.028);
    for (const d of sides)
      box(g, c, d * length * 0.325, 1.157 - length * 0.376, 0.196, wide, length, 0.039, -0.572 * d);
  }
  function bow(c, y = 1.084, z = 0.228, s = 1) {
    const tie = group(g, 0, y, z);
    tie.scale.setScalar(s);
    for (let d of sides) {
      ball(tie, c, d * 0.094, 0.014, 0.015, 0.097, 0.076, 0.041, 1, d * 0.254);
      box(tie, c, 0.048 * d, -0.069, 0, 0.071, 0.158, 0.026, d * 0.367);
    }
    disc(tie, gold, 0, 0, 0.052, 0.05, 0.028);
  }
  function buttons(c, top = 1.032, columns = 1, count = 3, z = 0.212) {
    for (const d of columns === 1 ? [0] : sides)
      for (let i = 0; i < count; i++) disc(g, c, d * 0.083, top - i * 0.097, z, 0.023, 0.021, 9);
  }
  function panel(x, y, w, h, c, trim, z = 0.194) {
    box(g, c, x, y, z, w, h, 0.029);
    box(g, trim, x, y + h * 0.37, z + 0.018, w + 0.016, 0.031, 0.024);
  }
  function kerchief(c) {
    stripe(c, 1.146, 0.124, 0.228, 0.918);
    box(g, c, -0.069, 1.023, 0.216, 0.119, 0.255, 0.058, -0.41);
    box(g, cream, -0.105, 0.953, 0.251, 0.119, 0.031, 0.018, -0.41);
  }
  function cape(c, y = 0.286, wide = 0.527) {
    loft(
      g,
      c,
      [
        [y, wide, 0.176, 0, -0.303],
        [0.773, 0.407, 0.179, 0, -0.241],
        [1.11, 0.33, 0.149, 0, -0.139],
      ],
      12
    );
    for (const d of sides) disc(g, gold, 0.197 * d, 1.115, 0.158, 0.041, 0.039);
  }
  function satchel(color = leather) {
    rod(g, leather, [0.239, 1.132, 0.245], [-0.213, 0.706, 0.275], 0.05, 0.034, 5, true);
    const bag = group(g, -0.201, 0.668, 0.241);
    bag.rotation.z = -0.164;
    box(bag, color, 0, 0, 0, 0.256, 0.197, 0.129);
    box(bag, '#c47c49', 0, 0.048, 0.023, 0.278, 0.092, 0.147);
    box(bag, gold, 0, 0, 0.105, 0.051, 0.058, 0.023);
  }
  function backpack(c) {
    box(g, c, 0, 0.916, -0.28, 0.668, 0.598, 0.368);
    box(g, deep, 0, 0.873, -0.478, 0.552, 0.312, 0.103);
    rod(g, light, [-0.417, 1.192, -0.311], [0.417, 1.192, -0.311], 0.116, 0.116, 10);
    for (const d of sides) {
      box(g, leather, d * 0.197, 0.954, 0.156, 0.059, 0.448, 0.059, 0.081 * d);
      box(g, gold, 0.197 * d, 0.917, 0.197, 0.075, 0.045, 0.025);
      box(g, leather, d * 0.223, 1.219, -0.329, 0.054, 0.231, 0.242);
    }
  }
  function argyle(c, alt) {
    for (let d = -1; d <= 1; d++) {
      const x = d * 0.135,
        z = 0.193 - 0.014 * Math.abs(d);
      box(g, d ? c : alt, x, 0.943, z, 0.136, 0.136, 0.031, PI / 4);
      box(g, cream, x, 1.035, z + 0.019, 0.04, 0.04, 0.012, PI / 4);
    }
  }
  function blossoms(radius, y, qty = 8, c = cream) {
    for (let i = 0; i < qty; i++) {
      const a = (i * TAU) / qty;
      const fl = petal(g, c, radius * Math.sin(a), y, 0.835 * radius * Math.cos(a), 0.052, 5);
      fl.rotation.order = 'YXZ';
      fl.rotation.y = a;
      fl.rotation.x = -0.326;
    }
  }
  function tails(c) {
    for (const d of sides) {
      const flap = group(g, d * 0.234, 0.623, -0.157);
      loft(
        flap,
        c,
        [
          [-0.395, 0.019, 0.022, d * 0.19, -0.021],
          [-0.216, 0.121, 0.099, d * 0.149, -0.01],
          [0.109, 0.139, 0.106, 0, 0],
          [0.277, 0.089, 0.106, -0.036 * d, 0],
        ],
        8
      );
      rod(flap, gold, [d * 0.18, -0.34, 0.021], [d * 0.066, 0.084, 0.131], 0.012);
    }
  }
  function nameplate(c) {
    box(g, cream, 0.151, 0.926, 0.219, 0.144, 0.079, 0.019);
    box(g, c, 0.151, 0.946, 0.233, 0.132, 0.024, 0.009);
    box(g, deep, 0.131, 0.91, 0.236, 0.082, 0.013, 0.017);
  }
  function crossed(c) {
    for (const d of sides)
      box(g, c, d * 0.071, 1.004, 0.196 + d * 0.011, 0.112, 0.399, 0.036, -d * 0.707);
  }

  // 女生日常款
  switch (model) {
    case 'petals': {
      skirt(main, 0.374, 0.472, cream, 12);
      sleeve = pale;
      armType = 'puff';
      cuff = main;
      stitchedHem(g, light, 0.521, 0.804, 0.413, 0.258, 12);
      blossoms(0.408, 0.549, 10);
      sash(deep, 0.795, 0.081);
      lapels(cream, 0.112, 0.262);
      bow(main, 1.085, 0.227, 0.723);
      for (let i = 0; i < 2; i++) disc(g, gold, 0, 0.951 - i * 0.079, 0.197, 0.022, 0.031);
      shoe = main;
      break;
    }
    case 'rider':
      jacket = deep;
      sleeve = deep;
      cuff = light;
      foot = 'boots';
      trousers = pale;
      lapels(main, 0.118, 0.371);
      buttons(gold, 1.025, 2);
      sash(leather, 0.732, 0.085, true);
      stitchedHem(g, deep, 0.58, 0.72, 0.313, 0.26);
      for (const d of sides) box(g, main, 0.174 * d, 0.633, 0.188, 0.127, 0.038, 0.046, d * 0.199);
      kerchief(accent);
      break;
    case 'blouse':
      jacket = pale;
      sleeve = pale;
      armType = 'lantern';
      cuff = main;
      trousers = main;
      legType = 'wide';
      shoe = deep;
      lapels(cream, 0.112, 0.288, main);
      bow(main, 1.072, 0.218, 0.802);
      sash(deep, 0.805, 0.139);
      for (const d of sides) box(g, light, d * 0.101, 0.798, 0.211, 0.073, 0.074, 0.026, PI / 4);
      break;
    case 'college':
      skirt(deep, 0.421, 0.416, pale, 14);
      armType = 'rolled';
      sleeve = cream;
      argyle(light, cream);
      sash(light, 0.767, 0.067);
      lapels(cream, 0.077, 0.229, deep);
      stripe(main, 0.604, 0.031, 0.359, 0.863);
      sock = cream;
      break;
    case 'moon': {
      armType = 'puff';
      sleeve = light;
      cuff = cream;
      const width = skirt(deep, 0.186, 0.535, gold);
      stitchedHem(g, main, 0.431, 0.793, 0.466, 0.268, 12);
      stitchedHem(g, light, 0.661, 0.817, 0.368, 0.264, 12);
      for (let k = -3; k <= 3; k++) {
        const y = 0.302 + 0.045 * (k % 2),
          r = width(y) + 0.012,
          a = 0.398 * k;
        star(g, k % 2 ? cream : gold, Math.sin(a) * r, y, Math.cos(a) * r * 0.839, 0.046).rotation.y = a;
      }
      stripe(gold, 0.782, 0.055, 0.294, 0.846);
      stripe(pale, 1.101, 0.086, 0.28);
      star(g, gold, 0, 1.043, 0.226, 0.092);
      cape(light, 0.281, 0.482);
      break;
    }
    case 'camp':
      jacket = light;
      sleeve = cream;
      armType = 'rolled';
      cuff = leather;
      legType = 'shorts';
      foot = 'boots';
      stripe(main, 1.118, 0.172, 0.315, 0.715);
      kerchief(deep);
      satchel();
      sash(leather, 0.736, 0.075, true);
      panel(0.153, 0.88, 0.123, 0.117, main, pale);
      ball(g, main, 0, 1.079, -0.213, 0.287, 0.207, 0.164, 1);
      break;
    case 'pinafore': {
      const width = skirt(deep, 0.342, 0.431, cream, 12);
      sleeve = cream;
      armType = 'puff';
      cuff = light;
      for (const d of sides) box(g, pale, d * 0.148, 1.068, 0.134, 0.069, 0.274, 0.072, -d * 0.194);
      box(g, pale, 0, 0.938, 0.196, 0.348, 0.286, 0.047);
      // 前片沿裙子同一条斜线裁剪，只覆盖前方的扇形区域。
      const apron = new T.CylinderGeometry(
        width(0.79) + 0.023,
        width(0.41) + 0.023,
        0.38,
        14,
        1,
        true,
        -0.937,
        1.874
      );
      solid(g, apron, cream, 0, 0.6, 0, 1, 1, 0.829);
      petal(g, main, 0, 0.949, 0.234, 0.091, 6);
      stripe(light, 0.781, 0.071, 0.283, 0.857);
      const pocket = group(g, 0, 0.574, 0.829 * (width(0.574) + 0.036));
      pocket.rotation.x = -0.334;
      box(pocket, main, 0, 0, 0, 0.216, 0.142, 0.021);
      box(pocket, light, 0, 0.06, 0.013, 0.236, 0.036, 0.022);
      break;
    }
    case 'fluffy':
      armType = 'lantern';
      sleeve = main;
      cuff = pale;
      legType = 'shorts';
      foot = 'sneaker';
      shoe = light;
      stitchedHem(g, main, 0.508, 1.102, 0.328, 0.29);
      stripe(pale, 0.52, 0.076, 0.33, 0.851);
      ball(g, light, 0, 1.045, -0.177, 0.386, 0.261, 0.228, 1);
      for (const d of sides) {
        ball(g, pale, d * 0.237, 1.213, -0.241, 0.111, 0.116, 0.086, 1);
        rod(g, cream, [d * 0.104, 1.12, 0.272], [d * 0.117, 0.895, 0.282], 0.015);
        ball(g, cream, d * 0.117, 0.874, 0.284, 0.052, 0.055, 0.052, 1);
      }
      stripe(light, 1.141, 0.15, 0.323, 0.914);
      panel(0, 0.7, 0.302, 0.153, deep, pale, 0.268);
      star(g, cream, 0, 0.699, 0.299, 0.053);
      break;
    case 'pearl':
      skirt(main, 0.343, 0.316, deep);
      armType = 'fitted';
      sleeve = light;
      cuff = cream;
      jacket = light;
      stitchedHem(g, light, 0.679, 1.053, 0.289, 0.269);
      stripe(deep, 0.692, 0.044, 0.298, 0.856);
      box(g, cream, 0, 0.899, 0.237, 0.043, 0.416, 0.022);
      for (const d of sides) {
        panel(d * 0.153, 0.816, 0.127, 0.098, main, cream, 0.21);
        for (let k = 0; k < 4; k++)
          ball(g, cream, d * (0.028 + 0.048 * k), 1.061 + k * 0.027, 0.215, 0.026);
      }
      buttons(gold, 1.013, 1, 3, 0.252);
      break;
    case 'silk':
      jacket = light;
      armType = 'bell';
      sleeve = light;
      cuff = main;
      skirt(main, 0.204, 0.457, pale, 15);
      crossed(cream);
      sash(deep, 0.848, 0.132);
      sash(gold, 0.818, 0.025);
      for (const d of sides) {
        const band = box(g, pale, d * 0.103, 0.504, 0.309, 0.086, 0.628, 0.028, d * 0.219);
        band.rotation.x = -0.309;
      }
      bow(accent, 0.854, 0.247, 0.71);
      blossoms(0.407, 0.336, 8, cream);
      break;

    // 男生日常款
    case 'waistcoat':
      jacket = main;
      sleeve = cream;
      armType = 'rolled';
      legType = 'shorts';
      sock = pale;
      lapels(deep, 0.079, 0.337);
      bow(accent, 1.09);
      buttons(gold, 0.921, 1, 3);
      for (let d of sides) box(g, deep, 0.141 * d, 0.794, 0.176, 0.133, 0.035, 0.027, 0.101 * d);
      sash(deep, 0.642, 0.075);
      break;
    case 'pilot':
      armType = 'padded';
      cuff = leather;
      trousers = boot;
      foot = 'boots';
      stitchedHem(g, main, 0.636, 1.09, 0.301, 0.321);
      stripe(deep, 0.656, 0.091, 0.311, 0.859);
      box(g, leather, 0, 0.874, 0.274, 0.05, 0.436, 0.018);
      for (const d of sides) {
        ball(g, cream, d * 0.146, 1.093, 0.152, 0.186, 0.094, 0.109, 1, d * 0.561);
        panel(d * 0.164, 0.781, 0.146, 0.136, deep, light, 0.223);
      }
      star(g, gold, 0.16, 0.969, 0.245, 0.056);
      break;
    case 'mandarin':
      sleeve = main;
      armType = 'loose';
      legType = 'wide';
      stitchedHem(g, main, 0.411, 1.053, 0.351, 0.271);
      stripe(light, 0.431, 0.065, 0.357, 0.831);
      stripe(deep, 1.174, 0.123, 0.167, 0.968);
      for (let i = 0; i < 4; i++) {
        box(g, gold, 0, 1.019 - 0.127 * i, 0.237 + 0.012 * i, 0.164, 0.02, 0.021);
        ball(g, pale, 0.044, 1.019 - 0.127 * i, 0.248 + 0.012 * i, 0.025);
      }
      break;
    case 'knit':
      armType = 'padded';
      cuff = deep;
      foot = 'sneaker';
      shoe = deep;
      stitchedHem(g, main, 0.595, 1.083, 0.29, 0.287);
      stripe(deep, 0.624, 0.079, 0.298, 0.861);
      stripe(light, 0.693, 0.032, 0.293, 0.866);
      const diamonds = group(g, 0, -0.077, 0.064);
      for (let j = -1; j <= 1; j++) {
        const z = 0.191 - 0.032 * Math.abs(j);
        box(diamonds, j ? light : deep, j * 0.127, 0.953, z, 0.128, 0.128, 0.02, PI / 4);
        box(diamonds, cream, j * 0.127, 0.953, z + 0.017, 0.052, 0.052, 0.018, PI / 4);
      }
      lapels(cream, 0.094, 0.22, deep);
      break;
    case 'tails':
      jacket = deep;
      sleeve = deep;
      tails(deep);
      cuff = cream;
      lapels(light, 0.101, 0.376);
      bow(gold, 1.116, 0.231, 0.858);
      buttons(gold, 0.944, 2, 2);
      sash(main, 0.73, 0.107);
      star(g, gold, 0.202, 1.034, 0.22, 0.054);
      break;
    case 'explorer':
      jacket = main;
      armType = 'rolled';
      sleeve = pale;
      legType = 'shorts';
      foot = 'boots';
      backpack(deep);
      kerchief(accent);
      for (const d of sides) panel(0.124 * d, 0.873, 0.155, 0.133, light, cream, 0.198);
      sash(leather, 0.728, 0.082, true);
      break;
    case 'tools':
      jacket = deep;
      armType = 'rolled';
      sleeve = light;
      cuff = deep;
      foot = 'boots';
      trousers = main;
      for (const d of sides) {
        box(g, main, d * 0.158, 0.969, 0.174, 0.106, 0.38, 0.051, -d * 0.102);
        disc(g, gold, 0.145 * d, 0.958, 0.207, 0.032, 0.027);
      }
      stripe(leather, 0.733, 0.149, 0.283, 0.761);
      for (let j = -1; j <= 1; j++) panel(0.163 * j, 0.673, 0.135, 0.185, leather, gold, 0.222);
      rod(g, ink, [0.176, 0.708, 0.261], [0.235, 0.973, 0.26], 0.024);
      ring(g, cream, 0.244, 0.996, 0.26, 0.041, 0.015);
      break;
    case 'varsity':
      sleeve = cream;
      armType = 'padded';
      cuff = main;
      foot = 'sneaker';
      shoe = main;
      stitchedHem(g, main, 0.602, 1.101, 0.293, 0.29);
      stripe(deep, 0.62, 0.082, 0.303, 0.86);
      stripe(pale, 0.62, 0.023, 0.309, 0.862);
      box(g, deep, 0, 0.869, 0.246, 0.057, 0.425, 0.034);
      buttons(cream, 1.021, 1, 4, 0.267);
      star(g, cream, 0.142, 0.961, 0.243, 0.092);
      for (const d of sides) box(g, pale, d * 0.159, 0.781, 0.216, 0.042, 0.148, 0.023, -d * 0.452);
      break;
    case 'trench':
      sleeve = main;
      cuff = deep;
      foot = 'boots';
      stitchedHem(g, main, 0.325, 1.089, 0.36, 0.288);
      stride = 0.481;
      lapels(light, 0.139, 0.415, deep);
      for (const d of sides) {
        for (let i = 0; i < 5; i++)
          if (i !== 2) disc(g, gold, d * 0.101, 0.99 - 0.119 * i, 0.24 + i * 0.011, 0.026, 0.025);
        box(g, deep, 0.206 * d, 0.576, 0.216, 0.051, 0.173, 0.03, -d * 0.567);
      }
      stripe(deep, 0.756, 0.092, 0.33, 0.86);
      box(g, gold, 0, 0.756, 0.283, 0.114, 0.068, 0.031);
      break;
    case 'haori':
      jacket = deep;
      sleeve = main;
      armType = 'bell';
      cuff = light;
      legType = 'wide';
      crossed(cream);
      for (const d of sides) {
        box(g, main, d * 0.192, 0.845, 0.104, 0.162, 0.693, 0.275, -d * 0.144);
        box(g, light, d * 0.121, 0.862, 0.247, 0.036, 0.643, 0.033, -d * 0.144);
      }
      stripe(deep, 0.759, 0.115, 0.301, 0.875);
      stripe(gold, 0.769, 0.023, 0.301, 0.904);
      disc(g, accent, 0, 0.769, 0.276, 0.061, 0.044);
      break;

    // 组内女装，沿用星图、林叶、水手领和运动条纹
    case 'celestial':
      jacket = main;
      sleeve = light;
      armType = 'bell';
      cuff = gold;
      skirt(deep, 0.32, 0.452, light);
      stripe(pale, 1.127, 0.097, 0.281);
      bow(deep, 1.042, 0.222, 0.836);
      sash(gold, 0.762, 0.039);
      for (let j = -2; j <= 2; j++) {
        const a = j * 0.462,
          y = 0.497 - 0.069 * (j % 2),
          r = 0.463 - 0.445 * (y - 0.32);
        star(g, j % 2 ? cream : gold, Math.sin(a) * r, y, 0.831 * Math.cos(a) * r, 0.055).rotation.y = a;
      }
      break;
    case 'leaves':
      armType = 'puff';
      sleeve = pale;
      skirt(main, 0.359, 0.411, cream, 12);
      for (let i = 0; i < 10; i++) {
        const a = (i * TAU) / 10;
        const leaf = group(g);
        leaf.rotation.y = a;
        const l = ball(leaf, i % 2 ? light : '#b7d36b', 0, 0.636, 0.243, 0.113, 0.239, 0.053, 1);
        l.rotation.x = -0.394;
      }
      stitchedHem(g, light, 0.959, 1.163, 0.437, 0.202, 0, 0.665);
      petal(g, cream, 0, 1.033, 0.281, 0.114);
      sash(deep, 0.808, 0.083);
      break;
    case 'sailor':
      jacket = cream;
      sleeve = cream;
      cuff = main;
      armType = 'short';
      skirt(main, 0.414, 0.413, cream, 14);
      sash(deep, 0.791, 0.073);
      lapels(main, 0.127, 0.339);
      bow('#ea855f', 0.964, 0.243, 0.828);
      for (const d of sides) box(g, pale, d * 0.112, 1.042, 0.222, 0.02, 0.308, 0.016, -d * 0.581);
      break;
    case 'tennis':
      jacket = main;
      armType = 'short';
      sleeve = light;
      cuff = deep;
      skirt(cream, 0.479, 0.397, main, 14);
      foot = 'sneaker';
      sash(deep, 0.769, 0.061);
      lapels(cream, 0.092, 0.237, deep);
      star(g, pale, 0.156, 0.986, 0.187, 0.066);
      stripe(cream, 0.878, 0.062, 0.254, 0.767);
      break;

    // 16 种人格的另一套专属服装，原版手持物仍由左臂关节驱动
    case 'INTJ':
      jacket = deep;
      sleeve = main;
      skirt(deep, 0.36, 0.341, light);
      lapels(light, 0.113, 0.35, main);
      sash(gold, 0.751, 0.047);
      stitchedHem(g, main, 0.598, 0.745, 0.321, 0.252);
      disc(g, gold, 0.103, 0.886, 0.223, 0.092, 0.031);
      disc(g, cream, 0.103, 0.886, 0.242, 0.072, 0.017);
      rod(g, deep, [0.103, 0.941, 0.259], [0.103, 0.881, 0.259], 0.008);
      rod(g, deep, [0.103, 0.884, 0.259], [0.151, 0.865, 0.259], 0.008);
      break;
    case 'INTP':
      sleeve = white;
      armType = 'rolled';
      cuff = light;
      trousers = deep;
      for (const d of sides) {
        box(g, white, d * 0.221, 0.837, 0.003, 0.158, 0.806, 0.41, d * 0.103);
        panel(0.224 * d, 0.621, 0.159, 0.136, '#daddea', cream, 0.211);
      }
      lapels('#eeebf6', 0.105, 0.293, deep);
      stripe(deep, 1.166, 0.098, 0.166, 0.941);
      star(g, gold, 0.212, 0.948, 0.236, 0.073);
      break;
    case 'ENTJ':
      jacket = deep;
      sleeve = deep;
      cuff = main;
      foot = 'boots';
      cape(main, 0.24, 0.514);
      lapels(main, 0.092, 0.287, cream);
      buttons(gold, 0.993, 2, 3);
      sash(light, 0.708, 0.075, true);
      rod(g, light, [0.254, 1.121, 0.234], [-0.227, 0.759, 0.248], 0.076, 0.034, 5, true);
      for (const d of sides) tube(g, gold, d * 0.28, 1.157, 0.02, 0.147, 0.147, 0.068, 9);
      break;
    case 'ENTP':
      sleeve = light;
      skirt(deep, 0.435, 0.376, main, 10);
      tails(main);
      lapels(deep, 0.116, 0.331, white);
      for (let j = 0; j < 3; j++)
        ball(g, cream, 0, 1.091 - j * 0.067, 0.234, 0.117 - j * 0.023, 0.066, 0.046, 1);
      disc(g, gold, 0, 1.124, 0.278, 0.052, 0.036);
      sash(light, 0.779, 0.071, true);
      break;
    case 'INFJ':
      armType = 'bell';
      sleeve = '#8fba69';
      cuff = pale;
      skirt('#749d52', 0.231, 0.453, pale);
      stitchedHem(g, main, 0.469, 0.807, 0.383, 0.246, 12);
      stripe(light, 1.122, 0.126, 0.29, 0.845);
      satchel(deep);
      box(g, cream, 0.072, 0.879, 0.275, 0.194, 0.142, 0.023, 0.172);
      for (const d of sides)
        rod(g, main, [0.072, 0.874, 0.293], [0.072 + 0.091 * d, 0.948 + d * 0.012, 0.293], 0.006);
      disc(g, gold, 0.071, 0.873, 0.297, 0.023, 0.027);
      break;
    case 'INFP':
      jacket = main;
      armType = 'rolled';
      sleeve = cream;
      cuff = light;
      trousers = deep;
      legType = 'shorts';
      foot = 'boots';
      lapels(light, 0.108, 0.387);
      sash(leather, 0.727, 0.077, true);
      satchel();
      petal(g, cream, 0, 1.076, 0.247, 0.087, 6);
      for (let j = 0; j < 3; j++)
        ball(g, pale, 0.094 + 0.034 * j, 0.871 + 0.066 * j, 0.212, 0.032, 0.057, 0.022, 1, -0.657);
      break;
    case 'ENFJ':
      jacket = deep;
      armType = 'puff';
      sleeve = light;
      skirt(main, 0.214, 0.469, gold, 12);
      cape('#91b553', 0.154, 0.563);
      sash(light, 0.799, 0.098, true);
      for (const d of sides)
        for (let i = 0; i < 3; i++)
          ball(
            g,
            gold,
            (0.064 + i * 0.065) * d,
            0.987 + 0.051 * i,
            0.181,
            0.037,
            0.094,
            0.031,
            1,
            d * 0.487
          );
      disc(g, pale, 0, 1.009, 0.209, 0.065, 0.037);
      break;
    case 'ENFP':
      jacket = deep;
      armType = 'rolled';
      sleeve = main;
      cuff = light;
      backpack(main);
      trousers = main;
      foot = 'sneaker';
      shoe = deep;
      kerchief('#b2ce53');
      for (const d of sides) panel(0.107 * d, 0.808, 0.161, 0.132, light, cream, 0.212);
      star(g, gold, 0.134, 0.936, 0.236, 0.064);
      break;
    case 'ISTJ':
      jacket = main;
      sleeve = main;
      skirt(deep, 0.398, 0.322, light);
      lapels(cream, 0.079, 0.338, deep);
      bow(teal, 1.083, 0.224, 0.571);
      sash(deep, 0.714, 0.071, true);
      buttons(gold, 0.96);
      nameplate(teal);
      break;
    case 'ISFJ':
      jacket = cream;
      sleeve = cream;
      armType = 'rolled';
      cuff = teal;
      trousers = main;
      stripe(teal, 1.147, 0.131, 0.202, 0.927);
      buttons(deep, 1.021, 2, 3);
      sash(main, 0.769, 0.111);
      box(g, cream, 0, 0.579, 0.217, 0.491, 0.298, 0.047);
      box(g, teal, 0, 0.458, 0.249, 0.497, 0.041, 0.019);
      petal(g, gold, 0, 0.613, 0.248, 0.068);
      break;
    case 'ESTJ':
      sleeve = main;
      skirt(deep, 0.349, 0.345, teal);
      stitchedHem(g, main, 0.552, 1.111, 0.31, 0.266);
      stripe(deep, 0.734, 0.084, 0.308, 0.849);
      lapels(teal, 0.124, 0.368);
      buttons(gold, 0.96, 2, 2, 0.233);
      nameplate(deep);
      box(g, gold, 0, 0.738, 0.281, 0.105, 0.058, 0.033);
      break;
    case 'ESFJ':
      jacket = deep;
      armType = 'rolled';
      sleeve = white;
      cuff = teal;
      lapels(teal, 0.101, 0.351);
      bow('#ff8b74', 1.103, 0.213, 0.894);
      buttons(gold, 0.921);
      sash(teal, 0.704, 0.086);
      box(g, pale, 0.193, 0.569, 0.206, 0.175, 0.343, 0.056, 0.148);
      box(g, teal, 0.208, 0.469, 0.242, 0.175, 0.027, 0.021, 0.148);
      break;
    case 'ISTP':
      jacket = main;
      sleeve = ink;
      armType = 'short';
      legType = 'wide';
      trousers = main;
      foot = 'boots';
      for (const d of sides) {
        box(g, deep, 0.172 * d, 1.044, 0.135, 0.064, 0.318, 0.058, -d * 0.183);
        panel(0.142 * d, 0.674, 0.182, 0.152, leather, boot, 0.204);
        disc(g, gold, 0.163 * d, 0.977, 0.182, 0.033, 0.031);
      }
      sash(deep, 0.793, 0.098, true);
      stripe(accent, 1.13, 0.091, 0.248, 0.815);
      break;
    case 'ISFP':
      jacket = pale;
      sleeve = cream;
      armType = 'rolled';
      cuff = main;
      stitchedHem(g, main, 0.473, 1.102, 0.348, 0.285);
      kerchief(deep);
      panel(0, 0.679, 0.328, 0.151, deep, pale, 0.274);
      for (let j = 0; j < 5; j++)
        disc(
          g,
          [teal, '#f45a68', gold, '#8faf62', cream][j],
          -0.187 + 0.085 * j,
          0.798 + 0.069 * Math.sin(j * 1.86),
          0.272,
          0.026 + 0.007 * j,
          0.029
        );
      break;
    case 'ESTP':
      jacket = cream;
      sleeve = main;
      armType = 'padded';
      legType = 'shorts';
      foot = 'sneaker';
      shoe = main;
      for (const d of sides) box(g, main, 0.181 * d, 0.976, 0.049, 0.149, 0.386, 0.348, -d * 0.117);
      stripe(deep, 0.741, 0.103, 0.288, 0.795);
      star(g, deep, 0, 0.986, 0.204, 0.092);
      box(g, accent, 0.138, 0.697, 0.212, 0.264, 0.166, 0.096, -0.114);
      box(g, cream, 0.146, 0.72, 0.268, 0.201, 0.024, 0.013, -0.114);
      break;
    case 'ESFP':
      jacket = main;
      sleeve = main;
      legType = 'flare';
      trousers = deep;
      lapels(deep, 0.126, 0.376, pale);
      sash(deep, 0.739, 0.108, true);
      for (const d of sides) {
        ball(g, gold, 0.28 * d, 1.098, 0, 0.167, 0.109, 0.153, 1);
        for (let i = 0; i < 3; i++)
          box(g, cream, d * (0.237 + 0.053 * i), 1.018, 0.121, 0.022, 0.128, 0.021, d * 0.093);
      }
      star(g, cream, 0, 0.963, 0.242, 0.114);
      break;
    default:
      throw new Error('未定义服装 ' + model);
  }

  // 躯干、四肢分别合批。袖口与袖章均使用手臂坐标，活动时随肩关节一起转动。
  loft(
    g,
    jacket,
    [
      [0.705, 0.235, 0.167],
      [0.79, 0.222, 0.158],
      [1.082, 0.273, 0.178],
      [1.148, 0.224, 0.143],
      [1.192, 0.121, 0.116],
    ],
    12
  );
  if (legType !== 'skirt')
    loft(
      g,
      trousers,
      [
        [0.508, 0.253, 0.167],
        [0.646, 0.254, 0.172],
        [0.748, 0.231, 0.16],
      ],
      12
    );
  const badgeRadius =
    { puff: 0.15, lantern: 0.133, loose: 0.14, bell: 0.143, padded: 0.141 }[armType] ?? 0.116;
  if (armType === 'bell') spread = Math.max(0.359, spread);
  function armPart(arm) {
    // 短袖、卷袖和泡泡袖露出的前臂
    tube(arm, skin, 0, -0.205, 0, 0.089, 0.075, 0.425);
    ball(arm, sleeve, 0, 0, 0, 0.116, 0.111, 0.116, 1);
    const band = (color, y, r, h) => tube(arm, color, 0, y, 0, r, r, h, 12);
    switch (armType) {
      case 'puff':
        ball(arm, sleeve, 0, -0.063, 0, 0.157, 0.164, 0.157, 1);
        band(cuff, -0.192, 0.118, 0.056);
        break;
      case 'short':
      case 'rolled': {
        const length = armType === 'short' ? 0.183 : 0.272;
        tube(arm, sleeve, 0, -length / 2, 0, 0.117, 0.115, length);
        band(cuff, -length, 0.127, 0.057);
        if (armType === 'rolled') band(cream, -length + 0.021, 0.13, 0.032);
        break;
      }
      case 'lantern':
        loft(
          arm,
          sleeve,
          [
            [-0.371, 0.103, 0.103],
            [-0.291, 0.162, 0.162],
            [-0.204, 0.154, 0.154],
            [0, 0.11, 0.11],
          ],
          12
        );
        band(cuff, -0.385, 0.107, 0.079);
        break;
      case 'bell':
        tube(arm, sleeve, 0, -0.184, 0, 0.124, 0.192, 0.368, 12);
        tube(arm, cuff, 0, -0.36, 0, 0.192, 0.202, 0.061, 12);
        band(cream, -0.297, 0.184, 0.017);
        break;
      case 'padded':
      case 'loose':
        ball(arm, sleeve, 0, -0.012, 0, 0.139, 0.128, 0.139, 1);
        tube(arm, sleeve, 0, -0.193, 0, 0.141, 0.128, 0.38, 12);
        band(cuff, -0.382, 0.124, 0.089);
        if (armType === 'padded') band(cream, -0.381, 0.126, 0.021);
        break;
      default:
        tube(arm, sleeve, 0, -0.198, 0, 0.116, 0.098, 0.401);
        band(cuff, -0.394, 0.109, 0.071);
    }
  }

  function legPart(leg, s) {
    const bare = legType === 'shorts' || legType === 'skirt';
    if (bare) {
      tube(leg, skin, 0, -0.192, 0, 0.107, 0.082, 0.394);
      tube(leg, sock, 0, -0.33, 0, 0.097, 0.084, 0.184);
      tube(leg, sock, 0, -0.245, 0, 0.102, 0.102, 0.032);
    }
    if (legType === 'shorts') {
      tube(leg, trousers, 0, -0.083, 0, 0.134, 0.143, 0.224);
      tube(leg, light, 0, -0.177, 0, 0.145, 0.146, 0.039);
    } else if (!bare) {
      const r = legType === 'wide' ? 0.137 : legType === 'flare' ? 0.15 : 0.102;
      loft(
        leg,
        trousers,
        [
          [-0.391, r, r],
          [-0.204, legType === 'wide' ? 0.136 : 0.112, 0.12],
          [0.023, 0.134, 0.143],
        ],
        10
      );
      if (legType === 'flare') tube(leg, gold, 0, -0.369, 0, r, r + 0.004, 0.034);
    }
    const sporty = foot === 'sneaker',
      low = foot === 'flat';
    const sole = sporty ? white : '#4c3336';
    tube(leg, shoe, 0, low ? -0.466 : -0.443, 0.013, 0.109, 0.118, low ? 0.096 : 0.16);
    ball(leg, shoe, 0, -0.462, 0.099, 0.119, 0.081, 0.156, 1);
    box(leg, sole, 0, -0.53, 0.061, 0.214, 0.051, 0.307);
    if ((foot === 'boots' || foot === 'ankle') && legType !== 'wide') {
      const y = foot === 'boots' ? -0.201 : -0.343;
      tube(leg, shoe, 0, (y - 0.461) / 2, 0, 0.123, 0.113, 0.461 + y);
      tube(leg, leather, 0, y, 0, 0.128, 0.128, 0.062);
      box(leg, gold, 0.076 * s, y, 0.102, 0.049, 0.045, 0.028);
    } else if (sporty) {
      tube(leg, sock, 0, -0.344, 0, 0.112, 0.106, 0.078);
      for (let i = 0; i < 2; i++)
        box(leg, cream, 0, -0.383 - i * 0.015, 0.112 + i * 0.049, 0.141, 0.018, 0.027);
      box(leg, light, 0.109 * s, -0.466, 0.082, 0.012, 0.036, 0.129, 0.31);
    } else if (low) {
      tube(leg, shoe, 0, -0.371, 0, 0.104, 0.104, 0.026);
      for (const d of sides)
        ball(leg, light, d * 0.034, -0.397, 0.134, 0.043, 0.028, 0.021, 1, d * 0.297);
      disc(leg, gold, 0, -0.399, 0.148, 0.023, 0.016);
    }
  }
  return { sleeve: armPart, leg: legPart, badgeRadius, stride, spread };
}
