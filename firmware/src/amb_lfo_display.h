/* SPDX-License-Identifier: GPL-3.0-only */
/* Resolve the actual control on this page. The same parameter can be visible
 * in several places. Global knobs and inactive controls have no layer route. */
static unsigned amb_knob_route(unsigned k,unsigned n)
{
    const amb_layer_t *l=&amb.layer[k];
    if(ambr.view==4)return 3;
    if(!ambr.view || !ambr.page){
        if(amb_home_alt_active(n))return n==2?ROUTE_EQ+1:(!n && amb_home_low_eq(l))?ROUTE_EQ:amb_param_route(n?P_DIST:P_ATK);
        if(!ambr.view){
            int live=ride_kind(k);
            if(live && !amb_home_echo())return ROUTE_COUNT;
            if(n==1 && amb_home_density(k,amb_home_echo()))return ROUTE_HOME_DENSITY;
        }
        return amb_home_glide(l,n)?amb_param_route(P_GLIDE):ROUTE_MACRO+n;
    }
    if(amb_filter_editor(l))return amb_filter_control(n,0,0,0);
    if(ambr.page==1)return amb_param_route(amb_sound_id(l,ambr.bank,n));
    if(ambr.page==2)return amb_param_route(amb_envelope_id(l,n));
    if(ambr.page==3)return !ambr.bank && n<2 && !amb_second_editor()?amb_param_route(n?P_LRATE:P_LWAVE):ROUTE_COUNT;
    if(ambr.page==5){
        if(ambr.fx==7)return ROUTE_TREM_RATE+n;
        if(ambr.fx==5)return ROUTE_GRAIN+n;
        if(ambr.fx==2 && n==3)return ROUTE_DELAY_TYPE;
        return amb_param_route(amb_fx_id(l,n));
    }
    if(ambr.page==6)return n?ROUTE_EQ+n-1:ROUTE_EQ_TYPE;
    /* Scored sections use their own swing and motion. Only pitched My grid
     * delegates its speed to the per-layer sequencer. */
    if(bono_source(k))return n==1 && bono_source(k)==BONO_GRID && l->role!=4?ROUTE_SPEED:ROUTE_COUNT;
    if(amb_arp_active(l)){
        static const uint8_t routes[]={ROUTE_MODE,ROUTE_SPEED,ROUTE_ARP_ORDER,ROUTE_ARP_RANGE,
            ROUTE_ARP_SOURCE,ROUTE_ARP_TIMING,ROUTE_ARP_GATE,ROUTE_ARP_ORDER};
        if(!ambr.bank && n==1 && amb_controls.arp[k].layer_time)return ROUTE_ARP_TIMING;
        return routes[4*!!ambr.bank+n];
    }
    if(amb_melody_editor()){
        if(!n)return ROUTE_MELODY_MODE;
        if(!amb_controls.manual_arp[k].enabled)return ROUTE_COUNT;
        return n==1?ROUTE_ARP_STYLE:n==2?ROUTE_ARP_ORDER:amb_controls.manual_arp[k].style?ROUTE_ARP_HITS:ROUTE_ARP_RANGE;
    }
    if(l->generated){
        unsigned id=amb_pattern_param(l,n);
        static const uint8_t drum[]={ROUTE_DENSITY,ROUTE_SWING,ROUTE_FILL,ROUTE_MUTATE};
        return id?amb_param_route(id):l->role==4?drum[n]:ROUTE_MODE+n;
    }
    if(l->role==4)return n==3?ROUTE_SWING:ROUTE_COUNT;
    static const uint8_t steps[]={ROUTE_COUNT,ROUTE_SPEED,ROUTE_NOTE,ROUTE_VEL};
    return steps[n];
}
static unsigned amb_link_mask(unsigned k,unsigned r)
{
    const amb_layer_t *l=&amb.layer[k];
    const amb_lfo_settings_t *b=&amb_controls.second[k];
    if(r>=ROUTE_COUNT)return 0;
    return (l->lfo_dest==r && l->lfo_depth) | ((b->dest==r && b->depth)<<1);
}
/* edge = -1 or 1 for the depth limits of both LFOs, 0 for the live value.
 * Use the engine's per-voice snapshot for parameter and macro destinations.
 * Sequencer switch readouts follow the edited step, leaving the pattern alone. */
