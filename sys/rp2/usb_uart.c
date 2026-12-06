/*
 * USB CDC-ACM console driver for RP2040 using TinyUSB.
 *
 * TinyUSB is an external dependency; see sys/rp2/README.usb.  When
 * UARTUSB_ENABLED is not defined this file compiles to nothing, so the
 * default UART console build is unaffected.
 */
#include <sys/param.h>
#include <sys/systm.h>
#include <machine/usb_uart.h>

#ifdef UARTUSB_ENABLED

#include "tusb.h"

/* ------------------------------------------------------------------ */
/* USB descriptors                                                     */
/* ------------------------------------------------------------------ */
#define USB_VID     0xcafe
#define USB_PID     0x4001
#define USB_BCD     0x0200

static tusb_desc_device_t const desc_device = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = USB_BCD,
    .bDeviceClass       = TUSB_CLASS_MISC,
    .bDeviceSubClass    = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol    = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .bcdDevice          = 0x0100,
    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,
    .bNumConfigurations = 0x01,
};

uint8_t const *
tud_descriptor_device_cb(void)
{
    return (uint8_t const *) &desc_device;
}

enum {
    ITF_NUM_CDC = 0,
    ITF_NUM_CDC_DATA,
    ITF_NUM_TOTAL
};

#define CONFIG_TOTAL_LEN    (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)
#define EPNUM_CDC_NOTIF     0x81
#define EPNUM_CDC_OUT       0x02
#define EPNUM_CDC_IN        0x82

static uint8_t const desc_configuration[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, 100),
    TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 4, EPNUM_CDC_NOTIF, 8,
                       EPNUM_CDC_OUT, EPNUM_CDC_IN, 64),
};

uint8_t const *
tud_descriptor_configuration_cb(uint8_t index)
{
    (void) index;
    return desc_configuration;
}

static char const *const string_desc_arr[] = {
    "GothBSD",          /* 0: manufacturer */
    "GothBSD CDC",      /* 1: product      */
    "0000000001",       /* 2: serial       */
};

uint16_t const *
tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    static uint16_t desc_str[32];
    uint8_t chr_count;

    (void) langid;

    if (index == 0) {
        desc_str[1] = 0x0409;   /* English (US) */
        chr_count = 1;
    } else {
        if (index >= sizeof(string_desc_arr) / sizeof(string_desc_arr[0]))
            return NULL;
        char const *str = string_desc_arr[index];
        chr_count = 0;
        while (str[chr_count] && chr_count < 31)
            chr_count++;
        for (uint8_t i = 0; i < chr_count; i++)
            desc_str[1 + i] = (uint16_t) str[i];
    }

    desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * chr_count + 2));
    return desc_str;
}

/* ------------------------------------------------------------------ */
/* Receive ring buffer                                                 */
/* ------------------------------------------------------------------ */
#define USB_RX_SIZE 256

static volatile uint8_t  rx_buf[USB_RX_SIZE];
static volatile unsigned rx_head, rx_tail;

static void
usb_drain(void)
{
    uint8_t tmp[64];

    while (tud_cdc_available()) {
        uint32_t n = tud_cdc_read(tmp, sizeof tmp);
        for (uint32_t i = 0; i < n; i++) {
            unsigned next = (rx_head + 1) % USB_RX_SIZE;
            if (next != rx_tail) {
                rx_buf[rx_head] = tmp[i];
                rx_head = next;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* TinyUSB CDC callbacks                                               */
/* ------------------------------------------------------------------ */

void
tud_cdc_rx_cb(uint8_t itf)
{
    (void) itf;
    usb_drain();
}

void
tud_cdc_rx_wanted_cb(uint8_t itf, char wanted_char)
{
    (void) itf;
    (void) wanted_char;
}

void
tud_cdc_tx_complete_cb(uint8_t itf)
{
    (void) itf;
}

void
tud_cdc_line_state_cb(uint8_t itf, bool dtr, bool rts)
{
    (void) itf;
    (void) dtr;
    (void) rts;
}

void
tud_cdc_line_coding_cb(uint8_t itf, cdc_line_coding_t const *p_line_coding)
{
    (void) itf;
    (void) p_line_coding;
}

void
tud_cdc_send_break_cb(uint8_t itf, uint16_t duration_ms)
{
    (void) itf;
    (void) duration_ms;
}

/* ------------------------------------------------------------------ */
/* Console interface                                                   */
/* ------------------------------------------------------------------ */
void
usb_uart_init(void)
{
    tusb_init();
}

void
usb_uart_task(void)
{
    tud_task();
    usb_drain();
}

void
usb_uart_putc(char c)
{
    if (!tud_cdc_connected())
        return;

    while (tud_cdc_write(&c, 1) == 0) {
        tud_task();
        if (!tud_cdc_connected())
            return;
    }
    tud_cdc_write_flush();
}

int
usb_uart_rcv(void)
{
    return rx_head != rx_tail;
}

int
usb_uart_getc(void)
{
    while (rx_head == rx_tail)
        usb_uart_task();

    int c = rx_buf[rx_tail];
    rx_tail = (rx_tail + 1) % USB_RX_SIZE;
    return c;
}

#else /* !UARTUSB_ENABLED */

void usb_uart_init(void) { }
void usb_uart_task(void) { }
void usb_uart_putc(char c) { (void)c; }
int  usb_uart_getc(void) { return -1; }
int  usb_uart_rcv(void) { return 0; }

#endif /* UARTUSB_ENABLED */
