#include "../../apps/SeoulScroll/PowerStatus.h"
#include <cassert>
int main() {
  PowerStatus p;
  using P = PowerStatus;
  for (int i=72;i<128;++i) {
    p.receive(i,0);
    assert(p.mode==P::Clock);
  }
  p.receive(71,0);
  p.tick(120000);
  assert(p.mode==P::WaitTimeout && p.receive(76,120001)!=76);
  p.receive(71,0);
  p.receive(72,1);
  assert(p.mode==P::ProtocolError);
  p.receive(76,2);
  p.receive(80,3);
  p.receive(80,4);
  assert(p.mode==P::ProtocolError);
  uint32_t t=0xfffffc00;
  p.receive(71,t);
  p.receive(76,t);
  for (int i=0;i<70;++i) {
    t+=250;
    assert(p.receive(80+i%32,t)==80+i%32);
    assert(p.mode==(i<2?P::Wait:P::Ready));
  }
  p.tick(t+1199);
  assert(p.mode==P::Ready);
  p.receive(86,t+1200);
  assert(p.mode==P::LinkLost);
  p.receive(0,t+1500);
  assert(p.mode==P::Clock);
}
