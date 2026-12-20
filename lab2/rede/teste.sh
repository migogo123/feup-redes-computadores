#!/bin/bash
# Teste rápido no tux63:  bash teste.sh [rede1]
N1=${1:-172.16.61}
for d in $N1.1 172.16.1.254 ftp.netlab.fe.up.pt google.com; do
  printf '%-22s ' $d; ping -c1 -W2 $d >/dev/null 2>&1 && echo OK || echo FALHA; done
