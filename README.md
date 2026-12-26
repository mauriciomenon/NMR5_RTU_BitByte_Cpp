# NMR5 RTU BitByte (C++)

Ferramenta de apoio ao SCADA NMR5: converte BITBYTE <-> PNTNO, calcula pontos analogicos (BIAS/SCALE,
INT16/HEX16) e mostra as tabelas de localizacao das UTRs, de canais e protocolos e de cores dos cabos. Feita em
C++23 com Qt 6 Widgets. E um dos cinco apps NMR5 (Web, Python, Java, C++ e Rust): mesmo calculo, mesmos textos e
mesmo Guia NMR5. A tela e a estrutura do codigo seguem o app Rust 2.0.0 (`NMR5_RTU_BitByte_Rust`).

Versao atual: `2.0.2`

> Atencao: ate a 1.3.1 o `SCALE` mostrado estava errado sempre que `BIAS` diferente de 0 (ex.: todo ponto
> 4-20 mA). `BIAS` e as conversoes estavam certos. Use a 1.3.2 ou mais nova e confira o `SCALE` dos pontos
> cadastrados com versoes antigas (ver CHANGELOG).

- Codigo e releases: <https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp>
- Espelho GitLab: <https://gitlab.com/mauricio.menon/nmr5_rtu_bitbyte_cpp>

## Build rapido

Na raiz do repo, com tudo commitado (com alteracao nao commitada o comando para e lista os arquivos). Um comando
por sistema: confere as ferramentas, compila, roda os testes, gera os pacotes e so no fim troca a pasta de
produtos.

