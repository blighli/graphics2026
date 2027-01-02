// 界面线条图标
const $ = (s) => document.querySelector(s),
  el = (id) => document.getElementById(id);
const icons = {
  lock: '<rect x="4" y="10" width="16" height="12" rx="3"/><path d="M7 10V7a5 5 0 0 1 10 0v3m-5 5v2"/>',
  folder:
    '<path d="M3 18V6q0-2 2-2h5l2 3h7q2 0 2 2v2M3 18l2-6q.4-1.5 2-1.5h13q2 0 1.5 2L20 18q-.5 2-2 2H5q-2 0-2-2Z"/>',
  plus: '<path d="M12 5v14M5 12h14"/>',
  gear: '<path d="M10 2h4l.57 2.32 1.48.62 2.06-1.25 2.2 2.2-1.25 2.06.62 1.48L22 10v4l-2.32.57-.62 1.48 1.25 2.06-2.2 2.2-2.06-1.25-1.48.62L14 22h-4l-.57-2.32-1.48-.62-2.06 1.25-2.2-2.2 1.25-2.06-.62-1.48L2 14v-4l2.32-.57.62-1.48-1.25-2.06 2.2-2.2 2.06 1.25 1.48-.62Z" stroke-width="1.85"/><circle cx="12" cy="12" r="3.4"/>',
  steps:
    '<g transform="rotate(16 12 12)"><path d="M5 15C2 11 3 5 6 5s3 5 3 10ZM5 18h4c0 5-4 5-4 0ZM15 12C14 7 14 2 17 2s4 6 2 10ZM15 15h4c0 5-4 5-4 0Z" fill="currentColor" stroke-width="1"/></g>',
  play: '<path d="M6 4 Q6 2.8 7.4 3.5L20.1 11Q21.7 12 20.1 13L7.4 20.5Q6 21.2 6 20Z" fill="currentColor" stroke-width="1.4"/>',
  moon: '<path d="M20 16a9 9 0 0 1-12-12 9 9 0 1 0 12 12Z" fill="#ffda86" stroke="#ffda86"/><path d="m16 3 .9 3.1L20 7l-3.1.9L16 11l-.9-3.1L12 7l3.1-.9Z" fill="#fff4bc" stroke="none"/>',
  bread: '<path d="M6 12a5 5 0 0 1 1-9h10a5 5 0 0 1 1 9v9H6z" fill="#ffda85"/><path d="M10 6 9 9m6-3-1 3"/>',
  star: '<path d="m12 2 3 6 7 1-5 5 1 7-6-3-6 3 1-7-5-5 7-1Z" fill="#ffd264"/>',
  left: '<path d="m15 5-7 7 7 7"/>',
  right: '<path d="m9 5 7 7-7 7"/>',
  arrow: '<path d="M4 12h15m-6-6 6 6-6 6"/>',
  sprout:
    '<path stroke="none" fill="#79bb53" d="M11 15C-1 15 2 3 2 3s12 0 9 12Z"/><path fill="#409c71" stroke="none" d="M12 16C9 4 22 2 22 2s3 14-10 14Z"/><path stroke="#368564" d="M11 21q2-7 5-10M11 19q1-6-5-10"/>',
  dice: '<g transform="rotate(-13 12 12)"><rect x="3" y="3" width="18" height="18" rx="4"/><path d="M8 8h.1M16 8h.1M12 12h.1M8 16h.1M16 16h.1" stroke-width="3"/></g>',
  person: '<circle cx="12" cy="7.6" r="4.2"/><path d="M4 21a8 7 0 0 1 16 0Z"/>',
  tiles:
    '<rect x="3" y="3" width="7" height="7" rx="2"/><rect x="14" y="3" width="7" height="7" rx="2"/><rect x="3" y="14" width="7" height="7" rx="2"/><rect x="14" y="14" width="7" height="7" rx="2"/>',
  hair: '<path d="M4 13C2 4 7 3 11 3c6-3 12 3 9 11M4 13q3-1 6-5 3 4 10 5M5 13q0 8 7 8t7-8"/><path d="M10 15h0m4 0h0"/>',
  shirt: '<path d="m8 3-6 4 3 5 2-1v10h10V11l2 1 3-5-6-4c0 4-8 4-8 0Z"/>',
  female: '<circle cx="12" cy="8" r="5.9"/><path d="M12 14v8m-4-4h8"/>',
  male: '<circle cx="9" cy="15" r="6.2"/><path d="M14 10l7-7h-6m6 0v6"/>',
  check: '<path d="m5 12 5 5L20 7"/>',
  close: '<path d="m6 6 12 12M6 18 18 6"/>',
  help: '<circle cx="12" cy="12" r="9"/><path d="M9 9a3 3 0 1 1 4 3q-1 .4-1 2m0 3h0"/>',
  sound: '<path d="M3 9v6h4l5 4V5L7 9ZM16 8q4 4 0 8m3-11q6 7 0 14"/>',
  mute: '<path d="M3 9v6h4l5 4V5L7 9ZM16 10l5 5m0-5-5 5"/>',
  house: '<path d="M2 11 12 3l10 8m-3-2v12h-5v-7h-4v7H5V9"/>',
  book: '<path d="M12 6q-6-4-10-1v14q4-3 10 1 6-4 10-1V5q-4-3-10 1v14"/>',
  bag: '<path d="M4 10a8 8 0 0 1 16 0v9q0 2-2 2H6q-2 0-2-2zm4 11v-7h8v7M9 7h6"/>',
  chat: '<path d="M5 17c-6-6-1-14 7-14 12 0 13 16 1 16l-3-.2-6 2.5Z"/><path d="M8 11h0m4 0h0m4 0h0"/>',
  heart: '<path fill="currentColor" d="M12 21C-9 7 8-2 12 7c4-9 21 0 0 14Z"/>',
  water: '<path d="M12 2C10 7 5 10 5 15a7 7 0 1 0 14 0c0-5-5-8-7-13ZM8 15q.3 3 3 3"/>',
  pin: '<path d="M12 22S4 14 4 10a8 8 0 1 1 16 0c0 4-8 12-8 12Z"/><circle cx="12" cy="10" r="2.8"/>',
  edit: '<path d="M3 21l1-5L17 3l4 4L8 20Zm11-15 4 4"/>',
  map: '<path d="m2 6 7-3 6 3 7-3v15l-7 3-6-3-7 3ZM9 3v15m6-12v15"/>',
  sun: '<circle cx="12" cy="12" r="5" fill="#ffc353"/><path d="M12 1v2m0 18v2M1 12h2m18 0h2M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2"/>',
};
function icon(name, size = 22) {
  return `<svg aria-hidden="true" width="${size}" height="${size}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.15" stroke-linecap="round" stroke-linejoin="round">${icons[name] || ''}</svg>`;
}
function circleButton(action, img, title) {
  return `<button class="round" data-act="${action}" aria-label="${title}" title="${title}">${icon(img)}</button>`;
}
document.querySelectorAll('[data-icon]').forEach((el) => (el.innerHTML = icon(el.dataset.icon)));
