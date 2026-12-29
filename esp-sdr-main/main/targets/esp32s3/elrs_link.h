/* ExpressLRS flight link rules on 2.4 GHz: packets, their CRC and the hop sequence. Portable C.
 *
 * ELRS_VERSION is the version of the protocol on the air: 3 for ExpressLRS 3.x, 4 for 4.x. The two
 * cannot talk to each other. It comes from the configuration unless the compiler sets it. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifndef ELRS_VERSION
#include "sdkconfig.h"
#define ELRS_VERSION CONFIG_ELRS_VERSION
#endif
#if ELRS_VERSION != 3 && ELRS_VERSION != 4
#error Unknown version of the ExpressLRS protocol
#endif

#define ELRS_HOPS         240
#define ELRS_SYNC_CHANNEL (ELRS_VERSION == 3 ? 41 : 40)
#define ELRS_CHANNELS     12

/* The low two bits of data[0] in packets from the transmitter. */
#define ELRS_RC   0u
#define ELRS_SYNC 2u

typedef struct {
    uint8_t index, nonce; /* place in the hop sequence, packet counter */
    uint8_t denominator;  /* the telemetry ratio is 1:denominator, 1 if off */
    bool hybrid;          /* switch mode: Hybrid, else Wide */
} elrs_sync_t;

/* uid is bytes 2 to 5 of the binding UID. Channel n is at 2400.4 + n MHz. */
void elrs_hop_sequence(const uint8_t uid[4], uint8_t sequence[ELRS_HOPS]);
/* -1 for a wrong CRC, else the key that the CRC was made with, 0 for none. Version 3 keys RC packets
 * in Wide switch mode with their place in the dwell of hop packets. Version 4 keys everything but
 * sync packets with the packet counter: one in 64 damaged packets then passes with a random key, so
 * compare it with elrs_key. */
int elrs_check(const uint8_t data[8], const uint8_t uid[4], unsigned hop);
/* The key of the packet with this counter, if it has one. */
int elrs_key(uint8_t nonce, unsigned hop);
/* Reads a sync packet that passed elrs_check. False if it belongs to another link. */
bool elrs_sync(const uint8_t data[8], const uint8_t uid[4], elrs_sync_t *sync);
/* Pulse lengths in us from an RC packet, as an ExpressLRS receiver computes them. A packet holds
 * channels 1 to 5 and at most one other, which depends on the nonce in Wide switch mode. The
 * rest of us[] keeps its values. The telemetry ratio is 1:denominator, 1 if off. */
void elrs_channels(const uint8_t data[8], uint8_t nonce, unsigned denominator, bool hybrid,
                   uint16_t us[ELRS_CHANNELS]);
/* The same in CRSF units, 172 to 1811. They are never 0. */
void elrs_channels_crsf(const uint8_t data[8], uint8_t nonce, unsigned denominator, bool hybrid,
                        uint16_t crsf[ELRS_CHANNELS]);
/* Makes the telemetry packet with link statistics for the slot with this counter: link quality in
 * percent, signal strength as a positive number of dB below 1 mW, signal to noise ratio. */
void elrs_link_stats(uint8_t data[8], const uint8_t uid[4], uint8_t nonce, unsigned quality, unsigned weakness_dbm,
                     int snr_db);
