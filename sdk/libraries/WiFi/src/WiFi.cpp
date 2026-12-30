/********************************************************************************************************
 * @file    WiFi.cpp
 *
 * @brief   This is the source file for Arduino SDK
 *
 * @author  Platform Group
 * @date    2026
 *
 * @par     Copyright (c) 2026, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
 *
 *          Licensed under the Apache License, Version 2.0 (the "License");
 *          you may not use this file except in compliance with the License.
 *          You may obtain a copy of the License at
 *
 *              http://www.apache.org/licenses/LICENSE-2.0
 *
 *          Unless required by applicable law or agreed to in writing, software
 *          distributed under the License is distributed on an "AS IS" BASIS,
 *          WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *          See the License for the specific language governing permissions and
 *          limitations under the License.
 *
 *******************************************************************************************************/
#include "WiFiCommon.h"
#if PORT_CONFIG_WIFI_SUPPORTED 

extern "C" {
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>
}

// -----------------------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------- Debug ------------------------------------------------------
// -----------------------------------------------------------------------------------------------------------------------

/**
 * Output WiFi settings to an object derived from Print interface (like Serial).
 * @param p Print interface
 */
void WiFiClass::printDiag(Print &p) {
  const char *ssid = port_wifi_sta_get_ssid();
  const char *psk = port_wifi_sta_get_psk();
  const uint8_t *bssid = port_wifi_sta_get_bssid();
  unsigned pskLen = psk ? (unsigned)strlen(psk) : 0;
  uint8_t channel = 0;
  wl_status_t conn = WiFiSTAClass::status();

  /* The station is always available, the AP interface is only started on
   * demand by the configuration page. */
  p.print("Mode: STA");
  if(port_wifi_ap_is_start()) {
    p.print("+AP");
  }
  p.println();

  p.printf("Status: %d\n", (int)conn);

  p.printf("SSID (%u): %s\n", (unsigned)(ssid ? strlen(ssid) : 0), ssid ? ssid : "");

  /* The passphrase itself is not printed, a serial log is easy to share. */
  p.printf("Passphrase (%u): ", pskLen);
  for(unsigned i = 0; i < pskLen; i++) {
    p.print('*');
  }
  p.println();

  if(bssid != NULL) {
    p.printf("BSSID: %02x:%02x:%02x:%02x:%02x:%02x\n",
             (unsigned)bssid[0], (unsigned)bssid[1], (unsigned)bssid[2],
             (unsigned)bssid[3], (unsigned)bssid[4], (unsigned)bssid[5]);
  } else {
    p.println("BSSID: not set");
  }

  if(conn == WL_CONNECTED) {
    /* The channel is only valid once the station is associated. */
    if(port_wifi_get_sta_channel(&channel) && channel != 0) {
      p.printf("Channel: %u\n", (unsigned)channel);
    }
    p.printf("RSSI: %d dBm\n", (int)WiFiSTAClass::RSSI());
    p.printf("IP: %s\n", localIP().toString().c_str());
  }
}

void WiFiClass::enableProv(bool status) {
  prov_enable = status;
}

bool WiFiClass::isProvEnabled() {
  return prov_enable;
}

WiFiClass WiFi;

#endif /* PORT_CONFIG_WIFI_SUPPORTED */
