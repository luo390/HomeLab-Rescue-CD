'use strict'
// Draw the original 120 mm master. The optical encoding step is separate.
// node src/ribbon.cjs --check     compare the SVG in memory
// node src/ribbon.cjs out.svg     create a new SVG without replacing anything
const fs = require('node:fs')
const path = require('node:path')
const assert = require('node:assert/strict')

function ribbon(stars,flat=false) {
  const R=52.529,H=5.271,scale=Math.PI*55/173
  const out=[],q=n=>+n.toFixed(4)
  let x0=0
  const px=(u,v)=>{
    const a=(x0+u)*Math.PI/173
    return flat?[q((x0+u)*scale),q(H-v)]:[q(60+(R+v)*Math.sin(a)),q(60-(R+v)*Math.cos(a))]
  }
  function dot(x,y,r=.39){
    const p=px(x,y)
    out.push('<circle cx="'+p[0]+'" cy="'+p[1]+'" r="'+r+'"/>')
  }
  function line(w,ps,end=0,joint=-1){
    const points=[px(ps[0],ps[1])]
    for(let i=2;i<ps.length;i+=2){
      const x=ps[i-2],y=ps[i-1],dx=ps[i]-x,dy=ps[i+1]-y
      const steps=flat?1:Math.max(1,Math.ceil(Math.abs(dx)/.65))
      for(let k=1;k<=steps;k++)points.push(px(x+dx*k/steps,y+dy*k/steps))
    }
    out.push('<path fill="none" stroke="currentColor" stroke-width="'+w+'" stroke-linejoin="round" stroke-linecap="round" d="M'+points.map(p=>p.join(' ')).join('L')+'"/>')
    if(end)dot(ps[ps.length-2],ps[ps.length-1],end)
    if(joint>=0)dot(ps[joint*2],ps[joint*2+1],stars ? .385 : .325)
  }
  function gem(x,y,w,h,diamond=false) {
    const t=.255,s=diamond?[[0,1],[1,0],[0,-1],[-1,0]]:[[0,1],[t,t],[1,0],[t,-t],[0,-1],[-t,-t],[-1,0],[-t,t]]
    out.push('<path d="M'+s.map(([a,b])=>px(x+a*w,y+b*h).join(' ')).join('L')+'Z"/>')
  }
  const lengths=[26,21,31,18,25,23,29]
  for(const section of [0,1,2,3,4,5,6,4,6,1,3,0,5,2]){
    if(section===0) {
      line(.34,[0,2.55,4.8,2.55,6.52,4.27,11.5,4.27,13,5.77],0,2)
      line(.295,[1,-.45,2.62,1.17,6.48,1.17,7.86,2.55,14.9,2.55,16.68,4.33,21.65,4.33,23.15,5.83],0,4)
      line(.34,[9.98,-.42,11.4,1,15.64,1,17.19,2.55,26,2.55])
      if(!stars){
        line(.29,[19.91,-.4,21.36,1.05,25.05,1.05],.42)
        line(.285,[.5,5.75,1.98,4.27,4.08,4.27],.46)
        line(.265,[7.01,-.46,8.48,1.01,9.25,1.01],.355)
        dot(14.43,4.16,.45)
      }else{
        gem(3.36,4.08,1.09,.99);gem(1.58,3.92,.34,.42,true)
        gem(8.83,1.12,.61,.77,true);gem(14.31,4.09,.48,.57,true)
        gem(21.6,1.18,1.1,.845);gem(23.43,1.3,.36,.45,true)
      }
    }else if(section===1) {
      line(.34,[0,2.55,2.3,2.55,3.3,3.55,6.7,3.55,8.92,5.77])
      line(.32,[.36,-.42,2.99,2.21,7.82,2.21,8.75,3.14,11.6,3.14,12.8,4.34,16.85,4.34,18.26,5.75],0,3)
      line(.34,[8.19,-.41,9.43,.83,12.39,.83,14.11,2.55,21,2.55],0,2)
      if(!stars) {
        line(.27,[3.61,-.44,4.97,.92,7.49,.92],.385)
        line(.29,[15.37,-.4,16.94,1.17,19.13,1.17],.475)
        line(.26,[18.54,4.08,21.67,4.08,23.36,5.77])
        dot(18.54,4.08,.36)
      }else{
        gem(5.38,1.02,.46,.54,true);gem(16.74,1.19,.77,.83)
        gem(19.26,4.04,1.04,.97);gem(20.9,4.29,.32,.4,true)
      }
    }else if(section===2){
      line(.34,[0,2.55,4.57,2.55,5.22,1.9,8.75,1.9,10.77,3.92,15.69,3.92,17.53,5.76],0,3)
      line(.31,[6.55,-.43,7.51,.53,9.49,.53,11.32,2.36,16.82,2.36,18.79,4.33,24.26,4.33,25.7,5.77],0,4)
      line(.34,[12.73,-.43,14.03,.87,17.52,.87,19.2,2.55,22.45,2.55,23.13,1.87,26.33,1.87,27.01,2.55,31,2.55])
      if(!stars){
        line(.27,[3.96,4.08,7.19,4.08,8.87,5.76])
        dot(3.96,4.08,.425)
        line(.255,[.33,-.45,1.9,1.12,3.84,1.12],.39)
        line(.275,[19.35,-.44,20.82,1.03,21.79,1.03],.35)
        line(.3,[24.24,-.45,25.33,.64,27.06,.64,27.61,1.19,29.41,1.19],.445)
        line(.275,[27.91,5.75,29.52,4.14,31.78,4.14],.37)
      }else{
        gem(2.25,1.22,.47,.63,true)
        gem(6.53,3.75,1.38,1.28);gem(8.49,4.35,.33,.42,true)
        gem(21.19,1.14,.62,.67,true)
        gem(27.94,4.02,1.14,.965);gem(29.83,4.12,.4,.49,true)
        gem(28.65,1.26,.37,.44,true)
      }
    }else if(section===3){
      line(.34,[0,2.55,3.06,2.55,6.29,5.78])
      line(.285,[.69,-.42,2.34,1.23,4.25,1.23,6.98,3.96,11.65,3.96,13.46,5.77],0,3)
      line(.34,[4.61,-.42,6.56,1.53,9.31,1.53,10.33,2.55,18,2.55],0,3)
      if(!stars){
        line(.27,[9.38,-.43,10.92,1.11,15.65,1.11],.47)
        line(.305,[14.26,4.17,16.92,4.17,18.52,5.77])
        dot(14.26,4.17,.395)
      }else{
        gem(12.51,1.1,1.125,.94);gem(14.29,1.25,.33,.45,true)
        gem(15.48,4.05,.51,.67,true)
      }
    }else if(section===4){
      line(.34,[0,2.55,5.31,2.55,6.31,3.55,12.48,3.55,14.7,5.77],0,1)
      line(.29,[1.42,-.42,2.81,.97,5.86,.97,7.14,2.25,13.46,2.25,15.24,4.03,21.5,4.03,23.24,5.77],0,5)
      line(.34,[10.69,-.44,12.05,.92,14.04,.92,15.67,2.55,25,2.55])
      if(!stars){
        line(.29,[1.36,5.72,2.88,4.2,4.94,4.2],.45)
        line(.255,[6.97,-.41,8.17,.79,9.97,.79],.345)
        line(.295,[15.92,-.42,17.53,1.19,21.62,1.19],.49)
        dot(23,1.19,.235)
      }else{
        gem(3.79,4.03,1,.92);gem(8.8,1.03,.38,.49,true)
        gem(19.59,1.14,1.23,.88);gem(17.41,1.22,.37,.48,true)
      }
    }else if(section===5){
      line(.34,[0,2.55,3.75,2.55,5.58,4.38,10.24,4.38,11.65,5.79])
      line(.34,[.04,-.43,1.68,1.21,4.39,1.21,5.73,2.55,9.79,2.55,10.67,1.67,14.83,1.67,15.71,2.55,23,2.55],0,4)
      if(!stars){
        line(.27,[4.94,-.4,6.43,1.09,8.46,1.09],.445)
        line(.28,[11.87,3.41,15.32,3.41,16.18,4.27,20.27,4.27,21.77,5.77],0,2)
        dot(11.87,3.41,.435)
        line(.3,[14.74,-.43,16.32,1.15,20.05,1.15],.435)
      }else{
        gem(7.28,1.16,.54,.69,true)
        gem(13.27,3.60,1.52,1.38);gem(15.56,4.16,.41,.55,true)
        gem(18.66,1.14,.74,.88)
      }
    }else{
      line(.34,[0,2.55,4.28,2.55,5.75,4.02,8.34,4.02,10.09,5.77],0,3)
      line(.28,[2.63,-.42,5.61,2.56,12.1,2.56,13.79,4.25,19.04,4.25,20.56,5.77],0,2)
      line(.34,[6.87,-.43,8.15,.85,12.7,.85,14.4,2.55,19.28,2.55,20.39,3.66,25.93,3.66,28.04,5.77],0,4)
      line(.34,[14.38,-.43,15.86,1.05,20.09,1.05,21.08,2.04,26.3,2.04,26.81,2.55,29,2.55])
      if(!stars){
        line(.275,[-.05,-.46,1.48,1.07,2.85,1.07],.375)
        line(.26,[1.82,4.19,4.12,4.19,5.68,5.75])
        dot(1.82,4.19,.375)
        line(.27,[22,-.47,23.28,.81,26,.81],.355)
        dot(11.07,4.05,.445)
      }else{
        gem(2.71,4.02,1.11,.925);gem(11.17,4.15,.41,.53,true)
        gem(24.37,.91,.61,.61,true)
      }
    }
    x0+=lengths[section]
    if(flat && x0>=78)break
  }
  return '<g fill="currentColor">'+out.join('')+'</g>'
}
function onDisc(stars){
  return '<defs><clipPath id="edge"><path clip-rule="evenodd" d="M2.2 60a57.8 57.8 0 1 0 115.6 0a57.8 57.8 0 1 0 -115.6 0M7.471 60a52.529 52.529 0 1 1 105.058 0a52.529 52.529 0 1 1 -105.058 0"/></clipPath></defs><g clip-path="url(#edge)">'+ribbon(stars)+'</g>'
}

function wrap(w,h,content,size='width="120mm" height="120mm"') {
  return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 '+w+' '+h+'" '+size+' color="#000">'+content+'</svg>'
}
const svg = wrap(120, 120,
  '<title>长折线-菱星 · 120 mm</title><rect width="120" height="120" fill="#fff"/>' + onDisc(true))
const target = process.argv[2]
if (!target || target === '--check') {
  const ref = fs.readFileSync(path.join(__dirname, 'stars.svg'))
  assert.ok(ref.equals(Buffer.from(svg)), 'Generated master differs from stars.svg')
  console.log('Matched stars.svg (' + ref.length + ' bytes)')
} else {
  if (!target.toLowerCase().endsWith('.svg')) throw Error('Use a new .svg filename')
  fs.writeFileSync(target, svg, {flag: 'wx'})
  console.log('Created ' + target)
}
