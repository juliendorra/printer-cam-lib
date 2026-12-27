#ifndef PC_HARDWARE_H
#define PC_HARDWARE_H
#include <appotech/audio.h>
#include <appotech/battery.h>
/* The pinned buttons driver debounces the resistor ladder in poll(). */
static uint32_t pc_keys(void){
    struct apx_buttons_info keys;
    apx_buttons_get_info(&keys);
    return keys.state;
}
static void pc_lens(unsigned side){
    if(side>1 || state==ABORTED || pst_supply_high() || pst_strobe_reads_high() || pst_phases_now())return;
    lamp_off();
    sensor_start(side);
}
static unsigned pc_audio_open(unsigned volume){
    if(volume>100 || apx_audio_init())return 0;
    apx_audio_volume(volume);
    return 1;
}
static void pc_play(const int16_t *pcm,unsigned samples,unsigned hz){
    apx_audio_play(pcm,samples*sizeof *pcm,hz);
}
/* Consume calibrated SDK telemetry only. No raw ADC guess, no PM writes.
 * A board with a battery sampler can supply a snapshot between jobs. */
static int pc_low_battery(const struct apx_battery_info *b){
    return b && b->initialized && b->valid && b->updates && !b->external_power && b->level==0;
}
static void pc_battery_warning(const struct apx_battery_info *b){
    if(pc_low_battery(b))notice(LANG("BATTERIE FAIBLE","LOW BATTERY"));
}
#endif
