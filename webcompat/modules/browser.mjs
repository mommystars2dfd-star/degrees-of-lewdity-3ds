// Generic browser facade for the passthrough runtime. No story/game emulation.
import {parseHTML, DOMParser, Event, CustomEvent} from "./linkedom.mjs";
export function createBrowser(html) {
  const win = parseHTML(html);
  const doc = win.document;
  globalThis.window=win; globalThis.self=win; globalThis.document=doc;
  globalThis.DOMParser=DOMParser; globalThis.Event=Event; globalThis.CustomEvent=CustomEvent;
  let timerId=0; const timers=new Map();
  function setTimeoutShim(callback,ms,...args) {
    if(typeof callback!=="function") throw new TypeError("Timer callbacks must be functions");
    const id=++timerId;timers.set(id,{callback,args}); return id;
  }
  function runTimers(){ const batch=[...timers];timers.clear();for(const [,t] of batch)t.callback(...t.args); }
  globalThis.setTimeout=setTimeoutShim;globalThis.clearTimeout=id=>timers.delete(id);
  win.setTimeout=globalThis.setTimeout;win.clearTimeout=globalThis.clearTimeout;
  win.location={href:"file:///story.html",protocol:"file:",host:"",hostname:"",pathname:"/story.html",search:"",hash:""};
  if(!doc.implementation)Object.defineProperty(doc,"implementation",{value:{
    createHTMLDocument(title=""){const d=parseHTML("<html><head><title></title></head><body></body></html>").document;d.title=title;return d;}
  }});
  if(!doc.readyState)Object.defineProperty(doc,"readyState",{value:"complete"});
  win.getComputedStyle=(element)=>element.style;
  const s=new Map();
  const storage={getItem:k=>s.has(String(k))?s.get(String(k)):null,setItem:(k,v)=>s.set(String(k),String(v)),removeItem:k=>s.delete(String(k)),clear:()=>s.clear(),key:i=>[...s.keys()][i]??null,get length(){return s.size;}};
  win.localStorage=storage;globalThis.localStorage=storage;
  return {window:win,document:doc,storage,runTimers};
}
