/* Langue : le français est dans la page, l'anglais dans les attributs data-en à côté. */
const enAnglais = () => document.documentElement.lang === 'en';
const dire = ([fr, en]) => enAnglais() ? en : fr;
(() => {
  const CLE = 'gf52-language', attributs = ['aria-label', 'alt', 'content'];
  const boutons = document.querySelectorAll('.langues button');
  const textes = [...document.querySelectorAll('[data-en]')].map(e => [e, e.textContent, e.dataset.en]);
  const autres = attributs.flatMap(a => [...document.querySelectorAll(`[data-en-${a}]`)]
    .map(e => [e, a, e.getAttribute(a), e.getAttribute('data-en-' + a)]));
  function appliquer(langue) {
    document.documentElement.lang = langue;
    for (const [e, ...t] of textes) e.textContent = dire(t);
    for (const [e, a, ...t] of autres) e.setAttribute(a, dire(t));
    for (const b of boutons) b.setAttribute('aria-pressed', b.dataset.lang === langue);
    document.dispatchEvent(new Event('langue'));
  }
  for (const b of boutons) b.addEventListener('click', () => {
    appliquer(b.dataset.lang);
    try { localStorage.setItem(CLE, b.dataset.lang); } catch {}
  });
  let choix = null;
  try { choix = localStorage.getItem(CLE); } catch {}
  appliquer(['fr', 'en'].includes(choix) ? choix : navigator.language.startsWith('fr') ? 'fr' : 'en');
})();

