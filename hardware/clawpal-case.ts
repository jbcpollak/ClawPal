// ClawPal countertop case for the Waveshare ESP32-S3-Touch-LCD-4.3 (not the 4.3B).
// SolidCraft build script: run it in an empty design to regenerate clawpal-case.sc.
//
// Frame (mm): X = right and Y = up as you look at the screen, Z = towards you.
// The glass front is Z = 0 and the PCB centre is X = Y = 0. "Depth" below means -Z.

const P: [string, string][] = [
  // Board (Waveshare dimension drawing and STEP)
  ["pcb_w", "106 mm"], ["pcb_h", "68 mm"],
  ["stack", "8.8 mm"],          // glass front to PCB back; Waveshare's STEP says 8.5
  ["standoff", "4 mm"],
  ["usb_y1", "21.03 mm"], ["usb_y2", "1.06 mm"], ["usb_d", "stack + 1.22 mm"],
  ["boot_x", "4.67 mm"], ["reset_x", "-6.55 mm"], ["btn_d", "stack + 1.8 mm"],
  // Fit
  ["gap", "0.4 mm"],            // board to wall, each side
  ["flex_gap", "2.9 mm"],       // room below the board for the display flex cables
  ["seat_gap", "0.1 mm"],       // standoff to clamping post
  // Case
  ["tilt", "30 deg"],           // lean back from vertical
  ["wall", "4 mm"], ["bwall", "2.4 mm"], ["lip", "2 mm"],
  ["r_out", "10 mm"], ["r_front", "3.5 mm"],              // corners seen from the front; front edge
  ["r_rear", "10 mm"], ["r_top", "15 mm"], ["r_side", "5 mm"], // rear nose, top-to-back bend, side edges
  ["win_x", "51 mm"], ["win_t", "31.4 mm"], ["win_b", "27.5 mm"],
  ["usb_w", "13.5 mm"], ["usb_h", "8 mm"], ["pin_d", "2.5 mm"],
  ["foot_d", "10.5 mm"], ["foot_depth", "1 mm"],
  // Snap fit
  ["clip_x", "32 mm"], ["clip_w", "12 mm"], ["clip_t", "1.4 mm"],
  ["clip_gap", "0.2 mm"], ["hook", "1 mm"],
  // Derived
  ["cx", "pcb_w/2 + gap"], ["cyt", "pcb_h/2 + gap"], ["cyb", "-(pcb_h/2 + flex_gap)"],
  ["ox", "cx + wall"], ["yt", "cyt + wall"], ["yb", "cyb - wall"],
  ["rim", "stack + standoff + seat_gap"],    // depth of the split between the parts
  ["ground_d", "rim + 10.1 mm"],             // depth where the ground face starts
  ["top_d", "rim + 14 mm"],                  // depth where the 45 deg back face starts
  ["nose_d", "(yt + top_d - yb + ground_d*tan(tilt))/(1 + tan(tilt))"],   // where they meet
  ["nose_in", "nose_d - (bwall*sqrt(2) + bwall/cos(tilt))/(1 + tan(tilt))"],
];
for (const [name, expression] of P) parameters.add({ name, expression });

const ex = (distance: string, name: string, o: any = {}) =>
  solid.extrude({ distance, name, operation: "new", ...o });

// Rounded-rectangle prism from depth `back`, `len` long towards the viewer.
function prism(name: string, x: string, y0: string, y1: string, r: string, back: string, len: string, o: any = {}) {
  sketch.create({ plane: "XY", offset: `-(${back})`, name: `${name} sketch` });
  sketch.rectangle.rounded({ p0: [`-(${x})`, y0], p1: [x, y1], radius: r });
  sketch.finish({});
  return ex(len, name, o);
}
// Side profile (y, depth) extruded across X from x0.
function profile(name: string, pts: [string, string][], x0: string, w: string, o: any = {}) {
  sketch.create({ plane: "YZ", offset: x0, name: `${name} sketch` });
  sketch.line({ points: pts.map(([y, d]) => [y, `-(${d})`]), closed: true });
  sketch.finish({});
  return ex(w, name, o);
}
// Box given by its spans; z spans are depths.
function box(name: string, x: [string, string], y: [string, string], d: [string, string], o: any = {}) {
  return solid.box({
    corner: [x[0], y[0], `-(${d[1]})`],
    length: `(${x[1]}) - (${x[0]})`, width: `(${y[1]}) - (${y[0]})`, height: `(${d[1]}) - (${d[0]})`,
    name, ...o,
  });
}
const F = { operation: "cut", targets: ["Front"] }, Fj = { operation: "join", targets: ["Front"] };
const B = { operation: "cut", targets: ["Back"] };

