/* SPDX-License-Identifier: GPL-3.0-only
 * The free cursor is an overlay. Flow owns the map and all of its stops. */
static void explore_glow(int x,int y,int radius,uint16_t ink)
{
    int r2=radius*radius;
    for(int j=-radius;j<=radius;j++){
        if(y+j>=147)break;
        for(int i=-radius;i<=radius;i++){
            int d=r2-i*i-j*j;
            if(d<=0 || x+i<8 || x+i>=232)continue;
            uint16_t *p=cv_px+240*(y+j)+x+i;
            int v=d*100/r2;
            *p=swap16(ux_mix(swap16(*p),ink,v*v/220));
        }
    }
}
static void explore_cross(int x,int y,int r,uint16_t ink)
{
    cv_rect(x-r,y,2*r+1,1,ink);cv_rect(x,y-r,1,2*r+1,ink);
}
static void explore_diamond(int x,int y,int r,uint16_t ink)
{
    for(int j=-r;j<=r;j++){
        int w=r-flow_abs(j);
        cv_rect(x-w,y+j,2*w+1,1,ink);
    }
}
static void explore_cursor(int now_x,int now_y,int moving)
{
    flow_point_t aim=moving?flow.now:flow.aim;
    int x=120+aim.x*100/8,y=compass_y(aim.y*100/8);
    int dx=x-now_x,dy=y-now_y,n=flow_abs(dx);
    if(flow_abs(dy)>n)n=flow_abs(dy);
    unsigned tick=fm1_ms;
    for(int i=10;i<231;i+=4)cv_rect(i,y,2,1,0x836a);
    for(int i=66;i<113;i+=4)cv_rect(x,i,1,2,0x836a);
    for(int i=0;i<n;i++)if((i+tick/110)%7<4)
        cv_rect(now_x+i*dx/n,now_y+i*dy/n,1,1,0xfd6c);
    if(moving && n<8)return;
    explore_glow(x,y,12+zen_sin(tick/3)/61,0xfbe9);
    explore_diamond(x,y,7,0x10a3);
    explore_diamond(x,y,6,0xfc8a);
    explore_diamond(x,y,3,0x10a3);
    explore_cross(x,y,2,0xffff);
}
/* Paint Now last so neither a selected stop nor a nearby aim can cover it. */
static void compass_star(int now_x,int now_y)
{
    int pulse=zen_sin(fm1_ms/3);
    explore_glow(now_x,now_y,15+pulse/96,0xff13);
    explore_diamond(now_x,now_y,6,0xfdd0);
    explore_diamond(now_x,now_y,5,0xffff);
    explore_cross(now_x,now_y,8,0xffbc);
    cv_rect(now_x-1,now_y-1,3,3,0xfed2);
    cv_rect(now_x,now_y,1,1,0xffff);
}
