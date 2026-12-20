#!/bin/bash
# Configura um tux para a topologia da Exp. 6 (bancada 6).
# Uso (no próprio tux):  sudo bash setup_tux.sh <62|63|64> [rede0] [rede1]
#   rede0 = prefixo da rede do tux63   (por omissão 172.16.60)
#   rede1 = prefixo da rede do tux62   (por omissão 172.16.61)
# Ex. com IPs dados na demo:  sudo bash setup_tux.sh 64 172.16.70 172.16.71
set -e
T=$1; N0=${2:-172.16.60}; N1=${3:-172.16.61}
[ -n "$T" ] || { echo "uso: $0 <62|63|64> [rede0] [rede1]"; exit 1; }
flush() { ip addr flush dev "$1"; ip link set "$1" up; }
case $T in
63)
  flush if_e1; ip addr add $N0.1/24 dev if_e1
  ip route replace default via $N0.254 dev if_e1 ;;
64)
  flush if_e1; ip addr add $N0.254/24 dev if_e1
  flush if_e2; ip addr add $N1.253/24 dev if_e2
  sysctl -w net.ipv4.ip_forward=1 net.ipv4.icmp_echo_ignore_broadcasts=0
  iptables -P FORWARD ACCEPT; iptables -F FORWARD
  ip route replace default via $N1.254 dev if_e2 ;;
62)
  flush if_e1; ip addr add $N1.1/24 dev if_e1
  ip route replace $N0.0/24 via $N1.253 dev if_e1
  ip route replace default via $N1.254 dev if_e1 ;;
*) echo "tux inválido: $T"; exit 1 ;;
esac
# A rota default da rede de gestão (if_mng) é retirada para o tráfego sair pela rede do lab.
# O SSH continua a funcionar a partir de endereços 10.x (rede da FEUP), porque 10.0.0.0/8 fica via if_mng.
ip route replace 10.0.0.0/8 via 10.227.20.254 dev if_mng
ip route del default via 10.227.20.254 dev if_mng 2>/dev/null || true
echo; ip -br addr | grep if_; echo; ip route
