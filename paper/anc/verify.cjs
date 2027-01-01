// Standalone version of the independent JavaScript replay engine.
const fs=require('node:fs')
const [movesFile,lexiconFile,expected]=process.argv.slice(2)
if(!movesFile||!lexiconFile||!expected)throw Error('Usage: node verify.cjs game.moves WORDLIST EXPECTED')
const D=new Set(fs.readFileSync(lexiconFile,'utf8').trim().toUpperCase().split(/\s+/))
const moves=fs.readFileSync(movesFile,'utf8').trim().split(/\r?\n/)
if(!moves.every(m=>/^(?:[A-O](?:[1-9]|1[0-5])|(?:[1-9]|1[0-5])[A-O]) [A-Za-z]{2,15}$/.test(m)))throw Error('invalid notation')
const stock=[9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2],abc="ABCDEFGHIJKLMNOPQRSTUVWXYZ?",idx=c=>c.charCodeAt(0)>90?26:c.charCodeAt(0)-65,val=[1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0],cost=c=>val[idx(c)],alpha=j=>abc[j-1];
let l=Array(289).fill(0),m=l.slice(),light=l.slice();
for(let r=1;r<=15;r++)for(let c=1;c<=15;c++){
 let a=Math.min(r-1,15-r),b=Math.min(c-1,15-c),p=17*r+c;if(a>b)[a,b]=[b,a]
 l[p]=(a===1||a===5)&&b===5?3:(a===0&&b===3)||(a===2&&b===6)||(a===3&&b===7)||(a===6&&b===6)?2:1
 m[p]=a===0&&(b===0||b===7)?3:a===b&&((a>=1&&a<=4)||a===7)?2:1
}
function addr(p){return alpha(p%17)+Math.floor(p/17)}
function decode(t){let a=t.match(/^([A-O])([0-9]+)$/),b=t.match(/^([0-9]+)([A-O])$/);return a?[17*+a[2]+a[1].charCodeAt(0)-64,17]:[17*+b[1]+b[2].charCodeAt(0)-64,1]}
function item(move){let [t,w]=move.split(' '),[p,d]=decode(t);return {p,d,w}}
function validate(cond,reason){if(!cond)throw Error(reason)}
function score(moves,opts={}){
 if(typeof moves==='string')moves=moves.trim().split('\n')
 let bag=stock.slice(),points=0,grid=Array(289).fill(''),turns=[],weights=light.slice(),birth=light.slice(),tc=0;
 for(let [j,move] of moves.entries()){
  let {p,d,w}=item(move),newp=[],contact=false
  validate(!grid[p-d]&&!grid[p+w.length*d],'boundary '+move)
  for(let i=0;i<w.length;i++){
   let q=p+i*d;validate(m[q],'off board')
   if(grid[q])validate(grid[q]===w[i],'conflict '+move)
   else{if([1,-1,17,-17].some(s=>grid[q+s]))contact=true;newp.push(q)}
  }
  validate(newp.length>0&&newp.length<=7&&(j?contact:(newp.length>=2&&newp.includes(144))), 'bad placement '+move)
  for(let q of newp){let c=grid[q]=w[(q-p)/d];birth[q]=j+1;tc++;bag[idx(c)]--;validate(opts.flex||bag[idx(c)]>=0,'bag '+move)}
  let turn=newp.length===7?50:0,words=[]
  function run(p,step){
   while(grid[p-step])p-=step;if(!grid[p+step])return
   let s='',mm=1,sub=0;
   for(let q=p;grid[q];q+=step){
    s+=grid[q].toUpperCase();sub+=cost(grid[q])*(birth[q]===j+1?l[q]:1)
    if(birth[q]===j+1)mm*=m[q]
   }
   for(let q=p;grid[q];q+=step)weights[q]+=mm*(birth[q]===j+1?l[q]:1)
   validate(D.has(s),'dictionary '+s+' on '+move);turn+=sub*mm;words.push([s,sub*mm])
  }
  run(p,d);for(let q of newp)run(q,18-d)
  validate(words.length,'no word '+move);points+=turn;turns.push({move,points,turn,words,newp})
 }
 return {bag,points,turns,grid,tc,weights,birth}
}
const bagstr=b=>b.map((n,i)=>abc[i].repeat(Math.max(0,n))).join('')
function inspect(g){return Array.from({length:15},(_,i)=>g.slice((i+1)*17+1,(i+1)*17+16).map(c=>c||'.').join(''))}



const game=score(moves)
validate(game.points===Number(expected)&&game.bag.every(x=>x===0),'total or full bag mismatch')
console.log(JSON.stringify({total:game.points,wordListSize:D.size,board:inspect(game.grid),turns:game.turns.map(t=>({move:t.move,played:t.newp.map(p=>[addr(p),game.grid[p]]),points:t.turn,cumulative:t.points,words:t.words}))},null,2))
