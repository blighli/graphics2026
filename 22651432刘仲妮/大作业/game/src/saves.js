// 旧版的唯一进度原地作为 01 号存档。每一份进度独立写入，列表只读取本游戏的键。
function createSaveStore(storage) {
  const prefix = SAVE_KEY + ':slot:';
  const key = (id) => (id === 1 ? SAVE_KEY : prefix + id);
  const temporary = new Map();
  const read = (id) => (storage ? storage.getItem(key(id)) : (temporary.get(id) ?? null));
  function list() {
    const ids = new Set(storage ? [1] : temporary.keys());
    if (storage) {
      for (let i = 0; i < storage.length; i++) {
        const k = storage.key(i);
        if (!k?.startsWith(prefix)) continue;
        const id = Number(k.slice(prefix.length));
        if (Number.isSafeInteger(id) && id > 1 && key(id) === k) ids.add(id);
      }
    }
    const slots = [];
    for (const id of ids) {
      const raw = read(id);
      if (raw === null) continue;
      let data = null;
      try {
        data = restoreTown(JSON.parse(raw));
      } catch {
        // 损坏的旧档单独标出，保留原文，不影响其他进度。
      }
      slots.push({ id, raw, data });
    }
    return slots.sort((a, b) => (b.data?.savedAt || 0) - (a.data?.savedAt || 0) || a.id - b.id);
  }
  function empty() {
    let id = 1;
    while (read(id) !== null) id++;
    return { id, raw: null };
  }
  function write(slot, data) {
    // 另一个实例可能在捏人期间保存过。再次核对选中的版本，避免静默替换新进度。
    if (read(slot.id) !== slot.raw) return false;
    const raw = JSON.stringify({ ...data, savedAt: Date.now() });
    if (storage) storage.setItem(key(slot.id), raw);
    else temporary.set(slot.id, raw);
    slot.raw = raw;
    slot.data = data;
    return true;
  }
  return { list, empty, write, persistent: !!storage };
}

const saves = (() => {
  try {
    desktopStore.getItem(SAVE_KEY);
    return createSaveStore(desktopStore);
  } catch {
    return createSaveStore(null);
  }
})();
let activeSlot = null,
  pendingSlot = null;
let slotChoices = [];
let saveWarning = '';
const slotNumber = (id) => '存档 ' + String(id).padStart(2, '0');

function save(interactive = false) {
  const slot = pendingSlot || activeSlot;
  if (!slot) return false;
  let conflict = false;
  try {
    conflict = !saves.write(slot, state);
    if (!conflict) {
      activeSlot = slot;
      pendingSlot = null;
      saveWarning = '';
      return true;
    }
  } catch {
    // setItem 失败时原值仍然保留，不能继续切换场景。
  }
  const message = conflict
    ? '这份存档已被其他窗口更改。可以把当前进度另存为一份新存档。'
    : '本地存储空间不足或应用限制了写入。请检查存储设置后再试，原存档会保留。';
  if (interactive) {
    dialog(
      '未能保存',
      '<p>' +
        message +
        '</p>' +
        (conflict ? '<button class="primary" data-act="saveCopy">另存为新存档</button>' : '') +
        '<button class="option" data-act="close">返回</button>',
      'saveError',
      'folder'
    );
  } else if (!saveWarning) toast('暂时无法保存，请在设置中尝试保存并返回首页。', 5000);
  saveWarning = message;
  return false;
}
function saveCopy() {
  if (!$('.saveError')) return;
  closeDialog();
  pendingSlot = saves.empty();
  if (mode === 'creator') handleCreator('enter');
  else if (inGame()) showTitle();
}

