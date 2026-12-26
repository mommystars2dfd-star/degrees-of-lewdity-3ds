// Original, content-neutral smoke test. Not a SugarCube implementation.
let state = { count: 0, place: "start" };
try { const previous = loadText(); if (previous) state = JSON.parse(previous); } catch {}
function show() {
  const passage = JSON.parse(readText(state.place + ".json"));
  if (state.place === "next") setModel(["models/body.rgba","models/gear.rgba"]); else clearModel();
  screen(passage.title, passage.body + "\n\nVisits: " + state.count, passage.choices.map(x => x.label));
}
globalThis.onChoose = i => {
  const passage = JSON.parse(readText(state.place + ".json"));
  state.place = passage.choices[i].target; state.count += 1;
  saveText(JSON.stringify(state)); show();
};
globalThis.onBack = () => { state.place = "start"; saveText(JSON.stringify(state)); show(); };
show();