static void amb_link_value(unsigned k,unsigned r,int edge,char *dest)
{
    const amb_layer_t *l=&amb.layer[k];
    const amb_lfo_settings_t *b=&amb_controls.second[k];
    const amb_arp_t *a=&amb_controls.arp[k];
    const amb_trem_t *t=&amb_controls.trem[k];
    const track_t *tr=&trk[k];
    int d1=l->lfo_dest==r?l->lfo_depth:0,d2=b->dest==r?b->depth:0;
    int base=0,lo=0,hi=100,v;
    const param_desc_t *desc=0;
    const char *unit=0,*const *names=0;
    if(r<4){
        int ph=mulq15(tr->lfo_val,tr->lfo_fade);
        if(!r){
            int add=edge?edge*(d1/2+d2/2):((ph*tr->p[P_LD_FLT]+amb_second_cut[k]*128)>>15);
            v=clamp(tr->p[P_FCUT]+add,0,127);desc=&TP[P_FCUT];
        }else if(r==1){
            v=edge?edge*(d1/12+d2/12)*3:((ph*tr->p[P_LD_PIT]*3)>>15)+amb_second[k].pitch;
            v=v*100/16;unit="ct";
        }else if(r==2){
            v=edge?clamp(l->base[P_PAN]+edge*(32767*d1/65536+32767*d2/65536),-64,63):tr->p[P_PAN];
            desc=&TP[P_PAN];
        }else{
            int level=bono_play_level(k,l);
            v=!edge?tr->p[P_LEVEL]:edge>0?level:level*(100-d1)*(100-d2)/10000;
            v=v*100/127;
        }
        goto format;
    }
    if(r<ROUTE_MACRO){
        unsigned id=amb_route_param[r-ROUTE_PARAM];
        desc=amb_param_desc(l,id);lo=desc->min;hi=desc->max;base=l->base[id];
        if(id==P_E0 && l->engine==ENGI_AMB_SAMPLE && base<AMB_FIELD_SOURCE)hi=AMB_FIELD_SOURCE-1;
        if(id==P_LRATE && base>=AMB_RANDOM_BARS){
            lo=amb_rate_min(base);hi=amb_rate_max(base);
            v=edge?(edge<0?lo:hi):amb_cycle_rate(tr->p[id],tr->lfo_rnd,k);
            if(amb_bar_rate(base)){desc=0;v++;unit=" bars";}
            goto format;
        }
        if(!edge){v=clamp(tr->p[id],lo,hi);goto format;}
    }else if(r<ROUTE_EQ){
        base=l->macro[r-ROUTE_MACRO];hi=127;
    }else if(r<ROUTE_MODE){
        base=amb.layer_eq[k][r-ROUTE_EQ];lo=-12;hi=12;unit="dB";
        if(r<ROUTE_EQ+3){base=amb_eq_ticks(base);lo=-48;hi=36;}
    }else if(r<ROUTE_GRAIN){
        switch(r){
            case ROUTE_MODE:base=l->mode;hi=!amb_pitched(l)?4:l->role?5:6;if(base>hi)base=hi;break;
            case ROUTE_SPEED:base=l->speed;hi=3;names=amb_speeds;break;
            case ROUTE_DENSITY:base=l->density;break;
            case ROUTE_FOLLOW:base=l->follow;break;
            case ROUTE_SWING:base=l->swing;break;
            case ROUTE_FILL:base=l->fill;break;
            case ROUTE_MUTATE:base=l->mutation;break;
            default:base=(r==ROUTE_NOTE?l->notes:l->velocity)[ambr.cursor];lo=1;hi=127;
                if(!base){str_cpy(dest,"REST",5);return;}
        }
    }else if(r<ROUTE_HOME_DENSITY){
        base=amb.grain[k][r-ROUTE_GRAIN];
        if(r==ROUTE_GRAIN+2){lo=-12;hi=12;unit="st";}
    }else switch(r){
        case ROUTE_HOME_DENSITY:base=100-amb_controls.layer_thinning[k];unit="%";break;
        case ROUTE_FX_TYPE:base=amb_controls.filter[k]>>4;hi=4;break;
        case ROUTE_FX_FREQ:base=amb_frequency_hz(amb_controls.filter[k]&15,amb_frequency_bank(k));lo=80;hi=16000;unit="Hz";break;
        case ROUTE_FX_RES:base=amb_controls.fx_shape[k]&15;hi=15;unit="%";break;
        case ROUTE_SYN_GAIN:case ROUTE_FX_GAIN:base=r==ROUTE_SYN_GAIN?amb_controls.bell_gain[k]:(int8_t)amb_controls.fx_shape[k]>>4;lo=-6;hi=6;unit="dB";break;
        case ROUTE_FX_SLOPE:case ROUTE_SYN_SLOPE:{
            int fx=r==ROUTE_FX_SLOPE;
            unsigned slope=amb_slope(k,fx);
            int thin=fx?((amb_controls.filter[k]>>4)==4 || !(amb_controls.fx_shape[k]&15)):l->base[P_FTYPE]==FT_BANDPASS;
            base=amb_slope_order(slope?slope:thin?1:2);}lo=1;hi=4;unit="dB/oct";break;
        case ROUTE_TREM_RATE:base=t->rate;lo=-64;hi=63;desc=&TP[P_APRATE];break;
        case ROUTE_TREM_DEPTH:base=t->depth;unit="%";break;
        case ROUTE_TREM_SHAPE:base=t->shape;hi=3;names=N_LWAVE;break;
        case ROUTE_TREM_PHASE:base=t->phase;hi=128;unit="deg";break;
        case ROUTE_DELAY_TYPE:base=amb.global[G_DTYPE];hi=6;names=N_DLYTYPE;break;
        case ROUTE_EQ_TYPE:base=(amb_controls.eq_isolator>>k)&1;hi=1;break;
        case ROUTE_ARP_SOURCE:base=a->source;hi=2;names=amb_arp_sources;break;
        case ROUTE_ARP_TIMING:base=a->layer_time;hi=1;break;
        case ROUTE_ARP_GATE:base=amb_arp_gate(a);lo=10;unit="%";break;
        case ROUTE_ARP_ORDER:base=l->generated?a->order:amb_controls.manual_arp[k].order;hi=ARP_ORDERS-1;names=amb_order_names;break;
        case ROUTE_MELODY_MODE:base=amb_melody_mode(k);hi=4;names=melody_modes;break;
        case ROUTE_ARP_STYLE:base=amb_controls.manual_arp[k].style;hi=1;break;
        default:base=l->generated?a->spread:amb_controls.manual_arp[k].amount;hi=2;
    }
    int arp_switch=r==ROUTE_ARP_TIMING || r==ROUTE_ARP_STYLE;
    int span=arp_switch?2:hi-lo;
    v=edge?clamp(base+edge*((d1*span+100)/200+(d2*span+100)/200),lo,hi):arp_switch?amb_arp_switch(k,r,base):amb_routed(k,r,base,lo,hi);
    if(r>=ROUTE_MACRO && r<ROUTE_EQ)v=(edge?v:ambr.macro_smooth[k][r-ROUTE_MACRO]/256)*100/127;
    if(r>=ROUTE_EQ && r<ROUTE_EQ+3){fmt_fix(dest,v*5,1);goto suffix;}
    if(r==ROUTE_MODE){
        names=l->role==5 && !amb_legacy_texture(l)?amb_noise_modes:amb_play_modes;
        if(amb_pitched(l) && v==hi)v=AMB_ARP;
    }
    if(r==ROUTE_FX_TYPE){if(!v){str_cpy(dest,"Off",4);return;}names=N_FTYPE;v=v<3?v-1:v-3+FT_BELL;}
    if(r==ROUTE_FX_RES)v=(v*100+7)/15;
    if(r==ROUTE_FX_SLOPE || r==ROUTE_SYN_SLOPE)v*=6;
    if(r==ROUTE_FX_GAIN || r==ROUTE_SYN_GAIN)v*=2;
    if(r==ROUTE_TREM_RATE)v+=64;
    if(r==ROUTE_TREM_PHASE)v=(v*180+64)/128;
    if(r==ROUTE_GRAIN+1){v=(32+v)*8000/FS;unit="ms";}
    if(r==ROUTE_ARP_RANGE){v++;unit=" oct";}
    if(r==ROUTE_ARP_HITS)v+=2;

    if(r==ROUTE_EQ_TYPE || r==ROUTE_ARP_TIMING || r==ROUTE_ARP_STYLE){
        str_cpy(dest,r==ROUTE_EQ_TYPE?(v?"Isolator":"3-band"):r==ROUTE_ARP_TIMING?(v?"Layer":"Steady"):
            (v?"Chord":"Phrase"),24);
        return;
    }
format:
    if(names){str_cpy(dest,names[v],24);return;}
    if(desc)param_format(desc,v,dest,&unit);else fmt_int(dest,v);
suffix:
    if(unit && str_len(dest)+str_len(unit)<10)str_cpy(dest+str_len(dest),unit,24-str_len(dest));
}
static void amb_lfo_range(unsigned k,unsigned r)
{
    if(!amb_route_name(&amb.layer[k],r))return;
    cv_rect(12,97,220,26,SCOPE_BG);
    for(int i=0;i<3;i++){
        char text[24];int x=15+71*i;
        amb_link_value(k,r,i-1,text);
        amb_text(x,99,i==0?"MIN":i==1?"NOW":"MAX",i==1?amb_primary_accent():SCOPE_INK,3);
        amb_text(x,112,text,SCOPE_INK,10);
    }
}
static int amb_link_card(unsigned n,int x,char *value,uint16_t ink)
{
    unsigned k=ambr.view==4?n:ambr.view?ambr.edit_layer:ambr.target-1;
    if(k>=4 || ambr.piece_preview!=255 || (ambr.view>1 && ambr.view!=4))return 0;
    unsigned r=amb_knob_route(k,n),mask=amb_link_mask(k,r);
    if(!mask)return 0;
    for(int i=0;i<=5;i+=5){
        cv_rect(x+i,18,5,5,ink);cv_rect(x+i+1,19,3,3,ABG);
    }
    cv_rect(x+3,20,4,1,ink);
    amb_text(x+11,15,mask==3?"1+2":mask==1?"1":"2",ink,3);
    amb_text(x+(mask==3?31:19),15,value,ADIM,mask==3?4:6);
    amb_link_value(k,r,0,value);
    return 1;
}
