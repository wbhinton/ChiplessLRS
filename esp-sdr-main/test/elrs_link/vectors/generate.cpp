// Prints packets made by the unmodified ExpressLRS sources (OTA.cpp, crc.cpp, random.cpp, FHSS.cpp).
#include <cstdio>
#include <cstring>
#include "OTA.h"
#include "FHSS.h"
#if V == 3
#include "common.h"
uint8_t UID[6]; 
expresslrs_mod_settings_s modset;
expresslrs_mod_settings_s *ExpressLRS_currAirRate_Modparams = &modset;
#endif
extern uint16_t OtaCrcInitializer;
static void hex(const char *n, const uint8_t *d, unsigned k) { printf("%s ", n); while (k--) printf("%02x", *d++); }
int main() {
  const uint8_t uids[3][6] = {{0,0,0x12,0x34,0x56,0x78},{0,0,0xa1,0xb2,0xc3,0xd4},{0,0,0xff,0x01,0x80,0x3f}};
  rngSeed(1);
  uint32_t r = 12345;
  auto rnd = [&]{ r = r * 1103515245u + 12345u; return (r >> 16) & 0x7fff; };
  for (auto &u : uids) {
    memcpy(UID, u, 6);
    printf("version %d\n", V); hex("uid", UID + 2, 4); puts("");
#if V == 3
    modset.FHSShopInterval = 4;
    FHSSrandomiseFHSSsequence(uidMacSeedGet());
#else
    FHSSrandomiseFHSSsequence(OtaGetUidSeed());
#endif
    printf("sync_channel %u\n", (unsigned)sync_channel);
    hex("hops", FHSSsequence, 240); puts("");
    OtaUpdateCrcInitFromUid();
    for (int hybrid = 0; hybrid < 2; hybrid++) {
      const OtaSwitchMode_e mode = hybrid ? smHybridOr16ch : smWideOr8ch;
      OtaUpdateSerializers(mode, OTA4_PACKET_SIZE);
      for (int d = 1; d <= 128; d = d == 1 ? 2 : d * 2)
        for (int n = 0; n < 12; n++) {
          uint32_t ch[16], out[16];
          for (auto &c : ch) c = n % 5 == 0 ? 172 : n % 5 == 1 ? 1811 : n % 5 == 2 ? 992 : 172 + rnd() % 1640;
          WORD_ALIGNED_ATTR OTA_Packet_s p;
          memset(&p, 0, sizeof p); memset(out, 0, sizeof out);
          OtaNonce = rnd() & 255;
#if V == 3
          OtaPackChannelData(&p, ch, rnd() & 1, d);
#else
          OtaPackChannelData(&p, ch, rnd() & 1);
#endif
          OtaGeneratePacketCrc(&p);
#if V == 3
          OtaUnpackChannelData(&p, out, d);
#else
          OtaUnpackChannelData(&p, out);
#endif
          printf("rc %u %d %d ", (unsigned)OtaNonce, d, hybrid); hex("", (uint8_t *)&p, 8);
          for (int i = 0; i < 12; i++) printf(" %u", (unsigned)out[i]);
          puts("");
        }
      for (int ratio = 0; ratio < 8; ratio++) {
        WORD_ALIGNED_ATTR OTA_Packet_s p; memset(&p, 0, sizeof p);
        OtaNonce = rnd() & 255;
        p.std.type = PACKET_TYPE_SYNC;
        p.std.sync.fhssIndex = rnd() % 240; p.std.sync.nonce = OtaNonce;
        p.std.sync.newTlmRatio = ratio; p.std.sync.switchEncMode = mode;
#if V == 3
        p.std.sync.rateIndex = 6; p.std.sync.UID3 = UID[3];
#else
        p.std.sync.rfRateEnum = 27; p.std.sync.geminiMode = ratio & 1;
#endif
        p.std.sync.UID4 = UID[4]; p.std.sync.UID5 = UID[5] ^ (ratio == 3 ? 0x2a : 0);
        OtaGeneratePacketCrc(&p);
        printf("sync %u %u %d %d ", (unsigned)p.std.sync.fhssIndex, (unsigned)OtaNonce, ratio ? 1 << (8 - ratio) : 1, hybrid);
        hex("", (uint8_t *)&p, 8); puts("");
      }
    }
    for (int i = 0; i < 20; i++) {
      WORD_ALIGNED_ATTR OTA_Packet_s p; memset(&p, 0, sizeof p);
      OtaNonce = rnd() & 255;
      const int q = rnd() % 101, w = rnd() & 127, snr = (int)(rnd() % 40) - 20;
#if V == 3
      p.std.type = PACKET_TYPE_TLM; p.std.tlm_dl.type = ELRS_TELEMETRY_TYPE_LINK;
      auto &s = p.std.tlm_dl.ul_link_stats.stats;
#else
      p.std.type = PACKET_TYPE_LINKSTATS;
      auto &s = p.std.data_dl.ul_link_stats.stats;
#endif
      s.uplink_RSSI_1 = s.uplink_RSSI_2 = w; s.modelMatch = 1; s.lq = q; s.SNR = snr * 4;
      OtaGeneratePacketCrc(&p);
      printf("stats %u %d %d %d ", (unsigned)OtaNonce, q, w, snr); hex("", (uint8_t *)&p, 8); puts("");
    }
  }
}
