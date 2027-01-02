// 所有路的控制点均为 [x, z]。转角切圆后，铺路、寻路和导览图共享这些折线。
function roundCorners(nodes) {
  let line = nodes;
  for (let pass = 0; pass < 2; pass++) {
    const next = [line[0]];
    for (let i = 1; i < line.length; i++) {
      const [x, z] = line[i - 1],
        [u, v] = line[i];
      next.push([0.75 * x + 0.25 * u, 0.75 * z + 0.25 * v], [0.25 * x + 0.75 * u, 0.25 * z + 0.75 * v]);
    }
    next.push(line[line.length - 1]);
    line = next;
  }
  return line;
}

// 田埂从东西两侧原有栅栏缺口穿过，东侧岔路向北通往湖心桥。
const lakePathX = 6;
const trailHalfWidth = 1.82;
function besideShortcut(x, z, margin = 0) {
  const r = trailHalfWidth + margin;
  return (
    (Math.abs(z - farmCenter.z) < r && x >= -24.8 && x <= 25.4) ||
    (Math.abs(x - lakePathX) < r && z <= farmCenter.z && z >= -35.1)
  );
}

function makeTownPaths() {
  const paths = [];
  function lane(width, points, kind = 'lane') {
    paths.push({ kind, width, points: points.length > 2 ? roundCorners(points) : points });
  }
  // 镇中心保留原有石板和喷泉的建模，这几条线只为寻路提供路面权重。
  lane(
    3.25,
    [
      [-22, 1.9],
      [22, 1.9],
    ],
    'center'
  );
  lane(
    1.95,
    [
      [-22, 8.855],
      [22, 8.855],
    ],
    'center'
  );
  for (const x of [-11.68, -1, 5, 14.58])
    lane(
      2,
      [
        [x, 1.9],
        [x, 8.855],
      ],
      'center'
    );
  lane(
    2,
    [
      [5, 1.9],
      [bakeryDoor.x, bakeryDoor.z],
    ],
    'center'
  );
  lane(
    2,
    [
      [door.x, 1.9],
      [door.x, door.z],
    ],
    'center'
  );
  lane(
    2,
    [
      [farmLaneX, 1.9],
      [farmLaneX, -10],
      [farmCenter.x, -12.3],
      [farmCenter.x, farmCenter.z],
    ],
    'center'
  );
  // 西岸：从温室的花园分岔，内侧小径通往北岸，外侧绕过紫藤巷到书屋。
  lane(3.25, [
    [-21, 1.9],
    [-26, 1.9],
    [-34, 0],
    [-43, 1],
    [-54, 4],
    [-63, 3],
    [-65, -3],
    [-61, -8],
    [-52, -10],
    [-46, -14],
    [-36, -15],
    [-31, -14],
    [-24, -11],
    [-24, -3],
    [-26, 1.9],
  ]);
  lane(2.37, [
    [-42, 1],
    [-42, -4],
    [-39, -9],
    [-40, -14],
  ]);
  lane(2.96, [
    [-40, -14],
    [-40, -21],
    [-42, -27],
    [-40, -35],
    [-37, -44],
  ]);
  lane(2.46, [
    [-24, -9],
    [-25, -18],
    [-24, -27],
    [-28, -29],
    [-34, -29],
    [-42, -27],
    [-49, -24],
    [-56, -26],
    [-59, -31],
    [-63, -36],
    [-58, -40],
    [-51, -43],
    [-43, -45],
    [-36, -44],
    [-26, -42],
  ]);
  lane(2.28, [
    [-54, -11],
    [-55, -18],
    [-55, -25],
  ]);
  lane(
    2.15,
    [
      [-60, 3],
      [-56, 8.7],
      [-44, 9],
      [-32, 8.3],
      [-21, 8.855],
    ],
    'bank'
  );
  lane(
    2,
    [
      [-35, 0],
      [-33, 8.5],
    ],
    'bank'
  );
  // 东岸：画坊临水，穿过北面的林荫道可从两边绕进乐园。
  lane(3.25, [
    [21, 1.9],
    [26, 1.9],
    [35, 4],
    [43, 3],
    [49, 0],
    [56, 0],
    [63, -2],
    [65, -8],
    [61, -10],
    [52, -12],
    [43, -16],
    [37, -14],
    [30, -9],
    [25, -8],
    [24, -3],
    [26, 1.9],
  ]);
  lane(2.41, [
    [44, 2],
    [43, -6],
    [45, -10],
    [44, -15],
  ]);
  lane(2.88, [
    [26, -8],
    [24, -16],
    [27, -22],
    [35, -25],
    [43, -26],
    [51, -24],
    [59, -26],
    [65, -27],
    [65.44, -36],
    [61, -42],
    [53, -42],
    [46, -43],
    [38, -41],
    [29, -38],
    [25, -39],
  ]);
  lane(2.38, [
    [52, -12],
    [50, -19],
    [51, -26],
    [50, -34],
    [53, -42],
  ]);
  lane(2.29, [
    [29, -38],
    [30, -31],
    [29, -23],
  ]);
  lane(
    2.15,
    [
      [21, 8.855],
      [32, 9.5],
      [48, 8.2],
      [59, 9.1],
      [64, 6],
      [62, -2],
    ],
    'bank'
  );
  lane(
    2,
    [
      [46, 8.5],
      [48, 0],
    ],
    'bank'
  );
  // 北面的湖滨步道把两翼接成环，去对街可以不折返镇中心。
  lane(2.9, [
    [-26, -42],
    [-20, -42],
    [-14, -37],
    [-4, -35],
    [6, -35],
    [18, -37],
    [25, -39],
  ]);
  lane(
    2.09,
    [
      [-20, -42],
      [-16, -51],
      [-8, -54],
      [3, -55],
      [13, -53],
      [18, -48],
      [18, -37],
    ],
    'bank'
  );
  lane(
    2.47,
    [
      [0, -54.75],
      [0, -35],
    ],
    'bridge'
  );
  // 前院留空，人行道从门阶连到街上。
  for (const a of [...addresses, ...districts]) {
    lane(
      a.lots ? 3.1 : 1.86,
      [
        [a.x, a.z - 0.97],
        [a.x, a.z + 3.94],
      ],
      'entry'
    );
  }
  // 中段沿用三维农场原有的十字田埂。林间段由 layPaths 铺设。
  const farmZ = farmCenter.z,
    left = farmCenter.x - 8.6,
    right = farmCenter.x + 8.6;
  lane(
    2.36,
    [
      [-24.7, farmZ],
      [left, farmZ],
    ],
    'trail'
  );
  lane(
    2.36,
    [
      [left, farmZ],
      [right, farmZ],
    ],
    'center'
  );
  lane(
    2.36,
    [
      [right, farmZ],
      [25.4, farmZ],
    ],
    'trail'
  );
  lane(
    2.42,
    [
      [lakePathX, farmZ],
      [lakePathX, -35.08],
    ],
    'trail'
  );
  return paths;
}
const townPaths = makeTownPaths();
function eachSegment(path, fn) {
  const pts = path.points;
  for (let j = 1; j < pts.length; j++) fn(...pts[j - 1], ...pts[j]);
}
