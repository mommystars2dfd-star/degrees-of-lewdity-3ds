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
  for(const element of doc.querySelectorAll("tw-storydata script[data-t3-script],tw-storydata style[data-t3-style]")){
    const script=element.localName==="script",key=element.getAttribute(script?"data-t3-script":"data-t3-style");
    if(!/^fixtures\/story-(?:script|style)-\d{6}\.txt$/.test(key))throw new Error("Invalid lazy story block");
    let override;Object.defineProperty(element,"textContent",{configurable:true,get(){return override===undefined?(script?readScript(key):readText(key)):override;},set(v){override=v==null?"":String(v);}});
  }
  const compact=resourceSize("fixtures/passage-catalog.json")!==null;
  if(compact){
    const rows=JSON.parse(readText("fixtures/passage-catalog.json"));
    // The version-pinned generic engine adapter replaces only its regular
    // passage registry. Special passages and all story scripts still use the
    // upstream initialization path.
    globalThis.createLazyPassageStore=(Passage,unescape)=>{
      const metadata=new Map(),cache=new Map(),overrides={};
      for(const row of rows){
        if(!Array.isArray(row)||row.length!==4||typeof row[0]!=="string"||typeof row[1]!=="string"||!Number.isInteger(row[2])||row[2]<0||row[2]>999999)throw new Error("Invalid passage catalog");
        metadata.set(unescape(row[0]),row);
      }
      function get(title){
        if(Object.prototype.hasOwnProperty.call(overrides,title))return overrides[title];
        if(!metadata.has(title))return undefined;
        if(cache.has(title)){const result=cache.get(title);cache.delete(title);cache.set(title,result);return result;}
        const [name,tags,index,pid]=metadata.get(title),el=doc.createElement("tw-passagedata");
        el.setAttribute("name",name);el.setAttribute("tags",tags);el.setAttribute("pid",pid);
        const key="passages/"+String(index).padStart(6,"0")+".txt";
        let override;
        Object.defineProperty(el,"textContent",{configurable:true,get(){return override===undefined?readText(key):override;},set(v){override=v==null?"":String(v);}});
        const result=new Passage(name,el);
        cache.set(title,result);if(cache.size>128)cache.delete(cache.keys().next().value);
        return result;
      }
      return new Proxy(overrides,{
        get(target,key){if(typeof key==="string"&&(metadata.has(key)||Object.prototype.hasOwnProperty.call(target,key)))return get(key);return Reflect.get(target,key);},
        set(target,key,value){Object.defineProperty(target,key,{value,writable:true,enumerable:true,configurable:true});cache.delete(key);return true;},
        has(target,key){return metadata.has(key)||Reflect.has(target,key);},
        ownKeys(target){return [...new Set([...metadata.keys(),...Reflect.ownKeys(target)])];},
        getOwnPropertyDescriptor(target,key){return Reflect.getOwnPropertyDescriptor(target,key)||(metadata.has(key)?{enumerable:true,configurable:true,get:()=>get(key)}:undefined);}
      });
    };
  }
  let patched=false;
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
      try{
        const src=element.getAttribute("src");
        if(src){
          const key=src.replace(/^\.\//,"");
          if(!key||key.startsWith("/")||key.includes(":")||key.includes("\\")||key.split("/").some(x=>!x||x==="."||x==="..")||!key.endsWith(".js"))throw new Error("Unsupported external script path");
          (0,eval)(readScript(key));
        }else {
          let code=element.textContent;
          if(compact&&code.includes("Story=function(){var _passages={}")){
            const anchor="Story=function(){var _passages={}";
            if(code.indexOf(anchor)!==code.lastIndexOf(anchor)||patched)throw new Error("Ambiguous compact registry anchor");
            code=code.replace(anchor,"Story=function(){var _passages=globalThis.createLazyPassageStore(Passage,Util.unescape)");
            patched=true;
          }
          (0,eval)(code);
        }
      }
      catch(e){throw new Error((element.id||"script")+": "+String(e)+" "+String(e.stack||""));}
    }
  }
  if(compact&&!patched)throw new Error("Compact registry requires the supported SugarCube 2.36.1 engine build");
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
