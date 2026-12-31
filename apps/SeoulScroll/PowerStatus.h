#pragma once
#include <stdint.h>

struct PowerStatus {
  enum Mode { Clock, Wait, Ready, WaitTimeout, LinkLost, ProtocolError };
  Mode mode = Clock;
  uint32_t last = 0;
  int next = 0;
  void tick(uint32_t now) {
    if (next && now-last >= 1200) {
      mode = LinkLost;
      next = 0;
    } else if (mode == Wait && !next && now-last >= 120000) {
      mode = WaitTimeout;
    }
  }

  int receive(int code, uint32_t now) {
    tick(now);
    if (code == 74) return code; // version
    if (code == 75) return int(mode);
    if (code == 0 || code == 71) {
      mode = code ? Wait : Clock;
      next = 0;
    } else if (code == 76 && (mode == Wait || mode == Ready ||
               mode == LinkLost || mode == ProtocolError)) {
      mode = Wait;
      next = 80;
    } else if (next && code == next) {
      if (code == 82) mode = Ready;
      next = code == 111 ? 80 : code+1;
    } else {
      if (mode == Wait || mode == Ready) mode = ProtocolError;
      next = 0;
      return 1;
    }
    last = now;
    return code;
  }
};
