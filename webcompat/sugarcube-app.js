// No story implementation here: run the unmodified upstream template in the emulated document.
const nativeScreen=screen;
(async()=>{
  const {createBrowser}=await import("modules/browser.mjs");
  const {createPresentation}=await import("modules/presentation.mjs");
  const {window:win, document:doc,runTimers}=createBrowser(readText("fixtures/sugarcube.html"));
  // Preserve the document's passage metadata while sourcing individual bodies
  // on demand through the ordinary DOM textContent API. SugarCube stays unchanged.
  for(const element of doc.querySelectorAll("tw-passagedata[data-t3-resource]")){
    const key=element.getAttribute("data-t3-resource");
    if(!/^passages\/\d{6}\.txt$/.test(key))throw new Error("Invalid lazy passage resource");
    let override;
    Object.defineProperty(element,"textContent",{configurable:true,get(){return override===undefined?readText(key):override;},set(value){override=value==null?"":String(value);}});
  }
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
  const presentation=createPresentation(win,doc,nativeScreen,setModel,clearModel);
  function draw(){
    const root=doc.querySelector("#passages");
    if(!win.SugarCube||!root||!root.querySelector(".passage")){
      if(errors.length)nativeScreen("SugarCube browser failure",errors.slice(-6).join(" | "),[]);
      return;
    }
    const passage=root.querySelector(".passage:last-child")||root;
    presentation.draw(passage,"SugarCube "+win.SugarCube.version.toString());
    const choose=globalThis.onChoose,text=globalThis.onText;
    globalThis.onChoose=i=>{choose(i);draw();};
    globalThis.onText=(i,value)=>{text(i,value);draw();};
    globalThis.onBack=()=>{win.SugarCube.Engine.backward();draw();};
  }
  globalThis.onTick=()=>{runTimers();draw();};
  nativeScreen("SugarCube startup","Initializing browser engine...",[]);
  globalThis.onTick();
})().catch(e=>nativeScreen("SugarCube browser failure",String(e)+"\n"+String(e.stack||""),[]));
