// 每一行都是角色自己的设计。发根、发梢参照四组人物色板，衣料继续用本组颜色。
const styles = {
  INTJ: ['#684d7d', '#947aa8', '斜梳短发', '钟楼礼服', '凝神', -0.019, 0.052, 0.026, 'flat'],
  INTP: ['#76475f', '#b47c97', '玫瑰高马尾', '星象研究服', '好奇', 0.108, 0.098, -0.021, 'o'],
  ENTJ: ['#2e3038', '#50545b', '高束长尾', '指挥官礼服', '笃定', -0.014, 0.065, 0.062, 'confident'],
  ENTP: ['#525259', '#88878b', '银灰侧分', '绅士马甲', '机敏', -0.13, 0.069, 0.047, 'smirk'],
  INFJ: ['#a3a4a4', '#e3e3df', '银白长发', '信使长袍', '和蔼', 0.067, 0.055, -0.031, 'kind'],
  INFP: ['#a1af3a', '#c6d650', '花环长发', '花园斗篷', '恬静', -0.098, 0.081, -0.012, 'soft'],
  ENFJ: ['#292a32', '#48484b', '乌木束发', '领唱披风', '温和', 0.024, 0.069, 0.021, 'warm'],
  ENFP: ['#348f74', '#60c4a2', '薄荷翘发', '旅行背包', '惊喜', 0.136, 0.094, -0.019, 'laugh'],
  ISTJ: ['#a0a5ae', '#dbdee0', '整齐银发', '车站制服', '专注', 0, 0.063, 0.01, 'serious'],
  ISFJ: ['#34333a', '#57595e', '巧克力短发', '甜点师围裙', '柔和', -0.071, 0.076, -0.033, 'sweet'],
  ESTJ: ['#48484d', '#696c72', '利落高束', '管家套装', '干练', 0.007, 0.057, 0.046, 'firm'],
  ESFJ: ['#292633', '#44434c', '爱心半扎', '下午茶礼裙', '亲切', 0.114, 0.074, -0.012, 'beam'],
  ISTP: ['#855915', '#c29814', '凌乱金棕', '木工背带装', '专心', -0.05, 0.053, 0.028, 'squint'],
  ISFP: ['#ae7f08', '#e0b331', '蓬松蜜金', '画室工作服', '出神', 0.127, 0.082, -0.008, 'dream'],
  ESTP: ['#906011', '#bf8a10', '上扬金发', '滑板夹克', '自信', -0.096, 0.062, 0.054, 'grin'],
  ESFP: ['#323139', '#545256', '舞台波浪', '乐手星光裙', '雀跃', -0.11, 0.092, -0.016, 'song'],
};
// 角色设定表。四个色系依次给出深色、主色、亮色、浅色、发色、发梢和点缀色。
const palettes = [
  ['#563e76', '#8963b1', '#b68cd3', '#ede3f7', '#533e71', '#785993', '#f0bd55'],
  ['#155d50', '#349268', '#69bb79', '#d9f2da', '#23584e', '#317863', '#fac459'],
  ['#2d547c', '#4389bc', '#74badd', '#ddf1fd', '#324e69', '#477399', '#f7a16f'],
  ['#984921', '#e79430', '#f8c153', '#fff0cd', '#85452e', '#a86036', '#45ad9e'],
];
// ID、称号、名字、职业、特质、专属装饰、性别。对白单独存放在 stories.js。
const people = [
  ['INTJ', '建筑师', '知远', '钟楼设计师', '沉思 · 规划 · 独立', 'diamond', 1],
  ['INTP', '逻辑学家', '小弦', '天文爱好者', '好奇 · 分析 · 求知', 'round', 0],
  ['ENTJ', '指挥官', '南乔', '集市发起人', '果断 · 领导 · 远见', 'crest', 0],
  ['ENTP', '辩论家', '言午', '发明家', '机敏 · 思辨 · 创新', 'bolt', 1],
  ['INFJ', '提倡者', '青葵', '信件收藏家', '洞察 · 坚定 · 温柔', 'leaf', 1],
  ['INFP', '调停者', '小满', '花园诗人', '理想 · 共情 · 想象', 'daisy', 0],
  ['ENFJ', '主人公', '夏和', '合唱团长', '热忱 · 感召 · 协作', 'laurel', 1],
  ['ENFP', '竞选者', '栗子', '旅行绘本家', '自由 · 灵感 · 热情', 'star', 0],
  ['ISTJ', '物流师', '石川', '车站管理员', '细致 · 务实 · 可靠', 'square', 1],
  ['ISFJ', '守卫者', '安安', '面包师', '体贴 · 耐心 · 守护', 'bow', 0],
  ['ESTJ', '总经理', '方正', '街区管家', '秩序 · 行动 · 担当', 'cap', 1],
  ['ESFJ', '执政官', '棉棉', '茶会主人', '友善 · 关怀 · 分享', 'heart', 0],
  ['ISTP', '鉴赏家', '阿拓', '木匠', '冷静 · 探索 · 巧手', 'goggle', 1],
  ['ISFP', '探险家', '桃乐', '写生画家', '敏锐 · 审美 · 随性', 'beret', 0],
  ['ESTP', '企业家', '飞白', '滑板少年', '直接 · 活力 · 冒险', 'band', 1],
  ['ESFP', '表演者', '可颂', '街头乐手', '乐观 · 节奏 · 表达', 'note', 0],
].map(([id, title, name, job, traits, detail, gender], i) => ({
  id,
  title,
  name,
  job,
  traits,
  detail,
  gender,
  hair: 5,
  outfit: 4,
  style: styles[id],
  group: i >> 2,
  colors: palettes[i >> 2],
}));
const person = Object.fromEntries(people.map((p) => [p.id, p]));
// 0 到 9 沿用旧存档。人格预设和组内款随性别改变轮廓，NPC 保留原造型。
// 每项为 [界面名称, 三维造型编号]。另一个性别的专属造型也保留此人格的发色与标志。
const alternateCuts = {
  INTJ: ['紫藤侧髻', 'architect'],
  INTP: ['玫瑰乱卷', 'stargazer'],
  ENTJ: ['黑曜背头', 'commander'],
  ENTP: ['银灰侧卷', 'inventor'],
  INFJ: ['银月长辫', 'moonlight'],
  INFP: ['花冠碎发', 'meadow'],
  ENFJ: ['桂冠长卷', 'choir'],
  ENFP: ['薄荷飞翘', 'traveler'],
  ISTJ: ['银灰齐肩', 'conductor'],
  ISFJ: ['可可碎盖', 'baker'],
  ESTJ: ['干练盘发', 'manager'],
  ESFJ: ['茶栗偏分', 'host'],
  ISTP: ['工坊双束', 'maker'],
  ISFP: ['蜜金长尾', 'painter'],
  ESTP: ['疾风高尾', 'skater'],
  ESFP: ['舞台飞刺', 'musician'],
};
const groupHair = [
  [['星轨侧束'], ['星轨斜分', 'orbit']],
  [['藤叶双辫'], ['松风束发', 'pine']],
  [['丝带低髻'], ['海盐短发', 'sailor']],
  [['逐风短尾', 'runner'], ['逐风短刺']],
];
// 同一列为切换性别时互相对应的款式。使用固定编号便于保留存档。
const cutLibrary = [
  [
    ['蜜桃双丸', 'peach'],
    ['蝶结高尾', 'ponytail'],
    ['齐刘海姬发', 'princess'],
    ['云朵长卷', 'waves'],
    ['鱼骨侧辫', 'braid'],
    ['外翘短发', 'flip'],
    ['星砂双尾', 'twintails'],
    ['花簪低髻', 'chignon'],
    ['缎带半扎', 'ribbon'],
  ],
  [
    ['松散中分', 'parted'],
    ['清爽寸头', 'crew'],
    ['复古飞机头', 'quiff'],
    ['绵羊小卷', 'curls'],
    ['武士髻', 'knot'],
    ['层次狼尾', 'wolf'],
    ['蘑菇碎盖', 'bowl'],
    ['运动发带', 'court'],
    ['刺猬短发', 'spikes'],
  ],
];
const cutSlots = cutLibrary.map((rows, g) => rows.map((_, i) => 10 + g * 9 + i));
const hairs = ['微卷长发', '清爽短发', '齐耳短发', '高丸子头', '蓬松卷发', '专属发型'];
function hairDesign(spec, gender, index) {
  if (index === 5) return gender === spec.gender ? [spec.style[2]] : alternateCuts[spec.id];
  if (index === 6 + spec.group) return groupHair[spec.group][gender];
  if (index >= 10) return cutLibrary[gender][cutSlots[gender].indexOf(index)];
  return [hairs[index]];
}
// 服装编号 0 到 8 与旧存档相同。角色的原版专属服保留，另一套按同一职业重新剪裁。
const outfits = ['林间斗篷', '学院制服', '园艺背带裤', '暖风大衣', '专属服装'];
const alternateSuits = {
  INTJ: '钟楼礼裙',
  INTP: '星象实验袍',
  ENTJ: '统领披风',
  ENTP: '燕尾礼裙',
  INFJ: '林间信使裙',
  INFP: '花园马甲',
  ENFJ: '领唱长裙',
  ENFP: '远行夹克',
  ISTJ: '站务套裙',
  ISFJ: '烘焙工作服',
  ESTJ: '管家风衣',
  ESFJ: '茶会马甲',
  ISTP: '木工连体裤',
  ISFP: '写生罩衫',
  ESTP: '滑板短夹克',
  ESFP: '乐队礼服',
};
const groupSuits = [
  ['占星披裙', '星图长衫'],
  ['森叶花裙', '苔原披肩'],
  ['水手百褶裙', '航海衫'],
  ['网球套裙', '日光球衣'],
];
const suitLibrary = [
  [
    ['花茶蓬蓬裙', 'petals'],
    ['原野骑装', 'rider'],
    ['灯笼袖套装', 'blouse'],
    ['菱格背心裙', 'college'],
    ['月光舞裙', 'moon'],
    ['露营短裤', 'camp'],
    ['烘焙围裙', 'pinafore'],
    ['绒球连帽衫', 'fluffy'],
    ['珍珠套裙', 'pearl'],
    ['交领长裙', 'silk'],
  ],
  [
    ['领结马甲', 'waistcoat'],
    ['飞行夹克', 'pilot'],
    ['盘扣长衫', 'mandarin'],
    ['菱格针织衫', 'knit'],
    ['星夜燕尾服', 'tails'],
    ['探险工装', 'explorer'],
    ['工坊背心', 'tools'],
    ['棒球外套', 'varsity'],
    ['双排扣风衣', 'trench'],
    ['山间羽织', 'haori'],
  ],
];
const suitSlots = suitLibrary.map((rows, g) => rows.map((_, i) => 9 + 10 * g + i));
function suitDesign(spec, gender, index) {
  if (index === 4) return gender === spec.gender ? [spec.style[3]] : [alternateSuits[spec.id], spec.id];
  if (index === 5 + spec.group)
    return [
      groupSuits[spec.group][gender],
      gender ? null : ['celestial', 'leaves', 'sailor', 'tennis'][spec.group],
    ];
  if (index >= 9) return suitLibrary[gender][suitSlots[gender].indexOf(index)];
  return [outfits[index]];
}
const groupNames = ['紫组', '绿组', '蓝组', '黄组'];
const wardrobe = {
  hair: {
    label: '发型',
    icon: 'hair',
    design: hairDesign,
    slots: cutSlots,
    signature: 5,
    groupStart: 6,
    common: [0, 1, 2, 3, 4],
  },
  outfit: {
    label: '服装',
    icon: 'shirt',
    design: suitDesign,
    slots: suitSlots,
    signature: 4,
    groupStart: 5,
    common: [0, 1, 2, 3],
  },
};
const styleKeys = Object.keys(wardrobe);
function looksFor(id, part, gender = person[id].gender) {
  const w = wardrobe[part],
    base = [w.signature, w.groupStart + person[id].group];
  return base.concat(w.slots[gender], w.common);
}
function styleLabel(id, part, index, gender = person[id].gender) {
  const p = person[id],
    w = wardrobe[part];
  const [name] = w.design(p, gender, index);
  const scope =
    index === w.signature
      ? '专属'
      : index === w.groupStart + p.group
        ? groupNames[p.group]
        : w.common.includes(index)
          ? '通用'
          : gender
            ? '男生'
            : '女生';
  return { name, scope };
}
function switchGender(actor, gender) {
  const next = { ...actor, gender };
  for (const part of styleKeys) {
    const slots = wardrobe[part].slots;
    const index = slots[actor.gender].indexOf(actor[part]);
    if (index >= 0) next[part] = slots[gender][index];
  }
  return next;
}
// 切换人格、读取存档、随机搭配和手动选择始终共用同一份许可列表。
function outfitFor(input, id = input.id) {
  const result = {
    id,
    name: input.name ?? '',
    gender: input.gender === 1 ? 1 : 0,
    hair: input.hair,
    outfit: input.outfit,
  };
  for (const part of styleKeys) {
    const choices = looksFor(id, part, result.gender);
    if (!choices.includes(result[part])) result[part] = choices[0];
  }
  return result;
}
const crops = [
  { name: '胡萝卜', color: '#fa843c', seconds: 12 },
  { name: '草莓', color: '#ef5254', seconds: 20 },
  { name: '向日葵', color: '#ffc82d', seconds: 28 },
  { name: '番茄', color: '#ef6141', seconds: 16 },
  { name: '南瓜', color: '#ffa243', seconds: 35 },
  { name: '玉米', color: '#ffce46', seconds: 24 },
];
const furniture = [
  ['沙发', '苔绿双人椅', '蜜橘沙发', '蓝莓格调', '粉樱软座'],
  ['地毯', '燕麦圆毯', '海盐条纹', '春日花毯', '赤陶方毯'],
  ['靠窗', '龟背竹', '小书柜', '落地灯', '向日葵'],
  ['墙面', '奶油白', '鼠尾草', '樱桃粉', '雾霾蓝'],
  ['茶几', '木圆桌', '书堆', '小茶桌', '留空'],
];
// 镜头朝向 -Z。农场在家门正北，屋右侧的巷子直通后院。
const door = { x: -7.8, z: -3.38 };
const farmCenter = { x: door.x, z: door.z - 17 };
const bakeryDoor = { x: 5, z: -4.81 };
const farmLaneX = door.x + 4.53;
// 存档、道路、碰撞和日程都使用原来的布局坐标。仅在户外换算成实际米数。
// 保持旧档落点、室内比例、人物身高与设置中的米/秒不变。
const townUnit = 0.82;
const townLimits = { x1: -69, x2: 69, z1: -57.5, z2: 11.33 };
// 两条田埂将 24 块田分为四畦，前六个位置沿用旧存档的编号。
const gardens = Array.from({ length: 24 }, (_, i) => {
  const bank = Math.floor(i / 6);
  const dx = (i % 3) * 1.965 + 1.812;
  return {
    x: farmCenter.x + (bank % 2 ? dx : -dx),
    z: farmCenter.z + (bank < 2 ? -1 : 1) * (2.213 + (Math.floor(i / 3) % 2) * 1.983),
  };
});
// 仅保存颜色编号和笔迹坐标，旧版进度也能得到独立的空白记录。
const brushColors = ['#fff9d7', '#fbc73f', '#fb7752', '#d54b70', '#8255ad', '#198592', '#22446c', '#57342c'];
function cleanStrokes(input) {
  if (!Array.isArray(input)) return [];
  return input
    .slice(0, 100)
    .filter(
      (line) =>
        Array.isArray(line) &&
        line.length >= 4 &&
        line.length <= 602 &&
        line.length % 2 === 0 &&
        brushColors[line[0]] &&
        Number.isInteger(line[0]) &&
        [5, 13, 28].includes(line[1]) &&
        line.slice(2).every((v, i) => Number.isInteger(v) && v >= 0 && v <= (i % 2 ? 600 : 900))
    )
    .map((line) => line.slice());
}
function tripRecords(input) {
  const valid = (k) => [0, 1, 2].includes(k);
  return {
    read: [0, 1, 2].map((i) => input?.read?.[i] === true),
    blossom: input?.blossom === true,
    bouquet: valid(input?.bouquet) ? input.bouquet : -1,
    strokes: cleanStrokes(input?.strokes),
    framed: valid(input?.framed?.sky)
      ? { sky: input.framed.sky, strokes: cleanStrokes(input.framed.strokes) }
      : null,
    rides: Number.isSafeInteger(input?.rides) && input.rides >= 0 ? input.rides : 0,
  };
}
function restoreTown(s) {
  if (
    ![1, 2].includes(s?.v) ||
    !Object.hasOwn(person, s.actor?.id) ||
    !Array.isArray(s.plots) ||
    ![6, gardens.length].includes(s.plots.length) ||
    s.plots.some((p) => p != null && (!Number.isInteger(p.crop) || !crops[p.crop])) ||
    (s.minutes != null && (!Number.isFinite(s.minutes) || s.minutes < 0)) ||
    (s.actor.name != null && typeof s.actor.name !== 'string')
  )
    return null;
  const fresh = newTown();
  // 旧农场中心在 (30.7, 1.86)。保留玩家在田间的相对位置，旧路上的人回到新入口。
  let { x, z } = s;
  if (!Number.isFinite(x) || !Number.isFinite(z)) ({ x, z } = fresh);
  if ((s.layout ?? 0) < 3 && x > 20.8) {
    if (x < 22 || z > 8.2 || z < -4.4) {
      x = farmLaneX;
      z = 0;
    } else {
      x = farmCenter.x + (x - 30.7);
      z = farmCenter.z + (z - 1.86);
    }
  }
  // 旧住宅街沿横轴排列。把在街上存档的玩家移到相应门前，镇中心与农场坐标不变。
  if (s.layout === 3 && Math.abs(x) > 21) {
    const block = x < -62.5 ? 0 : x < 0 ? 1 : x < 62.5 ? 2 : 3;
    const dx = x - [-83, -42, 42, 83][block];
    const slot = Math.max(-2, Math.min(2, Math.round(dx / 8)));
    const site = slot ? addresses[block * 4 + slot + (slot < 0 ? 2 : 1)] : districts[block];
    x = site.x;
    z = site.z + 1.45;
  }
  // 早期版本的外出名单已由日程取代，读档时只保留游戏进度。
  const { roster, ...saved } = s;
  return {
    ...fresh,
    ...saved,
    life: lifeRecord(s.life),
    items: counts(s.items, crops.length),
    cooked: counts(s.cooked, dishNames.length),
    layout: 4,
    stamps: fresh.stamps.map((_, i) => s.stamps?.[i] === true),
    trips: tripRecords(s.trips),
    excursions: districts.map((_, i) => ([0, 1, 2].includes(s.excursions?.[i]) ? s.excursions[i] : -1)),
    x,
    z,
    v: 2,
    actor: outfitFor(s.actor),
    plots: fresh.plots.map((_, i) => s.plots[i] ?? null),
  };
}
const SAVE_KEY = 'sixteen-town-v1';
function newTown() {
  return {
    v: 2,
    layout: 4,
    stamps: streetCorners.map(() => false),
    trips: tripRecords(),
    excursions: districts.map(() => -1),
    minutes: 540,
    paused: false,
    cooked: dishNames.map(() => 0),
    life: lifeRecord(),
    stars: 0,
    tea: 0,
    actor: { id: 'INFP', gender: 0, hair: 5, outfit: 4, name: '' },
    plots: gardens.map(() => null),
    items: crops.map(() => 0),
    bonds: {},
    fun: 0,
    decor: [0, 0, 0, 0, 0],
    decorated: false,
    x: -5.6,
    z: 1.3,
  };
}
function plotState(plot, now = Date.now()) {
  if (!plot) return { stage: 0, label: '播种' };
  if (!plot.water) return { stage: 1, label: '浇水' };
  const [stage,left]=nativeCrop(crops[plot.crop].seconds,(now-plot.water)/1000);
  return {stage,label:left?'生长中 '+left+' 秒':'收获',left};
}

