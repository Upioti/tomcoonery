// Drives Tomcoonery on macOS for the smoke test: lists its windows as the
// window server sees them and posts mouse and key events.
// Usage: osascript -l JavaScript mac.js <command> [args...]
ObjC.import('CoreGraphics');

function windows() {
  var list = ObjC.castRefToObject($.CGWindowListCopyWindowInfo($.kCGWindowListOptionOnScreenOnly, 0)), out = [];
  for (var i = 0; i < list.count; i++) {
    var d = list.objectAtIndex(i), b = d.objectForKey('kCGWindowBounds');
    out.push({ owner: ObjC.unwrap(d.objectForKey('kCGWindowOwnerName')), layer: ObjC.unwrap(d.objectForKey('kCGWindowLayer')),
               x: ObjC.unwrap(b.objectForKey('X')), y: ObjC.unwrap(b.objectForKey('Y')), w: ObjC.unwrap(b.objectForKey('Width')), h: ObjC.unwrap(b.objectForKey('Height')) });
  }
  return out;
}
function ours() { return windows().filter(function (w) { return w.owner == 'Tomcoonery'; }); }
function find(layer) { return ours().filter(function (w) { return w.layer == layer; })[0]; }
function biggest(layer) { return ours().filter(function (w) { return w.layer == layer; }).sort(function (a, b) { return b.w * b.h - a.w * a.h; })[0]; }
function on(w, f) { return { x: w.x + w.w / 2, y: w.y + w.h * (f || 0.75) }; }     // his body, below the head

function post(e) { $.CGEventPost($.kCGHIDEventTap, e); }
function mouse(type, p, button) { post($.CGEventCreateMouseEvent(null, type, p, button || 0)); }
function click(p) { mouse($.kCGEventMouseMoved, p); delay(0.15); mouse($.kCGEventLeftMouseDown, p); delay(0.08); mouse($.kCGEventLeftMouseUp, p); }
function right(p) { mouse($.kCGEventMouseMoved, p); delay(0.15); mouse($.kCGEventRightMouseDown, p, 1); delay(0.08); mouse($.kCGEventRightMouseUp, p, 1); }
function key(code, shift) {
  var down = $.CGEventCreateKeyboardEvent(null, code, true), up = $.CGEventCreateKeyboardEvent(null, code, false);
  if (shift) { $.CGEventSetFlags(down, $.kCGEventFlagMaskShift); $.CGEventSetFlags(up, $.kCGEventFlagMaskShift); }
  post(down); delay(0.03); post(up); delay(0.05);
}
function pt(p) { return Math.round(p.x) + ',' + Math.round(p.y); }

function run(argv) {
  var cmd = argv[0], n = argv.slice(1).map(Number);
  switch (cmd) {
  case 'list': return JSON.stringify(ours());
  case 'bar': return JSON.stringify(windows().filter(function (w) { return w.layer >= 24 && w.layer <= 27; }));
  case 'click': click({ x: n[0], y: n[1] }); return 'ok';
  case 'right': right({ x: n[0], y: n[1] }); return 'ok';
  case 'key': for (var i = 0; i < n.length; i++) key(n[i]); return 'ok';
  case 'him': {                                     // click | right on him, found right now
    var w = biggest(3); if (!w) return 'missing';
    var p = on(w, Number(argv[2]) || 0); if (argv[1] == 'right') right(p); else click(p); return pt(p);
  }
  case 'drag': {                                    // pick him up and fling him up and to the right
    var w = biggest(3); if (!w) return 'missing';
    var p = on(w, Number(argv[1]) || 0), s = pt(p);
    mouse($.kCGEventMouseMoved, p); delay(0.15); mouse($.kCGEventLeftMouseDown, p); delay(0.05);
    for (var i = 0; i < 24; i++) { p = { x: p.x + 14, y: p.y - 9 }; mouse($.kCGEventLeftMouseDragged, p); delay(0.016); }
    mouse($.kCGEventLeftMouseUp, p);
    return s + ' -> ' + pt(p);
  }
  case 'carry': {                                   // pick him up, carry him to (x, y), hold still, let go
    var w = biggest(3); if (!w) return 'missing';
    var p = on(w, 0.6), s = pt(p), dx = (n[0] - p.x) / 20, dy = (n[1] - p.y) / 20;
    mouse($.kCGEventMouseMoved, p); delay(0.15); mouse($.kCGEventLeftMouseDown, p); delay(0.05);
    for (var i = 0; i < 20; i++) { p = { x: p.x + dx, y: p.y + dy }; mouse($.kCGEventLeftMouseDragged, p); delay(0.03); }
    delay(0.4); mouse($.kCGEventLeftMouseUp, p);       // no speed left: he drops straight down
    return s + ' -> ' + pt(p);
  }
  case 'den': {                                     // click | right at art pixel (x, y) of the burrow
    var w = find(0); if (!w) return 'missing';
    var k = w.w / 400, p = { x: w.x + (n[0] + 0.5) * k, y: w.y + (n[1] + 0.5) * k };
    click(p); return pt(p) + ' k=' + k;
  }
  case 'status': {                                  // find | click | right on his menu bar icon
    var w = windows().filter(function (w) { return w.owner == 'Tomcoonery' && w.layer >= 24 && w.layer <= 27; })[0];
    if (!w) return 'missing';
    var p = { x: w.x + w.w / 2, y: w.y + w.h / 2 };
    if (argv[1] == 'right') right(p); else if (argv[1] == 'click') click(p); return pt(p);
  }
  }
  return 'unknown command ' + cmd;
}