// ---------------------------------------------------------------- Front bezel
prism("Front shell", "ox", "yb", "yt", "r_out", "rim", "rim + lip", { body_name: "Front" });
solid.fillet({ edges: [[0, 38.4, 2]], radius: "r_front", name: "Front edge" });
prism("Tongue", "cx + clip_t", "cyb - clip_t", "cyt + clip_t", "2 mm", "rim + 2 mm", "2.5 mm", Fj);
for (const sx of ["-", ""]) for (const [y0, y1] of [["cyb - 2 mm", "cyb + 5 mm"], ["cyt - 5 mm", "cyt + 2 mm"]])
  box(`Tongue corner ${sx ? "L" : "R"} ${y0}`, sx ? ["-cx - 2 mm", "-cx + 5 mm"] : ["cx - 5 mm", "cx + 2 mm"], [y0, y1], ["rim", "rim + 3 mm"], F);
box("Board cavity", ["-cx", "cx"], ["cyb", "cyt"], ["0 mm", "rim + 20 mm"], F);
for (const [n, a, b] of [["left", "-cx", "-47 mm"], ["mid", "2 mm", "12 mm"], ["right", "47 mm", "cx"]])
  box(`Board rest ${n}`, [a, b], ["cyb - 0.5 mm", "-(pcb_h/2 + gap)"], ["-0.5 mm", "stack + 1.7 mm"], Fj);
sketch.create({ plane: "XY", offset: "-1 mm", name: "Window sketch" });
sketch.rectangle.rounded({ p0: ["-win_x", "-win_b"], p1: ["win_x", "win_t"], radius: "1.5 mm" });
sketch.finish({});
ex("lip + 2 mm", "Screen window", F);
solid.chamfer({ edges: [[0, 31.4, 2]], distance: 1.5, name: "Window bevel" });

// Snap clips: two on top, two underneath, hooks facing outwards.
for (const [side, s, c] of [["top", "", "cyt"], ["bottom", "-", "cyb"]] as const) {
  const y = (e: string) => (s ? `${c} - (${e})` : `${c} + (${e})`);
  const span = (a: string, b: string): [string, string] => (s ? [y(b), y(a)] : [y(a), y(b)]);
  for (const [n, m] of [["left", "-clip_x"], ["right", "clip_x"]]) {
    const id = `${side} ${n}`, x0 = `${m} - clip_w/2`, x1 = `${m} + clip_w/2`;
    profile(`Clip ${id}`, [
      [y("0 mm"), "rim - 0.5 mm"], [y("clip_t"), "rim - 0.5 mm"], [y("clip_t"), "rim + 4.3 mm"],
      [y("clip_t + hook"), "rim + 4.7 mm"], [y("clip_t + hook"), "rim + 5.3 mm"],
      [y("clip_t - 0.4 mm"), "rim + 8 mm"], [y("0 mm"), "rim + 8 mm"],
    ], x0, "clip_w", Fj);
    box(`Clip relief ${id}`, [x0, x1], span("clip_t", "clip_t + 0.5 mm"), ["7 mm", "rim + 0.01 mm"], F);
    box(`Clip slit A ${id}`, [`${x0} - 0.5 mm`, x0], span("-0.1 mm", "clip_t + 0.5 mm"), ["7 mm", "rim + 3 mm"], F);
    box(`Clip slit B ${id}`, [x1, `${x1} + 0.5 mm`], span("-0.1 mm", "clip_t + 0.5 mm"), ["7 mm", "rim + 3 mm"], F);
  }
}

