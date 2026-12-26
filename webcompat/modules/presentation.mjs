// Generic DOM-to-native presentation adapter. Only explicitly marked model layers
// are sent to the upper screen; interactive HTML remains on the lower screen.
export function createPresentation(win,doc,screen,setModel,clearModel) {
  let last="",lastModel="";
  const textTypes=new Set(["text","search","email","url","tel","number"]);
  function bodyText(node){
    if(node.nodeType===3)return node.textContent||"";
    if(node.nodeType!==1)return "";
    const tag=node.localName;
    if(node.hidden||["script","style","img","input","select","textarea","button"].includes(tag))return "";
    if(tag==="br")return "\n";
    const text=Array.from(node.childNodes).map(bodyText).join("");
    return ["p","div","li","h1","h2","h3","section","article","ul","ol"].includes(tag)?text+"\n":text;
  }
  function draw(root,title){
    const valid=k=>typeof k==="string"&&k.length<=255&&/^[A-Za-z0-9_./ -]+\.(?:rgba|rle|png)$/.test(k)&&!k.startsWith("/")&&!k.split("/").includes("..");
    const explicit=[...root.querySelectorAll("img[data-native-layer]")].map(el=>el.getAttribute("src")||"");
    if(explicit.length>16||explicit.some(k=>!valid(k)||resourceSize(k)===null))throw new Error("Invalid native model resource");
    // With no explicit layer instructions, show the first local static PNG in
    // the passage. Do not guess arbitrary CSS layouts or layer unrelated art.
    const automatic=[...root.querySelectorAll("img")].map(el=>el.getAttribute("src")||"").map(k=>k.replace(/^\.\//,"")).find(k=>valid(k)&&k.endsWith(".png")&&resourceSize(k)!==null);
    const layers=explicit.length?explicit:automatic?[automatic]:[];
    const model=JSON.stringify(layers);
    if(model!==lastModel){if(layers.length)setModel(layers);else clearModel();lastModel=model;}
    const actions=[...root.querySelectorAll("a,button,input,textarea,select")].filter(el=>!el.disabled&&!el.hidden).flatMap(el=>{
      const tag=el.localName,type=(el.getAttribute("type")||"text").toLowerCase();
      const name=el.getAttribute("aria-label")||el.getAttribute("placeholder")||el.getAttribute("name")||el.id||"Text";
      if(tag==="textarea"||(tag==="input"&&textTypes.has(type)))return [{el,text:true,label:name+": "+(el.value||""),value:el.value||""}];
      if(tag==="input"&&["checkbox","radio"].includes(type))return [{el,toggle:true,label:(el.checked?"[x] ":"[ ] ")+name}];
      if(tag==="select")return Array.from(el.options||[]).map(opt=>({el,option:opt,label:(opt.selected?"[x] ":"[ ] ")+(opt.textContent||opt.value)}));
      if(tag==="a"||tag==="button"||(tag==="input"&&["button","submit"].includes(type)))return [{el,label:(el.textContent||el.value||"Continue").trim()}];
      return [];
    }).slice(0,32);
    function event(el,name){el.dispatchEvent(new win.Event(name,{bubbles:true,cancelable:true}));}
    const body=bodyText(root).replace(/\n{3,}/g,"\n\n").trim();
    const choices=actions.map(a=>a.label),inputs=actions.map(a=>a.text?a.value:null);
    globalThis.onChoose=i=>{
      const a=actions[i];if(!a||a.text)return;
      if(a.option){a.el.value=a.option.value;event(a.el,"input");event(a.el,"change");}
      else if(a.toggle){a.el.checked=a.el.type==="radio"?true:!a.el.checked;event(a.el,"click");event(a.el,"change");}
      else event(a.el,"click");
    };
    globalThis.onText=(i,value)=>{
      const a=actions[i];if(!a||!a.text)return;
      a.el.value=value;event(a.el,"input");event(a.el,"change");
    };
    const signature=JSON.stringify([title,body,choices,inputs,model]);
    if(signature!==last){last=signature;screen(title,body,choices,inputs);}
  }
  return {draw};
}
