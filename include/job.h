/* Use the exact same row source for preflight, output and continuation. */
#include "receipt.h"
_Static_assert(PST_DOTS==PC_DOTS && PST_POST_FEED_LINES==PC_FEED,"printer geometry");
#ifndef PC_STREAM
_Static_assert(SLIP_WIDTH*PC_DOTS<=sizeof print_buffer && !(SLIP_WIDTH&1),"buffer geometry");
static const uint8_t *pc_buffer=print_buffer;
static void emit_row(unsigned row,uint8_t *dots){
    pc_column(pc_buffer,SLIP_WIDTH,row,dots);
}
#endif
static struct pst_source source={emit_row,poll,0};
#include "print_alert.h"

static int pc_job(unsigned number,unsigned feed){
    source.skip=0;
    if(!SLIP_WIDTH || SLIP_WIDTH>PST_PRINT_LINES_MAX || (SLIP_WIDTH&1) || feed>PC_FEED){
        print_rejected(PRINT_LAYOUT,number,feed);return 0;
    }
    display_idle();capture_stop();flush_uart();
    struct apx_uart_info uart;
    apx_uart_get_info(&uart);
    if(uart.tx_queued||apx_display_status()!=APX_DISPLAY_READY||pst_supply_high()||
       pst_strobe_reads_high()||pst_phases_now()){
        pst_strobe_low();print_rejected(PRINT_BUSY,number,feed);return 0;
    }
    pst_job(&last,&source,SLIP_WIDTH,feed);
    photo_info=last.buffer_info;
    if(pst_supply_high()||pst_strobe_reads_high()||pst_phases_now()){
        pst_strobe_low();state=ABORTED;notice(LANG("ERREUR MAT@RIELLE","CHECK HARDWARE"));return 0;
    }
    print_result(number,feed,SLIP_WIDTH);
    return 1;
}