| Sistema | Comando | Produtos | Ultima conferencia |
|---|---|---|---|
| Windows 11 amd64 | `pwsh -NoProfile -File .\build_w11_amd64.ps1` | `dist\w11\amd64\`: `.exe` unico, `.zip`, instalador | 2026-11-26, 1 min 54 s (2 nucleos) |
| Windows 11 arm64 | `pwsh -NoProfile -File .\build_w11_arm64.ps1` | `dist\w11\arm64\` | so em maquina arm64 |
| Debian 13 amd64 (do Windows, via WSL) | `pwsh -NoProfile -File .\build_debian_amd64_wsl.ps1` | `dist\debian\amd64\` | nao rodado nesta versao |
| Debian 13 amd64 / arm64 | `./build_debian_amd64.sh` / `./build_debian_arm64.sh` | `dist/debian/<arch>/` | nao rodado nesta versao |
| macOS arm64 / amd64 | `./build_macos_arm64.sh` / `./build_macos_amd64.sh` | `dist/macos/<arch>/` | nao testado (sem Mac) |
| Arch amd64 / arm64 | `./build_arch_amd64.sh` / `./build_arch_arm64.sh` | `dist/arch/<arch>/` | nao testado |

Windows precisa do Visual Studio 2026 com C++ e do Qt 6.12.1 em `C:\Qt\6.12.1\msvc2022_64` (ou `$env:QT_ROOT`);
CMake, Ninja e NSIS o comando baixa sozinho para `.tools\`.
Limpar: `pwsh -NoProfile -File .\clean.ps1`. Detalhes: `README-BUILD.txt`.

## Como baixar

Pagina de downloads: <https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp/releases> (a release mais nova fica
no topo; os arquivos estao em "Assets"). `<versao>` abaixo e a versao atual e `<arch>` e `amd64` (PC comum).

### Qual arquivo escolher (Windows 11)

| Situacao | Arquivo | Como usar |
| --- | --- | --- |
| Uso normal, sem ser administrador do PC | `nmr5-rtu-bitbyte-cpp-<versao>-w11-amd64.exe` | Arquivo unico: salvar em qualquer pasta e dar duplo clique. Nao instala nada e nao pede administrador. |
| Quer atalho no menu Iniciar e desinstalador | `nmr5-rtu-bitbyte-cpp-<versao>-w11-amd64-installer.exe` | Instalador: pede administrador, instala em `C:\Program Files\NMR5 RTU BitByte (C++)\`, cria o atalho `NMR5 RTU BitByte (C++)` no menu Iniciar. Atualiza uma versao anterior sozinho. Desinstalar em Configuracoes > Apps. |
| Quer a pasta do app (pendrive) | `nmr5-rtu-bitbyte-cpp-<versao>-w11-amd64.zip` | Extrair tudo e abrir `bin\nmr5-rtu-bitbyte-cpp.exe`. Nao pede administrador. |

Os tres levam tudo o que o app precisa (Qt e runtime VC++); nao e preciso instalar mais nada.

- O exe unico, na primeira vez, extrai o app (cerca de 120 MB) para `%LOCALAPPDATA%\NMR5_RTU_cache` e leva
  alguns segundos para abrir; nas proximas vezes abre direto. Versoes antigas desse cache sao apagadas sozinhas.
  Para liberar o espaco, apague a pasta `NMR5_RTU_cache` (ela volta na proxima execucao).
- Os executaveis nao tem assinatura digital. Se o Windows mostrar "O Windows protegeu o computador", clique em
  `Mais informacoes` > `Executar assim mesmo`.
- Funciona a partir de qualquer pasta, inclusive com espaco ou acento no nome.
- Se o app do zip reclamar de `VCRUNTIME140.dll`, rode o instalador do runtime da pasta `runtimes/` deste
  repositorio (plano B, normalmente nao e preciso).

### Outros sistemas

| Sistema | Arquivo | Como usar |
| --- | --- | --- |
| Debian 13 | `nmr5-rtu-bitbyte-cpp-<versao>-debian-amd64.run` | Arquivo unico com o Qt dentro: `chmod +x` e executar. Extrai uma vez para `~/.cache/nmr5_rtu`. |
| Debian 13 (pasta) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-amd64.zip` | Extrair tudo e executar `./nmr5-rtu-bitbyte-cpp` na raiz da pasta. |
| Debian 13 (apt) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-amd64.deb` | `sudo apt install ./nmr5-rtu-bitbyte-cpp-<versao>-debian-amd64.deb` e depois `nmr5-rtu-bitbyte-cpp` (o apt instala o Qt 6 do sistema). |
| Debian 13 (so o binario) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-amd64-thin` | Usa o Qt 6 do apt (lista em [Runtimes](#runtimes)). |

O `.run` e o `.zip` do Debian foram gerados no Debian 13 e precisam de glibc igual ou mais nova (Debian 13,
Ubuntu 25.04 ou mais novos). Do sistema eles usam so a base de todo desktop (glibc, libstdc++, OpenGL/EGL,
X11/Wayland, fontconfig/freetype). Os scripts de build tambem geram pacotes para macOS, Arch/Artix e arm64,
mas eles nao estao na release (ver [VALIDATION_MATRIX.md](VALIDATION_MATRIX.md)).

## Requisitos

- Windows 11 de 64 bits (`amd64`); Windows 10 de 64 bits deve funcionar, mas nao foi testado. Sem administrador: exe
  unico ou zip. Com administrador: instalador.
- Debian 13 com ambiente grafico (X11 ou Wayland).

## Como usar

A janela tem cinco abas: `Pontos Analogicos`, `Pontos Digitais`, `Localizacao das UTRs`, `Canais e Protocolos` e
`Cabos` (`Ctrl+1` a `Ctrl+5`, ou o menu `Exibir`). Na tela os textos tem acentos e sao os mesmos do app Rust. Com
a janela maximizada o conteudo para em 1240 px de largura e fica centralizado.

### Pontos Analogicos (calculadora BIAS/SCALE)

1. `Transdutor`: `0-20 mA` ou `4-20 mA`. `Faixa`: `Unipolar` ou `Bipolar`. Bipolar e sempre o tipo 0-20 mA em
   -20..+20 mA (escolher Bipolar marca `0-20 mA`; escolher `4-20 mA` volta para Unipolar); o valor minimo e o de
   -20 mA, BIAS o de 0 mA e INT16 vai de -32768 a 32767.
2. `Escala (UTR → SCADA)`: `Valor de ENG minimo`, `Valor de ENG maximo`, `BIAS` e `SCALE` (ENG = unidades de
   engenharia). Digitar minimo e maximo calcula BIAS e SCALE; digitar BIAS e SCALE, como lidos do banco, devolve
   minimo e maximo (4-20 mA: min = (4 x BIAS + SCALE) / 5; 0-20 mA: min = BIAS; Bipolar: min = 2 x BIAS - SCALE;
   max = SCALE).
3. `Valor`: `Valor de ENG`, `Corrente (mA)`, `INT16` (-32768 a 32767) e `HEX16` (0x0000 a 0xffff, com ou sem
   `0x`). Qualquer um dos quatro recalcula os outros tres.
4. Cada campo editado recalcula o resto enquanto se digita, sem apagar o que foi digitado e sem janelas de erro. A
   linha abaixo dos campos mostra "Dentro da escala", "Fora da escala (4-20 mA Unipolar)" ou o motivo de um numero
   invalido ("Valor de ENG invalido.", "Corrente (mA) invalida.", "INT16 fora de -32768 a 32767.", "HEX16 fora de
   0x0000 a 0xffff.", "Minimo igual ao maximo.", "BIAS igual a SCALE.", "Valor de ENG maximo fora de
   -1000000000 a 1000000000.", "Resultado fora da faixa numerica."). Com a escala invalida nao ha tabela nem grafico.
   Aceita virgula ou ponto decimal.
5. Grafico pequeno, ao lado dos campos: a reta do SCADA com os 5 pontos da tabela e o valor calculado, sempre
   atualizado. Embaixo dele, "BIAS: -25   SCALE: 100   (6553, 0)" (INT16 e Valor de ENG calculados).
6. `Tabela`: os pontos 0%, 25%, 50%, 75% e 100% da faixa com Valor de ENG, Corrente (mA), INT16, HEX16 e SCADA (o
   que o SCADA le para aquele INT16), com ate 4 casas decimais. A linha `Atual` e o valor calculado, em negrito, na
   ordem do INT16; quando ele cai num dos cinco pontos a linha vira `Atual (50%)`.
7. `Grafico` (ou `Exibir > Grafico da escala`, `Ctrl+G`): janela com o grafico grande, a faixa, minimo, maximo,
   BIAS, SCALE e o valor calculado (INT16, HEX16 e SCADA). O ponto vermelho pode ser arrastado sobre a reta: anda
   contagem a contagem e atualiza os campos, a tabela e os dois graficos.

INT16 = parte inteira de (corrente / 20) x 32767 (sem arredondar, igual as outras versoes); em Bipolar o lado
negativo usa x 32768 arredondado para zero, como a planilha original. Fora da escala: corrente fora da faixa do
transdutor, ou INT16 digitado fora das contagens da faixa (6553 a 32767 em 4-20 mA, 0 a 32767 em 0-20 mA). Fora de 16
bits o HEX16 mostra `--`.

BIAS e SCALE sao os valores do SCADA NMR5 (tabela RANGER_SOANLG): `eng = BIAS + (SCALE - BIAS) x INT16 / 32767`.
BIAS e o valor de engenharia em INT16 = 0 e SCALE o valor em INT16 = 32767 (fundo de escala, nao a inclinacao).
Exemplo: 4-20 mA, 0..100 -> BIAS -25, SCALE 100. O SCALE e o proprio valor maximo, exato mesmo com faixas extremas
(4-20 mA, -1000000000..0.1 -> SCALE 0.1).

### Pontos Digitais (conversor BITBYTE/PNTNO)

Uma linha por sentido: `BITBYTE → PNTNO` (o numero digitado e o BITBYTE, o endereco IEC) e `PNTNO → BITBYTE` (o
numero digitado e o PNTNO, o ponto NM). Digite o numero e clique em `Converter` (ou Enter); o resultado aparece no
campo ao lado e pode ser selecionado e copiado. A unica mensagem e "Entrada invalida.", ao lado do resultado, para
texto, numero negativo ou fora das faixas. Na tela o campo se chama BITBYTE; a coluna do banco e BITBYT.

Regra da Secao 21 do SDRM (IEC-870-5 nao balanceado). Vale para as UTRs padrao. Nao vale para SEMD1, SEMD3, SEMD4,
CAG60 e UTRCLP (numeracao propria: consultar o banco), nem para UTRs pseudo (CCR*, UTRRTC*, UTRDTS*, UTRCMD, UTRDUP,
UTRIDB, UTRIBCAL, AGC*, STAUTR: BITBYT = 0). Nas UTRs CD01, ECCANDE (em parte), 765kV-P e 765kV-A os pontos 4WAY
usam PNTNO = 4096 + 2 x (BITBYT - 25000). Na faixa de pseudoponto, SEMD1, SEMD3 e SEMD4 tem pontos reais com BITBYT
preenchido: so o banco responde. No fim da aba, `Referencia` traz a fonte e a lista das excecoes.

`Faixas definidas`, com d = BITBYTE - S_F (S_F e o inicio da faixa do bloco) e div/mod = quociente e resto da
divisao inteira:

| Tipo | S_F | BITBYTE | PNTNO | Equacao |
| --- | --- | --- | --- | --- |
| Analogico | | 0-2047 | 0-2047 | PNTNO = BITBYTE |
| 2WAY sem timestamp | 10000 | 10000-11023 | 0-2046 | PNTNO = 2·d |
| 2WAY com timestamp | 15000 | 15000-16023 | 2048-4094 | PNTNO = 2048 + 2·d |
| 4WAY sem timestamp | 20000 | 20000-20255 | 4096-4599 | PNTNO = 4096 + 16·(d div 8) + (d mod 8) |
| 4WAY com timestamp | 25000 | 25000-25255 | 4608-5111 | PNTNO = 4608 + 16·(d div 8) + (d mod 8) |
| LACH sem timestamp | 33000 | 33000-33255 | 5120-5623 | PNTNO = 5120 + 16·(d div 8) + (d mod 8) |
| LACH com timestamp | 36000 | 36000-36255 | 5632-6135 | PNTNO = 5632 + 16·(d div 8) + (d mod 8) |
| Pseudoponto | | - | 7000-8192 | PNTNO → BITBYTE e 0 |

Na volta (PNTNO → BITBYTE), PNTNO impar em 0-4095 e os restos 8 a 15 de cada grupo de 16 dos blocos 4WAY e LACH
nao existem ("Entrada invalida."); PNTNO 0-2046 par e lido como 2WAY sem timestamp.

### Tabelas e busca

- `Localizacao das UTRs` (66 linhas: 64 UTRs, `SEMD1` e `SEMD3`): UTR, SOM, Logic, Link, localizacao, unidade,
  cota e eixo. O SOM tem tres digitos em cada numero (A001R001).
- `Canais e Protocolos`: canal, canal alternativo, endereco no canal, protocolo, tipo do canal e baud de cada UTR.
  IP e porta das UTRs IEC 60870-5-104 (UTR506 e UTR506-1, marcadas com `*`) aparecem na dica da linha e em
  `Copiar IP e porta` do clique direito.
- `Cabos`, `Codigo e Cores dos Cabos de UTRs (6006-DC-7199-E R1)`: um quadradinho da cor ao lado de cada nome; as
  linhas Laranja e Violeta sao grupos, e um clique na linha (ou Enter/Espaco nela) abre e fecha os 9 condutores.
- As linhas ficam na ordem dos dados; clique no titulo de uma coluna para ordenar (numeros em ordem numerica).
  As colunas tem a mesma largura e nenhuma fica cortada.
- Busca: so a aba `Localizacao das UTRs` tem o campo `Buscar na tabela`, que filtra a tabela enquanto se digita,
  por qualquer coluna, sem diferenciar maiusculas nem acentos (`forca` acha `Casa de Força`). Aparece "Filtro
  ativo"; o `x` do campo limpa. `Ir` (ou Enter) marca as celulas encontradas pela cor do texto.
- Copiar: clique direito numa celula > `Copiar valor`, `Copiar linha` ou `Copiar tabela` (cabecalho e linhas na
  tela); clique direito no cabecalho > `Copiar cabecalho` ou `Copiar tabela`. Duplo clique copia a celula. Os
  valores vao separados por TAB (colam no Excel uma coluna por valor). Vale tambem para a tabela da calculadora e
  a das faixas. As tabelas sao os arquivos de `data/` embutidos no app: uma fonte so, sem arquivo lido de outra
  pasta.

### Menus

- `Arquivo > Limpar filtros/calculos`: limpa o conversor, a calculadora (volta a 4-20 mA, 0..100, valor 0), a
  busca e as selecoes. `Arquivo > Sair` (`Ctrl+Q`).
- `Editar`: `Copiar` (`Ctrl+C`: o texto do campo em foco, senao as celulas selecionadas, ou a tabela inteira depois
  de `Selecionar tudo`, ou as celulas marcadas por `Ir`), `Copiar tabela` (`Ctrl+Shift+C`, a tabela da aba aberta)
  e `Selecionar tudo` (`Ctrl+A`: o texto do campo em foco, senao a tabela da aba).
- `Exibir`: as cinco abas (`Ctrl+1` a `Ctrl+5`) e `Grafico da escala` (`Ctrl+G`).
- `Configuracoes > Tema`: Gruvbox, Escuro, Claro, Cinza, Azul, Dracula e Rust (as cores do app Rust, padrao da
  primeira execucao). O tema fica gravado em `%APPDATA%\NMR5\nmr5-rtu-bitbyte-cpp.ini` (Windows) ou
  `~/.config/NMR5/nmr5-rtu-bitbyte-cpp.ini` (Linux) e volta na proxima vez. O quadradinho colorido a direita das
  abas tambem troca o tema.
- `Ajuda > Guia NMR5` (`F1`): janela propria, nao modal, com o guia de pontos analogicos e digitais do SCADA NMR5
  (mesmo texto nos 5 apps, pasta `guia/`). `Ajuda > Guia no navegador`, ou o botao `Abrir no navegador` no alto da
  janela do guia, abre o mesmo guia no navegador padrao (copia em `%LOCALAPPDATA%\NMR5\guia\`).
- `Ajuda > Sobre`: nome, versao, commit e data do build ("dev" fora do build oficial), funcao, C++, compilador e
  Qt, autor, licenca e os links clicaveis do GitHub e do GitLab. O titulo da janela principal e curto
  (`NMR5 RTU BitByte 2.0.2 - C++`); as outras terminam em `- NMR5 RTU BitByte` (`Sobre - NMR5 RTU BitByte`). O
  nome do pacote e da pasta de instalacao continua `NMR5 RTU BitByte (C++)`.

Erros e avisos que o exe (sem console) perderia vao para `%LOCALAPPDATA%\NMR5\nmr5-rtu-bitbyte-cpp-erro.log`
(Linux: `~/.local/state/nmr5/`).

## Linux: X11 e Wayland

O programa abre em X11 sempre que houver servidor X (`DISPLAY`), inclusive num desktop Wayland (via XWayland).
Sem servidor X, ou sem uma biblioteca X11 que o pacote nao leva, usa Wayland como reserva e mostra na abertura o
aviso "Modo de exibicao" com a causa e o comando de instalacao da distro (o mesmo texto vai para o terminal). Sem
X11 e sem Wayland: mensagem no terminal e saida com codigo 2.

Para escolher o modo: `QT_QPA_PLATFORM=xcb` ou `QT_QPA_PLATFORM=wayland` (sem aviso).

| Distro | Bibliotecas X11 do programa | Servidor X num desktop Wayland |
|---|---|---|
| Debian / Ubuntu | `sudo apt install libxcb1 libx11-6 libx11-xcb1 libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 libxcb-util1 libxcb-randr0 libxcb-render0 libxcb-shape0 libxcb-shm0 libxcb-sync1 libxcb-xfixes0 libxcb-xkb1` | `sudo apt install xwayland` |
| Fedora / RHEL | `sudo dnf install libxcb libX11 libX11-xcb libxkbcommon-x11 xcb-util-cursor xcb-util-wm xcb-util-image xcb-util-keysyms xcb-util-renderutil xcb-util` | `sudo dnf install xorg-x11-server-Xwayland` |
| Arch | `sudo pacman -S libxcb libx11 libxkbcommon-x11 xcb-util-cursor xcb-util-wm xcb-util-image xcb-util-keysyms xcb-util-renderutil xcb-util` | `sudo pacman -S xorg-xwayland` |
| openSUSE | `sudo zypper install libxcb1 libX11-6 libX11-xcb1 libxkbcommon-x11-0 libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-render-util0 libxcb-util1 libxcb-randr0 libxcb-render0 libxcb-shape0 libxcb-shm0 libxcb-sync1 libxcb-xfixes0 libxcb-xkb1` | `sudo zypper install xwayland` |

O `.deb` ja instala as bibliotecas. O `.zip` e o `.run` levam parte delas em `lib/`; `libxcb`, `libX11`,
`libX11-xcb` e `libxcb-randr/shm/sync/xfixes` vem sempre do sistema. O aviso nomeia so as que faltam.

## Versoes testadas

| Item | Testado |
| --- | --- |
| 2.0.0 (2026-11-26) | Windows 11 Pro 10.0.26300 amd64, Qt 6.12.1, MSVC 19.52: build oficial com os 10 testes passando (um QtTest por modulo de `src/core`, a janela offscreen e a versao). Exe unico capturado por PrintWindow (cliente 1060 x 760) ao lado do app Rust 2.0.0: as cinco abas, `Editar` e `Configuracoes > Tema` abertos, clique direito numa celula, conversor com resultado e com erro, busca com `Ir`, `Grafico da escala`, `Sobre`, `Guia NMR5` e `Editar` nos 7 temas; linhas a 0-2 px das do app Rust. Varredura de dados pessoais do zip, do exe unico e do instalador extraidos: nenhum caminho de usuario. Debian, macOS, Arch e arm64 nao rodados nesta versao. Instalador nao executado. |
| 1.5.0 (2026-11-17) | Windows 11 Pro 10.0.26300 amd64, Qt 6.12.0, MSVC 19.52: exe unico de release guiado so por UI Automation: BITBYT 36086 -> PNTNO 5798, dica do `?` com as excecoes, temas Claro e Escuro no tamanho padrao e maximizada, `Ajuda > Guia NMR5` aberto sem bloquear a janela principal (conversao feita com o guia aberto). Debian 13 (WSL): build, testes e conferencia do pacote (`LICENSE` e `copyright`); nao aberto em tela. Instalador nao executado (so extraido e conferido). |
| 1.3.1 (2026-11-16) | Windows 11 Pro 10.0.26300 amd64, Qt 6.12.0, MSVC 19.52, tela 1920x1200: exe unico de release aberto de uma pasta com espaco e acento, sem administrador; janela a 100% igual a 1.3.0 e, com escala 140% (equivale a um notebook 1920x1080 a 125%), janela dentro da tela e calculadora com rolagem. Debian 13 (WSL): build, testes e conferencia do pacote; nao aberto em tela. |
| 1.3.0 (2026-11-15) | Mesmo Windows: conversoes PTNO/BitByte nos limites das faixas, calculadora (modo `Medido` e mensagens de erro pela tela; `mA`, `INT16` e `HEX16` pelos testes automaticos), os 6 temas, Sobre, pesquisa, grupos de cabos, copia pelo menu `Editar`, janela de canais, duas aberturas ao mesmo tempo do exe unico. Instalador (2026-11-15): atualizacao a partir da 1.2.0 instalada, app aberto da pasta instalada, desinstalacao removeu pasta, registro e atalho. |
| Runtime | O app leva Qt 6.12.1 e o runtime VC++ 14.52 (Windows) ou Qt 6.8.2 (Debian 13). |

O instalador da 1.3.1 e o mesmo script NSIS da 1.3.0 (so o app dentro mudou); o teste de instalacao com
administrador foi feito na 1.3.0.

## Limitacoes conhecidas

- Executaveis sem assinatura digital (aviso do SmartScreen na primeira vez).
- O instalador pede administrador; sem ele, use o exe unico ou o zip.
- A data do build no `Sobre` e em UTC (um build feito a noite no Brasil aparece com a data do dia seguinte).
- PNTNO -> BITBYTE so responde onde a conta e unica: PNTNO de pseudoponto (7000 a 8192) da sempre BITBYTE 0, e
  PNTNO impar ou de bloco vazio da "Entrada invalida.".
- O conversor nao sabe de qual UTR e o ponto: aplica a regra da Secao 21 do SDRM, que nao vale para todas as
  UTRs (ver o paragrafo "Regra da Secao 21 do SDRM" em Como usar). Os blocos 20000-20255 e 33000-33255 vem so
  do SDRM: nenhum ponto do banco os usa.
- Engenharia -> `INT16` trunca, entao ida e volta diferem ate 1 contagem.
- Nao ha tema "do sistema": o tema e escolhido em `Configuracoes > Tema` (igual nos outros apps).
- Desinstalar nao apaga o arquivo do tema (`%APPDATA%\NMR5\`), o log de erro e a copia do guia
  (`%LOCALAPPDATA%\NMR5\`) nem o cache do exe unico (`%LOCALAPPDATA%\NMR5_RTU_cache\`); podem ser apagados a mao.
- 2.0.0: so o Windows 11 amd64 foi gerado e conferido; os scripts de Debian, Arch, macOS e arm64 mudaram para Qt
  Widgets sem rodar.

## Gerar o build e limpar

Resumo (detalhes em [README-BUILD.txt](README-BUILD.txt)): na raiz do repositorio, com a arvore commitada,
`powershell -NoProfile -ExecutionPolicy Bypass -File .\build_w11_amd64.ps1` gera em `dist\w11\amd64\` o exe
unico, o instalador e o zip; `pwsh -NoProfile -File .\build_debian_amd64_wsl.ps1` (ou `./build_debian_amd64.sh`
no Debian) gera `dist/debian/amd64/`. `.\clean.ps1` (ou `./clean.sh`) apaga as pastas de trabalho e
`.\clean.ps1 -Dist` tambem os produtos.

Nomes: o app aparece como `NMR5 RTU BitByte (C++)` (Sobre, menu Iniciar, instalador, pasta de instalacao), a
janela mostra `NMR5 RTU BitByte <versao> - C++` (desde a 1.4.0, igual nos apps Java e Python) e todo binario,
pacote e arquivo de release comeca com `nmr5-rtu-bitbyte-cpp`. Ate a 0.2.5 os nomes eram `NMR5 RTU`,
`nmr5_rtu` e `nmr5-rtu`; o instalador do Windows e o `.deb` substituem a instalacao antiga.

Historico: este repositorio foi separado, com historico, da pasta `cpp/` do repositorio
`Hitachi_NMR5_bibyte_java2qt6_port` (hoje `NMR5_RTU_BitByte_Python`) em 2026-11-13 e e independente: todos os
comandos rodam a partir da raiz dele. Remotos: `origin` busca do GitHub e publica no GitHub e no GitLab.

## Para quem compila

As secoes a seguir sao para quem gera o build ou altera o codigo.

## Ferramentas e versoes

Toda versao de ferramenta, URL de download e SHA-256 que o build usa fica em
um unico arquivo: [tools/versions.env](tools/versions.env) (formato
`CHAVE=VALOR`, lido pelos scripts bash e PowerShell). Para trocar uma versao,
edite esse arquivo e a linha correspondente da tabela abaixo. O teste
`nmr5_version_check` falha se a tabela, os arquivos de CI e o manifesto
divergirem. "sistema" significa que vale o que estiver instalado na maquina de
build. Ultima validacao: 2026-11-15.

| Ferramenta | Versao | Usado para | Onde esta fixado | Como atualizar |
| --- | --- | --- | --- | --- |
| Versao do app | 2.0.2 | CMake `PROJECT_VERSION`, tela Sobre, nomes dos pacotes | `scripts/VERSION` | Editar o arquivo e a linha "Versao atual" deste README. O teste `nmr5_version_check` falha se divergirem. |
| Windows | 11 Pro 10.0.26300 amd64 | Build e pacote Windows | sistema | Windows Update. |
| Visual Studio | 2026, versao principal 18 (validado com 18.12.0 Community), carga C++ | Compilador e linker MSVC | `tools/versions.env` chave `W11_VS_MAJOR`, conferido com `vswhere` | Visual Studio Installer. O atalho imprime a linha `winget` se faltar. |
| MSVC | toolset minimo 14.51, o dos runners do GitHub (validado no PC com 14.52.37025, `cl` 19.52.37029) | Compilar app, testes e launcher | `tools/versions.env` chave `W11_MSVC_TOOLSET_MIN` | Visual Studio Installer. |
| Windows SDK | 10.0.28000.0 | Cabecalhos e `rc.exe` | sistema (impresso no log do build) | Visual Studio Installer. |
| Runtime VC++ no pacote | o redist mais novo do Visual Studio do build (hoje 14.52.37029) | DLLs ao lado do `nmr5-rtu-bitbyte-cpp.exe` | `scripts/package_w11.ps1` (pasta mais nova em `VC\Redist\MSVC`) | Acompanha o Visual Studio. |
| Qt (Windows) | 6.12.1 `msvc2022_64` / `msvc2022_arm64` | Bibliotecas Qt, `windeployqt` | `tools/versions.env` chave `W11_QT_VERSION`, pasta em `$env:QT_ROOT` | Instalar o novo kit pelo Qt Online Installer (exige conta Qt, nao da para baixar sozinho) e trocar a versao no manifesto. |
| CMake (Windows) | 4.5.0 | Configurar, build, instalar, `ctest` | `tools/versions.env` chave `W11_CMAKE_VERSION` mais URL e SHA-256 por arquitetura | Trocar versao, URL e SHA-256 (arquivo `cmake-<versao>-SHA-256.txt` da Kitware). |
| Ninja (Windows) | 1.13.2 | Gerador de build | `tools/versions.env` chave `W11_NINJA_VERSION` mais URL e SHA-256 por arquitetura | Trocar versao, URL e SHA-256 (calculado do zip oficial, o projeto nao publica checksum). |
| NSIS (Windows) | 3.12 | Gerar o instalador `-installer.exe` (`tools/installer/nmr5_rtu.nsi`) | `tools/versions.env` chave `W11_NSIS_VERSION` mais URL e SHA-256 (um zip x86 para as duas arquiteturas) | Trocar versao, URL e SHA-256 (calculado do zip oficial do SourceForge, o projeto nao publica SHA-256). |
| PowerShell | Windows PowerShell 5.1 ou PowerShell 7 | Scripts `.ps1` | sistema | Windows Update / `winget upgrade Microsoft.PowerShell`. |
| WSL | Debian 13 (trixie) amd64 | Build e pacote Debian a partir do Windows | sistema | `wsl --update`, `sudo apt full-upgrade`. |
| g++ (Debian) | 14.2.0 | Compilar no Debian | `tools/versions.env` chave `DEBIAN_GXX_VERSION`, pacote apt | Mudar de versao do Debian e atualizar o manifesto. |
| Qt (Debian) | 6.8.2 (`qt6-base-dev`, `qt6-wayland`) | Bibliotecas e plugins, copiados para dentro do produto normal | `tools/versions.env` chave `DEBIAN_QT_VERSION` e lista `DEBIAN_BUILD_PACKAGES` | Mudar de versao do Debian e atualizar o manifesto. |
| CMake (Debian) | 3.31.6 | Build e CPack (`.deb`) | `tools/versions.env` chave `DEBIAN_CMAKE_VERSION`, pacote apt | Idem. |
| Ninja (Debian) | 1.12.1 | Gerador de build | `tools/versions.env` chave `DEBIAN_NINJA_VERSION`, pacote apt | Idem. |
| dpkg-dev | o do Debian 13 | `dpkg-shlibdeps` para o `Depends` do `.deb` | apt | `sudo apt upgrade`. |
| Qt (macOS) | 6.12.0 (kit oficial universal arm64 + x86_64) | Bibliotecas Qt, `macdeployqt` | `tools/versions.env` chave `MACOS_QT_VERSION`, pasta em `$QT_ROOT`; alvo minimo macOS 26.0 em `CMakeLists.txt:4` | Trocar a versao no manifesto. No PC: Qt Online Installer (ou Homebrew, sem versao fixa). |
| C++ | C++23 | Padrao da linguagem | `CMakeLists.txt` (`CMAKE_CXX_STANDARD`) | Editar o arquivo. |
| CI GitHub: runner | ubuntu-26.04 | Hospeda o container Debian do CI | `tools/versions.env` chave `CI_RUNNER_IMAGE` e `.github/workflows/ci.yml` | Editar os dois. |
| CI GitHub e GitLab: container | debian:trixie@sha256:9c6e381421d0f48d1b8133e573f33c185ee16cbf505eda9c4a8a4791b25ea8a6 | Shellcheck, build Release e `ctest` (GitHub); atalho `build_debian_amd64.sh` completo (GitLab) | `tools/versions.env` chave `CI_CONTAINER_IMAGE`, `.github/workflows/ci.yml` e `.gitlab-ci.yml` | Trocar o digest nos tres arquivos. |
| CI GitHub: `actions/checkout` | v7.0.1 `3d3c42e5aac5ba805825da76410c181273ba90b1` | Clonar o repositorio | `.github/workflows/ci.yml` | Trocar SHA e comentario da tag. |
| VC++ Redistributable | 14.52.37029.0 | Instalador reserva em `runtimes/` | `runtimes/README.md` | Baixar de novo e atualizar a tabela. |

Este repositorio nao usa JDK, Gradle, Python, uv, PyInstaller nem Nuitka.

## Build rapido

Um atalho na raiz por sistema e arquitetura leva um clone novo ate todos os
pacotes, sem passo manual. Cada atalho:

1. Confere se a maquina e do sistema e arquitetura do nome (senao sai com
   codigo 2, nao ha build cruzado).
2. Faz o bootstrap das ferramentas (Windows e Debian): resolve cada
   ferramenta do manifesto, confere a versao e imprime caminho e versao de
   tudo que vai usar (o log do build e o registro de procedencia). Se algo
   falta e nao pode ser baixado sozinho, sai com codigo 3 e imprime o comando
   exato para copiar e colar. Nada e alterado fora do processo do script
   (PATH, registro e variaveis globais ficam como estao).
3. Recusa a arvore com alteracoes nao commitadas (codigo 2) e imprime o commit
   usado, para o pacote corresponder exatamente a um commit.
4. Limpa `build/` e `build.stage.*/`, compila em Release, roda os testes, gera
   todos os pacotes numa pasta temporaria e so entao substitui
   `dist/<os>/<arch>/` (uma falha mantem os produtos anteriores). Lista os
   produtos com tamanho.

Qualquer falha encerra com codigo diferente de zero.

| Atalho | Onde rodar | Produtos em |
| --- | --- | --- |
| `build_w11_amd64.ps1` | Windows 11 amd64 | `dist\w11\amd64\` |
| `build_w11_arm64.ps1` | Windows 11 arm64 | `dist\w11\arm64\` |
| `build_debian_amd64.sh` | Debian amd64 (ou WSL Debian) | `dist/debian/amd64/` |
| `build_debian_arm64.sh` | Debian arm64 | `dist/debian/arm64/` |
| `build_arch_amd64.sh` | Arch/Artix amd64 | `dist/arch/amd64/` |
| `build_arch_arm64.sh` | Arch/Artix arm64 | `dist/arch/arm64/` |
| `build_macos_arm64.sh` | macOS arm64 | `dist/macos/arm64/` |
| `build_macos_amd64.sh` | macOS amd64 (Intel) | `dist/macos/amd64/` |

Windows, em um PowerShell comum (nao precisa de Developer PowerShell):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_w11_amd64.ps1
```

Bootstrap no Windows:

- Visual Studio: achado com `vswhere` (versao principal e toolset minimo do
  manifesto), ambiente carregado com `vcvarsall.bat`. Se faltar, o atalho
  imprime a linha `winget install` do Visual Studio com a carga C++.
- Qt: a pasta do kit vem de `$env:QT_ROOT` ou do padrao
  `C:\Qt\<versao>\msvc2022_64`. O `Qt6Core.dll` tem de ser exatamente da versao
  do manifesto. O Qt nao pode ser baixado sem conta Qt, entao, se faltar, o
  atalho imprime os dois comandos do Qt Online Installer.
- CMake, Ninja e NSIS: usados de `.tools\<nome>-<versao>\` dentro do repositorio
  (pasta ignorada pelo git). Na primeira vez sao baixados dos releases
  oficiais, conferidos pelo SHA-256 do manifesto e extraidos ali. Sem rede, o
  atalho aceita a copia de `C:\Qt\Tools` ou do `PATH` somente se a versao for
  exatamente a do manifesto. Um SHA-256 diferente interrompe o build.

Debian (ou `wsl -d Debian` no Windows):

```bash
./build_debian_amd64.sh
```

No WSL, rode num clone no disco do Linux (ex.: `~/src/`), nunca na pasta do
Windows (`/mnt/c/...`, nem por link): todos os scripts de build Linux recusam
essa pasta e saem com codigo 2, porque misturaria `build`/`dist` com o build Windows e o `dpkg-deb`
rejeita as permissoes 777 do disco do Windows.

Bootstrap no Debian: todas as ferramentas vem do apt. O atalho confere os
pacotes de `DEBIAN_BUILD_PACKAGES` e as versoes do manifesto, usa somente
`/usr/bin` (o `PATH` do usuario nao interfere) e, se faltar algo, imprime a
linha `sudo apt install` completa e sai com codigo 3.

Produtos:

- Windows: `nmr5-rtu-bitbyte-cpp-<versao>-w11-<arch>.exe` (arquivo unico),
  `nmr5-rtu-bitbyte-cpp-<versao>-w11-<arch>-installer.exe` (instalador NSIS: Arquivos de
  Programas, atalho no menu Iniciar, desinstalador),
  `nmr5-rtu-bitbyte-cpp-<versao>-w11-<arch>.zip` e a pasta `nmr5-rtu-bitbyte-cpp\` (o conteudo do zip,
  usada por `scripts\variants\build_run_w11.ps1`).
- Debian:
  - `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.run`: produto normal, arquivo unico com o
    Qt dentro.
  - `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.zip`: a mesma pasta do `.run`, com o
    launcher `nmr5-rtu-bitbyte-cpp` na raiz, `bin/`, `lib/`, `plugins/` e `share/`.
  - `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>-thin`: so o binario, usa o Qt do sistema
    (sem RUNPATH: nunca carrega bibliotecas da pasta atual).
  - `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.deb`: variante do gerenciador de pacotes,
    com o Qt do sistema em `Depends`.
- Arch/Artix: `nmr5-rtu-bitbyte-cpp`, `.zip` e `.tar.zst` (tarball com a arvore de
  arquivos, nao um pacote nativo `pacman`).
- macOS: `nmr5-rtu-bitbyte-cpp`, `NMR5 RTU BitByte (C++).app`, `nmr5-rtu-bitbyte-cpp-<versao>-macos-<arch>.zip` e
  `.dmg` (quando `hdiutil` esta
  disponivel).

O produto normal do Debian e montado por `scripts/bundle_debian.sh`: binario,
bibliotecas que o `ldd` aponta (Qt, ICU e dependencias), plugins Qt
(plataformas xcb, wayland e offscreen, integracoes GL do xcb, metodos de
entrada, formatos de imagem basicos) e um `bin/qt.conf`. Nao ha `patchelf`: o launcher `nmr5-rtu-bitbyte-cpp` da raiz ajusta o
`LD_LIBRARY_PATH` so para o app. O script termina com duas conferencias: o
`ldd` so pode resolver bibliotecas de dentro da pasta (ou da lista de base do
sistema) e o app e iniciado em modo offscreen com ambiente limpo para conferir
em `/proc/<pid>/maps` que nenhum Qt do sistema foi carregado.

Na raiz ficam so os atalhos `build_<os>_<arch>.*`, `build_debian_amd64_wsl.ps1` e `clean.*`. Variantes de
desenvolvimento: `scripts/build_<os>.sh` / `scripts\build_w11.ps1` (mesmo build, sem conferir arquitetura nem
arvore limpa; fora do atalho o Sobre mostra `dev`) e `scripts/variants/build_run_<os>.sh` /
`scripts\variants\build_run_w11.ps1` (build e depois abre o app). Eles publicam em `dist/<os>/<arch>/` somente depois de build, testes e pacote
concluidos.

## Release

Regra do repositorio: builds e pacotes sao gerados LOCALMENTE. O GitHub Actions
so roda verificacoes leves e nenhum workflow gera pacote.

1. Em cada maquina alvo, rode o atalho da raiz do SO/arquitetura
   (`build_w11_amd64.ps1`, `build_w11_arm64.ps1`, `build_debian_amd64.sh`,
   `build_debian_arm64.sh`, `build_macos_arm64.sh`, `build_macos_amd64.sh`);
   os produtos ficam em `dist/<os>/<arch>/`. Nao ha build cruzado.
2. Crie e envie a tag `v<versao>` (igual a `scripts/VERSION`) e o release:
   `gh release create v<versao> --notes-file <notas>`; as notas saem da secao
   da versao no `CHANGELOG.md`.
3. Anexe os produtos de cada maquina:
   `gh release upload v<versao> dist/<os>/<arch>/*-<versao>* --clobber` (so os
   produtos; a pasta `nmr5-rtu-bitbyte-cpp` do Windows nao vai).
4. O app do macOS nao e assinado com Developer ID nem notarizado, e os
   executaveis do Windows nao tem assinatura digital.

## Runtimes

O produto normal de cada sistema ja leva o runtime. A pasta
[runtimes/](runtimes/README.md) guarda o que um usuario pode precisar instalar
a mao nos outros casos:

- `runtimes/windows-amd64/vc_redist.x64.exe` e
  `runtimes/windows-arm64/vc_redist.arm64.exe`: Microsoft Visual C++
  Redistributable. So e necessario se o app nao abrir por falta de
  `VCRUNTIME140.dll`/`MSVCP140.dll`. O exe unico e o zip ja levam essas DLLs.
- Debian, produto normal (`.run` e `.zip`): o Qt vai dentro. Do sistema ele usa
  so componentes de base que um desktop ja tem. Em uma instalacao minima, sem
  ambiente grafico, instale:

  ```bash
  sudo apt install libegl1 libglx0 libopengl0 libfontconfig1 libfreetype6 libx11-6 libx11-xcb1 \
    libxcb1 libxcb-glx0 libxcb-randr0 libxcb-shm0 libxcb-sync1 libxcb-xfixes0 \
    libwayland-client0 libwayland-cursor0 libwayland-egl1 zlib1g libexpat1 libstdc++6
  ```

- Debian, `.deb`: nao ha arquivo de runtime, o apt puxa os pacotes Qt 6.
- Debian, `-thin`: precisa dos pacotes Qt 6 do apt:

  ```bash
  sudo apt install libqt6core6t64 libqt6gui6 libqt6widgets6
  ```

- Os arquivos Qt do Debian nao ficam em `runtimes/`: sao copiados dos pacotes
  apt da maquina de build (versao conferida pelo bootstrap) para dentro do
  produto normal.
- Nada passa de 90 MB, entao nao ha links externos. Versoes, origem, SHA-256 e
  licenca estao em [runtimes/README.md](runtimes/README.md).

## Origem dos dados

| Tabela | Fonte | Verificacao |
|---|---|---|
| Codigo e cores dos cabos de UTRs (`data/cable_rows.csv`) | Documento Itaipu `6006-DC-7199-E R1`, "Tabla de correspondencia para diagramas de interconexiones - cables para TADMIC y SCADA", copia em `docs/6006-DC-7199-E_R1.pdf` | Teste `nmr5_data_tests` (`cableGroupsExpandToTheDocumentRows`) fixa as linhas agrupadas do documento; em 2026-11-13 o fio do grupo II Laranja foi corrigido de 61-99 para 61-69 |
| Localizacao das UTRs (`data/rtu_rows.csv`) | Configuracao do SCADA NMR5 (UTRs e seus canais/enlaces de comunicacao); nao ha documento publicado | Logic = `RTUNUM` e Link = `PHYADD` conferidos pelo teste `logicAndLinkAreTheDatabaseRtunumAndPhyadd` com o banco (`docs/banco_scada/RANGER_SORTU.csv`) nas UTRs IEC 60870-5-101; UTR506 e UTR506-1 usam IEC 60870-5-104 e mantem o Link historico, com observacao abaixo da tabela; SEMD1 e SEMD3 tem so Logic e Link (da base), os demais campos ficam `-` |
| Canais e protocolos das UTRs (`data/rtu_channel_rows.csv`) | Banco do SCADA NMR5, `RANGER_SORTU` + `RANGER_SOPCP` (copia em `docs/banco_scada/`); gerado por `uv run --no-project python tools/gen_rtu_channel_table.py` | Teste `channelTableIsTheDatabaseJoin` refaz a juncao do extrato do banco e compara as 66 linhas |

O CSV e a unica copia de cada tabela (embutido no exe). Ao alterar uma tabela, cite a fonte aqui e atualize o teste.

## Requisitos para compilar

### Windows 11

- Visual Studio 2026 (versao 18, `W11_VS_MAJOR` do manifesto; Community ou Build Tools) com a carga
  "Desenvolvimento para desktop com C++": MSVC, Windows 11 SDK. Para arm64,
  tambem as ferramentas MSVC ARM64.
- Qt 6.12.1 pelo Qt Online Installer: kit `MSVC 2022 64-bit` (ou
  `MSVC 2022 ARM64`). CMake e Ninja podem vir do mesmo instalador
  (`C:\Qt\Tools`) ou do `winget`:

```powershell
winget install -e --id Kitware.CMake
winget install -e --id Ninja-build.Ninja
```

### Debian 13

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build dpkg-dev file \
  qt6-base-dev qt6-wayland
```

E a lista `DEBIAN_BUILD_PACKAGES` de `tools/versions.env`. O atalho
`build_debian_<arch>.sh` imprime essa mesma linha se faltar algum pacote. Os
pacote `qt6-wayland` e necessario porque seus plugins sao copiados para dentro do
produto normal.

O codigo usa C++23 (`std::expected`): g++ 14 ou mais novo (Debian 13).

### Arch/Artix

```bash
sudo pacman -Syu --needed base-devel cmake ninja qt6-base
```

### macOS

```bash
xcode-select --install
brew install cmake ninja
```

Qt 6.12.0 pelo Qt Online Installer (kit `macOS`), com a pasta do kit em
`QT_ROOT` antes de rodar o atalho; o `macdeployqt` desse kit copia o Qt para dentro
do app:

```bash
export QT_ROOT="$HOME/Qt/6.12.0/macos"
./build_macos_arm64.sh
```

Sem `QT_ROOT` o atalho usa o Qt que estiver no `PATH` (por exemplo
`brew install qt`, sem versao fixa):

```bash
brew install qt
```

## Build manual para desenvolvimento

Linux e macOS (no macOS use `qt-cmake` ou `$(brew --prefix qt)/bin/qt-cmake`
no lugar do primeiro `cmake`):

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/nmr5-rtu-bitbyte-cpp
```

Windows, em um Developer PowerShell do Visual Studio:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.1\msvc2022_64
cmake --build build
ctest --test-dir build --output-on-failure
```

No Windows o `build\nmr5-rtu-bitbyte-cpp.exe` so abre com `C:\Qt\6.12.1\msvc2022_64\bin`
no `PATH`; para um app que abre sozinho use o atalho de build.

## Validacao local

- `ctest --test-dir build --output-on-failure`: um executavel QtTest por modulo de `src/core` (`nmr5_analog_tests`,
  `nmr5_app_tests`, `nmr5_bitbyte_tests`, `nmr5_data_tests`, `nmr5_display_tests`, `nmr5_layout_tests`,
  `nmr5_search_tests`, `nmr5_theme_tests`), `nmr5_ui_smoke_tests` (janelas na plataforma offscreen) e
  `nmr5_version_check` (versao unica em `scripts/VERSION`).
- Referencias externas dos testes: vetores 6.2/6.3 da auditoria SOSTAT, planilha original (Plan1), banco do SCADA
  (`docs/banco_scada/`: `RANGER_SORTU`, `RANGER_SOPCP`), documento 6006-DC-7199-E e os vetores dos apps Rust e Web.
- `nmr5_version_check` tambem confere `tools/versions.env` contra a tabela "Ferramentas e versoes" e contra os
  arquivos de CI.
- CI: `.github/workflows/ci.yml` roda, em um container Debian 13, shellcheck, build Release e `ctest`, sem gerar
  pacote. `.gitlab-ci.yml` (nao executado hoje) roda o atalho `build_debian_amd64.sh` inteiro.

## Temas (desenvolvimento)

Os 7 temas ficam em `src/core/theme.h` (uma paleta por tema, com os papeis do app Rust: `bg`, `text`, `line`,
`found`...). `resources/style.qss` usa os papeis (`$menu`, `$line`) e `theme::styleSheet()` preenche com o tema da
tela; o que o Qt nao estiliza (graficos, quadradinhos, celulas encontradas, barra de menus) le `theme::palette()` ao
desenhar. O escolhido fica em `%APPDATA%\NMR5\nmr5-rtu-bitbyte-cpp.ini`, chave `theme`. `--theme <chave>` mostra um
tema so nesta execucao (capturas), sem gravar.

O `Sobre` mostra `Versao <x.y.z> - commit <hash> - <AAAA-MM-DD>`: o commit (`git rev-parse HEAD`) e a data UTC do
build oficial, gravados no binario pelo CMake; fora dos atalhos de build aparece `dev`.

## Conteudo

- `src/core/`: logica sem tela (so Qt Core), um modulo por modulo do app Rust: `app` (nomes, versao, log de erro),
  `analog` (calculadora BIAS/SCALE, mensagens num enum), `bitbyte` (conversor BITBYTE/PNTNO e textos da aba),
  `data` (tabelas dos CSV embutidos, copia, ordenacao, grupos de cabos), `search` (busca), `theme` (paletas e
  folha de estilo), `layout` (largura das colunas, rotulos dos eixos) e `display` (Linux: X11 primeiro).
- `src/ui/`: janelas (Qt Widgets): `main_window` (menus, abas, tema), `tabs` (Pontos Analogicos, Pontos Digitais,
  abas de tabela), `table` (tabelas, delegates, busca, copia), `chart` (graficos), `windows` (Sobre, Guia NMR5,
  aviso do Linux), `ui` (medidas e pecas comuns, estilo da barra de menus) e `main.cpp`.
- `resources/style.qss`: folha de estilo unica, preenchida pela paleta do tema.
- `data/*.csv`: tabelas de UTRs, canais/protocolos e cabos, embutidas no executavel (a unica fonte).
- `guia/`: Guia NMR5 (`guia.html` e figuras 1x/2x), conteudo gerado fora deste repo e igual nos cinco apps; copiar
  sem editar.
- `tools/gen_rtu_channel_table.py`: gera `data/rtu_channel_rows.csv` a partir de `docs/banco_scada/` e
  `data/rtu_rows.csv`.
- `docs/banco_scada/`: extrato do banco do SCADA NMR5 usado pelos testes.
- `tests/`: um teste QtTest por modulo de `src/core`, `ui_smoke_tests.cpp` e `check_version.cmake`.
- `LICENSE`: texto da GPL v2; `tools/linux/copyright`: arquivo de licenca do `.deb`.
- `CMakeLists.txt`: projeto Qt 6 (Core, Gui, Widgets), testes e CPack.
- `build_<os>_<arch>.*`: atalhos de build por sistema e arquitetura (os unicos na raiz, com `clean.*`).
- `scripts/variants/`: variantes de desenvolvimento (`build_run_*`) e conferencias do macOS.
- `scripts/VERSION`: versao unica do projeto.
- `scripts/build_<os>.*`, `scripts/package_*`: build, teste e pacote por sistema.
- `scripts/bundle_debian.sh`: monta e confere a pasta do produto normal do Debian (Qt dentro).
- `scripts/lib/`: funcoes comuns dos scripts (bash e PowerShell), incluindo o bootstrap das ferramentas.
- `tools/versions.env`: manifesto unico de versoes, URLs e SHA-256 das ferramentas.
- `tools/sfx/`: launcher do exe unico do Windows e arquivos do `.run` e do bundle do Debian.
- `tools/installer/nmr5_rtu.nsi`: script NSIS do instalador do Windows.
- `tools/windows/version.rc.in`: recurso de versao do exe do Windows (Propriedades > Detalhes), preenchido pelo
  CMake.
- `tools/icon/`: icone da janela e da barra de tarefas em PNG de 16 a 256 px (`src/ui/app_icon.h`); o mesmo
  desenho esta em `tools/sfx/nmr5_rtu.ico` (exe e instalador) e em `tools/linux/nmr5-rtu-bitbyte-cpp.png` (menu do
  Linux).
- `.github/workflows/ci.yml`: verificacoes leves do GitHub (sem pacote).
- `.github/workflows/publication_check.yml`: checagem de publicacao do GitHub (autoria, credito de IA, arquivos de
  segredo e caminhos de usuario).
- `runtimes/`: instaladores de runtime.
- `layout_baselines/`: capturas da interface QML ate a 1.6.0 (sem uso desde a 2.0.0).
- `TECHNICAL_RISKS.md`, `VALIDATION_MATRIX.md`: riscos conhecidos e o que foi validado.

## Referencias

- Qt CMake command line: https://doc.qt.io/qt-6/cmake-build-on-cmdline.html
- Qt Windows deployment: https://doc.qt.io/qt-6/windows-deployment.html
- Qt macOS deployment: https://doc.qt.io/qt-6/macos-deployment.html
- Apple Command Line Tools: https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/
- Homebrew Qt: https://formulae.brew.sh/formula/qt
- Debian `qt6-base-dev`: https://packages.debian.org/stable/qt6-base-dev
- Artix `qt6-base`: https://packages.artixlinux.org/packages/world/x86_64/qt6-base/
- Microsoft winget: https://learn.microsoft.com/windows/package-manager/winget/

## Notas de layout

- Medidas do app Rust 2.0.0: texto de 14 px em linhas de 23 px (notas de 12 px em 19 px), linhas de tabela de 32
  px (30 px na tabela das faixas, 13 px), barra de menus de 28 px e a linha embaixo, menus em blocos de 80 px,
  margem de 16 px e conteudo de no maximo 1240 px (`src/ui/ui.h`).
- Colunas espacadas pelo centro: larguras iguais, e a coluna cujo texto precisa de mais fica com o que precisa
  (`layout::fitWidths`); a largura que cada coluna precisa segue a regra do app Rust (caracteres x 8 + 28,
  cabecalho x 1,1 + 1).
- Toda mudanca de layout se confere por captura nativa do exe empacotado ao lado do app Rust.

## Licenca

Licenca: GPL v2 ou posterior (`GPL-2.0-or-later`), texto em `LICENSE` (vai junto no zip, no exe unico, no
instalador, no `.run` e no `.deb`). Qt e o runtime VC++ que vao dentro dos pacotes seguem as licencas deles.
