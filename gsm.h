#pragma once
#include <stdint.h>

// Initializes USART0 at 9600 baud (PD0=RX, PD1=TX).
// Automatically disables PCINT2 on PD0 (UART conflict).
void    gsm_init(void);

// Sends a string followed by \r\n
void    gsm_send_cmd(const char *cmd);

// Reads one line up to \n or timeout (ms). Returns number of characters.
uint8_t gsm_read_line(char *buf, uint8_t maxlen, uint16_t timeout_ms);

// Waits for "OK" or "ERROR" in the next lines. 1=OK, 0=ERROR/timeout.
uint8_t gsm_wait_ok(uint16_t timeout_ms);

// Checks if the module responds (AT -> OK). 1=online.
uint8_t gsm_check(void);

// Sends SMS in text mode. Blocking (~5s).
void    gsm_sms(const char *number, const char *text);

// Initiates a voice call. Returns 1=OK (call started), 0=ERROR (SIM PIN, no network, etc).
uint8_t gsm_call(const char *number);

// Hangs up the current call (ATH).
void    gsm_hangup(void);

// Reads signal strength (0-31, 99=unknown).
uint8_t gsm_signal(void);

// Non-blocking: returns 1 if a RING URC is sitting in the UART buffer, 0 otherwise.
uint8_t gsm_has_ring(void);

// Fills indices[] with SIM slot numbers of stored messages. Returns count, or 0xFF on error.
uint8_t gsm_sms_list(uint8_t *indices, uint8_t max_count);

// Reads the message at SIM slot idx. Fills sender and body (truncated). Returns 1 on success.
uint8_t gsm_sms_read(uint8_t idx, char *sender, uint8_t sender_len,
                     char *body, uint8_t body_len);

// Deletes the message at SIM slot idx.
void    gsm_sms_delete(uint8_t idx);