/* Démo : le graphique rejoue les mesures relevées dans le plugin, en phase avec le son. */
(() => {
  const DUREE = 8, IMAGES = 240, BANDES = 64;
  const canvas = document.querySelector('#spectre'), ctx = canvas.getContext('2d');
  const bouton = document.querySelector('#lire'), libelle = bouton.querySelector('b');
  const etat = document.querySelector('#etat');
  const calme = matchMedia('(prefers-reduced-motion: reduce)').matches;
  const mesures = {};
  for (const [nom, b64] of Object.entries(window.GF52_SPECTRES))
    mesures[nom] = Uint8Array.from(atob(b64), c => c.charCodeAt(0));

  const textes = {
    original: ['Original : la boucle avant le plugin, avec sa résonance.', 'Original: the loop before the plugin, resonance included.'],
    traite: ['Traité : le rouge montre ce que le plugin retire à cet instant.', 'Processed: red shows what the plugin is removing right now.'],
    delta: ['Delta : uniquement la partie retirée, avant le dosage de Mix.', 'Delta: only the part being removed, before Mix is applied.']
  };
  const reglages = { guitare: ['Preset Electric Bite.', 'Electric Bite preset.'], batterie: ['Preset Snare Ring.', 'Snare Ring preset.'] };
  const repos = { guitare: 0, batterie: 18 };
  let son = 'guitare', ecoute = 'traite', audio = null, pistes = null, debut = 0, jeton = 0;
  let coupe = calme ? 1 : 0, depart = null;
  const tampons = {};

  const niveau = new Float32Array(BANDES), retrait = new Float32Array(BANDES);
  function lireImage(position, lisse) {
    const d = mesures[son], a = Math.floor(position) % IMAGES, b = (a + 1) % IMAGES, m = position % 1;
    for (let i = 0; i < BANDES; i++) {
      const v = k => d[a * 128 + k] * (1 - m) + d[b * 128 + k] * m;
      const n = v(i) / 2.5 - 100;
      niveau[i] = lisse ? Math.max(n, niveau[i] - 1.6) : n;
      retrait[i] = v(i + BANDES) / 12;
    }
  }

  function tracer() {
    const r = Math.min(devicePixelRatio || 1, 2), L = canvas.clientWidth, H = canvas.clientHeight;
    if (canvas.width !== Math.round(L * r) || canvas.height !== Math.round(H * r)) {
      canvas.width = Math.round(L * r); canvas.height = Math.round(H * r);
    }
    ctx.setTransform(r, 0, 0, r, 0, 0);
    ctx.clearRect(0, 0, L, H);
    const sol = H - 48, haut = 14;
    const y = db => sol - Math.max(0, Math.min(1, (db + 66) / 48)) * (sol - haut);
    const x = i => i * L / (BANDES - 1);
    const forme = (valeur, couleur) => {
      ctx.beginPath(); ctx.moveTo(0, H + 1); ctx.lineTo(0, y(valeur(0)));
      for (let i = 1; i < BANDES; i++) {
        const c = (x(i - 1) + x(i)) / 2;
        ctx.bezierCurveTo(c, y(valeur(i - 1)), c, y(valeur(i)), x(i), y(valeur(i)));
      }
      ctx.lineTo(L, H + 1); ctx.closePath(); ctx.fillStyle = couleur; ctx.fill();
    };
    if (ecoute === 'original') forme(i => niveau[i], '#06373b');
    else {
      forme(i => niveau[i], '#e4213b');
      forme(i => niveau[i] - retrait[i] * coupe, ecoute === 'delta' ? '#d99dac' : '#06373b');
      if (ecoute === 'delta') { ctx.fillStyle = '#06373b'; ctx.fillRect(0, sol, L, H - sol + 1); }
    }
    ctx.fillStyle = '#a9c9c9'; ctx.font = '14px "Schibsted Grotesk", system-ui, sans-serif'; ctx.textAlign = 'center';
    for (const [f, t] of [[50, '50 Hz'], [200, '200 Hz'], [1000, '1 kHz'], [3000, '3 kHz'], [10000, '10 kHz']])
      ctx.fillText(t, L * Math.log(f / 30) / Math.log(640), H - 16);
  }

  function boucle(t) {
    let encore = false;
    if (coupe < 1) {
      depart ??= t;
      const u = Math.max(0, Math.min(1, (t - depart - 500) / 900));
      coupe = 1 - (1 - u) ** 3; encore = coupe < 1;
    }
    if (pistes) {
      const p = Math.max(0, audio.currentTime - (audio.outputLatency || 0) - debut) % DUREE;
      lireImage(p / DUREE * IMAGES, true); encore = true;
    }
    tracer();
    if (encore) requestAnimationFrame(boucle); else enCours = false;
  }
  let enCours = false;
  const animer = () => { if (!enCours) { enCours = true; requestAnimationFrame(boucle); } };

  const annoncer = () => { etat.textContent = `${dire(textes[ecoute])} ${dire(reglages[son])}`; };
  const LIRE = ['Écouter', 'Listen'], CHARGE = ['Chargement', 'Loading'], ARRET = ['Arrêter', 'Stop'];
  let texteBouton = LIRE;
  function afficherBouton(actif, texte) {
    texteBouton = texte; bouton.setAttribute('aria-pressed', actif); libelle.textContent = dire(texte);
  }
  document.addEventListener('langue', () => { libelle.textContent = dire(texteBouton); annoncer(); });

  const charger = nom => new Promise((ok, non) => {
    if (window.GF52_AUDIO?.[nom]) return ok(window.GF52_AUDIO[nom]);
    const s = document.createElement('script');
    s.src = `audio/${nom}.js`; s.onload = () => ok(window.GF52_AUDIO[nom]); s.onerror = non;
    document.head.append(s);
  });
  async function preparer(nom) {
    if (tampons[nom]) return tampons[nom];
    const source = await charger(nom), sortie = {};
    for (const [k, b64] of Object.entries(source))
      sortie[k] = await audio.decodeAudioData(Uint8Array.from(atob(b64), c => c.charCodeAt(0)).buffer);
    return tampons[nom] = sortie;
  }
  function arreter() {
    jeton++;
    if (pistes) for (const p of Object.values(pistes)) {
      p.gain.gain.setTargetAtTime(0, audio.currentTime, .01); p.source.stop(audio.currentTime + .08);
    }
    pistes = null; afficherBouton(false, LIRE);
  }
  async function jouer() {
    const mien = ++jeton;
    afficherBouton(true, CHARGE);
    try {
      audio ??= new (window.AudioContext || window.webkitAudioContext)();
      await audio.resume();
      const t = await preparer(son);
      if (mien !== jeton) return;
      debut = audio.currentTime + .06; pistes = {};
      for (const [k, tampon] of Object.entries(t)) {
        const source = audio.createBufferSource(), gain = audio.createGain();
        // Certains navigateurs gardent l'amorce AAC : la boucle fait toujours 8 s exactes.
        const amorce = tampon.duration > DUREE + .03 ? 2112 / 48000 : 0;
        source.buffer = tampon; source.loop = true; source.loopStart = amorce; source.loopEnd = amorce + DUREE;
        gain.gain.value = k === ecoute ? 1 : 0;
        source.connect(gain).connect(audio.destination); source.start(debut, amorce);
        pistes[k] = { source, gain };
      }
      afficherBouton(true, ARRET); animer();
    } catch {
      if (mien !== jeton) return;
      arreter(); etat.textContent = dire(['Le son n’a pas pu être chargé. Recharge la page, puis réessaie.', 'The audio could not be loaded. Reload the page, then try again.']);
    }
  }
  bouton.addEventListener('click', () => bouton.getAttribute('aria-pressed') === 'true' ? arreter() : jouer());
  document.querySelectorAll('input[name=ecoute]').forEach(e => e.addEventListener('change', () => {
    ecoute = e.value;
    if (pistes) for (const [k, p] of Object.entries(pistes))
      p.gain.gain.setTargetAtTime(k === ecoute ? 1 : 0, audio.currentTime, .012);
    annoncer(); animer();
  }));
  document.querySelectorAll('input[name=son]').forEach(e => e.addEventListener('change', () => {
    const jouait = bouton.getAttribute('aria-pressed') === 'true';
    arreter(); son = e.value; lireImage(repos[son], false); annoncer(); animer();
    if (jouait) jouer();
  }));
  document.querySelectorAll('.lecteur input').forEach(e => { e.checked = e.defaultChecked; });
  lireImage(repos[son], false); annoncer(); animer();
  // Si le navigateur suspend l'animation, afficher quand même l'état final.
  setTimeout(() => { coupe = 1; tracer(); }, 2000);
  new ResizeObserver(animer).observe(canvas);
  document.fonts?.ready.then(animer);
})();

