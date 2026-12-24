#pragma once
#include <WiFiUdp.h>
#include "CRSFParser.h"

// CRWF v1, little endian. Only the current IP/port/token can renew a lease.
class CrwfReceiver {
  WiFiUDP udp;
  IPAddress peer;
  uint16_t port = 0;
  uint32_t previous = 0;
  uint32_t token = 0, seq = 0, tx = 0, seen = 0;
  bool ready = false, armed = false;
  static uint32_t read32(const uint8_t* p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
  }
  void release() {
    previous = token;
    token = 0;
    ready = armed = false;
  }

public:
  CRSFParser rc;
  bool begin() { return udp.begin(8888); }
  bool poll(uint32_t now) {
    if (token && now - seen >= FAILSAFE_TIMEOUT_MS) release();
    uint8_t b[42];
    const int n = udp.parsePacket();
    if (n <= 0) return false;
    if (n != 42 && n != 16) { udp.clear(); return false; }
    const IPAddress ip = udp.remoteIP();
    const uint16_t src = udp.remotePort();
    if (udp.read(b, n) != n || memcmp(b,"CRWF",4) || b[4]!=1 || b[6] || b[7]) return false;
    const uint32_t id = read32(b+8), next = read32(b+12);
    if (!id || (token && (id!=token || ip!=peer || port!=src || int32_t(next-seq)<=0))) return false;
    if (n==16 && b[5]==2 && token) { release(); return true; }
    if (n!=42 || b[5]!=1 || (b[16]!=0xc8 && b[16]!=0xea) ||
        b[17]!=24 || b[18]!=0x16 || CRSFParser::crc8(b+18,23)!=b[41]) return false;
    if (!token) {
      if (id==previous && int32_t(next-seq)<=0) return false;
      peer=ip;
      port=src;
      token=id;

    }
    seq=next;
    seen=now;
    rc.unpackChannels(b+19);
    const int gas = CRSFParser::crsfToUs(rc.channels[CH_THROTTLE]);
    const int arm = CRSFParser::crsfToUs(rc.channels[CH_ARM_INDEX]);
    const bool neutral = abs(gas-1500)<=40;
    if (arm <= 1300) {
      armed=false;
      ready=neutral;
    } else if (arm >= 1700) {
      if (!armed) armed=ready && neutral;
      ready=false;
    } else {
      armed=false;
      ready=ready && neutral;
    }
    return true;
  }
  bool enabled() const { return token && armed; }
  void write(const uint8_t* frame, size_t n) {
    if (!token || n>64) return;
    uint8_t b[80]={'C','R','W','F',1,3,0,0};
    memcpy(b+8,&token,4);
    memcpy(b+12,&tx,4);
    ++tx;
    memcpy(b+16,frame,n);
    if (udp.beginPacket(peer,port)) {
      udp.write(b,16+n);
      udp.endPacket();
    }
  }
  void loop() {}
};
