// Clara Colour portrait. Keep native menus, settle frames and maintenance flashes.
if (plat->cfa_field && plat->size==36 && plat->wait_cmpl && nds_panel_is_color() &&
    nds_global_config_bool("nds_colour_zones",false)) {
    static bool failed = false;
    static long previous_seq = -1;
    static long previous_turn = 0;
    long stamp = 0;
    int tap = -1;
    const auto kind = nds_gesture_last(&stamp, &tap);
    const long now = nds_now();
    const bool fresh = (kind == NDS_GESTURE_TAP || kind == NDS_GESTURE_SWIPE)
        && now >= stamp && now-stamp <= 1 && previous_seq != gseq;
    const bool first = !previous_turn || now < previous_turn || now-previous_turn > 90;
    if (armed && fresh) { previous_turn = now; previous_seq = gseq; }
    if (!armed && is_flash) previous_turn = 0;
    uint32_t original[9];
    memcpy(original,u,sizeof(original));
    if (want_anim && !settle && nds_reader_is_open() && fresh &&
        (!first || nds_zone::grey(wf)) && !failed && !nds_force_bw() &&
        nds_zone::eligible(original)) {
        const bool rtl = nds_zone::direction(nds_rtl() != (nds_turn_dir == 1),
            nds_global_config_get("nds_direction"),fresh,original[2],
            kind==NDS_GESTURE_TAP?tap:-1,kind==NDS_GESTURE_SWIPE?nds_horizontal():0);
        uint32_t frame[9];
        memcpy(frame,original,sizeof frame);
        frame[7]=nds_zone::mapped_flags(original,nds_probe_layout(fd));
        if (nds_zone::grey(wf)) {
            frame[4]=nds_default_strip_wf(plat,wf);
            frame[5]=UPD_PARTIAL;
        }
        const unsigned delay=nds_delay_us(10000);
        uint64_t tick=0;
        const bool ok=nds_zone::submit(frame,rtl,nds_ephemeral_marker,
            [&](uint32_t *part){
                tick=nds_zone_clock();
                return real_ioctl(fd,request,part)>=0;
            },
            [&](uint32_t marker,unsigned gap){
                if(plat->wait_sub){
                    if(real_ioctl(fd,plat->wait_sub,&marker)<0)return false;
                }else{
                    uint32_t ack[2]={marker,0};
                    if(real_ioctl(fd,plat->wait_cmpl,ack)<0 || ack[1])return false;
                }
                const uint64_t end=nds_zone_clock();
                const uint64_t spent=tick && end>=tick?end-tick:0;
                const unsigned target=nds_zone::interval(delay,nds_zone::strips,gap);
                if(spent<target)usleep(target-spent);
                return true;
            });
        nds_last_send_us = nds_now_us();
        if (!ok) {
            failed = true;
            NDS_LOG("ZONES failed wf=%u, restoring original request and disabling zones",wf);
            return real_ioctl(fd,request,argp);
        }
        if(nds_verbose_enabled)NDS_LOG("ZONES 12 wf=%u sent_flags=0x%x dir=%s",wf,frame[7],rtl?"R->L":"L->R");
        return 0;
    }
    // Never re-enter the legacy sweep on a skipped or failed turn.
    if(nds_zone::supported(wf))return real_ioctl(fd,request,argp);
}
