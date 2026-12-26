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
  let last="";
  function draw(){
    const root=doc.querySelector("#passages");
    if(!win.SugarCube||!root||!root.querySelector(".passage")){
      if(errors.length)nativeScreen("SugarCube browser failure",errors.slice(-6).join(" | "),[]);
      return;
    }
    const passage=root.querySelector(".passage:last-child")||root;
    const links=[...passage.querySelectorAll("a")];
    const title="SugarCube "+win.SugarCube.version.toString(),body=passage.textContent.trim(),choices=links.map(x=>x.textContent);
    globalThis.onChoose=i=>{if(links[i])links[i].dispatchEvent(new win.Event("click",{bubbles:true,cancelable:true}));draw();};
    globalThis.onBack=()=>{win.SugarCube.Engine.backward();draw();};
    const signature=JSON.stringify([title,body,choices]);
    if(signature!==last){last=signature;nativeScreen(title,body,choices);}
  }
  globalThis.onTick=()=>{runTimers();draw();};
  nativeScreen("SugarCube startup","Initializing browser engine...",[]);
  globalThis.onTick();
})().catch(e=>nativeScreen("SugarCube browser failure",String(e)+"\n"+String(e.stack||""),[]));
