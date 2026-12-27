// The covers of the page's made-up games, drawn by us for the site's pictures and video: a scene of 320 × 200, and the style of the title.

const many = (count, draw) => Array.from({ length: count }, (_, i) => draw(i)).join('');
const disc = (x, y, r, fill, more = '') => `<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" ${more}/>`;
const box = (x, y, w, h, fill, more = '') => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${fill}" ${more}/>`;
const shape = (d, fill, more = '') => `<path d="${d}" fill="${fill}" ${more}/>`;
const line = (d, stroke, width, more = '') =>
  `<path d="${d}" fill="none" stroke="${stroke}" stroke-width="${width}" stroke-linecap="round" ${more}/>`;
const at = (x, y, drawn, size = 1, turn = 0) => `<g transform="translate(${x} ${y}) rotate(${turn}) scale(${size})">${drawn}</g>`;
const sky = (...colours) =>
  `<linearGradient id="sky" x2="0" y2="1">${colours.map((c, i) => `<stop offset="${i / (colours.length - 1)}" stop-color="${c}"/>`).join('')}</linearGradient>${box(0, 0, 320, 200, 'url(#sky)')}`;
const stars = (count, colour = '#fff') =>
  many(count, i => disc((i * 83) % 320, (i * 47) % 120, 0.6 + (i % 3) * 0.4, colour, `opacity="${0.4 + (i % 4) * 0.2}"`));
const cloud = (x, y, size, colour) => at(x, y, disc(-16, 4, 11, colour) + disc(0, 0, 16, colour) + disc(17, 5, 12, colour), size);
const pine = (x, y, size, colour) => at(x, y, shape('M0-40L13-20H7L17-4H-17L-7-20H-13ZM-3-4H3V4H-3Z', colour), size);

const tower = (x, y, w, h) =>
  box(x, y, w, h, '#e8eefc') +
  box(x + w * 0.62, y, w * 0.38, h, '#b9c8ec') +
  shape(`M${x - 4} ${y}L${x + w / 2} ${y - w * 1.5}L${x + w + 4} ${y}Z`, '#2f5fd0') +
  shape(`M${x + w / 2} ${y - w * 1.5}L${x + w + 4} ${y}H${x + w * 0.62}Z`, '#2148a4') +
  box(x + w / 2 - 2, y + 9, 4, 9, '#4a5a8c', 'rx="2"');
const block = (x, y, colour, turn = 0) =>
  at(
    x,
    y,
    box(-19, -19, 38, 38, colour, 'rx="6"') +
      box(-19, 11, 38, 8, '#0002', 'rx="4"') +
      disc(-7, -3, 3, '#2a2140') +
      disc(7, -3, 3, '#2a2140') +
      line('M-6 5Q0 11 6 5', '#2a2140', 2.4),
    1,
    turn,
  );
const plane = (colour, shade) => shape('M30 0L-20 4L-14 13Z', shade) + shape('M30 0L-24-15L-20 4Z', colour);
const flower = (x, y, size, petals, heart) =>
  line(`M${x} ${y}Q${x + 5} ${y + 40} ${x} 210`, '#2f7a3c', 4 * size) +
  at(
    x,
    y,
    many(9, i => `<ellipse cy="-15" rx="6.5" ry="12" fill="${petals}" transform="rotate(${i * 40})"/>`) + disc(0, 0, 9, heart),
    size,
  );
const kite = (x, y, size, turn, [a, b]) =>
  at(
    x,
    y,
    line('M0 30Q14 44 0 58T4 88', '#fff', 1.6) +
      shape('M0-30L20 0L0 30L-20 0Z', a) +
      shape('M0-30L20 0H0ZM0 30L-20 0H0Z', b) +
      many(3, i => shape(`M${i % 2 ? 2 : 5} ${46 + i * 15}l-6-4v8zl6-4v8z`, a)),
    size,
    turn,
  );
const lantern = (x, y, size, colour) =>
  line(`M${x} 0V${y}`, '#1a1030', 1) +
  disc(x, y + 12 * size, 30 * size, colour, 'opacity=".18"') +
  at(
    x,
    y,
    `<ellipse cy="12" rx="13" ry="12" fill="${colour}"/><ellipse cy="12" rx="5" ry="12" fill="#fff5c4" opacity=".7"/>` +
      box(-6, -2, 12, 4, '#5a2430') +
      box(-6, 22, 12, 4, '#5a2430'),
    size,
  );
