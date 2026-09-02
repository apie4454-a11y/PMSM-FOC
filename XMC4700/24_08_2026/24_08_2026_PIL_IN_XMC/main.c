#include "DAVE.h"
#include "Controllers.h"
#include <math.h>
#include <string.h>

typedef struct {
    float rpm_ramp;
    float id_motor;
    float iq_motor;
    float theta_mech;
} RxPacket;

typedef struct {
    float Va;
    float Vb;
    float Vc;
    float dummy;
} TxPacket;

static RxPacket rx_buf;
static TxPacket tx_buf;

int main(void)
{
    if (DAVE_Init() != DAVE_STATUS_SUCCESS) {
        while (1);
    }

    // Initialize Generated Controller State Memory
    memset(&Controllers_DW, 0, sizeof(DW_Controllers_T));
    memset(&Controllers_B, 0, sizeof(B_Controllers_T));
    Controllers_initialize();

    // ------------------------------------------------------------------
    // WARM-UP: Burn the first (invalid) sample where ELAPS_T = 0
    // ------------------------------------------------------------------
   // Controllers_U.rpm_ramp   = 0.0f;
   // Controllers_U.id_motor   = 0.0f;
   // Controllers_U.iq_motor   = 0.0f;
   // Controllers_U.theta_mech = 0.0f;
    //Controllers_step();  // discard output — eliminates divide-by-zero
    // ------------------------------------------------------------------

    // Default buffer values
   // rx_buf.rpm_ramp   = 1250.0f;
   // rx_buf.id_motor   = 0.0f;
   // rx_buf.iq_motor   = 0.2f;
   // rx_buf.theta_mech = 5.0f;

    tx_buf.Va    = 0.0f;
    tx_buf.Vb    = 0.0f;
    tx_buf.Vc    = 0.0f;
    tx_buf.dummy = 0.0f;

    uint8_t *rx_ptr = (uint8_t*)&rx_buf;
    uint8_t *tx_ptr = (uint8_t*)&tx_buf;

    while (1)
    {
        for (int i = 0; i < 16; i++) {
            while (XMC_USIC_CH_RXFIFO_IsEmpty(UART_0.channel));
            rx_ptr[i] = (uint8_t)XMC_UART_CH_GetReceivedData(UART_0.channel);
        }

        Controllers_U.rpm_ramp   = (real_T)rx_buf.rpm_ramp;
        Controllers_U.id_motor   = (real_T)rx_buf.id_motor;
        Controllers_U.iq_motor   = (real_T)rx_buf.iq_motor;
        Controllers_U.theta_mech = (real_T)rx_buf.theta_mech;

        Controllers_step();

        if (isnan(Controllers_Y.Va) || isnan(Controllers_Y.Vb) || isnan(Controllers_Y.Vc)) {
            tx_buf.Va = 0.0f;
            tx_buf.Vb = 0.0f;
            tx_buf.Vc = 0.0f;
        } else {
            tx_buf.Va = (float)Controllers_Y.Va;
            tx_buf.Vb = (float)Controllers_Y.Vb;
            tx_buf.Vc = (float)Controllers_Y.Vc;
        }
        tx_buf.dummy = 0.0f;

        for (int i = 0; i < 16; i++) {
            XMC_UART_CH_Transmit(UART_0.channel, tx_ptr[i]);
        }
    }
}
