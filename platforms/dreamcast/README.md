# Ignition para Sega Dreamcast

O port usa KallistiOS 2.2.3 e foi compilado com `sh-elf-gcc` 13.2.0.
Instale o SDK com as ferramentas do KOS (`genromfs` e `bin2c`), um
compilador C para o computador, GNU Make, Python 3 e `mkdcdisc` 0.0.4.

## Compilar a partir do seu CD

Use os arquivos de uma cópia própria do Ignition para PC. A árvore extraída
precisa conter `LEVELS/CANADA/CANADA.PIC` e os demais diretórios do jogo.
Se você tem o CD em formato CUE/BIN, o extrator incluso prepara essa árvore.
Execute na raiz do repositório e ajuste os caminhos para a sua instalação.

```bash
make HOST=linux cd_extract
./cd_extract /caminho/para/Ignition.cue data/Ignition/disc

source ~/Dreamcast/sdk/kos/environ.sh
make -j4 ignition-dc MKDCDISC=/caminho/para/mkdcdisc
```

`DC_DATA=/caminho/para/disc` aponta para uma árvore já extraída. Conserve
localmente os dados do CD, as imagens geradas e os arquivos VMU. A CDI sai em
`build-dreamcast/ignition-dc/ignition-dc.cdi`. O ELF
inclui uma imagem de abertura lida dos seus dados originais.

| Alvo `make` | Raster da corrida | CDI em `build-dreamcast/` |
| --- | --- | --- |
| `dreamcast-640x400-br` | 640×400 | `640x400-br/ignition-640x400-br.cdi` |
| `dreamcast-640x240-br` | 640×240 | `640x240-br/ignition-640x240-br.cdi` |
| `dreamcast-400x250-br` | 400×250 | `400x250-br/ignition-400x250-br.cdi` |
| `dreamcast-320x200-br` | 320×200 | `320x200-br/ignition-320x200-br.cdi` |

Todos os modos apresentam a imagem em 640×480. O modo experimental de
640×240 preserva o campo de visão aproximado de 640×400, usa o HUD menor e
processa 40% menos pixels por quadro. O SH-4 rasteriza a cena em software
e o PVR apresenta o quadro pronto. O SH-4 também mistura o áudio em
software a 44,1 kHz. O AICA reproduz o stream PCM16 estéreo via KOS.

Os alvos BR incluem a opção Brasil na seleção de idioma e o perfil VMU
`IGNITION_BR` na porta detectada pelo jogo. O guia de botões está no menu de
opções, com arte opcional. Para acrescentar imagens próprias ao guia e
LCD da VMU, veja `python3 tools/prepare_dc_assets.py --help`. O build
funciona com o guia em texto e o save VMU quando a arte opcional está ausente.

Abra a CDI diretamente no Flycast. Para reproduzir a configuração de teste,
use RAM de 16 MB, HLE BIOS, dynarec e console serial desativado.