// 西北书屋、西南温室、东南画坊、东北乐园。每块住宅地为 [门前 x, 门前 z, 朝向角度]，负 z 为北。
// 同一套坐标用于场景建模、自动寻路、居民散步、地图和手册。
const districts = [
  {
    street: '紫藤巷',
    x: -51,
    z: -47,
    lots: [
      [-62, -40, 21],
      [-37, -48, -12],
      [-28, -33, -22],
      [-49, -28, 12],
    ],
    name: '森林书屋',
    icon: 'book',
    hint: '在书架挑书，去阅读桌读完收集书签',
    options: ['风的来信', '迟到的钟', '月亮的口袋'],
  },
  {
    street: '铃兰径',
    x: -33,
    z: -18,
    lots: [
      [-61, -12, 23],
      [-47, -17, 11],
      [-53, 0, 0],
      [-30.8, -4, -20],
    ],
    name: '花语温室',
    icon: 'sprout',
    hint: '挑选花色、浇灌花圃，把花束放回家',
    options: ['杏子橙', '蔷薇粉', '矢车菊蓝'],
  },
  {
    street: '海盐街',
    x: 52,
    z: -4,
    lots: [
      [30.8, -13, 17],
      [42, -19, -7],
      [61, -14, -20],
      [35, 0, -12],
    ],
    name: '河畔画坊',
    icon: 'edit',
    hint: '挑一幅河景作底画，动手画好再装裱',
    options: ['晨雾', '落霞', '星夜'],
  },
  {
    street: '向阳路',
    x: 60,
    z: -46,
    lots: [
      [29, -42, 18],
      [46, -47, 9],
      [60, -30, -15],
      [38, -29, -6],
    ],
    name: '星光乐园',
    icon: 'star',
    hint: '换灯光，坐摩天轮或旋转木马',
    options: ['柠檬汽水', '蜜桃晚霞', '星河漫游'],
  },
];
const homeDetails = [
  ['钟表阁', '我把钟楼的图纸改到了第七版。来，站在这扇窗前，刚好能看清分针。'],
  ['星图阁', '如果把屋顶掀开，今晚就能看见七颗星。嗯……得先解决下雨的问题。'],
  ['风帆居', '集市的新路线铺在桌上。你来挑一个摊位，剩下的交给我。'],
  ['发条屋', '这盏灯能靠争论发电。你不信？太好了，咱们已经开始了。'],
  ['信笺馆', '有些信寄给十年后的自己。我也替你留了一个空信封。'],
  ['雏菊屋', '我把掉在窗台上的花瓣夹进了书里。等到冬天，翻开就是春天啦。'],
  ['和声居', '我刚试过，这个角落的回声最温柔。来，你起个头，我来和声。'],
  ['远行屋', '快来快来！我画了一张会迷路的地图，每条岔路都有一家好吃的小店！'],
  ['时刻阁', '列车时刻表已经贴好了。窗边那把椅子，下午三点晒太阳最合适。'],
  ['麦香居', '我留了面包最松软的那一块。先坐坐吧，茶还有点烫呢。'],
  ['青瓦馆', '钥匙挂左边，雨伞放右边。客人的拖鞋？早就给你备好啦。'],
  ['茶糖屋', '你一来，第二只杯子就派上用场了！糖罐在你手边，随意加。'],
  ['橡木屋', '椅子刚修好。坐坐看，有一点晃我就再磨一下。'],
  ['水彩阁', '看，窗边那抹蓝……刚才还是灰的。我想把这一刻画下来。'],
  ['滑板屋', '这块板子是我第一次滑下长坡用的。下回去河边，我教你转弯！'],
  ['八音居', '欢迎来到我的客厅音乐会！今天只有一位听众，所以你可以随便点歌。'],
];
const addresses = people.map((p, i) => {
  const district = districts[p.group],
    [x, z, angle] = district.lots[i % 4];
  const yaw = (angle * Math.PI) / 180;
  return {
    x,
    z,
    yaw,
    centerX: x - 3.28 * Math.sin(yaw),
    centerZ: z - 3.28 * Math.cos(yaw),
    street: district.street,
    number: (i % 4) + 1,
    title: homeDetails[i][0],
    greeting: homeDetails[i][1],
  };
});
// 好感直接从历史记录推导。这样旧存档、切换存档及重新打开游戏的门锁不会出现分歧。
const friendAt = 9,
  giftPoints = 2;