/* Visite de l'interface : positions dans l'image de 980 × 440. */
(() => {
  const c = {
    Depth: [478, 68, 108, 138, ['Renforce la réduction des résonances détectées. Augmente-le doucement ; si le son devient terne, reviens en arrière.',
      'Increases how much detected resonances are cut. Raise it gently; if the sound turns dull, back off.']],
    Threshold: [592, 68, 116, 138, ['Plus il est haut, plus la détection est sélective : les petits pics passent sans être touchés.',
      'The higher it is, the more selective the detection: small peaks pass through untouched.']],
    Attack: [464, 206, 82, 106, ['Ralentit l’entrée en action de la correction. Allonge-le si les consonnes ou les attaques perdent en précision.',
      'Slows how quickly the correction kicks in. Lengthen it if consonants or attacks lose definition.']],
    Release: [554, 206, 82, 106, ['Prolonge le retour au niveau initial. Raccourcis-le si la correction s’entend sur la note suivante.',
      'Extends the return to the original level. Shorten it if you can hear the correction on the next note.']],
    Harmonics: [644, 206, 82, 106, ['Protège les harmoniques de la note détectée. Vérifie le résultat à l’oreille sur les accords complexes.',
      'Protects the harmonics of the detected note. Check complex chords by ear.']],
    Transient: [464, 311, 82, 106, ['Préserve les attaques brèves, comme le début d’un coup de caisse claire.',
      'Preserves short attacks, such as the start of a snare hit.']],
    Presence: [554, 311, 82, 106, ['Concentre la détection autour de 3,4 kHz et la rend moins sensible ailleurs.',
      'Focuses detection around 3.4 kHz and makes it less sensitive elsewhere.']],
    Reference: [644, 311, 82, 106, ['Protège les pics récurrents appris avec Learn. À 0 %, le profil est ignoré.',
      'Protects the recurring peaks learned with Learn. At 0%, the profile is ignored.']],
    'Stereo Link': [768, 92, 88, 308, ['À 100 %, la plus forte correction s’applique aux deux canaux. À 0 %, gauche et droite sont indépendantes.',
      'At 100%, the strongest correction applies to both channels. At 0%, left and right are independent.']],
    Mix: [874, 92, 72, 308, ['Dose le signal traité par rapport à l’original.',
      'Balances the processed signal against the original.']],
    Mode: [590, 6, 200, 42, ['Choisit entre Stereo, Dual Mono, Mid/Side et Mono.',
      'Chooses between Stereo, Dual Mono, Mid/Side and Mono.']],
    Learn: [796, 8, 88, 38, ['Mémorise le timbre d’un passage de référence. Active-le 5 à 10 secondes, puis désactive-le.',
      'Memorises the tone of a reference passage. Turn it on for 5 to 10 seconds, then off.']],
    Delta: [883, 8, 88, 38, ['Fait entendre uniquement ce que le plugin retire.',
      'Plays only what the plugin removes.']],
    Presets: [290, 6, 294, 42, ['Un clic sur le nom ouvre la bibliothèque. Les flèches passent d’un preset à l’autre.',
      'Click the name to open the library. The arrows step from one preset to the next.']]
  };
  const zone = document.querySelector('.commandes'), repere = document.querySelector('.repere');
  const titre = document.querySelector('.detail h3'), texte = document.querySelector('.detail p');
  let actuel = 'Depth';
  function choisir(nom) {
    actuel = nom;
    const [x, y, l, h, t] = c[nom];
    Object.assign(repere.style, { left: x / 9.8 + '%', top: y / 4.4 + '%', width: l / 9.8 + '%', height: h / 4.4 + '%' });
    titre.textContent = nom; texte.textContent = dire(t); repere.hidden = false;
    for (const b of zone.children) b.setAttribute('aria-pressed', b.textContent === nom);
  }
  for (const nom of Object.keys(c)) {
    const b = document.createElement('button');
    b.type = 'button'; b.textContent = nom; b.onclick = () => choisir(nom); zone.append(b);
  }
  document.querySelector('.ecran').addEventListener('click', e => {
    const r = e.currentTarget.getBoundingClientRect();
    const x = (e.clientX - r.left) / r.width * 980, y = (e.clientY - r.top) / r.height * 440;
    const n = Object.keys(c).find(k => x >= c[k][0] && x <= c[k][0] + c[k][2] && y >= c[k][1] && y <= c[k][1] + c[k][3]);
    if (n) choisir(n);
  });
  document.addEventListener('langue', () => choisir(actuel));
  choisir(actuel);
})();

document.querySelectorAll('.copier').forEach(b => b.addEventListener('click', async () => {
  const code = b.parentElement.querySelector('code');
  try { await navigator.clipboard.writeText(code.textContent); b.textContent = dire(['Chemin copié', 'Path copied']); }
  catch { getSelection().selectAllChildren(code); b.textContent = dire(['Chemin sélectionné', 'Path selected']); }
  setTimeout(() => { b.textContent = dire(['Copier le chemin', 'Copy path']); }, 2000);
}));
