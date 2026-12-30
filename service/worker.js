// The meeting place of AimMaster: a Cloudflare Worker with one Durable Object. Nothing is stored, it all lives in memory for as long as somebody hosts.
// A host stays connected here with a party code. Whoever joins gets the host's address and the host gets theirs, so both can open their router toward each other (UDP hole punching).
// The game itself never runs through this. Plain text, one thing a line. Run it: npx wrangler dev, put it online: npx wrangler deploy, then its host name goes into HUB_HOST in src/hub.h.
// shortcut: one object for the whole world, good for some hundred parties at once; give each region its own when that is not enough.
const B32 = '0123456789ABCDEFGHJKMNPQRSTVWXYZ', POLL = 10000, GONE = 15000;

export function codeOf(key) { // the same key gives the same code every time: 25 bits and 5 to check, six letters, at least one digit
  for (let k = 0; ; k++) {
    let h = 2166136261;
    for (const c of key + k) h = Math.imul(h ^ c.charCodeAt(0), 16777619) >>> 0;
    const v = (h ^ h >>> 25) & 0x1ffffff, n = v * 32 + ((v ^ v >>> 5 ^ v >>> 10 ^ v >>> 15 ^ v >>> 20) & 31);
    const s = [25, 20, 15, 10, 5, 0].map(b => B32[n >>> b & 31]).join('');
    if (/\d/.test(s)) return s;
  }
}
const text = (s, status = 200) => new Response(s + '\n', { status, headers: { 'Content-Type': 'text/plain', 'Cache-Control': 'no-store' } });
const port = s => { const n = +s; return Number.isInteger(n) && n > 0 && n < 65536 ? n : 0; };
const lan = s => /^(10|127|172\.(1[6-9]|2\d|3[01])|192\.168)\.[\d.]{3,11}:\d{1,5}$/.test(s || '') ? s.replace(':', ' ') : ''; // only ever an address at home
const num = (s, max) => Math.min(Math.max(s | 0, 0), max);

export class Hub {
  constructor() { this.parties = new Map(); this.seen = new Map(); this.minute = 0; }
  async fetch(req) {
    const u = new URL(req.url), q = u.searchParams, ip = req.headers.get('CF-Connecting-IP') || '127.0.0.1', now = Date.now();
    if (now - this.minute > 60000) this.minute = now, this.seen.clear();
    const n = (this.seen.get(ip) || 0) + 1;
    this.seen.set(ip, n);
    if (n > 200) return text('slow down', 429);
    for (const [c, p] of this.parties) if (!p.wake && now - p.t > GONE) this.parties.delete(c);
    if (u.pathname === '/host') {
      const key = q.get('k') || '';
      if (!/^[0-9a-f]{16}$/.test(key)) return text('bad key', 400);
      const code = codeOf(key);
      let p = this.parties.get(code), fresh = !p; // a new party gets its code at once
      if (p && p.key !== key) return text('X'); // somebody else has this code: ask again with another key
      if (!p) {
        if (this.parties.size >= 2000 || [...this.parties.values()].filter(o => o.ip === ip).length >= 8) return text('full', 429);
        this.parties.set(code, p = { key, joins: [] });
      }
      p.wake?.();
      Object.assign(p, {
        ip, port: port(q.get('p')), up: q.get('u') === '1', lan: lan(q.get('l')), open: q.get('o') === '1', t: now,
        info: ['style', 'kind', 'map', 'n', 'max', 'a', 'b', 'lock', 'phase'].map(k => num(q.get(k), 99)).join(' '), name: (q.get('name') || '').replace(/[^ -~]/g, '?').slice(0, 23),
      });
      if (!fresh && !p.joins.length) await new Promise(done => {
        const end = () => { if (p.wake === end) p.wake = null; done(); };
        p.wake = end, setTimeout(end, POLL);
      });
      p.t = Date.now();
      return text(['C ' + code, ...p.joins.splice(0)].join('\n'));
    }
    if (u.pathname === '/join') {
      const p = this.parties.get((q.get('c') || '').toUpperCase());
      if (!p) return text('N');
      const home = lan(q.get('l')), at = port(q.get('p')), to = [], same = p.ip === ip;
      if (p.joins.length < 32) {
        if (at) p.joins.push(`J ${ip} ${at}`);
        if (same && home) p.joins.push(`J ${home}`);
      }
      p.wake?.();
      if (same && p.lan) to.push(`H ${p.lan}`);
      if (p.port) to.push(`H ${p.ip} ${p.port}`);
      if (p.up) to.push(`H ${p.ip} 27015`);
      return text(to.length ? to.join('\n') : 'N');
    }
    if (u.pathname === '/list') return text([...this.parties].filter(([, p]) => p.open).slice(0, 30).map(([c, p]) => `S ${c} ${p.info} ${p.name}`).join('\n'));
    return text('AimMaster', 404);
  }
}
export default { fetch: (req, env) => env.HUB.get(env.HUB.idFromName('world')).fetch(req) };