// ---------------------------------------------------------------- Wedge back
const N: any = {};
for (const q of parameters.list({}).parameters) N[q.name] = q.value;
prism("Back outline", "ox", "yb", "yt", "r_out", "rim + 90 mm", "90 mm", { body_name: "Back" });
profile("Back wedge", [["yb", "rim - 1 mm"], ["yt", "rim - 1 mm"], ["yt", "top_d"],
  ["yt + top_d - nose_d", "nose_d"], ["yb", "ground_d"]], "-80 mm", "160 mm", { body_name: "Wedge" });
solid.fillet({ body: "Wedge", edges: [[0, N.yt + N.top_d - N.nose_d, -N.nose_d]], radius: "r_rear", name: "Rear nose" });
solid.fillet({ body: "Wedge", edges: [[0, N.yt, -N.top_d]], radius: "r_top", name: "Top bend" });
solid.combine({ target: "Back", tools: ["Wedge"], operation: "intersect", name: "Back body" });
solid.fillet({ body: "Back", edges: [[N.ox, 12, 12 - N.top_d - N.yt], [-N.ox, 12, 12 - N.top_d - N.yt]], radius: "r_side", name: "Soft side edges" });
prism("Hollow", "ox - bwall", "yb + bwall", "yt - bwall", "r_out - bwall", "rim + 90 mm", "91 mm", { body_name: "Core" });
profile("Hollow wedge", [["yb", "rim - 2 mm"], ["yt", "rim - 2 mm"], ["yt", "top_d - bwall*sqrt(2)"],
  ["yt + top_d - bwall*sqrt(2) - nose_in", "nose_in"], ["yb", "ground_d - bwall/sin(tilt)"]],
  "-80 mm", "160 mm", { body_name: "Core wedge" });
solid.fillet({ body: "Core wedge", edges: [[0, N.yt + N.top_d - N.bwall * Math.SQRT2 - N.nose_in, -N.nose_in]],
  radius: "r_rear - bwall", name: "Hollow nose" });
solid.combine({ target: "Core", tools: ["Core wedge"], operation: "intersect", name: "Hollow body" });
// Corner posts clamp the board's four standoffs against the bezel.
for (const [n, x, y] of [["TL", ["-70 mm", "-45.5 mm"], ["26.5 mm", "60 mm"]], ["TR", ["45.5 mm", "70 mm"], ["26.5 mm", "60 mm"]],
  ["BL", ["-70 mm", "-45.5 mm"], ["-60 mm", "-26.5 mm"]], ["BR", ["45.5 mm", "70 mm"], ["-60 mm", "-26.5 mm"]]] as any)
  box(`Post ${n}`, x, y, ["rim - 3 mm", "rim + 95 mm"], { operation: "cut", targets: ["Core"] });
solid.combine({ target: "Back", tools: ["Core"], operation: "cut", name: "Hollow out" });
// Recess for the bezel's tongue.
prism("Tongue recess", "cx + clip_t + clip_gap", "cyb - clip_t - clip_gap", "cyt + clip_t + clip_gap", "2.2 mm",
  "rim + 2.4 mm", "2.5 mm", { body_name: "Ring" });
box("Tongue recess core", ["-(cx - 0.2 mm)", "cx - 0.2 mm"], ["cyb + 0.2 mm", "cyt - 0.2 mm"], ["rim - 1 mm", "rim + 3 mm"],
  { operation: "cut", targets: ["Ring"] });
