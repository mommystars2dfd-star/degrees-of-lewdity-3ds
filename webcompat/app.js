// Original generic browser-runtime smoke test, no third-party game content.
(async () => {
  const {createBrowser}=await import("modules/browser.mjs");
  const key="fixtures/page.html", size=resourceSize(key);
  const head=new Uint8Array(readResource(key,0,9));
  if(size<9||String.fromCharCode(...head)!=="<!doctype")throw new Error("Resource range content");
  let rejected=false;try{readResource(key,size-1,2);}catch(e){rejected=true;}
  if(!rejected||resourceSize("missing")!==null)throw new Error("Invalid range accepted");
  let clock=1000;
  const {window:win,document:doc,storage,runTimers}=createBrowser(readText("fixtures/page.html"),{now:()=>clock,storageKey:"generic-browser-smoke-test"});
  // Load unmodified upstream jQuery in the emulated document.
  (0,eval)(readText("modules/jquery.js"));
  const $=win.jQuery;
  if(typeof $!=="function") throw new Error("jQuery did not initialize");
  $("#result").text("DOM + jQuery ready");
  $("#button").on("click",()=>{ $("#result").text("Event dispatch passed"); });
  $("#button").trigger("click");
  storage.setItem("test","ok");
  const sequence=[];
  const cancelled=setTimeout(()=>sequence.push("cancelled"),5);clearTimeout(cancelled);
  setTimeout(()=>sequence.push("late"),20);
  setTimeout(()=>{sequence.push("early");setTimeout(()=>sequence.push("nested"),0);},10);
  const repeating=setInterval(()=>sequence.push("interval"),10);
  runTimers();if(sequence.length)throw new Error("Timer ran early");
  clock+=10;runTimers();
  if(sequence.join(",")!=="early,interval")throw new Error("Timer ordering");
  clearInterval(repeating);
  runTimers();if(sequence.join(",")!=="early,interval,nested")throw new Error("Nested timer");
  clock+=10;runTimers();if(sequence.join(",")!=="early,interval,nested,late")throw new Error("Timer cancellation");
  let quotaRejected=false;
  try{storage.setItem("test","x".repeat(270000));}catch(e){quotaRejected=true;}
  if(!quotaRejected||storage.getItem("test")!=="ok")throw new Error("Storage quota rollback failed");
  sessionStorage.setItem("session-only","yes");
  if($("#result").text()!=="Event dispatch passed")throw new Error("jQuery event test failed");
  if(storage.getItem("test")!=="ok")throw new Error("Storage test failed");
  globalThis.onChoose=()=>{};
  globalThis.onBack=()=>{};
  screen("Browser runtime smoke test",$("#result").text()+"; storage quota and timer tests passed",[]);
})().catch(e=>screen("Browser compatibility error",String(e.stack||e),[]));
