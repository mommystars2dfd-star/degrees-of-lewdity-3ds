const assert=require('node:assert/strict'), fs=require('node:fs'), vm=require('node:vm'), path=require('node:path');
const root=path.join(__dirname,'../demo');let saved=null, view=null;
function boot(){
 const ctx=vm.createContext({readText:key=>fs.readFileSync(path.join(root,key),'utf8'),screen:(title,body,choices)=>{view={title,body,choices}},setModel:()=>{},clearModel:()=>{},saveText:s=>{saved=s},loadText:()=>saved});
 vm.runInContext(fs.readFileSync(path.join(root,'app.js'),'utf8'),ctx);return ctx;
}
let c=boot();assert.match(view.title,/Runtime smoke/);assert.match(view.body,/Visits: 0/);
c.onChoose(0);assert.match(view.title,/Second resource/);assert.match(view.body,/Visits: 1/);
c=boot();assert.match(view.title,/Second resource/);assert.match(view.body,/Visits: 1/);
c.onBack();assert.match(view.title,/Runtime smoke/);
console.log('PASS: JavaScript demo navigation and persistent state contract (Node mock; not QuickJS)');
