#include <uart.h>

void sys_uart_init(void)
{
    uint32_t val;

    /* Enable UART0 clock gate */
    val = *CCU_UART_GATE;
    val |= (1 << 16);
    *CCU_UART_GATE = val;

    /* Deassert UART0 reset */
    val = *CCU_UART_RESET;
    val |= (1 << 16);
    *CCU_UART_RESET = val;

    /* Configure UART0: 115200 8N1 */
    *UART_IER = 0x00;
    *UART_FCR = 0xf7;
    *(volatile uint32_t *)(UART0_BASE + 0x10) = 0x00;  // MCR

    /* Enable DLAB */
    val = *UART_LCR;
    val |= (1 << 7);
    *UART_LCR = val;

    /* Set baud rate divisor (0x000D) */
    *UART_DLL = 0x0d & 0xff;
    *UART_DLH = (0x0d >> 8) & 0xff;

    /* Disable DLAB */
    val = *UART_LCR;
    val &= ~(1 << 7);
    *UART_LCR = val;

    /* 8 data bits, no parity, 1 stop bit */
    val = *UART_LCR;
    val &= ~0x1f;
    val |= (3 << 0);  // 8 bits
    *UART_LCR = val;
}

void sys_uart_putc(char c)
{
    *UART_THR = (uint32_t)c;
}

char sys_uart_getc(void)
{
    return (char)(*UART_RBR);
}