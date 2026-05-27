#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "gsm.h"
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define GSM_BAUD     9600UL
#define UBRR_VAL     (F_CPU / (16UL * GSM_BAUD) - 1)
#define GSM_SIM_PIN  "0000"   // set to your SIM PIN

void gsm_init(void)
{
    // PD0 was used as PCINT2 — disable the conflict
    PCICR  &= ~(1 << PCIE2);
    PCMSK2 &= ~(1 << PCINT16);
    PORTD  &= ~(1 << PD0);

    UBRR0H = (uint8_t)(UBRR_VAL >> 8);
    UBRR0L = (uint8_t)(UBRR_VAL);
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);  // 8N1

    // Auto-baud sync: send AT until OK is received
    _delay_ms(500);
    for (uint8_t i = 0; i < 5; i++) {
        gsm_send_cmd("AT");
        if (gsm_wait_ok(300)) break;
    }
    gsm_send_cmd("ATE0");  // disable echo
    gsm_wait_ok(300);

    // Check for active SIM PIN and unlock if needed
    char buf[32];
    gsm_send_cmd("AT+CPIN?");
    for (uint8_t i = 0; i < 4; i++) {
        gsm_read_line(buf, sizeof(buf), 500);
        if (strncmp(buf, "+CPIN: SIM PIN", 14) == 0) {
            gsm_send_cmd("AT+CPIN=" GSM_SIM_PIN);
            gsm_wait_ok(3000);
            break;
        }
        if (strncmp(buf, "+CPIN: READY", 12) == 0) break;
    }
}

static void uart_putc(char c)
{
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = (uint8_t)c;
}

static int16_t uart_getc(uint16_t timeout_ms)
{
    uint16_t t = 0;
    while (!(UCSR0A & (1 << RXC0))) {
        _delay_ms(1);
        if (++t >= timeout_ms) return -1;
    }
    return (uint8_t)UDR0;
}

static void uart_puts(const char *s)
{
    while (*s) uart_putc(*s++);
}

void gsm_send_cmd(const char *cmd)
{
    uart_puts(cmd);
    uart_putc('\r');
    uart_putc('\n');
}

uint8_t gsm_read_line(char *buf, uint8_t maxlen, uint16_t timeout_ms)
{
    uint8_t i = 0;
    int16_t c;
    while (i < maxlen - 1) {
        c = uart_getc(timeout_ms);
        if (c < 0)     break;
        if (c == '\n') break;
        if (c == '\r') continue;
        buf[i++] = (char)c;
    }
    buf[i] = '\0';
    return i;
}

uint8_t gsm_wait_ok(uint16_t timeout_ms)
{
    char buf[24];
    for (uint8_t attempts = 8; attempts; attempts--) {
        gsm_read_line(buf, sizeof(buf), timeout_ms);
        if (strcmp(buf, "OK")    == 0) return 1;
        if (strcmp(buf, "ERROR") == 0) return 0;
        if (strncmp(buf, "+CME ERROR", 10) == 0) return 0;
    }
    return 0;
}

static uint8_t wait_char(char expected, uint16_t timeout_ms)
{
    int16_t c;
    uint16_t elapsed = 0;
    while (elapsed < timeout_ms) {
        c = uart_getc(10);
        if (c < 0) { elapsed += 10; continue; }
        if ((char)c == expected) return 1;
    }
    return 0;
}

uint8_t gsm_check(void)
{
    gsm_send_cmd("AT");
    return gsm_wait_ok(1000);
}

void gsm_sms(const char *number, const char *text)
{
    gsm_send_cmd("AT+CMGF=1");
    gsm_wait_ok(1000);

    uart_puts("AT+CMGS=\"");
    uart_puts(number);
    uart_puts("\"\r\n");

    if (!wait_char('>', 5000)) return;  // wait for '>' prompt

    uart_puts(text);
    uart_putc(0x1A);  // Ctrl+Z sends the message
    gsm_wait_ok(10000);
}

uint8_t gsm_call(const char *number)
{
    uart_puts("ATD");
    uart_puts(number);
    uart_puts(";\r\n");
    return gsm_wait_ok(500);
}

void gsm_hangup(void)
{
    gsm_send_cmd("ATH");
    gsm_wait_ok(1000);
}

uint8_t gsm_signal(void)
{
    char buf[24];
    gsm_send_cmd("AT+CSQ");
    for (uint8_t i = 4; i; i--) {
        gsm_read_line(buf, sizeof(buf), 1000);
        if (strncmp(buf, "+CSQ:", 5) == 0)
            return (uint8_t)atoi(buf + 6);
    }
    return 99;
}

// Returns number of messages found, or 0xFF on module/SIM error.
uint8_t gsm_has_ring(void)
{
    if (!(UCSR0A & (1 << RXC0))) return 0;  // no byte waiting — instant return
    char buf[16];
    gsm_read_line(buf, sizeof(buf), 50);
    return strcmp(buf, "RING") == 0;
}

uint8_t gsm_sms_list(uint8_t *indices, uint8_t max_count)
{
    char buf[64];
    uint8_t count = 0;

    gsm_send_cmd("AT+CMGF=1");
    if (!gsm_wait_ok(300)) return 0xFF;

    gsm_send_cmd("AT+CMGL=\"ALL\"");

    for (uint8_t tries = 0; tries < 12 && count < max_count; tries++) {
        gsm_read_line(buf, sizeof(buf), 300);
        if (strcmp(buf, "OK") == 0) break;
        if (strcmp(buf, "ERROR") == 0)              return 0xFF;
        if (strncmp(buf, "+CME ERROR", 10) == 0)   return 0xFF;
        if (strncmp(buf, "+CMGL:", 6) == 0)
            indices[count++] = (uint8_t)atoi(buf + 7);
    }
    return count;
}

uint8_t gsm_sms_read(uint8_t idx, char *sender, uint8_t sender_len,
                     char *body, uint8_t body_len)
{
    char buf[80];
    char cmd[12];
    snprintf(cmd, sizeof(cmd), "AT+CMGR=%u", idx);
    gsm_send_cmd(cmd);

    for (uint8_t i = 0; i < 8; i++) {
        gsm_read_line(buf, sizeof(buf), 1000);
        if (strncmp(buf, "+CMGR:", 6) != 0) continue;

        // Parse sender from: +CMGR: "status","sender",...
        char *p = buf + 7;
        p = strchr(p, '"');  if (!p) break; p++;   // skip opening " of status
        p = strchr(p, '"');  if (!p) break; p++;   // skip past closing " of status
        while (*p == ',') p++;                      // skip comma(s)
        if (*p != '"') break;
        p++;                                        // skip opening " of sender
        char *end = strchr(p, '"');
        if (!end) break;
        uint8_t slen = (uint8_t)(end - p);
        if (slen >= sender_len) slen = sender_len - 1;
        for (uint8_t j = 0; j < slen; j++) sender[j] = p[j];
        sender[slen] = '\0';

        gsm_read_line(body, body_len, 1000);
        return 1;
    }
    sender[0] = '\0';
    body[0]   = '\0';
    return 0;
}

void gsm_sms_delete(uint8_t idx)
{
    char cmd[12];
    snprintf(cmd, sizeof(cmd), "AT+CMGD=%u", idx);
    gsm_send_cmd(cmd);
    gsm_wait_ok(1000);
}
