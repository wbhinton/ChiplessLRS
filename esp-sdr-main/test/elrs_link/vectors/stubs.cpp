#include "OTA.h"
#include "logging.h"
#include "options.h"
firmware_options_t firmwareOptions;
#if V == 3
#include "CRSF.h"
#include "common.h"
Stream *TxBackpack;
elrsLinkStatistics_t CRSF::LinkStatistics;
void CRSF::updateUplinkPower(uint8_t) {}
extern uint8_t UID[6];
uint32_t uidMacSeedGet() { /* as in common.cpp */
    return ((uint32_t)UID[2] << 24) + ((uint32_t)UID[3] << 16) + ((uint32_t)UID[4] << 8) + (UID[5]^OTA_VERSION_ID);
}
#else
Stream *BackpackOrLogStrm;
const char version[] = "4.1.0";
#endif
