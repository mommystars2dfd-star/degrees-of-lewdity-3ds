// No story implementation here: run the unmodified upstream template in the emulated document.
const nativeScreen=screen;
(async()=>{
  const {createBrowser}=await import("modules/browser.mjs");
  const {window:win, document:doc,runTimers}=createBrowser(readText("fixtures/sugarcube.html"));
  let errors=[];
  const log=(...parts)=>errors.push(parts.map(p=>p&&p.stack?String(p.stack):String(p)).join(" "));
  globalThis.console={log(){},info(){},warn:log,error:log,debug(){},assert(c,...parts){if(!c)log(...parts);}};
  win.console=globalThis.console;
  win.alert=globalThis.alert=(message)=>log(message);
  win.confirm=globalThis.confirm=()=>false;
  // Execute the actual browser scripts in document order. Let SugarCube process
  // its own story data, scripts, macros and state.
  for (const element of doc.querySelectorAll("script")) {
    const type=element.getAttribute("type")||"text/javascript";
    if(type==="text/javascript"||type==="application/javascript") {
      try{(0,eval)(element.textContent);}
      catch(e){throw new Error((element.id||"script")+": "+String(e)+" "+String(e.stack||""));}
    }
  }
  for(let i=0;i<20;i++)runTimers();
  if(!win.SugarCube||!win.SugarCube.Engine)throw new Error("SugarCube did not initialize: "+errors.slice(-6).join(" | "));
  function draw(){
    const root=doc.querySelector("#passages");if(!root)throw new Error("No passage container");
    const links=[...root.querySelectorAll("a")];
    globalThis.onChoose=i=>{links[i].dispatchEvent(new win.Event("click",{bubbles:true,cancelable:true}));for(let k=0;k<4;k++)runTimers();draw();};
    globalThis.onBack=()=>{win.SugarCube.Engine.backward();for(let k=0;k<4;k++)runTimers();draw();};
    nativeScreen("SugarCube "+win.SugarCube.version.toString(),root.textContent.trim(),links.map(x=>x.textContent));
  }
  draw();
})().catch(e=>nativeScreen("SugarCube browser failure",String(e)+"\n"+String(e.stack||""),[]));
