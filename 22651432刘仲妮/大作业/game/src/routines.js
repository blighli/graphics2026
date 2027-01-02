// 居民的一天。每一站用场景坐标表示，室内的地图锚点是入口。
// 地名、停步位置、可选的室内场景。街角的模型围绕这些位置摆放。
const townStops = {
  clock: ['钟楼花园', -46, -34.6],
  books: ['换书亭', -55, -33],
  library: ['森林书屋前', -50.8, -43.8],
  telescope: ['山坡望远镜', -28.4, -47.4],
  lake: ['湖心桥', 0, -44.6],
  reeds: ['睡莲池边', -8.6, -36.8],
  overlook: ['北岸林径', 13.2, -51.8],
  mail: ['信件角', -36, -6.35],
  picnic: ['野餐草坪', -61, -20.4],
  flowers: ['花市', -47, -5.8],
  glass: ['花语温室前', -33, -14.74],
  pear: ['果树小径', -44, 4.8],
  west: ['西街', -17.827, 1.881],
  crops: ['屋后农场', farmCenter.x, farmCenter.z],
  gate: ['花架秋千', -2.527, 2.11],
  plaza: ['喷泉广场', 6.574, -1.455],
  band: ['喷泉南阶', 5.18, 5.49],
  oven: ['麦穗面包屋', bakeryDoor.x, bakeryDoor.z, 'bakery'],
  quay: ['河畔码头', -0.26, 10.45],
  stars: ['河畔观星台', 4, 10.54],
  river: ['河畔步道', 11.86, 8.672],
  stand: ['河边画架', 27.5, 6.76],
  prints: ['晾画小院', 39.2, -7.57],
  studio: ['河畔画坊前', 52, -0.84],
  tea: ['河畔茶席', 56.7, 6.38],
  east: ['海盐街口', 24.6, -6.39],
  sign: ['向阳路口', 38.24, -25.24],
  ramp: ['滑板坡', 43.65, -37.4],
  show: ['露天乐台', 55.5, -35.65],
  kiosk: ['汽水车', 54.1, -46.27],
  park: ['星光乐园前', 60, -42.2],
  balloons: ['彩球广场', 44, -31],
};
// 每行是「步速、依次出发的时刻和活动」。时刻写作 HHMM。
// 一些站点在不同的日子轮换。末项是离开最后一站、出发回家的时刻。
const routines = {
  INTJ: [
    1.26,
    [635, 'clock', '核对钟楼图纸', 'write'],
    [910, 'lake', '量桥面的跨度', 'look'],
    [1150, 'library', '查建筑年鉴', 'read'],
    [1425, 'prints', '研究透视线', 'write', 'books', '整理旧图册'],
    [1700, 'clock', '校准时针', 'work'],
    1850,
  ],
  INTP: [
    1.28,
    [813, 'telescope', '调试目镜', 'look'],
    [1032, 'books', '翻星图册', 'read'],
    [1240, 'lake', '算水波的周期', 'look', 'overlook', '追踪云影'],
    [1508, 'library', '解一页谜题', 'write'],
    [1755, 'telescope', '等第一颗星', 'look'],
    2028,
  ],
  ENTJ: [
    1.65,
    [625, 'sign', '规划集市动线', 'write'],
    [842, 'flowers', '给花市排摊位', 'wave'],
    [1115, 'plaza', '召集摊主', 'wave'],
    [1342, 'east', '核对送货表', 'write', 'studio', '看展场图纸'],
    [1655, 'show', '安排开场次序', 'wave'],
    1915,
  ],
  ENTP: [
    1.57,
    [733, 'west', '试飞纸飞机', 'wave'],
    [945, 'clock', '拆解钟摆原理', 'work'],
    [1204, 'books', '交换怪点子', 'read', 'library', '找机械插画'],
    [1452, 'ramp', '测滑板的速度', 'look'],
    [1732, 'kiosk', '试新配方', 'work'],
    1952,
  ],
  INFJ: [
    1.18,
    [621, 'reeds', '安静听水声', 'look'],
    [840, 'mail', '寄出晨间来信', 'write'],
    [1110, 'library', '收集旧明信片', 'read'],
    [1330, 'picnic', '给远方写信', 'write', 'pear', '在树下写信'],
    [1623, 'west', '等回信', 'read'],
    1830,
  ],
  INFP: [
    1.17,
    [707, 'glass', '照料新花苗', 'tend'],
    [916, 'flowers', '挑一束雏菊', 'tend'],
    [1140, 'reeds', '写一首睡莲小诗', 'write', 'lake', '写一首水面小诗'],
    [1418, 'books', '在旧书里夹花瓣', 'read'],
    [1645, 'picnic', '听草叶的声音', 'look'],
    1840,
  ],
  ENFJ: [
    1.51,
    [640, 'band', '带大家练声', 'music'],
    [908, 'show', '排练和声', 'music'],
    [1152, 'kiosk', '给团员带汽水', 'wave'],
    [1420, 'plaza', '招募新团员', 'wave', 'east', '邀请路人试唱'],
    [1705, 'band', '指挥黄昏合唱', 'music'],
    1940,
  ],
  ENFP: [
    1.66,
    [751, 'gate', '给新邻居带路', 'wave'],
    [935, 'park', '画摩天轮游记', 'write'],
    [1129, 'overlook', '找一条新路', 'look', 'lake', '记下过桥的人'],
    [1357, 'mail', '寄旅行明信片', 'write'],
    [1720, 'river', '追着晚霞散步', 'wave'],
    2000,
  ],
  ISTJ: [
    1.43,
    [600, 'east', '核对早班时刻', 'write'],
    [816, 'quay', '登记靠岸的船', 'write'],
    [1020, 'sign', '巡查路牌', 'work'],
    [1304, 'clock', '按钟声对时', 'look', 'telescope', '核对方位'],
    [1604, 'quay', '整理最后一班船票', 'read'],
    1836,
  ],
  ISFJ: [
    1.36,
    [610, 'oven', '烤第一炉面包', 'work'],
    [1010, 'crops', '挑新鲜的原料', 'tend'],
    [1124, 'oven', '分装午餐面包', 'work'],
    [1404, 'tea', '送下午茶', 'wave', 'picnic', '送野餐点心'],
    [1634, 'oven', '准备明天的面团', 'work'],
    1858,
  ],
  ESTJ: [
    1.61,
    [613, 'park', '检查开园准备', 'work'],
    [829, 'east', '检查路灯', 'write'],
    [1040, 'flowers', '清点摊位', 'write'],
    [1320, 'quay', '核对靠岸记录', 'read', 'plaza', '核对值班表'],
    [1613, 'sign', '收好巡街记录', 'write'],
    1903,
  ],
  ESFJ: [
    1.39,
    [659, 'flowers', '买茶桌上的花', 'tend'],
    [927, 'picnic', '摆好野餐垫', 'work'],
    [1159, 'band', '约大家来喝茶', 'wave', 'river', '送手作小饼干'],
    [1350, 'tea', '主持下午茶', 'wave'],
    [1711, 'studio', '替画展布置鲜花', 'tend'],
    1923,
  ],
  ISTP: [
    1.37,
    [642, 'ramp', '拧紧滑板轮轴', 'work'],
    [857, 'lake', '检查桥的榫卯', 'work'],
    [1120, 'prints', '修理画框', 'work', 'stand', '修理木画架'],
    [1343, 'park', '给转轴上油', 'work'],
    [1659, 'ramp', '试试新坡道', 'skate'],
    1909,
  ],
  ISFP: [
    1.23,
    [724, 'river', '给晨光调色', 'write'],
    [952, 'studio', '挑颜料', 'work'],
    [1217, 'stand', '画水面的倒影', 'write', 'prints', '试一组新颜色'],
    [1457, 'glass', '写生花房', 'write'],
    [1739, 'reeds', '画一幅落日', 'write'],
    1931,
  ],
  ESTP: [
    1.77,
    [736, 'park', '挑战开场第一圈', 'wave'],
    [900, 'ramp', '练滑板转身', 'skate'],
    [1127, 'river', '沿河练加速', 'skate', 'east', '绕街角练加速'],
    [1443, 'lake', '挑战直线平衡', 'skate'],
    [1709, 'park', '约一场竞速', 'wave'],
    2009,
  ],
  ESFP: [
    1.6,
    [827, 'kiosk', '给朋友带汽水', 'wave'],
    [1018, 'balloons', '试一支新曲', 'music'],
    [1226, 'tea', '即兴弹一小段', 'music', 'studio', '为画展开场'],
    [1435, 'band', '带路人打拍子', 'music'],
    [1725, 'show', '开露天音乐会', 'music'],
    2034,
  ],
};
// 同一地点有活动搭档时，站在不同一侧，留出玩家走近说话的空间。
const activityOffsets = {
  INTJ: { lake: [0, 3.06], library: [-1.46, 0], books: [0, 3.15] },
  ENTJ: { flowers: [3.12, 0], show: [-2.9, 0] },
  ENTP: { books: [-3.07, 0], library: [0, 3.12] },
  INFJ: { library: [1.77, 0] },
  ENFJ: { band: [-2.87, 0] },
  ENFP: { lake: [0, -3.06] },
  ISFJ: { tea: [3.01, 0] },
  ESTJ: { park: [-2.88, 0], flowers: [0, 3.07] },
  ISTP: { ramp: [-2.52, 1.97] },
  ESFP: { tea: [-3.12, 0], studio: [2.78, 0] },
};
function dayPlan(i, day) {
  const profile = routines[people[i].id],
    a = addresses[i];
  const house = {
    key: 'home',
    place: a.street + ' ' + a.number + ' 号',
    x: a.x,
    z: a.z,
    inside: 'home',
    activity: '在家休息',
    gesture: 'rest',
  };
  const at = (hhmm) => Math.floor(hhmm / 100) * 60 + (hhmm % 100);
  const rows = profile.slice(1, -1).map(([when, key, activity, gesture, alt, other]) => {
    if (day % 2 === 1 && alt) {
      key = alt;
      activity = other;
    }
    const [place, x, z, inside] = townStops[key];
    const [dx, dz] = activityOffsets[people[i].id]?.[key] || [0, 0];
    return { start: at(when), key, place, x: x + dx, z: z + dz, activity, gesture, inside };
  });
  return [{ ...house, start: 0 }, ...rows, { ...house, start: at(profile.at(-1)) }];
}
// 非玩家角色只保存游戏时钟，不另外保存坐标。按当天分钟在路线的累计长度上采样，
// 因此读档、快进、室内外切换、暂停后恢复时，街景和地图都能得到同一个位置。
function makeRoutines(nav, extend = null) {
  const plans = people.map((_, i) => [dayPlan(i, 0), dayPlan(i, 1)]);
  function sample(i, minutes) {
    const base = plans[i][Math.floor(minutes / 1440) % 2];
    const plan = extend ? extend(base, i, minutes) : base, now = minutes % 1440;
    let k=plan.length-1;
    while (k>0 && plan[k].start>now) --k;
    const stop=plan[k], before=plan[k-1]||stop, next=plan[k+1], target=townStops[stop.key];
    const flags=(k===0?1:0)|(!next?2:0)|(stop.inside?4:0)|(stop.key==='lake'?8:0)
      |(stop.gesture==='skate'?16:0)|(['tend','work','look'].includes(stop.gesture)&&target?32:0);
    const [x,z,angle,speed,moving]=nativeResident(nav.id,i,[
      before.x,before.z,stop.x,stop.z,target?.[1]||0,target?.[2]||0,
      now-stop.start,(next?.start??1259)-now,routines[people[i].id][0],townUnit],flags);
    if(moving){
      const homeward=stop.key==='home', destination=stop.place.replace(/前$/,'');
      return {x,z,angle,key:stop.key,place:stop.place,gesture:'walk',speed,
        activity:homeward?'正在回家':'前往'+destination,status:homeward?'回家路上':'去'+destination,moving:true};
    }
    return {...stop,x,z,angle,speed,moving:false,status:stop.inside==='home'?'在家休息':stop.place};
  }
  return { sample, plans };
}
