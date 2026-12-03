/* Machine-local diagnostic state; none of this enters a guest snapshot. */
std::vector<GB_headroom_counters_t> headroom_ring;
static constexpr unsigned headroom_ring_capacity=1024;

GB_headroom_counters_t headroom_snapshot() const {
    auto c=gb.llr_headroom;
    c.cpu_exec=gb.llr_native_count+gb.llr_fallback_count;
    c.apu_run_calls=gb.llr_audio_costs.synthesis_calls;
    c.apu_samples=gb.llr_audio_costs.samples;
    c.display_run_calls=gb.llr_display_services;
    c.adv_cpu_cycles=c.adv_large_cycles;
    for(unsigned i=0;i<17;++i)c.adv_cpu_cycles+=i*c.adv_hist[i];
    c.adv_dots=0;
    for(auto n:c.adv_mode_dots)c.adv_dots+=n;
    return c;
}
// Development rings are queried through the existing API. Construction never
// arms instruction capture or writes a report in response to an environment variable.
void headroom_frame() {
#if GBCLLR_HEADROOM_COUNTERS
    auto& c=gb.llr_headroom;
    ++c.frames;
    if(!(gb.io_registers[GB_IO_LCDC]&0x80))++c.lcd_off_frames;
    if(gb.cgb_double_speed)++c.double_speed_frames;
    if(c.frames%60==0) {
        if(headroom_ring.empty())headroom_ring.resize(headroom_ring_capacity);
        headroom_ring[(c.frames/60-1)%headroom_ring_capacity]=headroom_snapshot();
    }
#endif
}
