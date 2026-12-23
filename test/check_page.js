/* node test/check_page.js NAMES : the HTML map against the C driver (output of test_driver names) */
const fs=require('fs'),path=require('path'),m={exports:{}};
const h=fs.readFileSync(path.join(__dirname,'../docs/index.html'),'utf8');
new Function('module',h.split('<script>')[1].split('</script>')[0])(m);
const {MONO,COLOR,putText,toBytes}=m.exports;let bad=0;const ck=(c,t)=>{if(!c){bad++;console.log('FAIL',t)}};
const c=new Map(fs.readFileSync(process.argv[2],'utf8').split('\n').filter(l=>/^\d+ (MONO|COLOR)_/.test(l)).map(l=>l.split(' ').reverse()));
const js=new Map([...MONO.names,...COLOR.names].map(([n,[k]])=>[k,String(n)]));
for(const [k,n] of c)ck(js.get(k)===n,k+' C '+n+' HTML '+js.get(k));for(const k of js.keys())ck(c.has(k),k+' only in HTML');
for(const S of [MONO,COLOR]){const seen=new Set(S.names.keys()),dig=[];S.base.forEach((b,d)=>S.seg(d).forEach(o=>dig.push(b+o)));
  dig.forEach(n=>{ck(!seen.has(n),'pixel twice '+n);seen.add(n)});S.dot.forEach(n=>n&&seen.add(n));
  const miss=[...Array(S.n).keys()].filter(n=>!seen.has(n));ck(String(miss)===(S===MONO?'':'90,91,124,188,189,190,191,194,195'),'unnamed '+miss)}
const p=Array(128).fill(0);putText(MONO,p,5,'25.3');ck(p[79]===1&&p[71]===0,'point');ck(toBytes(p).length===16,'bytes');
console.log(bad?bad+' FAILED':'check_page: all passed, '+c.size+' names');process.exit(bad?1:0);
