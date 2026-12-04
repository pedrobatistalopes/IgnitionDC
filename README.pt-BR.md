# IgnitionDC

[English](README.md)

Port para Sega Dreamcast de *Ignition*, jogo de corrida lançado para PC em
1997 pela Unique Development Studios. O IgnitionDC parte da
[reimplementação do Ignition mantida por xesf](https://github.com/xesf/ignition).

> Para gerar uma CDI jogável, use uma cópia própria do *Ignition* para PC.
> A compilação extrai e empacota os arquivos originais no seu computador.

## Recursos

- Corridas renderizadas em 320×240 com saída em 640×480.
- Limite de 30 FPS e contador de FPS na tela.
- Efeitos sonoros estéreo a 22,05 kHz pelo AICA, silenciados durante a pausa.
- Controles do Dreamcast, guia de botões no menu, opção Brasil e saves no VMU.

## Requisitos

No Linux ou WSL2, instale um compilador C nativo, GNU Make, Python 3,
[KallistiOS](https://github.com/KallistiOS/KallistiOS) com o compilador SH-4 e
[mkdcdisc](https://gitlab.com/simulant/mkdcdisc). O port foi compilado com
KallistiOS 2.2.3, SH-ELF GCC 13.2.0 e mkdcdisc 0.0.4.

## Compilação

```bash
git clone https://github.com/pedrobatistalopes/IgnitionDC.git
cd IgnitionDC
source /caminho/para/kos/environ.sh
./build.sh "/caminho/para/Ignition.cue"
```

Mantenha junto ao CUE os arquivos que ele referencia. O script também aceita
um diretório já extraído que contenha `LEVELS/CANADA/CANADA.PIC`. Use
`KOS_BASE` para indicar onde instalou o KallistiOS se ainda não carregou o
ambiente. Se o `mkdcdisc` estiver fora do `PATH`, indique o executável com
`MKDCDISC`.

O arquivo gerado é `build-dreamcast/320x240-fps/ignition-320x240-fps.cdi`.
Abra-o no [Flycast](https://github.com/flyinghead/flycast) ou grave-o em
CD-R para um Dreamcast com suporte a MIL-CD. O
[guia do port](platforms/dreamcast/README.md) descreve as outras opções de compilação.

## Licença

O código-fonte do IgnitionDC está sob a [GNU GPL v3](LICENSE). Os dados
originais do jogo pertencem aos respectivos detentores de direitos.