function friendship(bond) {
  const valid = n => Number.isSafeInteger(n) && n>0?n:0;
  return nativeRelation(valid(bond?.visits),valid(bond?.gifts),valid(bond?.shared));
}
function relation(p) {
  return friendship(state.bonds[p.id]);
}

// 小镇日历与每个存档独立的生活记录。日期从入住第一天算起。
const seasons = ['春', '夏', '秋', '冬'];
const seasonDays = 4;
const weatherNames = ['晴', '多云', '小雨', '飘雪'];
const feastNames = ['春日花会', '星河烟火夜', '金穗丰收节', '暖冬雪人节'];
function townDate(minutes){return nativeCalendar(minutes);}
const fishNames = ['小银鱼', '锦鲤', '莲叶鳑鲏', '月光鲈', '彩鳍鳟', '蓝尾鲷', '灯笼鱼', '雪点鲑'];
const dishNames = [
  '胡萝卜面包',
  '草莓小派',
  '葵花籽饼干',
  '番茄方披萨',
  '南瓜布丁',
  '玉米松饼',
  '香草烤鱼',
  '苹果蛋挞',
  '云朵蛋糕',
];
const petTypes = ['橘猫', '小柴犬', '垂耳兔'];
const outingTypes = [
  'fish',
  'cook',
  'photo',
  'farm',
  'read',
  'ride',
  'art',
  'flower',
  'star',
  'stroll',
  'commons',
  'festival',
];
function counts(input, n) {
  return Array.from({ length: n }, (_, i) =>
    Number.isSafeInteger(input?.[i]) && input[i] > 0 ? input[i] : 0
  );
}
// 各玩法独立完成和跳过，农场仍保留地块编号。存档不包含 DOM、定时器或临时小游戏。
const guideSections = {
  walk: ['初到小镇', '街道上', ['walk']],
  chat: ['认识邻居', '靠近居民时', ['chat']],
  garden: ['农场种植', '屋后农场', ['plant', 'water', 'pick']],
  fish: ['湖岸钓鱼', '湖心桥、河畔码头', ['fish']],
  cook: ['烹饪', '麦穗面包屋', ['cook']],
  decor: ['房间装饰', '自己的小屋', ['decorSelect', 'decor']],
  invite: ['好友邀约', '小镇日记里的好友邀约', ['invite']],
  photo: ['拍照留念', '打开相机时', ['photo']],
};
const lessons = ['farm', ...Object.values(guideSections).flatMap((row) => row[2])];
function readGuide(input) {
  if (!input || typeof input !== 'object' || Array.isArray(input)) return null;
  const plot = input.plot;
  const topics = (key) =>
    Object.keys(guideSections).filter((k) => Array.isArray(input[key]) && input[key].includes(k));
  return {
    version: input.version === 2 ? 2 : 1,
    skipped: topics('skipped'),
    collapsed: topics('collapsed'),
    done: lessons.filter((k) => Array.isArray(input.done) && input.done.includes(k)),
    plot: Number.isInteger(plot) && gardens[plot] ? plot : -1,
  };
}
function learn(g, name, plot = -1) {
  if (!g || !lessons.includes(name) || g.done.includes(name)) return false;
  g.done.push(name);
  if (gardens[plot]) g.plot = plot;
  return true;
}
function guideComplete(g, section) {
  return g.done.includes(guideSections[section][2].at(-1));
}
function guiding(g, section) {
  return !!g && !g.skipped.includes(section) && !guideComplete(g, section);
}
function prepareGuides(s) {
  const l = s.life;
  if (l.guide?.version === 2) return;
  // 旧版已关闭搬家清单的玩家不会再次被要求走路或种田。
  const g = l.guide ?? readGuide({ skipped: ['walk', 'chat', 'garden'] });
  if (s.decorated) learn(g, 'decor');
  if (l.catches.some(Boolean)) learn(g, 'fish');
  if (s.cooked.some(Boolean) || l.chef.some(Boolean)) learn(g, 'cook');
  if (l.photos.length) learn(g, 'photo');
  if (l.buddy || l.outings.some(Boolean)) learn(g, 'invite');
  if (s.fun > 0) learn(g, 'pick');
  if (people.some((p) => s.bonds[p.id]?.visits)) learn(g, 'chat');
  g.version = 2;
  l.guide = g;
}
function lifeRecord(s = {}) {
  s = s || {};
  const num = (k, d = 0) => (Number.isSafeInteger(s[k]) && s[k] >= 0 ? s[k] : d);
  const validPet = [0, 1, 2].includes(s.pet?.kind);
  const photos = Array.isArray(s.photos)
    ? s.photos
        .filter(
          (p) =>
            p &&
            typeof p.src === 'string' &&
            p.src.length < 130000 &&
            /^data:image\/jpeg;base64,[\w+/=]+$/.test(p.src)
        )
        .slice(-10)
        .map((p) => ({ src: p.src, caption: String(p.caption || '').slice(0, 65) }))
    : [];
  // 旧版同行改成一起散步，已有的叶币、好感与相片都不重算。
  const active = s.buddy?.task === 'case' ? { ...s.buddy, task: 'stroll' } : s.buddy,
    dayInt = Number.isSafeInteger(active?.day) && active.day > 0;
  return {
    guide: readGuide(s.guide),
    leaves: num('leaves', 8),
    tilled: counts(s.tilled, 24),
    commons: counts(s.commons, 6),
    harvestDay: counts(s.harvestDay, 6),
    picked: num('picked'),
    flowerDay: num('flowerDay'),
    buddy:
      dayInt &&
      Number.isInteger(active.i) &&
      active.i >= 0 &&
      active.i < 16 &&
      outingTypes.includes(active.task)
        ? { i: active.i, task: active.task, day: active.day, done: active.done === true }
        : null,
    visitDay: num('visitDay'),
    outings: counts(s.outings, 16),
    visits: counts(s.visits, 16),
    catches: counts(s.catches, fishNames.length),
    fish: counts(s.fish, fishNames.length),
    best: counts(s.best, fishNames.length),
    food: counts(s.food, dishNames.length),
    chef: counts(s.chef, dishNames.length),
    chores: counts(s.chores, 3),
    stock: counts(s.stock, 2),
    farmLevel: counts(s.farmLevel, 3),
    pet: validPet
      ? {
          kind: s.pet.kind,
          name: String(s.pet.name || '团子').slice(0, 10),
          love: counts([s.pet.love], 1)[0],
        }
      : null,
    care: counts(s.care, 3),
    moments: Array.from({ length: 8 }, (_, i) => {
      const a = s.moments?.[i];
      return a && [0, 1].includes(a.choice) && Number.isSafeInteger(a.day) && a.day > 0
        ? {
            day: a.day,
            choice: a.choice,
            read: a.read === true,
            ...(i === 0 && [0, 1, 2, 3].includes(a.talent)
              ? { talent: a.talent, buds: counts(a.buds, 2).map((n) => Math.min(n, 2)) }
              : {}),
          }
        : null;
    }),
    walk:
      Number.isInteger(s.walk?.i) &&
      s.walk.i >= 0 &&
      s.walk.i < 8 &&
      !s.moments?.[s.walk.i] &&
      [1, 2].includes(s.walk.step)
        ? { i: s.walk.i, step: s.walk.step }
        : null,
    walkDay: num('walkDay'),
    festivals: counts(s.festivals, 4),
    photos,
    frame: Number.isInteger(s.frame) && photos[s.frame] ? s.frame : -1,
    diary: (Array.isArray(s.diary) ? s.diary : []).slice(-36).map((v) =>
      String(v)
        .slice(0, 108)
        .replace('「侦探搭档」', '「街角漫步」')
        .replace(/解开了「(?:消失的星星蛋糕|不署名的春信|半夜的咔嗒声)」。/, '和邻居度过了一个难忘的日子。')
    ),
    inviteDay: num('inviteDay'),
    photoGoals: counts(s.photoGoals, 4),
  };
}
function waterInRain(plots, now = Date.now()) {
  let n = 0;
  for (const p of plots)
    if (p && !p.water) {
      p.water = now;
      n++;
    }
  return n;
}
function petEligible(minutes) {
  return townDate(minutes).day >= 3;
}
function activeCompanion(data) {
  const b = data.life.buddy,
    d = townDate(data.minutes);
  return b && b.day === d.day && d.hour >= 6 && d.hour < 21 && friendship(data.bonds[people[b.i].id]).friend
    ? b
    : null;
}
