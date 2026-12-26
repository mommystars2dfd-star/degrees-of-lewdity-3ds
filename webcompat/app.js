// Original generic browser-runtime smoke test, no third-party game content.
(async () => {
  const {createBrowser}=await import("modules/browser.mjs");
  const {window:win,document:doc,storage,runTimers}=createBrowser(readText("fixtures/page.html"));
  // Load unmodified upstream jQuery in the emulated document.
  (0,eval)(readText("modules/jquery.js"));
  const $=win.jQuery;
  if(typeof $!=="function") throw new Error("jQuery did not initialize");
  $("#result").text("DOM + jQuery ready");
  $("#button").on("click",()=>{ $("#result").text("Event dispatch passed"); });
  $("#button").trigger("click");
  storage.setItem("test","ok");
  runTimers();
  if($("#result").text()!=="Event dispatch passed")throw new Error("jQuery event test failed");
  if(storage.getItem("test")!=="ok")throw new Error("Storage test failed");
  globalThis.onChoose=()=>{};
  globalThis.onBack=()=>{};
  screen("Browser runtime smoke test",$("#result").text()+"; storage facade passed",[]);
})().catch(e=>screen("Browser compatibility error",String(e.stack||e),[]));