function savedDate(ms) {
  if (!Number.isFinite(ms)) return '旧版进度';
  const date = new Date(ms);
  const two = (n) => String(n).padStart(2, '0');
  return (
    date.getFullYear() +
    '/' +
    two(date.getMonth() + 1) +
    '/' +
    two(date.getDate()) +
    '  ' +
    two(date.getHours()) +
    ':' +
    two(date.getMinutes())
  );
}
// 游戏昵称由玩家输入，只用 textContent 写入，列表和覆盖确认共用同一张居民卡。
function slotCard(slot, action = '') {
  const { id, data } = slot;
  const node = document.createElement(action && data ? 'button' : 'div');
  node.className = 'slotCard';
  if (!data) {
    node.classList.add('unavailable');
    node.textContent = slotNumber(id) + '　暂时无法读取，已保留原档';
    return node;
  }
  const a = data.actor;
  node.classList.add('g' + person[a.id].group);
  const day = 1 + Math.floor(data.minutes / minutesPerDay);
  const night = wholeHour(data.minutes) < 6 || wholeHour(data.minutes) >= 19;
  node.innerHTML =
    '<span class="slotFace"><img src="' +
    portrait(a) +
    '" alt=""><b>' +
    slotNumber(id) +
    '</b></span>' +
    '<span class="slotText"><span><strong></strong><b>' +
    a.id +
    '</b></span>' +
    '<span>' +
    icon(night ? 'moon' : 'sun', 16) +
    '第 ' +
    day +
    ' 天 · ' +
    clockText(data.minutes) +
    '</span>' +
    '<small>' +
    savedDate(data.savedAt) +
    '</small></span>';
  node.querySelector('strong').textContent = a.name || '小芽';
  if (action) {
    node.dataset.act = action + ':' + id;
    const load = action === 'resume';
    node.insertAdjacentHTML(
      'beforeend',
      '<span class="slotAction">' + (load ? '加载' : '覆盖') + icon('right', 16) + '</span>'
    );
  }
  return node;
}
function slotMenu(loading) {
  try {
    slotChoices = saves.list();
  } catch {
    return dialog('读取存档失败', '<p>请检查应用的本地存储设置后重试。</p>', 'saveError', 'folder');
  }
  const empty = !slotChoices.some((slot) => slot.data);
  const create =
    '<button class="newSlot" data-act="newSlot"><i>' +
    icon('plus', 26) +
    '</i><span>创建新存档<small>从第一天开始，搬入后自动保存</small></span>' +
    icon('right', 20) +
    '</button>';
  const heading = loading ? '加载存档' : '开始游戏';
  const note = saves.persistent ? '' : '<p class="slotNote">应用未开放本地存储，存档仅在本次游戏中有效。</p>';
  let content = note;
  if (loading && empty)
    content +=
      '<div class="noSlots">' +
      icon('sprout', 38) +
      (slotChoices.length ? '没有可加载的存档' : '还没有存档') +
      '</div>';
  if (!loading || empty) content += create;
  if (slotChoices.length) {
    if (!loading && !empty)
      content += '<h3>覆盖旧存档</h3><p class="slotNote">选好新角色后，还需要确认一次才会覆盖。</p>';
    content += '<div class="slotList"></div>';
  }
  dialog(
    heading,
    content,
    loading ? 'saveMenu loadingSlots' : 'saveMenu startingSlots',
    loading ? 'folder' : 'play'
  );
  const list = $('.slotList');
  for (const s of slotChoices) list.append(slotCard(s, loading ? 'resume' : 'replace'));
}
function confirmOverwrite() {
  dialog(
    '确认覆盖存档？',
    '<div class="oldSlot"></div><p>将用新角色「<strong></strong>」替换这份存档，从第一天开始。原来的角色、农场、家具和交友进度都无法恢复。</p>' +
      '<div class="prefActions"><button data-act="close">取消</button><button class="primary" data-act="confirmOverwrite">确认覆盖</button></div>',
    'saveMenu confirmOverwrite',
    'folder'
  );
  $('.oldSlot').append(slotCard(pendingSlot));
  $('.confirmOverwrite p strong').textContent = draft.name.trim() || '小芽';
}
function slotAction(cmd, value) {
  if (cmd === 'begin' || cmd === 'load') slotMenu(cmd === 'load');
  else if (cmd === 'newSlot') beginGame(saves.empty(), false);
  else if (cmd === 'replace' || cmd === 'resume') {
    const slot = slotChoices.find((s) => s.id === Number(value));
    if (slot?.data) beginGame(slot, cmd === 'resume');
  } else return false;
  return true;
}
