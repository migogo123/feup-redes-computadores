#!/bin/bash
# Gera os comandos para colar no GTKterm (switch e router) da Exp. 6.
# Uso: bash mikrotik.sh [rede0] [rede1]     (por omissão 172.16.60 172.16.61)
# Portas do switch medidas em 2026-12-08: tux63=ether20, tux64.E1=ether22,
# tux64.E2=ether23, tux62=ether18, RC ether2=ether24. Confirmar com
# /interface bridge host print se os cabos mudarem.
N0=${1:-172.16.60}; N1=${2:-172.16.61}; B0=bridge${N0##*.}; B1=bridge${N1##*.}
cat <<EOS
########## SWITCH ##########
/interface bridge add name=$B0
/interface bridge add name=$B1
/interface bridge port remove [find interface=ether20]
/interface bridge port remove [find interface=ether22]
/interface bridge port remove [find interface=ether23]
/interface bridge port remove [find interface=ether18]
/interface bridge port remove [find interface=ether24]
/interface bridge port add bridge=$B0 interface=ether20
/interface bridge port add bridge=$B0 interface=ether22
/interface bridge port add bridge=$B1 interface=ether23
/interface bridge port add bridge=$B1 interface=ether18
/interface bridge port add bridge=$B1 interface=ether24
/interface bridge port print brief

########## ROUTER (RC) ##########
/ip address add address=172.16.1.69/24 interface=ether1
/ip address add address=$N1.254/24 interface=ether2
/ip route add dst-address=0.0.0.0/0 gateway=172.16.1.254
/ip route add dst-address=$N0.0/24 gateway=$N1.253
/ip firewall nat print
# só se a lista acima estiver vazia:
/ip firewall nat add chain=srcnat action=masquerade out-interface=ether1
EOS