const leaf = (x, y, size, turn, colour) =>
  at(x, y, shape('M0 0C24-22 60-22 88 0C60 22 24 22 0 0Z', colour) + line('M6 0H78', '#0003', 2), size, turn);
const house = (x, y, w, h, wall) =>
  box(x, y, w, h, wall) +
  shape(`M${x - 6} ${y}L${x + w / 2} ${y - 20}L${x + w + 6} ${y}Z`, '#2a1838') +
  many(4, i => box(x + w * (i % 2 ? 0.6 : 0.18), y + 10 + (i >> 1) * 24, w * 0.22, 13, i === 2 ? '#7a4a58' : '#ffd277', 'rx="1.5"'));

const font = (family, more = '') => `font-family: ${family}; zoom: 1.3; line-height: 1; ${more}`;
const outlined = (colour, width = 0.5) => `-webkit-text-stroke: ${width}rem ${colour}; paint-order: stroke fill;`;

export const covers = {
  'Azure Kingdom': [
    sky('#2f7fe0', '#8fd0f7', '#e2f5ff') +
      cloud(50, 48, 1.1, '#fff') +
      cloud(275, 36, 0.9, '#fff') +
      shape('M0 140Q80 95 160 132T320 112V200H0Z', '#7fc0a0') +
      tower(118, 84, 20, 60) +
      tower(182, 84, 20, 60) +
      tower(146, 58, 28, 90) +
      tower(92, 108, 16, 40) +
      tower(212, 108, 16, 40) +
      box(100, 116, 120, 36, '#d5dff6') +
      shape('M150 152V134a10 10 0 0 1 20 0V152Z', '#4a5a8c') +
      shape('M0 160Q90 130 180 156T320 146V200H0Z', '#4f9f6c') +
      shape('M0 182Q120 156 320 180V200H0Z', '#357f56'),
    font('Copperplate', `zoom: 1.1; font-weight: 700; color: #ffe9a8; ${outlined('#1c3a86')}`),
  ],
  'Block Party': [
    sky('#ffd84a', '#ff9d3c') +
      many(12, i => shape('M160 100L148-160H172Z', '#fff3', `transform="rotate(${i * 30} 160 100)"`)) +
      many(8, i => block(20 + i * 40, 181, ['#ff5d6c', '#3fb8e8', '#58c96a', '#a06be0'][i % 4])) +
      block(40, 142, '#58c96a', -5) +
      block(82, 143, '#a06be0') +
      block(238, 143, '#ff5d6c') +
      block(280, 142, '#3fb8e8', 7) +
      block(30, 42, '#3fb8e8', -18) +
      block(292, 48, '#58c96a', 20) +
      block(160, 26, '#ff5d6c', 9) +
      many(26, i =>
        box(
          (i * 67) % 320,
          (i * 41) % 130,
          5,
          5,
          ['#fff', '#ff5d6c', '#3fb8e8', '#7a4fd0'][i % 4],
          `transform="rotate(${i * 25} ${(i * 67) % 320} ${(i * 41) % 130})"`,
        ),
      ),
    font('"Arial Rounded MT Bold"', `color: #fff; rotate: -4deg; ${outlined('#6a2bb8', 0.6)}`),
  ],
  'Cloud Racers': [
    sky('#38306e', '#8a62a8', '#f0a08c', '#ffd9a0') +
      disc(232, 118, 22, '#fff0c8') +
      many(6, i => cloud(i * 62, 156, 1.7, '#c98bb0')) +
      box(0, 160, 320, 40, '#c98bb0') +
      many(6, i => cloud(30 + i * 62, 176, 1.6, '#e9b3bd')) +
      box(0, 180, 320, 20, '#e9b3bd') +
      many(6, i => cloud(i * 64, 196, 1.5, '#fff1ea')) +
      '<ellipse cx="262" cy="58" rx="9" ry="25" fill="none" stroke="#ffe27a" stroke-width="4"/>' +
      line('M20 60Q60 40 100 38', '#fff', 3, 'opacity=".35"') +
      at(124, 36, plane('#fff', '#b9c6e6'), 1.1, -4) +
      at(56, 132, plane('#ffb3a0', '#cc6f62'), 0.8, 8) +
      at(196, 66, plane('#8fe0c0', '#4fa488'), 0.55, -10),
    font('"Avenir Next"', `font-weight: 800; font-style: italic; color: #fff; ${outlined('#38306e')}`),
  ],
  'Deep Harbor': [
    sky('#0b2a4a', '#1d5f7a', '#f0a868') +
      stars(24) +
      shape('M262 62L0 14V74Z', '#ffe9a0', 'opacity=".28"') +
      shape('M268 62L320 48V84Z', '#ffe9a0', 'opacity=".28"') +
      shape('M225 148Q265 118 320 138V160H225Z', '#1a3444') +
      shape('M256 142L260 74H272L276 142Z', '#f4f0e6') +
      shape('M258.500 100L259.500 86H272.500L273.500 100ZM256.500 130L257.500 116H274.500L275.500 130Z', '#d8493c') +
      box(258, 58, 16, 16, '#ffe9a0') +
      shape('M255 58L266 46L277 58Z', '#d8493c') +
      box(0, 146, 320, 54, '#0f4a5e') +
      many(14, i => line(`M${(i * 71) % 300} ${156 + ((i * 13) % 40)}h${14 + (i % 3) * 8}`, '#5fc0c4', 1.6, 'opacity=".5"')) +
      at(
        78,
        148,
        shape('M-34 0H36L26 14H-26Z', '#c8503c') +
          box(-1.5, -52, 3, 52, '#4a3020') +
          shape('M4-50L30-6H4Z', '#fff4dc') +
          shape('M-4-42L-24-6H-4Z', '#ffd9a0'),
      ),
    font('Futura', `zoom: 1.15; font-weight: 700; color: #fff4dc; ${outlined('#0b2a4a')}`),
  ],
  'Ember Tactics': [
    sky('#1c0c1e', '#5a1424', '#e0522c') +
      shape('M70 160L138 58Q160 66 182 58L250 160Z', '#2a101c') +
      shape('M138 58Q160 66 182 58L190 70Q176 82 172 104Q164 84 156 122Q150 84 130 70Z', '#ff9a3c') +
      disc(160, 44, 26, '#ff7a2c', 'opacity=".25"') +
      shape('M0 150L60 118L120 156L200 140L262 112L320 148V200H0Z', '#1a0a14') +
      many(9, i =>
        many(3, j =>
          shape(
            'M-18 0L-9-8H9L18 0L9 8H-9Z',
            (i + j) % 4 ? 'none' : '#ff7a2c55',
            `stroke="#ff9a5c" stroke-opacity=".6" transform="translate(${i * 40 + (j % 2) * 20} ${166 + j * 13})"`,
          ),
        ),
      ) +
      at(
        44,
        96,
        shape('M-3 34L-4-40L0-50L4-40L3 34Z', '#dfe4f0') + box(-13, 32, 26, 5, '#e0a83c') + box(-2.5, 37, 5, 15, '#6a3a28'),
        1,
        -24,
      ) +
      at(
        276,
        96,
        shape('M-3 34L-4-40L0-50L4-40L3 34Z', '#dfe4f0') + box(-13, 32, 26, 5, '#e0a83c') + box(-2.5, 37, 5, 15, '#6a3a28'),
        1,
        24,
      ) +
      many(28, i => disc((i * 53) % 320, (i * 37) % 150, 0.8 + (i % 3) * 0.7, '#ffc05c', 'opacity=".85"')),
    font('Palatino', `font-weight: 700; color: #ffd27a; ${outlined('#3a0c14')}`),
  ],
  'Frost Golf': [
    sky('#123a6a', '#4aa0c8', '#d8f2fa') +
      shape('M0 60Q90 10 180 50T320 30V60Q230 90 160 74T0 92Z', '#7af0c0', 'opacity=".4"') +
      shape('M0 130L60 74L104 120L160 82L226 134L276 88L320 124V200H0Z', '#a4cfe6') +
      shape('M60 74L78 93L64 98L54 92L44 89ZM160 82L180 98L162 104L142 95ZM276 88L292 101L276 107L262 101Z', '#fff') +
      shape('M0 152Q90 118 190 146T320 138V200H0Z', '#eef8fd') +
      pine(28, 152, 1, '#2c6a78') +
      pine(54, 158, 0.75, '#3b7f8a') +
      pine(300, 150, 0.95, '#2c6a78') +
      '<ellipse cx="232" cy="160" rx="13" ry="3.500" fill="#2f5f7c"/>' +
      line('M232 160V92', '#f4f4f4', 3) +
      shape('M233 92L268 103L233 115Z', '#ff5470') +
      disc(98, 172, 9, '#fff', 'stroke="#9cc4d8" stroke-width="1.500"') +
      line('M112 169Q160 146 216 158', '#6aa8c4', 1.8, 'stroke-dasharray="1 6"') +
      many(34, i => disc((i * 71) % 320, (i * 43) % 190, 1 + (i % 3) * 0.6, '#fff', 'opacity=".85"')),
    font('"Arial Rounded MT Bold"', `color: #fff; ${outlined('#1c5a8c')}`),
  ],
  'Garden Quest': [
    sky('#74cdf0', '#d6f4c8') +
      disc(262, 42, 22, '#fff2a0') +
      disc(262, 42, 34, '#fff2a0', 'opacity=".35"') +
      cloud(70, 38, 1, '#fff') +
      shape('M0 122Q70 80 160 116T320 100V200H0Z', '#9ad67a') +
      shape('M0 148Q110 112 220 144T320 136V200H0Z', '#64b858') +
      shape('M148 200Q140 172 168 156T166 128L172 127Q186 146 172 160T188 200Z', '#f0dca4') +
      flower(34, 118, 1.35, '#ff7a9c', '#ffe27a') +
      flower(76, 152, 0.95, '#fff', '#ffb83c') +
      flower(284, 122, 1.3, '#ffc83c', '#8a4a24') +
      flower(244, 156, 0.9, '#b48cf0', '#fff2a0') +
      flower(6, 160, 0.8, '#ffc83c', '#8a4a24') +
      flower(314, 166, 0.8, '#ff7a9c', '#ffe27a') +
      shape('M0 190Q160 174 320 190V200H0Z', '#3a9048'),
    font('"Marker Felt"', `font-weight: 700; color: #fff8d0; ${outlined('#24682f', 0.55)}`),
  ],
  'Hollow Moon': [
    sky('#0a0c24', '#2a2458', '#6a4a8c') +
      stars(46) +
      disc(160, 84, 82, '#f4e8c0', 'opacity=".12"') +
      disc(160, 84, 62, '#f4e8c0') +
      disc(172, 80, 47, '#2a2458') +
      many(14, i => disc(140 + ((i * 29) % 66), 50 + ((i * 19) % 62), 0.8, '#fff')) +
      disc(112, 74, 4, '#d8c694') +
      disc(119, 106, 6, '#d8c694') +
      disc(142, 136, 4, '#d8c694') +
      shape('M0 160Q80 128 170 152T320 142V200H0Z', '#140f30') +
      line(
        'M262 152Q258 124 268 104M264 126Q246 116 244 98M266 116Q284 106 288 90M268 104Q262 92 266 80M244 98Q236 92 236 84M288 90Q296 86 298 78',
        '#140f30',
        4,
      ) +
      at(
        66,
        140,
        shape('M-8 6Q-10-14 0-18Q10-14 8 6Z', '#140f30') +
          disc(0, -20, 6, '#140f30') +
          shape('M-5-24L-7-33L0-26L7-33L5-24Z', '#140f30') +
          disc(-2, -20, 1.2, '#ffe27a') +
          disc(2.5, -20, 1.2, '#ffe27a'),
      ) +
      shape('M0 182Q160 162 320 180V200H0Z', '#080618'),
    font('Didot', `font-weight: 700; color: #fff; letter-spacing: .03em; ${outlined('#1a1640')}`),
  ],
  'Island Mail': [
    sky('#3cb4e8', '#b4ecf0') +
      cloud(48, 34, 1, '#fff') +
      cloud(290, 64, 0.8, '#fff') +
      box(0, 134, 320, 66, '#1f9cc0') +
      many(12, i => line(`M${(i * 83) % 300} ${146 + ((i * 17) % 46)}q6-5 12 0t12 0`, '#a4ecf0', 2)) +
      '<ellipse cx="88" cy="150" rx="70" ry="15" fill="#f6dfa0"/><ellipse cx="84" cy="143" rx="46" ry="12" fill="#6cc46c"/>' +
      line('M76 144Q72 112 88 86', '#9a6a3c', 6) +
      many(6, i => at(88, 86, shape('M0 0Q20-16 40 4Q20-4 0 0Z', i % 2 ? '#2f9a54' : '#45b868'), 1, i * 60 - 20)) +
      box(112, 118, 5, 24, '#8a5a34') +
      box(103, 108, 24, 14, '#e0483c', 'rx="6"') +
      at(
        236,
        40,
        shape('M-26-4Q-62-28-68 0Q-46 2-26 10ZM26-4Q62-28 68 0Q46 2 26 10Z', '#fff') +
          box(-28, -17, 56, 38, '#fff6e0', 'rx="4" stroke="#d8b888" stroke-width="2"') +
          line('M-26-14L0 7L26-14', '#d8b888', 2.5) +
          disc(0, 7, 6, '#e0483c'),
        0.85,
        -8,
      ) +
      line('M172 66Q150 82 128 104', '#fff', 2.4, 'stroke-dasharray="1 7"'),
    font('"Chalkboard SE"', `font-weight: 700; color: #fff; ${outlined('#0f5f86', 0.55)}`),
  ],
  'Jungle Tennis': [
    sky('#0f4a34', '#2f8a4c', '#c8e87a') +
      disc(160, 96, 74, '#f4ffb4', 'opacity=".3"') +
      shape('M70 200L118 132H202L250 200Z', '#c8683c') +
      line('M92 200L128 134M228 200L192 134M106 162H214M160 134V162', '#fff', 2.2) +
      box(94, 146, 132, 16, '#fff3') +
      line('M94 146H226', '#fff', 2.6) +
      at(
        272,
        104,
        `<ellipse rx="25" ry="31" fill="#fff2" stroke="#ff7a3c" stroke-width="6"/>` +
          many(5, i => line(`M${i * 9 - 18}-25V25M-22 ${i * 10 - 20}H22`, '#fff', 0.9)) +
          line('M0 34V70', '#6a3a24', 7),
        0.95,
        24,
      ) +
      line('M60 44Q90 40 104 58', '#fff', 6, 'opacity=".35"') +
      disc(52, 48, 15, '#e4f53c') +
      line('M41 38Q54 48 45 62M63 37Q52 47 61 60', '#fff', 2) +
      many(6, i => leaf(-8, 40 + i * 32, 0.95, -46 + i * 15, ['#1a6a3c', '#2c8a4a', '#125030'][i % 3])) +
      many(6, i => leaf(328, 20 + i * 36, 0.8, 226 - i * 15, ['#125030', '#1a6a3c', '#2c8a4a'][i % 3])) +
      many(5, i => leaf(20 + i * 74, -8, 0.7, 60 + i * 14, i % 2 ? '#1a6a3c' : '#125030')),
    font('Impact', `color: #fff36a; letter-spacing: .03em; ${outlined('#0c3a26', 0.55)}`),
  ],
  'Kite Heroes': [
    sky('#2a6ce0', '#7ac4f8', '#fff0c4') +
      cloud(40, 118, 1.2, '#fff') +
      cloud(180, 134, 1, '#fff') +
      cloud(290, 112, 1.3, '#fff') +
      shape('M0 168Q80 134 170 160T320 150V200H0Z', '#6cbc5c') +
      shape('M0 186Q130 162 320 182V200H0Z', '#459848') +
      kite(56, 52, 1.05, 18, ['#ff5a4c', '#ffc23c']) +
      kite(262, 48, 1.1, -16, ['#7a5ae0', '#5ce0d0']) +
      kite(160, 30, 0.6, 6, ['#ff8ac0', '#fff']) +
      many(3, i =>
        at(
          128 + i * 32,
          160 - (i % 2) * 3,
          shape('M-5 14L-4-2H4L5 14Z', ['#e0483c', '#3c6ae0', '#8a4ad0'][i]) +
            disc(0, -7, 5.5, '#ffd9b4') +
            shape('M-3-1L-17 8L-14-3Z', '#ffc23c'),
          1,
        ),
      ),
    font('"Avenir Next Condensed"', `font-weight: 800; font-style: italic; color: #ffe04c; ${outlined('#1c3c9c', 0.55)}`),
  ],
  'Lantern Town': [
    sky('#1a1440', '#4a2860', '#c8587c') +
      stars(26) +
      many(7, i => house(-12 + i * 50, 104 + (i % 3) * 9, 38, 100, ['#4c2c54', '#5e3450', '#3e2650'][i % 3])) +
      shape('M118 200L146 150H174L202 200Z', '#8a5464') +
      line('M0 22Q80 54 160 26T320 26', '#1a1030', 1.6) +
      lantern(30, 38, 1.05, '#ff8a3c') +
      lantern(84, 46, 0.85, '#ff5a5c') +
      lantern(238, 44, 0.95, '#ffb03c') +
      lantern(292, 36, 1.1, '#ff6a4c') +
      lantern(160, 24, 0.7, '#ffc45c') +
      many(7, i => disc(24 + i * 47, 134 + ((i * 23) % 40), 2, '#ffe08c', 'opacity=".8"')),
    font('Optima', `font-weight: 800; color: #ffeab4; ${outlined('#4a1438')}`),
  ],
  'Metro Drift': [
    sky('#12062e', '#5a1478', '#ff5a8c') +
      disc(160, 110, 46, '#ffc24c') +
      many(4, i => box(110, 104 + i * 10, 100, 2 + i, '#a02c80')) +
      many(14, i => box(i * 24 - 6, 70 + ((i * 31) % 40), 21, 90, i % 2 ? '#1c0c3c' : '#28104c')) +
      many(40, i => box(4 + ((i * 53) % 312), 84 + ((i * 17) % 48), 3, 4, i % 3 ? '#5ce8ff' : '#ff8ad0', 'opacity=".8"')) +
      shape('M0 200L128 136H192L320 200Z', '#180a30') +
      line('M0 200L128 136M320 200L192 136', '#5ce8ff', 2.5) +
      line('M160 140V146M160 154V164M160 174V192', '#ffe27a', 3) +
      at(
        206,
        170,
        shape('M-36 10L-32-6L-18-8L-9-20H15L25-8L37-4L38 10Z', '#ff3c6c') +
          shape('M-13-8L-7-17H2V-8ZM6-8V-17H13L20-8Z', '#9cecff') +
          disc(-20, 11, 8, '#0c0618') +
          disc(22, 11, 8, '#0c0618') +
          disc(-20, 11, 3, '#ccd') +
          disc(22, 11, 3, '#ccd'),
        1.05,
        -5,
      ),
    font('Futura', `font-weight: 800; font-style: italic; color: #5ce8ff; ${outlined('#2a0a50')}`),
  ],
  'Night Library': [
    sky('#1c1430', '#3c2440') +
      many(
        4,
        j =>
          many(
            25,
            i =>
              box(
                i * 13,
                6 + j * 48 + ((i * 7 + j * 3) % 11),
                11,
                38 - ((i * 7 + j * 3) % 11),
                ['#a04848', '#3c6a8c', '#c8943c', '#4c7a58', '#7a4c8c'][(i * 3 + j) % 5],
              ) + box(i * 13 + 2, 16 + j * 48 + ((i * 7 + j * 3) % 11), 7, 2, '#fff5'),
          ) + box(0, 44 + j * 48, 320, 6, '#5a3828'),
      ) +
      box(0, 0, 320, 200, '#140c28', 'opacity=".45"') +
      disc(160, 128, 74, '#ffc45c', 'opacity=".22"') +
      disc(160, 128, 42, '#ffc45c', 'opacity=".25"') +
      box(154, 136, 12, 26, '#fff0d0', 'rx="2"') +
      shape('M160 114Q171 128 160 136Q149 128 160 114Z', '#ffd25c') +
      shape('M106 172Q134 158 160 170Q186 158 214 172V184Q186 172 160 182Q134 172 106 184Z', '#fff4dc'),
    font('Baskerville', `font-weight: 700; color: #ffe9bc; ${outlined('#2a1430')}`),
  ],
};

/// Runs in the page: each picture that appears is given the cover of its game.
export const dress = `{
  const covers = ${JSON.stringify(
    Object.fromEntries(
      Object.entries(covers).map(([title, [scene, style]]) => [
        title,
        [
          `url("data:image/svg+xml,${encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 320 200" width="1280" height="800" preserveAspectRatio="xMidYMid slice">${scene}</svg>`)}") center / cover`,
          style,
        ],
      ]),
    ),
  )};
  new MutationObserver(() => {
    for (const name of document.querySelectorAll('.picture > .name:not([style])')) {
      const [background, style] = covers[name.textContent];
      name.parentElement.style.background = background;
      name.style = style;
    }
  }).observe(document, { childList: true, subtree: true });
}`;
