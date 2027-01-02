/* Runs inside the app page; see test_app.py. */
(async () => {
  const lines = []; let bad = 0;
  const pre = document.createElement("pre"); pre.id = "result"; if (location.hash) pre.hidden = true; document.body.append(pre);
  const ok = (name, c, info = "") => { if (!c) bad++; lines.push(`${c ? "ok  " : "FAIL"} ${name} ${c ? "" : info}`); };
  addEventListener("error", e => ok("no script error", false, e.message));
  addEventListener("unhandledrejection", e => ok("no script error", false, e.reason));
  const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  /* touches run on a clock of their own: a busy computer must not turn a tap into a long press */
  const real = performance.now.bind(performance); let clock = null; performance.now = () => clock ?? real();
  const wait = ms => new Promise(r => setTimeout(r, ms));
  const until = async f => { for (let i = 0; i < 100 && !f(); i++) await wait(50); };
  try {
    ok("starts at 90%, no dead zone", same(v.pads, [PDEF(90), PDEF(90)]));

    /* the same numbers as the C code */
    let w = VEC.stick.filter(([d, f, x, y, a, b]) => { const p = [x, y]; stick(p, 0, [d, f]); return !same(p, [a, b]); });
    ok(`stick: ${VEC.stick.length} values as in C`, !w.length, JSON.stringify(w.slice(0, 4)));
    w = VEC.trigger.filter(([d, f, x, a, keep]) => { const p = [x, 0x24]; trigger(p, 0, 1, 4, [d, f]); return !same(p, [a, keep ? 0x24 : 0x20]); });
    ok(`trigger: ${VEC.trigger.length} values as in C`, !w.length, JSON.stringify(w.slice(0, 4)));
    const seen = {};
    w = VEC.gesture.filter(([min, ...f]) => { const s = {}; return f.some(([on, id, x, y, t, two, e]) => { seen[e] = (seen[e] || 0) + 1; return gesture(s, !!on, id, x, y, t, !!two, min) !== e; }); });
    ok(`gesture: ${VEC.gesture.length} touches as in C, every kind ${JSON.stringify(seen)}`, !w.length && Object.keys(seen).length === 6, JSON.stringify(w[0]));

    /* profiles */
    const keep = structuredClone(v);
    v.maps[0][3] = 9; v.maps[1][9] = 17; v.swipe = 500; v.hold = 120;
    v.light[1] = {mode: 5, bright: 35, period: 1250, c: ["#102030", "#a0b0c0"]};
    v.pads[0] = {zone: [240, 1680], stick: [[7, 88], [0, 100]], trig: [20, 75]};
    v.pads[1] = {zone: [192, 384], stick: [[40, 50], [3, 91]], trig: [0, 100]};
    const want = structuredClone(v), blob = build(), z = new Uint8Array(await blob.arrayBuffer());
    ok("profile from the ZIP", same(await readProfile(z), want), JSON.stringify(await readProfile(z)));
    const bin = await unzipBin(z);
    ok("profile from ds5g.bin", same(await readProfile(bin), want));
    for (let b = 10; b <= 100; b += 5) { v.light[0].bright = b; if (readBin(patch(bytes(FILES.touch))).light[0].bright !== b) ok("brightness " + b, false); }
    v = structuredClone(want);
    ok("profile file", same(await readProfile(text(JSON.stringify({format: "DS345 profile", version: 1, settings: v}))), want));
    const old = bin.slice(); old.set(text("DS35CFG3"), CFG_OFF); old.fill(0, CFG_OFF + 52, CFG_OFF + 72);
    const up = await readProfile(old);
    ok("ds5g.bin from before: same mapping, sticks untouched", same(up.maps, want.maps) && same(up.pads, [PDEF(100), PDEF(100)]));
    /* a ZIP packed again, compressed */
    const packed = new Uint8Array(await new Response(new Blob([bin]).stream().pipeThrough(new CompressionStream("deflate-raw"))).arrayBuffer());
    const zz = new Uint8Array(await zip([["x/readme.txt", text("hi")], ["x/ds5g.bin", packed]]).arrayBuffer()), zd = new DataView(zz.buffer);
    for (let i = 0; i < zz.length - 46; i++) if (zd.getUint32(i) === 0x504B0102) zd.setUint16(i + 10, 8, true);
    ok("profile from a compressed ZIP", same(await readProfile(zz), want));
    const fails = async b => { try { await readProfile(b); return ""; } catch (e) { return e.message; } };
    ok("SPRX: explained", /not in the SPRX/.test(await fails(bytes(FILES.base["ds45pad_vsh.sprx"]))));
    ok("empty ds5g.bin refused", /no DS345 settings/.test(await fails(bytes(FILES.touch))));
    ok("other file refused", /not a DS345 profile/.test(await fails(text("hello"))));
    ok("cut ZIP refused", await fails(z.slice(0, 5000)) !== "");
    const evil = structuredClone(want); evil.pads[0].stick[0][1] = 0;
    ok("bad value refused", /damaged/.test(await fails(text(JSON.stringify({format: "DS345 profile", version: 1, settings: evil})))));
    ok("old browser settings kept", same(upgrade({maps: want.maps, swipe: 350, hold: 80}).pads, [PDEF(100), PDEF(100)]));
    v = keep; show();

    /* dividers */
    moveZone(0, 0); ok("divider stops at 10%", v.pads[0].zone[0] === 192);
    moveZone(0, 1900); ok("dividers never cross", v.pads[0].zone[0] === 1280 - 192);
    $("thirds").click(); ok("equal zones", same(v.pads[0].zone, [640, 1280]));
    const sl = document.querySelector('[data-r="1,0"]'); sl.value = 12; sl.dispatchEvent(new Event("input", {bubbles: true}));
    ok("slider stored", v.pads[0].stick[1][0] === 12 && sl.previousElementSibling.textContent === "12%"); v.pads[0].stick[1][0] = 0; show();

    ok("corner match: 79% gives about 90", Math.abs(matchCorner(.79, 1, 0) - 90) <= 1, matchCorner(.79, 1, 0));
    ok("corner match: short stick still gets 100%", matchCorner(.88, .93, 0) === 93, matchCorner(.88, .93, 0));
    ok("corner match: DS3-like stick unchanged", matchCorner(.883, 1, 0) === 100, matchCorner(.883, 1, 0));

    /* fake controllers on the Test page; the cases of tests/test_payload.c */
    document.querySelector('[data-p="test"]').click();
    const frame = (o = {}) => {
      const e = new Uint8Array(63), L = LAYOUT[type], t = type ? 34 : 32, {x = 0, y = 0, on = 0, click = 0} = o;
      e.set(o.st || [128, 128, 128, 128]); e[L.b] = 8 | (o.b0 || 0); e[L.b + 1] = o.b1 || 0; e[L.b + 2] = click ? 2 : 0; e[L.trig] = o.l2 || 0;
      if (o.l2) e[L.b + 1] |= 4;
      if (type) { e[32] = 1; e[29] = 0x18; } else e[52] = 0x07;
      e[t] = on ? 5 : 0x85; e[t + 1] = x; e[t + 2] = x >> 8 | (y & 15) << 4; e[t + 3] = y >> 4; e[t + 4] = 0x80;
      new DataView(e.buffer).setInt16(L.acc + 2, 8192, true);
      HID.pad.oninputreport({reportId: 1, data: new DataView(e.buffer)});
      return [...pressed(outRep)].join();
    };
    for (const pid of [0x0CE6, 0x09CC]) {
      HID.pad.productId = pid; $("connect").click(); await wait(20);
      const n = IDS[pid][0];
      ok(`${n}: connected`, dev === HID.pad && frame() === "" && !$("live").hidden);
      const tap = (a, b) => { clock = real(); frame({on: 1, x: a, y: 500}); clock += 20; frame({on: 1, x: b, y: 500}); const r = frame({x: b, y: 500}); clock += 200; const end = frame(); clock = null; return r + "|" + end; };
      v.maps[type] = [5, 11, 6, 12, 1, 2, 4, 15, 13, 7];
      ok(`${n}: taps and swipes`, same([tap(300, 305), tap(900, 905), tap(1700, 1705), tap(500, 1200), tap(1200, 500)], ["select|", "cross|", "circle|", "right|", "l2|"]));
      ok(`${n}: log`, $("log").firstChild.textContent === "Swipe left → L2", $("log").textContent);
      v.pads[type].zone = [240, 1680]; v.pads[type].trig = [20, 80];
      ok(`${n}: moved divider`, tap(250, 252) === "cross|");
      ok(`${n}: click, no tap after it`, frame({on: 1, x: 250, y: 500, click: 1}) === "start" && frame({x: 250, y: 500}) === "");
      ok(`${n}: L2 dead zone`, frame({l2: 51}) === "" && frame({l2: 52}) === "l2" && frame() === "");
      frame({st: [27, 228, 128, 128]}); ok(`${n}: corner filled`, outRep[0] === 16 && outRep[1] === 239, [...outRep.slice(0, 4)].join());
      ok(`${n}: buttons`, frame({b0: 0x80, b1: 0x22}) === "triangle,r1,start,up" || frame({b0: 0x80, b1: 0x22}) === "triangle,r1,start");
      /* roll both sticks: a circle cut off at 0.79 on the diagonal */
      v.pads[type].stick = [[0, 100], [0, 100]]; $("match").click();
      for (let a = 0; a < 720 && match; a += 3) {
        const c = [Math.cos, Math.sin].map(f => Math.max(-1, Math.min(1, f(a * Math.PI / 180) * .79 / Math.SQRT1_2))), q = c.map(k => Math.round(128 + k * (k < 0 ? 128 : 127)));
        frame({st: [...q, ...q]});
      }
      for (let a = 0; a < 40 && match; a += 3) frame({st: [255, 128 + a, 255, 128 + a]});
      ok(`${n}: Match DS3 corners`, !match && v.pads[type].stick.every(r => Math.abs(r[1] - 90) <= 1), $("mmsg").textContent + JSON.stringify(v.pads[type].stick));
      await until(() => /%/.test($("bat").textContent));
      ok(`${n}: battery text`, $("bat").textContent === (type ? "Battery: 85%, charging" : "Battery: 75%, on battery"), $("bat").textContent);
      HID.sent.length = 0;
      document.querySelector('[data-v="1"]').click(); await until(() => HID.sent.length > 1);
      const s = HID.sent.slice(), at = type ? 4 : 3;
      ok(`${n}: vibration starts and stops`, s.length === 2 && s[0][0] === (type ? 5 : 2) && s[0][1].length === (type ? 31 : 47) && s[0][1][at] === 255 && s[1][1][at] === 0, JSON.stringify(s));
      HID.sent.length = 0; document.querySelector('[data-l="ff0000"]').click(); await wait(20);
      ok(`${n}: red light`, same(HID.sent[0][1].slice(type ? 5 : 44, type ? 8 : 47), [255, 0, 0]), JSON.stringify(HID.sent));
      HID.sent.length = 0; document.querySelector('[data-l="p"]').click(); await until(() => HID.sent.length > 3); document.querySelector('[data-l="000000"]').click();
      ok(`${n}: pattern plays`, HID.sent.length > 3);
      $("wiggle").click();
      if (type) { const e = new Event("disconnect"); e.device = dev; HID.dispatchEvent(e); ok("USB test fails on a dropout", /test failed/.test($("tmsg").textContent) && $("tmsg").checkVisibility() && !dev && !wiggle); }
      else { if (!location.hash) { await until(() => /Passed|Failed/.test($("wmsg").textContent)); await wait(16000); await until(() => /Passed|Failed/.test($("wmsg").textContent)); ok("USB test passes", /Passed/.test($("wmsg").textContent)); } $("close").click(); await wait(50); ok("disconnect button", !dev && !HID.pad.opened); }
    }
    HID.pad.productId = 0x0CE6; $("connect").click(); await wait(20);
    HID.pad.oninputreport({reportId: 1, data: new DataView(new ArrayBuffer(9))});
    ok("Bluetooth: asks for the cable", /USB cable/.test($("tmsg").textContent));
    $("close").click(); await wait(50);

    /* leave something to look at */
    v = DEF(); v.pads[0].zone = [480, 1440]; v.pads[0].stick[0][0] = 8; show();
    if (location.hash === "#test") {
      $("connect").click(); await wait(20); document.querySelector('[data-m="2"]').click();
      for (let a = 0; a <= 400; a += 4) { const q = [Math.cos(a / 57.3), Math.sin(a / 57.3)].map(k => Math.max(0, Math.min(255, Math.round(128 + k * 138)))); frame({st: [...q, ...q]}); }
      const t0 = performance.now(); for (let i = 0; i < 20; i++) { frame({on: 1, x: 700 + i * 30, y: 400 + i * 10, st: [30, 40, 190, 100], b0: 0x20, b1: 1, l2: 160}); }
    } else document.querySelector('[data-p="setup"]').click();
  } catch (e) { ok("finished", false, e.stack); }
  lines.push(bad ? bad + " FAILED" : "ALL OK");
  pre.textContent = lines.join("\n");
})();
