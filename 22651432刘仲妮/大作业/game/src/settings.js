// 这些偏好独立于居民存档，初次启动时也可以安全地修改。
const SETTINGS_KEY = 'sixteen-town-settings-v1';
const defaultSettings = { speed: 2.4, dayMinutes: 24, sound: false };
const paceChoices = [
  [1.8, '慢走'],
  [2.4, '散步'],
  [3.1, '快步'],
];
const dayChoices = [12, 24, 48];
function readSettings(saved) {
  const result = { ...defaultSettings };
  if (paceChoices.some(([v]) => v === saved?.speed)) result.speed = saved.speed;
  if (dayChoices.includes(saved?.dayMinutes)) result.dayMinutes = saved.dayMinutes;
  if (typeof saved?.sound === 'boolean') result.sound = saved.sound;
  return result;
}
const settings = { ...defaultSettings };
function loadSettings() {
  try {
    Object.assign(settings, readSettings(JSON.parse(desktopStore.getItem(SETTINGS_KEY))));
  } catch {
    // 本地存储不可用时，本次游戏仍可使用内存中的默认值。
  }
}
function storeSettings() {
  try {
    desktopStore.setItem(SETTINGS_KEY, JSON.stringify(settings));
  } catch {
    toast('设置已应用，本次关闭游戏后可能不会保留。');
  }
}

function settingOptions(label, glyph, key, items) {
  return `<fieldset data-option="${key}"><legend>${icon(glyph, 21)}${label}</legend>
    <div>${items.map(([value, text]) => `<button data-act="set:${key}:${value}" aria-pressed="${settings[key] === value}">${text}</button>`).join('')}</div></fieldset>`;
}
function settingsMenu() {
  const leave = inGame() ? '保存并返回首页' : '放弃本次修改，返回首页';
  dialog(
    '游戏设置',
    (inGame()
      ? '<div class="activeSave">' +
        icon('folder', 18) +
        slotNumber(activeSlot.id) +
        (saveWarning ? ' · 尚未保存' : saves.persistent ? ' · 自动保存' : ' · 仅本次有效') +
        '</div>'
      : '') +
      settingOptions('步行速度', 'steps', 'speed', paceChoices) +
      settingOptions(
        '一天时长',
        'sun',
        'dayMinutes',
        dayChoices.map((n) => [n, n + ' 分钟'])
      ) +
      '<p id="paceHint" class="note" aria-live="polite"></p>' +
      settingOptions('游戏音效', 'sound', 'sound', [
        [false, '关闭'],
        [true, '开启'],
      ]) +
      `<div class="welcomeActions">
        <button data-act="watchFilm">${icon('play', 18)}${mode === 'title' ? '观看' : '重看'}开场故事</button>
        ${inGame() ? '<button data-act="guide:book">' + icon('sprout', 19) + '新手指引</button>' : ''}
      </div>
      <div class="prefActions"><button data-act="defaults">恢复默认</button><button class="primary" data-act="close">${icon('check', 21)}完成</button></div>
    ${mode === 'title' ? '' : '<button class="returnTitle" data-act="title">' + icon('house', 18) + leave + '</button>'}`,
    'preferences',
    'gear'
  );
  showPreferences();
}
function showPreferences() {
  for (const button of document.querySelectorAll('.preferences [data-act^="set:"]')) {
    const [, key, value] = button.dataset.act.split(':');
    button.setAttribute('aria-pressed', String(settings[key]) === value);
  }
  const seconds = (settings.dayMinutes * 60) / 24;
  el('paceHint').textContent =
    '现实中每过 ' + (seconds < 60 ? seconds + ' 秒' : seconds / 60 + ' 分钟') + '，小镇时钟前进 1 小时。';
}
function changePreference(cmd, key, value) {
  if (cmd === 'defaults') Object.assign(settings, defaultSettings);
  else if (cmd === 'audio') settings.sound = !settings.sound;
  else {
    const v = key === 'sound' ? value === 'true' : Number(value);
    Object.assign(settings, readSettings({ ...settings, [key]: v }));
  }
  storeSettings();
  if (el('paceHint')) showPreferences();
  systemUI();
  chime(440, 659);
}
