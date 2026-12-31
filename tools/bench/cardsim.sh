#!/bin/bash
# cardsim.sh CORE DIR : a simulator for bench.sh with CPU=1, out of CORE, the copy of the core that Masagin's bench.mk made: writes to $01000000 (the card) get clocks of their own, +cardack. In DIR; some minutes. Its path goes into build/sim.path
set -e
cd "$(dirname "$0")/../.."
rsync -a --exclude obj "$1/" "$2"
sed -i -e 's/slowack = 0, snoop_per/slowack = 0, cardack = 0, snoop_per/' -e 's/^\tvoid.(\$value\$plusargs("slowack=%d", slowack));/&\n\tif (!$value$plusargs("cardack=%d", cardack)) cardack = slowack;/' \
  -e "s/w = run ? waits : slowack + /w = run ? waits : (mem_addr[31:24] == 8'h01 ? cardack : slowack) + /" "$2/tb/mem_port_model.sv"
test "$(grep -c cardack "$2/tb/mem_port_model.sv")" = 3
sim=$(DEFS="+define+PIPES=2 +define+FUSE=1" VJ=2 nice -n 19 "$2/tb/build_sim.sh")
mkdir -p build; echo "$sim" > build/sim.path
