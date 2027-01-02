// 远处的群山和湖面采用矢量分层，前景岛屿和角色由 OpenGL 实时渲染。
function panorama() {
  const r = rng(72);
  const scatter = (n, fn) => Array.from({ length: n }, (_, i) => fn(i)).join('');
  const woods = (y, c, lo, h, n) =>
    scatter(n, (i) => {
      const x = i * (1610 / n) + r() * 28,
        s = lo + h * r(),
        base = y + Math.sin(x / 110) * 38 + r() * 61;
      return `<use href="#pine" transform="translate(${x} ${base}) scale(${s})" fill="${c}"/>`;
    });
  const house = (x, y, s, color) => `<g transform="translate(${x} ${y}) scale(${s})">
 <rect x="-33" y="-44" width="69" height="46" rx="2" fill="#fff2c9"/>
 <path d="M-38 -42L-21 -72H22L42 -42Z" fill="${color}"/><path d="M-30 -55V-75H-21V-56" fill="${color}"/>
 <path d="M-8 0V-16Q0 -28 8 -16V0M17 -28h10v12H17zM-24 -28h10v12h-10z" fill="#719fa4"/></g>`;
  return `<svg viewBox="0 0 1600 960" preserveAspectRatio="xMidYMid slice" width="100%" height="100%" xmlns="http://www.w3.org/2000/svg">
 <defs>
 <linearGradient id="air" x2="0" y2="1"><stop stop-color="#87dbe6"/><stop offset=".4" stop-color="#ccf4e9"/><stop offset=".64" stop-color="#ffefbf"/><stop offset="1" stop-color="#fff4d7"/></linearGradient>
 <linearGradient id="lake" x2="0" y2="1"><stop stop-color="#b1eae0"/><stop offset=".88" stop-color="#70c9cc"/></linearGradient>
 <g id="cloud" fill="#fffefa"><path d="M0 0Q-10 -14 28 -19Q24 -55 62 -51C68 -109 154 -116 163 -58Q194 -64 201 -35Q245 -39 254 -9Q258 0 233 0Z"/><rect x="265" y="-9" width="32" height="9" rx="5"/></g>
 <path id="pine" d="M-5 4V-28L-36 -28L-18 -61L-29 -61L-10 -94L-19 -94L0 -142L19 -94L10 -94L30 -58L20 -58L36 -27L5 -27V4Z"/>
 <path id="bird" d="M0 0Q10 -2 16 9Q20 -4 33 -5Q22 -1 17 14Z"/>
 <path id="spark" d="M0 -13Q1 0 10 0Q0 2 0 13Q-1 2 -10 0Q-1 -1 0 -13Z"/>
 </defs>
 <path fill="url(#air)" d="M0 0H1600V960H0Z"/>
 <g opacity=".79"><use href="#cloud" transform="translate(-80 258) scale(1.54)"/><use href="#cloud" transform="translate(270 153) scale(.51)"/>
 <use href="#cloud" transform="translate(700 192) scale(1.06)"/><use href="#cloud" transform="translate(165 427) scale(.7)"/>
 <use href="#cloud" transform="translate(1220 219) scale(1.71)"/><use href="#cloud" transform="translate(815 351) scale(.59)"/></g>
 <g fill="#538e95" opacity=".67"><use href="#bird" transform="translate(558 102) scale(.87) rotate(-10)"/><use href="#bird" transform="translate(595 124) scale(.6) rotate(6)"/><use href="#bird" transform="translate(613 89) scale(.51) rotate(10)"/></g>
 <g class="skyBalloon" transform="translate(781 322) rotate(9)" opacity=".9">
 <path d="M-25 16L-11 53H11L25 16" stroke="#a37953" stroke-width="2" fill="none"/><path fill="#a87954" d="M-12 48H12L9 62H-9Z"/>
 <path fill="#fff3cd" d="M-16 32Q-50 1 -37 -29A40 40 0 0 1 37 -29Q50 1 16 32Z"/>
 <path fill="#ff9273" d="M-16 32Q-50 1 -37 -29Q-28 -53 0 -54Q-36 -45 -13 32ZM16 32Q50 1 37 -29Q28 -53 0 -54Q36 -45 13 32ZM-5 32Q-21 -36 0 -54Q21 -36 5 32Z"/></g>
 <path fill="#b1dfc7" d="M0 440L108 337L246 492L359 407L500 506L703 380L839 484L1077 340L1285 462L1503 322L1600 426V813H0Z"/>
 <path fill="#a1d4c3" d="M0 383L146 527L278 435L386 534L713 506L820 404L989 517L1179 374L1410 482L1600 369V730H0Z"/>
 ${woods(583, '#95cdb2', 0.45, 0.42, 117)}
 <path fill="#94cdae" d="M0 537 Q200 603 450 531T950 532T1600 505V809H0Z"/>
 <path fill="url(#lake)" d="M0 582H1600V960H0Z"/>
 <g stroke="#eefff4" stroke-linecap="round" stroke-width="4" opacity=".69">${scatter(85, () => `<path d="M${r() * 1600} ${597 + r() * 356}h${r() * 69 + 7}"/>`)}</g>
 <g opacity=".93"><path d="M0 586Q100 541 315 629Q367 660 0 653Z M706 630Q768 570 1015 531L1600 532V667L921 672Q678 655 706 630Z" fill="#9dcc82"/>
 ${house(158, 594, 0.978, '#ee9274')}${house(246, 622, 0.61, '#eda957')}${house(79, 592, 0.651, '#759da5')}${house(858, 595, 0.891, '#fbad6e')}${house(794, 613, 0.57, '#648e9b')}
 ${[12, 54, 106, 207, 282, 732, 756, 913, 961, 1564, 1471].map((x, i) => `<use href="#pine" transform="translate(${x} ${613 + (i % 3) * 7}) scale(${0.37 + r() * 0.496})" fill="#63b193"/>`).join('')}</g>
 <path d="M0 686Q112 719 252 797Q327 839 484 960H0Z M525 960Q905 700 1163 689L1600 571V960Z" fill="#add97c"/>
 <path d="M0 788Q214 751 493 957H0ZM612 960Q818 847 1058 806L1600 781V960Z" fill="#84c886"/>
 ${[
   [-10, 898, 1.84],
   [97, 883, 0.92],
   [181, 915, 0.648],
   [780, 927, 0.99],
   [892, 888, 1.37],
   [1566, 862, 1.7],
 ]
   .map(([x, y, s]) => `<use href="#pine" transform="translate(${x} ${y}) scale(${s})" fill="#5cae83"/>`)
   .join('')}
 <g fill="#fffbed">${[
   [210, 336, 1],
   [301, 237, 0.5],
   [690, 220, 1.1],
   [725, 415, 0.7],
   [744, 221, 0.46],
   [264, 456, 0.88],
   [170, 479, 0.48],
   [704, 593, 0.47],
   [318, 156, 0.49],
   [565, 548, 0.52],
 ]
   .map(([x, y, s]) => `<use href="#spark" transform="translate(${x} ${y}) scale(${s})"/>`)
   .join('')}</g>
 </svg>`;
}
