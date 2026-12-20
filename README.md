# Cliente FTP e configuração de uma rede de computadores

Projeto do Lab 2 de **Redes de Computadores** (L.EIC, FEUP, 2026/2027), feito em grupo por **Diogo Coelho** e **Miguel Ribeiro**.

O projeto tem duas partes: uma aplicação em C que descarrega ficheiros por FTP e a configuração, em laboratório, de uma rede com duas sub-redes, um router Linux, um router MikroTik com NAT e DNS. No fim, a aplicação corre nessa rede e o seu tráfego TCP é analisado no Wireshark.

**Tecnologias:** C, sockets TCP/IP (POSIX), FTP (RFC 959), URLs (RFC 1738), Linux (`ip`, `iptables`, `sysctl`), MikroTik RouterOS, Wireshark, Bash.

📄 [Relatório completo (PDF)](lab2/Relatorio_Lab2.pdf)

> **In English:** an FTP client written in C (RFC 959/1738, passive mode, two TCP connections) and the hands-on setup of a routed network: two subnets on bridges of a MikroTik switch, a Linux PC acting as a router, a MikroTik router with NAT, and DNS. Every step was analysed with Wireshark (ARP, ICMP, ICMP Redirect, NAT, DNS and TCP congestion control).

---

## Parte 1: aplicação `download`

Cliente FTP mínimo num único ficheiro C ([`lab2/download.c`](lab2/download.c)) que descarrega um ficheiro a partir de um URL:

```
./download ftp://[<user>:<password>@]<host>/<url-path>
```

1. **parse**: separa o URL em utilizador, password, host e caminho.
2. **dns**: resolve o nome do host (`gethostbyname`).
3. **connect**: abre a ligação TCP de **controlo** na porta 21.
4. **login**: `USER`/`PASS` (anónimo se o URL não tiver credenciais).
5. **pasv**: `TYPE I` e modo passivo (`PASV`); a porta de dados sai da resposta 227.
6. **retr**: abre a ligação TCP de **dados** e pede o ficheiro com `RETR`.
7. **transfer**: grava o ficheiro na pasta atual e espera pelo `226`.

Se alguma fase falhar, o programa diz qual e porquê (p. ex. `ERRO na fase [login]: ...`) e termina com código 1.

### Compilar e correr

```bash
cd lab2
make
./download ftp://ftp.up.pt/pub/gnu/emacs/elisp-manual-21-2.8.tar.gz
./download ftp://demo:password@test.rebex.net/readme.txt
```

## Parte 2: configuração da rede (experiências 1 a 6)

Montámos a rede passo a passo, cada experiência sobre a anterior, até à topologia final:

![Topologia final da rede](docs/figuras/lab2_topologia.png)

| Exp. | Tema | O que analisámos |
|---|---|---|
| 1 | Configurar uma rede IP | ARP, ICMP, endereços MAC e IP |
| 2 | Duas bridges no switch | Separação de domínios de broadcast |
| 3 | PC Linux como router | Encaminhamento IP e ARP em cada salto |
| 4 | Router MikroTik e NAT | ICMP Redirect, tradução de endereços |
| 5 | DNS | Consultas e respostas DNS |
| 6 | Ligações TCP com a aplicação | As duas ligações do FTP, ARQ do TCP (Dup ACKs, SACK, fast retransmission), débito estável de cerca de 510 Mbit/s e partilha da capacidade entre duas ligações |

Os scripts em [`lab2/rede/`](lab2/rede) reproduzem a configuração final:

- `setup_tux.sh`: configura cada PC (endereços, rotas e `ip_forward` no router Linux);
- `mikrotik.sh`: gera os comandos RouterOS para o switch (bridges) e para o router (rotas e NAT);
- `teste.sh`: verifica a conectividade até ao servidor FTP e à Internet.

Os comandos completos, as capturas e as respostas às questões do guião estão no [relatório](lab2/Relatorio_Lab2.pdf).

## Estrutura

```
lab2/
  download.c          cliente FTP
  Makefile
  rede/               scripts de configuração dos PCs e dos equipamentos MikroTik
  Relatorio_Lab2.pdf
docs/figuras/         figuras deste README
```

## Autores

- Diogo Coelho
- Miguel Ribeiro ([@migogo123](https://github.com/migogo123))
