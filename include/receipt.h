#ifndef PC_RECEIPT_H
#define PC_RECEIPT_H
#include <stdint.h>
enum { PC_DOTS=384, PC_FEED=80, PC_ROWS_PER_CM=80 };
static inline unsigned pc_mm(unsigned rows,unsigned feed){
    return ((rows+feed)*10+PC_ROWS_PER_CM/2)/PC_ROWS_PER_CM;
}
static inline unsigned pc_gap(unsigned part,unsigned count,unsigned gap){
    return part+1==count?PC_FEED:gap;
}
/* Transpose an already composed landscape receipt, one head row at a time. */
static inline void pc_column(const uint8_t *image,unsigned stride,unsigned row,uint8_t *dots){
    for(unsigned i=0;i<PC_DOTS;i++)dots[i]=image[i*stride+row];
}
/* Optional pre-screen for line artwork. Photographs retain the stock heat curve. */
static inline uint8_t pc_bayer(unsigned x,unsigned y,uint8_t luma){
    static const uint8_t rank[]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
    return luma>rank[(y&3)*4+(x&3)]*16+7?255:0;
}
#endif
