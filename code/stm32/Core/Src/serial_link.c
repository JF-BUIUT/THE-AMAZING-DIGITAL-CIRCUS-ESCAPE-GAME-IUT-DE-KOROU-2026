/* serial_link.c — réception par interruption (anneau d'octets), émission bloquante. */
#include "serial_link.h"
#include "main.h"
#include <string.h>

extern UART_HandleTypeDef huart1;

#define RB_SIZE 256            /* puissance de 2 */
static volatile uint8_t rb[RB_SIZE];
static volatile uint16_t rb_w, rb_r;

void serial_init(void)
{
    __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);
    HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
}

void USART1_IRQHandler(void)
{
    uint32_t isr = huart1.Instance->ISR;
    if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE))
        huart1.Instance->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
    if (isr & USART_ISR_RXNE_RXFNE) {
        uint8_t c = (uint8_t)huart1.Instance->RDR;
        uint16_t n = (uint16_t)((rb_w + 1) & (RB_SIZE - 1));
        if (n != rb_r) { rb[rb_w] = c; rb_w = n; }     /* anneau plein : l'octet est perdu */
    }
}

void serial_send(const char *s)
{
    HAL_UART_Transmit(&huart1, (const uint8_t *)s, (uint16_t)strlen(s), 100);
}

int serial_getline(char *buf, size_t cap)
{
    static char line[96];
    static size_t n;
    while (rb_r != rb_w) {
        char c = (char)rb[rb_r];
        rb_r = (uint16_t)((rb_r + 1) & (RB_SIZE - 1));
        if (c == '\r' || c == '\n') {
            if (n) {
                size_t k = n < cap - 1 ? n : cap - 1;
                memcpy(buf, line, k); buf[k] = 0;
                n = 0;
                return 1;
            }
        } else if (n < sizeof line - 1) {
            line[n++] = c;
        }
    }
    return 0;
}
