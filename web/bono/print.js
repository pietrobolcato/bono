// Two moving, screen-printed landscapes for the sleeping LCD. Everything
// after Start comes from the emulated instrument including its own intro.
export function paint(canvas,light){
  const c=canvas.getContext("2d"),motion=matchMedia("(prefers-reduced-motion: reduce)")
  let last=-100,request
  function frame(ms){
    if(canvas.parentElement.hidden)return
    if(!motion.matches)request=requestAnimationFrame(frame)
    if(ms-last<80)return
    last=ms
    const t=ms/1000
    function box(x,y,w,h,col){c.fillStyle=col;c.fillRect(Math.floor(x),Math.floor(y),w,h)}
    function disc(x,y,r,col){
      for(let j=-r;j<=r;j+=2){
        const dx=2*Math.round(Math.sqrt(r*r-j*j)/2)
        box(x-dx,y+j,dx*2,2,col)
      }
    }
    const base=light?'#152f41':'#211f32'
    box(0,0,240,240,base)
    if(light){
      disc(171,104,47,'#244655');disc(171,104,40,'#2b5463');disc(171,104,33,'#ffbb74')
      for(let j=0;j<6;j++)box((j*87+27-t*(3+j%3)%300+3000)%300-60,62+(j*37)%56,24+5*j,2,j%2?'#e9d5af':'#779ca3')
      for(let j=0;j<5;j++){
        const color=['#88c7cc','#5995ac','#306781','#20465d','#112535'][j]
        for(let x=0;x<240;x+=2){
          const u=x+t*(2+j*1.4)
          const y=2*Math.round((119+j*17+12*Math.sin(.037*u+2*j)+6*Math.sin(.081*u+1.6*j))/2)
          box(x,y,2,240-y,color)
        }
      }
    }else{
      disc(166,106,48,'#533043');disc(166,106,41,'#dc5940');disc(166,106,34,'#ff975b')
      for(let j=0;j<8;j++)box(119,104+6*j,94,1+j*.38|0,base)
      for(let j=0;j<3;j++){
        const col=['#a8463c','#623442','#151827'][j]
        for(let i=0;i<17;i++){
          const x=Math.floor((i*20+7*j-t*(1.2+j*1.2)%340+3400)%340)-27
          const y=96+34*j+((i*43+j*23)%61)
          box(x,y,22,177,col)
          if(i%3===0)box(x+2,y-9,8,10,col)
          for(let k=0;k<5;k++)for(let w=0;w<3;w++)if((k*23+i*7+w)%5<2)box(x+3+w*6,y+4+k*7,3,3,j===2?'#bf7145':'#ee9866')
        }
      }
    }
    for(let k=0;k<26;k++){
      const x=(k*67+3)%240,y=6+(k*43)%82
      if((y>49||x>185)&&Math.sin(k*5+t)>-.45)box(x,y,1+(k%4===0),1+(k%4===0),'#fbf0cb')
    }
  }
  frame(0)
  motion.addEventListener('change',()=>{cancelAnimationFrame(request);last=-100;frame(0)})
}
