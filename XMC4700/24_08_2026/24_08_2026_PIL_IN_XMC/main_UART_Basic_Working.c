#include "DAVE.h"

// Struct for receiving and transmitting 4 floats (16 bytes)
typedef struct {
    float val1;
    float val2;
    float val3;
    float val4;
} Packet;

int main(void)
{
    if (DAVE_Init() != DAVE_STATUS_SUCCESS) {
        while (1);
    }

    Packet rx_data;
    Packet tx_data;
    uint8_t *rx_ptr = (uint8_t*)&rx_data;
    uint8_t *tx_ptr = (uint8_t*)&tx_data;

    while (1) {
        // 1. Read 16 raw bytes into the float struct
        for (int i = 0; i < 16; i++) {
            while (XMC_USIC_CH_RXFIFO_IsEmpty(UART_0.channel));
            rx_ptr[i] = (uint8_t)XMC_UART_CH_GetReceivedData(UART_0.channel);
        }

        // 2. Increment values as actual FLOATS
        tx_data.val1 = rx_data.val1 + 1.0f;
        tx_data.val2 = rx_data.val2 + 1.0f;
        tx_data.val3 = rx_data.val3 + 1.0f;
        tx_data.val4 = rx_data.val4 + 1.0f;

        // 3. Transmit 16 float bytes back to Simulink
        for (int i = 0; i < 16; i++) {
            XMC_UART_CH_Transmit(UART_0.channel, tx_ptr[i]);
        }
    }
}
