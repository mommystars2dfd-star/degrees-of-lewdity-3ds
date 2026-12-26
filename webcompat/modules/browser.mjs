// Generic browser facade for the passthrough runtime. No story/game emulation.
import * as DOM from "./linkedom.mjs";
const {parseHTML, DOMParser, Event, CustomEvent}=DOM;
export function createBrowser(html) {
  const win = parseHTML(html);
  const doc = win.document;
  globalThis.window=win; globalThis.self=win; globalThis.document=doc;
  for(const [name,ctor] of Object.entries(DOM))if(/^[A-Z]/.test(name)&&typeof ctor==="function"){globalThis[name]=ctor;win[name]=ctor;}
  for(const tag of ["audio","video"]){const proto=Object.getPrototypeOf(doc.createElement(tag));if(!proto.canPlayType)proto.canPlayType=()=>"";} 
  // DocumentFragment textContent concatenates descendants in browsers.
  const fragmentProto=Object.getPrototypeOf(doc.createDocumentFragment());
  Object.defineProperty(fragmentProto,"textContent",{configurable:true,get(){return Array.from(this.childNodes).filter(n=>n.nodeType!==8).map(n=>n.textContent??"").join("");},set(value){while(this.firstChild)this.removeChild(this.firstChild);if(value!=null&&String(value)!=="")this.appendChild(doc.createTextNode(String(value)));}});
  let timerId=0; const timers=new Map();
  function setTimeoutShim(callback,ms,...args) {
    if(typeof callback!=="function") throw new TypeError("Timer callbacks must be functions");
    const id=++timerId;timers.set(id,{callback,args}); return id;
  }
  function setIntervalShim(callback,ms,...args) {
    const id=setTimeoutShim(callback,ms,...args);timers.get(id).repeat=true;return id;
  }
  function runTimers(){ const batch=[...timers];for(const [id,t] of batch){if(!timers.has(id))continue;if(!t.repeat)timers.delete(id);t.callback(...t.args);} }
  globalThis.setTimeout=setTimeoutShim;globalThis.clearTimeout=id=>timers.delete(id);
  win.setTimeout=globalThis.setTimeout;win.clearTimeout=globalThis.clearTimeout;
  win.setInterval=globalThis.setInterval=setIntervalShim;win.clearInterval=globalThis.clearInterval=globalThis.clearTimeout;
  win.requestAnimationFrame=globalThis.requestAnimationFrame=fn=>setTimeoutShim(()=>fn(Date.now()),16);
  win.cancelAnimationFrame=globalThis.cancelAnimationFrame=globalThis.clearTimeout;
  win.location={href:"file:///story.html",protocol:"file:",host:"",hostname:"",pathname:"/story.html",search:"",hash:""};
  globalThis.location=win.location;
  const nav={userAgent:"Mozilla/5.0 (Twine3DS; Nintendo 3DS) AppleWebKit/537.36",platform:"Nintendo 3DS",language:"en-US",languages:["en-US"],cookieEnabled:false,onLine:false,maxTouchPoints:1};
  win.navigator=globalThis.navigator=nav;
  win.innerWidth=globalThis.innerWidth=320;win.innerHeight=globalThis.innerHeight=240;
  for(const [key,value] of [["clientWidth",320],["clientHeight",240]])if(!doc.documentElement[key])Object.defineProperty(doc.documentElement,key,{value,configurable:true});
  if(!doc.hasFocus)doc.hasFocus=()=>true;
  if(!doc.implementation)Object.defineProperty(doc,"implementation",{value:{
    createHTMLDocument(title=""){const d=parseHTML("<html><head><title></title></head><body></body></html>").document;d.title=title;return d;}
  }});
  if(!doc.readyState)Object.defineProperty(doc,"readyState",{value:"complete"});
  win.getComputedStyle=globalThis.getComputedStyle=(element)=>element.style;
  win.scrollTo=globalThis.scrollTo=()=>{};
  win.scrollBy=globalThis.scrollBy=()=>{};
  win.scroll=globalThis.scroll=win.scrollTo;
  win.pageXOffset=win.pageYOffset=win.scrollX=win.scrollY=0;
  function createStorage(){const s=new Map();
  return {getItem:k=>s.has(String(k))?s.get(String(k)):null,setItem:(k,v)=>s.set(String(k),String(v)),removeItem:k=>s.delete(String(k)),clear:()=>s.clear(),key:i=>[...s.keys()][i]??null,get length(){return s.size;}};
  }
  const storage=createStorage();win.localStorage=globalThis.localStorage=storage;
  win.sessionStorage=globalThis.sessionStorage=createStorage();
  return {window:win,document:doc,storage,runTimers};
}
