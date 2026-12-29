/* Checks elrs_link.c on a computer against packets made by the ExpressLRS sources, see README.md. */
#include "elrs_link.h"

#include <stdio.h>
#include <string.h>

#define HOP 4 /* at 250 Hz */

static unsigned checks, failures, line_number;
#define CHECK(x) \
    do { \
        checks++; \
        if (!(x) && failures++ < 20) printf("line %u: %s\n", line_number, #x); \
    } while (0)

static void unhex(const char *s, uint8_t *out, unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        unsigned v = 0;
        if (sscanf(s + 2 * i, "%2x", &v) != 1) CHECK(!"hex digits");
        out[i] = (uint8_t)v;
    }
}

/* As the receivers do: the key must be the one for this counter, a sync packet must carry it. */
static bool accept(const uint8_t data[8], const uint8_t uid[4], uint8_t nonce) {
    const int key = elrs_check(data, uid, HOP);
    if (key < 0 || (key > 0 && key != elrs_key(nonce, HOP))) return false;
    elrs_sync_t sync;
    return (data[0] & 3) != ELRS_SYNC || (elrs_sync(data, uid, &sync) && sync.nonce == nonce);
}

static void damage(const uint8_t good[8], const uint8_t uid[4], uint8_t nonce) {
    for (unsigned bit = 0; bit < 64; bit++) {
        uint8_t data[8];
        memcpy(data, good, 8);
        data[bit / 8] ^= (uint8_t)(1u << bit % 8);
        /* Bits 6 and 7 of the counter meet the packet type in the CRC of version 4. For the counters
         * 64 and 128 one wrong bit of the type cancels out, and ExpressLRS 4.1.0 accepts it too. */
        if (ELRS_VERSION > 3 && bit < 2 && nonce == 64u << bit) continue;
        CHECK(!accept(data, uid, nonce));
    }
}

int main(int argc, char **argv) {
    FILE *f = argc > 1 ? fopen(argv[1], "r") : NULL;
    if (!f) {
        puts("usage: test_elrs_link vectors.txt");
        return 2;
    }
    char line[1024], text[600];
    uint8_t uid[4] = {0}, data[8];
    unsigned counts[3] = {0};
    while (fgets(line, sizeof(line), f)) {
        unsigned nonce, a, b, c, ch[ELRS_CHANNELS];
        int snr;
        line_number++;
        if (sscanf(line, "version %u", &a) == 1) {
            CHECK(a == ELRS_VERSION);
        } else if (sscanf(line, "uid %599s", text) == 1) {
            unhex(text, uid, 4);
        } else if (sscanf(line, "sync_channel %u", &a) == 1) {
            CHECK(a == ELRS_SYNC_CHANNEL);
        } else if (sscanf(line, "hops %599s", text) == 1) {
            uint8_t want[ELRS_HOPS], got[ELRS_HOPS];
            unhex(text, want, ELRS_HOPS);
            elrs_hop_sequence(uid, got);
            CHECK(!memcmp(want, got, ELRS_HOPS));
        } else if (sscanf(line, "rc %u %u %u %599s %u %u %u %u %u %u %u %u %u %u %u %u", &nonce, &a, &b, text, ch, ch + 1,
                          ch + 2, ch + 3, ch + 4, ch + 5, ch + 6, ch + 7, ch + 8, ch + 9, ch + 10, ch + 11) == 16) {
            uint16_t got[ELRS_CHANNELS] = {0};
            unhex(text, data, 8);
            const int key = elrs_check(data, uid, HOP);
            CHECK(key == (ELRS_VERSION == 3 && b ? 0 : elrs_key((uint8_t)nonce, HOP)));
            elrs_channels_crsf(data, (uint8_t)nonce, a, b, got);
            for (unsigned i = 0; i < ELRS_CHANNELS; i++) CHECK(got[i] == ch[i]);
            damage(data, uid, (uint8_t)nonce);
            const uint8_t other[4] = {uid[0], uid[1], uid[2], (uint8_t)(uid[3] ^ 0x40)};
            CHECK(!accept(data, other, (uint8_t)nonce));
            if (ELRS_VERSION > 3)
                for (unsigned n = 0; n < 256; n++) CHECK(accept(data, uid, (uint8_t)n) == (n == nonce));
            counts[0]++;
        } else if (sscanf(line, "sync %u %u %u %u %599s", &a, &nonce, &b, &c, text) == 5) {
            elrs_sync_t sync = {0};
            unhex(text, data, 8);
            CHECK(elrs_check(data, uid, HOP) == 0);
            CHECK(elrs_sync(data, uid, &sync));
            CHECK(sync.index == a && sync.nonce == nonce && sync.denominator == b && sync.hybrid == (c != 0));
            damage(data, uid, (uint8_t)nonce);
            const uint8_t other[4] = {uid[0], uid[1], (uint8_t)(uid[2] ^ 1), uid[3]};
            CHECK(!elrs_sync(data, other, &sync));
            counts[1]++;
        } else if (sscanf(line, "stats %u %u %u %d %599s", &nonce, &a, &b, &snr, text) == 5) {
            uint8_t got[8];
            unhex(text, data, 8);
            elrs_link_stats(got, uid, (uint8_t)nonce, a, b, snr);
            CHECK(!memcmp(got, data, 8));
            counts[2]++;
        } else
            CHECK(!"known line");
    }
    fclose(f);
    CHECK(counts[0] && counts[1] && counts[2]);
    printf("version %u: %u RC, %u sync, %u telemetry packets, %u checks, %u failures\n", ELRS_VERSION, counts[0],
           counts[1], counts[2], checks, failures);
    return failures != 0;
}