solid.combine({ target: "Back", tools: ["Ring"], operation: "cut", name: "Cut tongue recess" });
for (const [side, s, c] of [["top", "", "cyt"], ["bottom", "-", "cyb"]] as const) {
  const y = (q: string) => (s ? `${c} - (${q})` : `${c} + (${q})`);
  const span = (a: string, b: string): [string, string] => (s ? [y(b), y(a)] : [y(a), y(b)]);
  for (const [n, m] of [["left", "-clip_x"], ["right", "clip_x"]]) {
    const x: [string, string] = [`${m} - clip_w/2 - 0.5 mm`, `${m} + clip_w/2 + 0.5 mm`];
    box(`Clip window ${side} ${n}`, x, span("clip_t", "wall + 1 mm"), ["rim + 4.3 mm", "rim + 7.2 mm"], B);
  }
}
sketch.create({ plane: "XY", offset: "-(top_d + 3 mm)", name: "Vent sketch" });
for (let i = -4; i <= 4; i++)
  sketch.rectangle.rounded({ p0: [i * 8 - 1.5, -4], p1: [i * 8 + 1.5, 24], radius: 1.45 });
sketch.finish({});
ex("90 mm", "Vents", { ...B, direction: "negative" });
for (const [n, x] of [["left", "-43 mm"], ["right", "43 mm"]])
  for (const [m, a] of [["front", "9 mm"], ["rear", "(nose_d - ground_d)/cos(tilt) - 20 mm"]])
    solid.cylinder({
      diameter: "foot_d", height: "foot_depth + 5 mm", axis: ["0", "-cos(tilt)", "-sin(tilt)"],
      base: [x, `yb + (${a})*sin(tilt) + foot_depth*cos(tilt)`, `-(ground_d + (${a})*cos(tilt)) + foot_depth*sin(tilt)`],
      name: `Foot recess ${m} ${n}`, ...B,
    });

// ---------------------------------------------------------------- Openings through both parts
for (const [n, y] of [["UART", "usb_y1"], ["USB", "usb_y2"]]) {
  box(`${n} tongue gap`, ["cx - 1 mm", "cx + clip_t + 0.1 mm"], [`${y} - usb_w/2 - 0.5 mm`, `${y} + usb_w/2 + 0.5 mm`],
    ["rim", "rim + 2.1 mm"], F);
  sketch.create({ plane: "YZ", offset: "cx - 1 mm", name: `${n} port sketch` });
  sketch.rectangle.rounded({ p0: [`${y} - usb_w/2`, "-usb_d - usb_h/2"], p1: [`${y} + usb_w/2`, "-usb_d + usb_h/2"], radius: "3 mm" });
  sketch.finish({});
  ex("wall + 2 mm", `${n} port`, { operation: "cut", targets: ["Front", "Back"] });
}
// The plungers stand 0.25 mm proud of the PCB: keep the wall off them even if the board shifts up.
box("Button relief", ["reset_x - 4 mm", "boot_x + 4 mm"], ["cyt - 1 mm", "cyt + 0.8 mm"], ["stack - 0.5 mm", "rim + 3 mm"], F);
for (const [n, x] of [["BOOT", "boot_x"], ["RESET", "reset_x"]])
  solid.cylinder({ diameter: "pin_d", height: "wall + 2 mm", base: [x, "cyt - 1 mm", "-btn_d"], axis: "Y", name: `${n} pinhole`, ...F });

// Engraved labels, 0.4 mm deep.
function label(text: string, plane: any, at: number[], height: number) {
  sketch.create({ plane, name: `Label ${text} sketch` });
  sketch.text({ text, at, height, align: "center" });
  sketch.finish({});
  ex("0.4 mm", `Label ${text}`, { operation: "cut", direction: "negative", targets: ["Front"] });
}
const top = { origin: [0, "yt", 0], x_dir: [1, 0, 0], y_dir: [0, 0, -1] };
const right = { origin: ["ox", 0, 0], x_dir: [0, 0, -1], y_dir: [0, 1, 0] };
label("BOOT", top, [4.67 + 1.2, 4.2], 2.8);
label("RST", top, [-6.55 - 1.2, 4.2], 2.8);
label("UART", right, [6.8, 9.9], 2.4);
label("USB", right, [6.8, -9.4], 2.4);

appearance.assign({ bodies: ["Front"], color: "#2f353d" });
appearance.assign({ bodies: ["Back"], color: "#d9763f" });
