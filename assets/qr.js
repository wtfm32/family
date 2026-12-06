/* Switchyard QR: tiny dependency-free QR code generator (ISO/IEC 18004).
 * Byte mode, error correction M, versions 1-10, all 8 masks scored.
 * API: window.SwitchyardQR.svg(text, { size, dark, light, label }) -> SVG string. */
(function (root) {
  'use strict';

  /* Level M block structure per version: ec codewords per block, [count, dataLen] groups. */
  var VERS = [null,
    { ec: 10, b: [[1, 16]] },
    { ec: 16, b: [[1, 28]] },
    { ec: 26, b: [[1, 44]] },
    { ec: 18, b: [[2, 32]] },
    { ec: 24, b: [[2, 43]] },
    { ec: 16, b: [[4, 27]] },
    { ec: 18, b: [[4, 31]] },
    { ec: 22, b: [[2, 38], [2, 39]] },
    { ec: 22, b: [[3, 36], [2, 37]] },
    { ec: 26, b: [[4, 43], [1, 44]] }
  ];
  var ALIGN = [null, [], [6, 18], [6, 22], [6, 26], [6, 30], [6, 34],
    [6, 22, 38], [6, 24, 42], [6, 26, 46], [6, 28, 50]];

  /* GF(256), primitive polynomial 0x11D */
  var EXP = [], LOG = [];
  (function () {
    var x = 1, i;
    for (i = 0; i < 255; i++) {
      EXP[i] = x;
      LOG[x] = i;
      x <<= 1;
      if (x & 0x100) { x ^= 0x11D; }
    }
    for (i = 255; i < 512; i++) { EXP[i] = EXP[i - 255]; }
  }());

  function gmul(a, b) {
    if (a === 0 || b === 0) { return 0; }
    return EXP[LOG[a] + LOG[b]];
  }

  function rsGenerator(deg) {
    var res = [1], i, j, next;
    for (i = 0; i < deg; i++) {
      next = [];
      for (j = 0; j <= res.length; j++) { next[j] = 0; }
      for (j = 0; j < res.length; j++) {
        next[j] ^= res[j];
        next[j + 1] ^= gmul(res[j], EXP[i]);
      }
      res = next;
    }
    return res;
  }

  function rsRemainder(data, deg) {
    var gen = rsGenerator(deg), rem = [], i, j, factor;
    for (i = 0; i < deg; i++) { rem[i] = 0; }
    for (i = 0; i < data.length; i++) {
      factor = data[i] ^ rem.shift();
      rem.push(0);
      for (j = 0; j < deg; j++) { rem[j] ^= gmul(gen[j + 1], factor); }
    }
    return rem;
  }

  function utf8Bytes(str) {
    var out = [], i, c, d;
    for (i = 0; i < str.length; i++) {
      c = str.charCodeAt(i);
      if (c >= 0xD800 && c < 0xDC00 && i + 1 < str.length) {
        d = str.charCodeAt(i + 1);
        if (d >= 0xDC00 && d < 0xE000) {
          c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00);
          i++;
        }
      }
      if (c < 0x80) {
        out.push(c);
      } else if (c < 0x800) {
        out.push(0xC0 | (c >> 6), 0x80 | (c & 63));
      } else if (c < 0x10000) {
        out.push(0xE0 | (c >> 12), 0x80 | ((c >> 6) & 63), 0x80 | (c & 63));
      } else {
        out.push(0xF0 | (c >> 18), 0x80 | ((c >> 12) & 63), 0x80 | ((c >> 6) & 63), 0x80 | (c & 63));
      }
    }
    return out;
  }

  function dataCapacity(v) {
    var t = 0, i, g = VERS[v].b;
    for (i = 0; i < g.length; i++) { t += g[i][0] * g[i][1]; }
    return t;
  }

  /* Build the final interleaved codeword sequence for the chosen version. */
  function makeCodewords(bytes) {
    var v, cap, ccBits, bits = [], i, j, k;
    for (v = 1; v <= 10; v++) {
      ccBits = v < 10 ? 8 : 16;
      if (4 + ccBits + 8 * bytes.length <= dataCapacity(v) * 8) { break; }
    }
    if (v > 10) { throw new Error('Text is too long for a QR code (max 213 bytes).'); }
    cap = dataCapacity(v) * 8;

    function put(val, len) {
      var n;
      for (n = len - 1; n >= 0; n--) { bits.push((val >>> n) & 1); }
    }
    put(4, 4);
    put(bytes.length, ccBits);
    for (i = 0; i < bytes.length; i++) { put(bytes[i], 8); }
    for (i = 0; i < 4 && bits.length < cap; i++) { bits.push(0); }
    while (bits.length % 8 !== 0) { bits.push(0); }
    for (i = 0; bits.length < cap; i ^= 1) { put(i === 0 ? 0xEC : 0x11, 8); }

    var data = [];
    for (i = 0; i < bits.length; i += 8) {
      var b = 0;
      for (j = 0; j < 8; j++) { b = (b << 1) | bits[i + j]; }
      data.push(b);
    }

    var info = VERS[v], blocks = [], ecs = [], pos = 0, g, len, blk;
    for (g = 0; g < info.b.length; g++) {
      for (k = 0; k < info.b[g][0]; k++) {
        len = info.b[g][1];
        blk = data.slice(pos, pos + len);
        pos += len;
        blocks.push(blk);
        ecs.push(rsRemainder(blk, info.ec));
      }
    }
    var out = [], maxLen = 0;
    for (i = 0; i < blocks.length; i++) { if (blocks[i].length > maxLen) { maxLen = blocks[i].length; } }
    for (i = 0; i < maxLen; i++) {
      for (j = 0; j < blocks.length; j++) { if (i < blocks[j].length) { out.push(blocks[j][i]); } }
    }
    for (i = 0; i < info.ec; i++) {
      for (j = 0; j < blocks.length; j++) { out.push(ecs[j][i]); }
    }
    return { version: v, codewords: out };
  }

  function formatBits(mask) {
    /* ECC level M indicator is 00; data = 00 mask(3). BCH(15,5), gen 0x537, xor 0x5412 */
    var data = (0 << 3) | mask, rem = data, i;
    for (i = 0; i < 10; i++) { rem = (rem << 1) ^ ((rem >>> 9) * 0x537); }
    return ((data << 10) | rem) ^ 0x5412;
  }

  function versionBits(v) {
    /* BCH(18,6), gen 0x1F25 */
    var rem = v, i;
    for (i = 0; i < 12; i++) { rem = (rem << 1) ^ ((rem >>> 11) * 0x1F25); }
    return (v << 12) | rem;
  }

  function Grid(v) {
    var n = 17 + 4 * v, y, x;
    this.v = v;
    this.n = n;
    this.m = [];
    this.f = [];
    for (y = 0; y < n; y++) {
      this.m[y] = [];
      this.f[y] = [];
      for (x = 0; x < n; x++) { this.m[y][x] = 0; this.f[y][x] = false; }
    }
  }
  Grid.prototype.setFn = function (x, y, dark) {
    this.m[y][x] = dark ? 1 : 0;
    this.f[y][x] = true;
  };
  Grid.prototype.finder = function (cx, cy) {
    var dx, dy, x, y, d;
    for (dy = -4; dy <= 4; dy++) {
      for (dx = -4; dx <= 4; dx++) {
        x = cx + dx; y = cy + dy;
        if (x >= 0 && x < this.n && y >= 0 && y < this.n) {
          d = Math.max(Math.abs(dx), Math.abs(dy));
          this.setFn(x, y, d !== 2 && d !== 4);
        }
      }
    }
  };
  Grid.prototype.alignment = function (cx, cy) {
    var dx, dy;
    for (dy = -2; dy <= 2; dy++) {
      for (dx = -2; dx <= 2; dx++) {
        this.setFn(cx + dx, cy + dy, Math.max(Math.abs(dx), Math.abs(dy)) !== 1);
      }
    }
  };
  Grid.prototype.drawFormat = function (mask) {
    var bits = formatBits(mask), n = this.n, i;
    function bit(k) { return ((bits >>> k) & 1) === 1; }
    for (i = 0; i <= 5; i++) { this.setFn(8, i, bit(i)); }
    this.setFn(8, 7, bit(6));
    this.setFn(8, 8, bit(7));
    this.setFn(7, 8, bit(8));
    for (i = 9; i < 15; i++) { this.setFn(14 - i, 8, bit(i)); }
    for (i = 0; i < 8; i++) { this.setFn(n - 1 - i, 8, bit(i)); }
    for (i = 8; i < 15; i++) { this.setFn(8, n - 15 + i, bit(i)); }
    this.setFn(8, n - 8, true); /* dark module */
  };
  Grid.prototype.drawVersion = function () {
    var bits, n = this.n, i, a, b, bt;
    if (this.v < 7) { return; }
    bits = versionBits(this.v);
    for (i = 0; i < 18; i++) {
      bt = ((bits >>> i) & 1) === 1;
      a = n - 11 + (i % 3);
      b = Math.floor(i / 3);
      this.setFn(a, b, bt);
      this.setFn(b, a, bt);
    }
  };
  Grid.prototype.drawFunctionPatterns = function () {
    var n = this.n, i, j, pos = ALIGN[this.v], last = pos.length - 1;
    for (i = 0; i < n; i++) {
      this.setFn(6, i, i % 2 === 0);
      this.setFn(i, 6, i % 2 === 0);
    }
    this.finder(3, 3);
    this.finder(n - 4, 3);
    this.finder(3, n - 4);
    for (i = 0; i < pos.length; i++) {
      for (j = 0; j < pos.length; j++) {
        if ((i === 0 && j === 0) || (i === 0 && j === last) || (i === last && j === 0)) { continue; }
        this.alignment(pos[i], pos[j]);
      }
    }
    this.drawFormat(0);
    this.drawVersion();
  };
  Grid.prototype.placeData = function (cw) {
    var n = this.n, i = 0, total = cw.length * 8, right, vert, j, x, y, up;
    for (right = n - 1; right >= 1; right -= 2) {
      if (right === 6) { right = 5; }
      for (vert = 0; vert < n; vert++) {
        for (j = 0; j < 2; j++) {
          x = right - j;
          up = ((right + 1) & 2) === 0;
          y = up ? n - 1 - vert : vert;
          if (!this.f[y][x] && i < total) {
            this.m[y][x] = (cw[i >>> 3] >>> (7 - (i & 7))) & 1;
            i++;
          }
        }
      }
    }
  };
  Grid.prototype.clone = function () {
    var g = new Grid(this.v), y, x;
    for (y = 0; y < this.n; y++) {
      for (x = 0; x < this.n; x++) { g.m[y][x] = this.m[y][x]; g.f[y][x] = this.f[y][x]; }
    }
    return g;
  };

  function maskTest(mask, x, y) {
    switch (mask) {
      case 0: return (x + y) % 2 === 0;
      case 1: return y % 2 === 0;
      case 2: return x % 3 === 0;
      case 3: return (x + y) % 3 === 0;
      case 4: return (Math.floor(x / 3) + Math.floor(y / 2)) % 2 === 0;
      case 5: return (x * y) % 2 + (x * y) % 3 === 0;
      case 6: return ((x * y) % 2 + (x * y) % 3) % 2 === 0;
      default: return ((x + y) % 2 + (x * y) % 3) % 2 === 0;
    }
  }

  function applyMask(g, mask) {
    var x, y;
    for (y = 0; y < g.n; y++) {
      for (x = 0; x < g.n; x++) {
        if (!g.f[y][x] && maskTest(mask, x, y)) { g.m[y][x] ^= 1; }
      }
    }
  }

  function penalty(g) {
    var n = g.n, m = g.m, p = 0, x, y, i, run, dark = 0, k, lineGet;

    /* N1: runs of 5+ in rows and columns */
    for (y = 0; y < n; y++) {
      for (var dir = 0; dir < 2; dir++) {
        run = 1;
        for (i = 1; i < n; i++) {
          var a = dir === 0 ? m[y][i] : m[i][y];
          var b = dir === 0 ? m[y][i - 1] : m[i - 1][y];
          if (a === b) {
            run++;
            if (run === 5) { p += 3; } else if (run > 5) { p += 1; }
          } else {
            run = 1;
          }
        }
      }
    }
    /* N2: 2x2 blocks */
    for (y = 0; y < n - 1; y++) {
      for (x = 0; x < n - 1; x++) {
        k = m[y][x];
        if (k === m[y][x + 1] && k === m[y + 1][x] && k === m[y + 1][x + 1]) { p += 3; }
      }
    }
    /* N3: 1:1:3:1:1 finder-like pattern with 4 light modules on either side */
    var pat = [1, 0, 1, 1, 1, 0, 1], line, ok, left, right2, j;
    for (y = 0; y < n; y++) {
      for (var d2 = 0; d2 < 2; d2++) {
        line = [];
        for (i = 0; i < n; i++) { line.push(d2 === 0 ? m[y][i] : m[i][y]); }
        for (i = 0; i + 7 <= n; i++) {
          ok = true;
          for (j = 0; j < 7; j++) { if (line[i + j] !== pat[j]) { ok = false; break; } }
          if (!ok) { continue; }
          left = i >= 4;
          for (j = 1; left && j <= 4; j++) { if (line[i - j] !== 0) { left = false; } }
          right2 = i + 7 + 4 <= n;
          for (j = 0; right2 && j < 4; j++) { if (line[i + 7 + j] !== 0) { right2 = false; } }
          if (left) { p += 40; }
          if (right2) { p += 40; }
        }
      }
    }
    /* N4: dark/light balance */
    for (y = 0; y < n; y++) { for (x = 0; x < n; x++) { dark += m[y][x]; } }
    var total = n * n;
    k = Math.ceil(Math.abs(dark * 20 - total * 10) / total) - 1;
    if (k > 0) { p += k * 10; }
    return p;
  }

  function buildMatrix(text) {
    var res = makeCodewords(utf8Bytes(text)), base = new Grid(res.version), mask, g, best = null, bestP = 1e9, pn;
    base.drawFunctionPatterns();
    base.placeData(res.codewords);
    for (mask = 0; mask < 8; mask++) {
      g = base.clone();
      applyMask(g, mask);
      g.drawFormat(mask);
      pn = penalty(g);
      if (pn < bestP) { bestP = pn; best = g; }
    }
    return best;
  }

  function esc(s) {
    return String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
  }

  function svg(text, opts) {
    opts = opts || {};
    var size = opts.size > 0 ? Math.round(opts.size) : 240;
    var dark = opts.dark || '#111411';
    var light = opts.light || '#ffffff';
    var label = opts.label || 'QR code';
    var g = buildMatrix(String(text)), n = g.n, dim = n + 8, d = '', x, y, start;
    for (y = 0; y < n; y++) {
      x = 0;
      while (x < n) {
        if (g.m[y][x]) {
          start = x;
          while (x < n && g.m[y][x]) { x++; }
          d += 'M' + (start + 4) + ' ' + (y + 4) + 'h' + (x - start) + 'v1h-' + (x - start) + 'z';
        } else {
          x++;
        }
      }
    }
    return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ' + dim + ' ' + dim +
      '" width="' + size + '" height="' + size + '" role="img" aria-label="' + esc(label) +
      '" shape-rendering="crispEdges">' +
      '<rect width="' + dim + '" height="' + dim + '" fill="' + esc(light) + '"/>' +
      '<path fill="' + esc(dark) + '" d="' + d + '"/></svg>';
  }

  root.SwitchyardQR = { svg: svg };
}(window));
