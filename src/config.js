// Central configuration, style + move data, and tuning constants.
export const CONFIG = {
  GRAV: -30,
  ARENA_RADIUS: 46,
  HERO_HP: 100,
  HERO_SPEED: 7.5,
  HERO_SPEED_BUFF: 11,
  JUMP_VEL: 11,
  DASH_IFRAMES: 0.35,
  DASH_COOLDOWN: 0.4,
  KI_MAX: 100,
  KI_REGEN: 14,
  ULT_MAX: 100,
  FIXED_DT: 1 / 60,
  MAX_SUBSTEPS: 4,
  DELTA_CLAMP_MS: 50,
  SCARF_POINTS: 9,
  SCARF_DAMP: 0.94,
  SNAPSHOT_DT: 0.12,
  SNAPSHOT_DEEP: 22,
  ENEMY_BASE_HP: (w) => 34 + 7 * w,
  BOSS_BASE_HP: (w) => 380 + 40 * w,
};

export const STYLES = [
  'CURSE ARTS', 'GHOUL', 'KAIJU', 'SAIYAN', 'VALKYRIE', 'DELINQUENT',
];

// 6 styles x 8 moves = 48. Order: X, R, C, V, G, T, B(ult), chord/built-in.
export const MOVES = [
  // 0 CURSE ARTS (Jujutsu Kaisen homage)
  [
    { n: 'Lapse: Blue', ki: 25, cd: 6 },
    { n: 'Reversal: Red', ki: 20, cd: 5 },
    { n: 'Hollow Purple', ki: 30, cd: 8 },
    { n: 'Infinity', ki: 20, cd: 10 },
    { n: 'Twin Blues', ki: 25, cd: 7 },
    { n: 'Simple Domain', ki: 15, cd: 12 },
    { n: 'ULT: Unlimited Void', ki: 0, cd: 20, ult: true },
    { n: 'Black Flash', ki: 20, cd: 9 },
  ],
  // 1 GHOUL (Tokyo Ghoul homage)
  [
    { n: 'Kagune Lash', ki: 15, cd: 4 },
    { n: 'Tentacle Grasp', ki: 20, cd: 7 },
    { n: 'Rinkaku Bloom', ki: 25, cd: 8 },
    { n: 'Kakuhou Burst', ki: 25, cd: 9 },
    { n: 'Cannibalize', ki: 20, cd: 10 },
    { n: 'Mask Stance', ki: 15, cd: 12 },
    { n: 'ULT: Half-Kakuja', ki: 0, cd: 25, ult: true },
    { n: 'Kagune Wall', ki: 20, cd: 11 },
  ],
  // 2 KAIJU (Kaiju No.8 homage)
  [
    { n: 'Kaiju Smash', ki: 20, cd: 6 },
    { n: 'Hide Hardening', ki: 15, cd: 12 },
    { n: 'Monster Cannon', ki: 30, cd: 9 },
    { n: 'Tail Whip', ki: 18, cd: 6 },
    { n: 'Bio-Axis Sniper', ki: 25, cd: 8 },
    { n: 'Kaiju Roar', ki: 20, cd: 14 },
    { n: 'ULT: Molt Burst', ki: 0, cd: 25, ult: true },
    { n: 'Headbutt', ki: 20, cd: 10 },
  ],
  // 3 SAIYAN (Dragon Ball homage)
  [
    { n: 'Ki Volley', ki: 20, cd: 5 },
    { n: 'Kaio-ken', ki: 15, cd: 14 },
    { n: 'KAMEHAMEHA', ki: 25, cd: 10 },
    { n: 'Instant Transmission', ki: 20, cd: 8 },
    { n: 'Destructo Disc', ki: 20, cd: 7 },
    { n: 'Solar Flare', ki: 15, cd: 12 },
    { n: 'ULT: Spirit Bomb', ki: 0, cd: 25, ult: true },
    { n: 'Afterimage Rush', ki: 20, cd: 9 },
  ],
  // 4 VALKYRIE (Record of Ragnarok homage)
  [
    { n: 'Sky Eater', ki: 20, cd: 6 },
    { n: "Adam's Eyes", ki: 15, cd: 14 },
    { n: 'Divine Reflection', ki: 20, cd: 11 },
    { n: 'Halberd Throw', ki: 18, cd: 7 },
    { n: 'Volund Overdrive', ki: 15, cd: 15 },
    { n: 'Battle Hymn', ki: 15, cd: 16 },
    { n: 'ULT: Ragnarok', ki: 0, cd: 25, ult: true },
    { n: 'Wall-Vault', ki: 15, cd: 9 },
  ],
  // 5 DELINQUENT (Tokyo Revengers / Mikey homage)
  [
    { n: "Mikey's Kick", ki: 15, cd: 5 },
    { n: 'Invincible Read', ki: 15, cd: 14 },
    { n: 'Time Leap', ki: 30, cd: 16 },
    { n: 'Cyclone Kick', ki: 25, cd: 9 },
    { n: 'Crane Counter', ki: 20, cd: 10 },
    { n: "Commander's Aura", ki: 15, cd: 13 },
    { n: 'ULT: Toman Charge', ki: 0, cd: 25, ult: true },
    { n: 'Spin Knockback', ki: 20, cd: 10 },
  ],
];

export const MOVE_KEYS = ['X', 'R', 'C', 'V', 'G', 'T', 'B', '★'];

export const LORE = [
  'Dusk falls on the Neon Ward. The portals open.',
  'A lone stylist walks the crosswalk.',
  'Shades pour from violet rifts.',
  'Six arts. Forty-eight moves. One survivor.',
  'KAITO — the last stylist.',
];

// Colors used across the game (anime dusk palette).
export const PALETTE = {
  sun: 0xffc37a,
  rim: 0x7dd3fc,
  hemiSky: 0x8b5cf6,
  hemiGround: 0x2b1b3d,
  fog: 0x2b1b3d,
  asphalt: 0x3a3a44,
  heroBody: 0x2563eb,
  heroHair: 0xfacc15,
  heroScarf: 0xef4444,
  enemyBody: 0x4c1d95,
  enemyHair: 0x1e1b4b,
  bossBody: 0x3f6212,
  bossHair: 0x1a2e05,
  curse: 0x38bdf8,
  cursePurple: 0xa855f7,
  ghoul: 0x84cc16,
  kaiju: 0xf97316,
  saiyan: 0xfde047,
  valkyrie: 0xe2e8f0,
  delinquent: 0xfacc15,
};
