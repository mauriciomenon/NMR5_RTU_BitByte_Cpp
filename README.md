# NMR5 RTU BitByte (C++)

Ferramenta de apoio ao SCADA NMR5: converte BITBYT <-> PNTNO, calcula pontos analogicos (Raw Counts,
BIAS/SCALE, INT16/HEX16) e mostra as tabelas de localizacao das UTRs, de cores dos cabos e de canais e
protocolos das UTRs. Feita em C++20 com Qt 6 (QML). E um dos cinco apps NMR5 (Web, Python, Java, C++ e
Rust): mesmo calculo, mesmos textos e mesmo Guia NMR5. Os apps Java (`NMR5_RTU_BitByte_Java`) e Python
(`NMR5_RTU_BitByte_Python`) tem as mesmas telas e os mesmos resultados.

Versao atual: `1.6.0`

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
| Windows 11 amd64 | `pwsh -NoProfile -File .\build_w11_amd64.ps1` | `dist\w11\amd64\`: `.exe` unico, `.zip`, instalador | 2026-11-24, 2 min 56 s |
| Windows 11 arm64 | `pwsh -NoProfile -File .\build_w11_arm64.ps1` | `dist\w11\arm64\` | so em maquina arm64 |
| Debian 13 amd64 (do Windows, via WSL) | `pwsh -NoProfile -File .\build_debian_amd64_wsl.ps1` | `dist\debian\amd64\` | nao rodado nesta versao |
| Debian 13 amd64 / arm64 | `./build_debian_amd64.sh` / `./build_debian_arm64.sh` | `dist/debian/<arch>/` | nao rodado nesta versao |
| macOS arm64 / amd64 | `./build_macos_arm64.sh` / `./build_macos_amd64.sh` | `dist/macos/<arch>/` | nao testado (sem Mac) |
| Arch amd64 / arm64 | `./build_arch_amd64.sh` / `./build_arch_arm64.sh` | `dist/arch/<arch>/` | nao testado |

Windows precisa do Visual Studio 2026 com C++ e do Qt 6.12.0 em `C:\Qt\6.12.0\msvc2022_64` (ou `$env:QT_ROOT`);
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
| Quer a pasta do app (pendrive, editar CSV) | `nmr5-rtu-bitbyte-cpp-<versao>-w11-amd64.zip` | Extrair tudo e abrir `bin\nmr5-rtu-bitbyte-cpp.exe`. Nao pede administrador. |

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

- Windows 11 de 64 bits (`amd64`); Windows 10 de 64 bits deve funcionar, mas nao foi testado. Sem administrador: exe unico ou zip. Com administrador: instalador.
- Tela: a janela nunca abre maior que a area util da tela. Em telas menores (notebook com escala 125% ou 150%,
  1366x768) a coluna das calculadoras ganha barra de rolagem e as tabelas rolam para o lado.
- Debian 13 com ambiente grafico (X11 ou Wayland).

## Como usar

Menus da janela principal:

| Menu | O que faz |
| --- | --- |
| `NMR5 RTU > Grafico da escala` | Abre o grafico e a tabela de 5 pontos da calculadora analogica (igual ao botao `Grafico`). |
| `NMR5 RTU > Limpar filtros/calculos` | Limpa o conversor BITBYT/PNTNO, volta a calculadora para 4-20 mA unipolar (4 a 20), 0..100, `Medido` 50 e limpa a pesquisa. |
| `Editar` | `Copiar valor`, `Copiar linha`, `Copiar linha com cabecalho` e `Selecionar tudo` da ultima tabela em que se clicou. |
| `Tabelas > Canais e protocolos` | Abre a janela da tabela de canais e protocolos das UTRs. |
| `Configuracoes > Tema` | Escolhe o tema: Gruvbox (padrao), Escuro, Claro, Cinza, Azul, Dracula. Fica gravado para a proxima vez. A bolinha colorida ao lado do botao `Ir` passa para o proximo tema. |
| `Ajuda > Guia NMR5` | Abre o guia dos pontos analogicos e digitais (SDRM, banco e contas do SCADA) numa janela propria; a janela principal continua usavel. |
| `Ajuda > Sobre` | Nome, versao, numero e data do build, funcao, versoes de Qt e C++, autor, licenca e links do GitHub e do GitLab (clicaveis, abrem no navegador). |

### Conversao de Pontos SCADA (BITBYT <-> PNTNO)

Um campo so, `BITBYT (endereco IEC) ou PNTNO (ponto NM)`, com os nomes das colunas do banco (tabela `SOSTAT`) e
do SDRM. Digite o numero e clique em `BITBYT → PNTNO` (o numero digitado e o BITBYT; Enter faz o mesmo) ou em
`PNTNO → BITBYT` (o numero digitado e o PNTNO). `Limpar` limpa. O resultado aparece com rotulo e numero (ex.:
`PNTNO do BITBYT 36086` e `5798`) e pode ser selecionado e copiado; a mensagem, quando ha, fica na linha de baixo.

Ate a 1.4.0 a tela chamava o BITBYT de "PTNO" e o PNTNO de "BitByte"; os numeros sao os mesmos.

Regra da Secao 21 do SDRM (IEC-870-5 nao balanceado). Vale para as UTRs padrao. Nao vale para SEMD1, SEMD3, SEMD4, CAG60 e UTRCLP (numeracao propria: consultar o banco), nem para UTRs pseudo (CCR*, UTRRTC*, UTRDTS*, UTRCMD, UTRDUP, UTRIDB, UTRIBCAL, AGC*, STAUTR: BITBYT = 0). Nas UTRs CD01, ECCANDE (em parte), 765kV-P e 765kV-A os pontos 4WAY usam PNTNO = 4096 + 2 x (BITBYT - 25000). Na faixa de pseudo ponto, SEMD1, SEMD3 e SEMD4 tem pontos reais com BITBYT preenchido: so o banco responde.

Na tela fica uma linha, "Regra do SDRM Secao 21. Para um ponto especifico, o banco e a referencia.", e o `?` ao lado
mostra as excecoes (passar o mouse, focar com Tab ou clicar): "Excecoes: SEMD1, SEMD3, SEMD4, CAG60, UTRCLP, UTRs
pseudo e 4WAY de CD01, ECCANDE e 765kV. Ha pontos divergentes tambem em UTRs padrao (ex.: UTR670-1)."

Faixas aceitas pelo conversor:

| Tipo | BITBYT (endereco IEC) | PNTNO (ponto NM) | Regra |
| --- | --- | --- | --- |
| Analogico | 0-2047 | 0-2047 | PNTNO = BITBYT (so BITBYT → PNTNO) |
| 2WAY sem timestamp | 10000-11023 | 0-2046 | PNTNO = (BITBYT - 10000) x 2 |
| 2WAY com timestamp | 15000-16023 | 2048-4094 | PNTNO = (BITBYT - 15000) x 2 + 2048 |
| 4WAY sem timestamp | 20000-20255 | 4096-4599 | d = BITBYT - 20000; PNTNO = int(d/8) x 16 + d mod 8 + 4096 |
| 4WAY com timestamp | 25000-25255 | 4608-5111 | d = BITBYT - 25000; PNTNO = int(d/8) x 16 + d mod 8 + 4608 |
| LACH sem timestamp | 33000-33255 | 5120-5623 | d = BITBYT - 33000; PNTNO = int(d/8) x 16 + d mod 8 + 5120 |
| LACH com timestamp | 36000-36255 | 5632-6135 | d = BITBYT - 36000; PNTNO = int(d/8) x 16 + d mod 8 + 5632 |
| Pseudo ponto | - | 7000-8192 | PNTNO → BITBYT da 0 |

Com/sem timestamp: nome do bloco no SDRM (o SOETYP do ponto esta no banco).

Na volta (PNTNO → BITBYT), PNTNO impar em 0-4095 e os restos 8 a 15 de cada grupo de 16 dos blocos 4WAY e LACH
nao existem. Mensagens ("Titulo: texto"):

| Caso | Numero | Mensagem |
| --- | --- | --- |
| Entrada nao inteira, negativa ou fora das faixas | `--` | Erro: Entrada invalida ou fora das faixas do SDRM. |
| BITBYT → PNTNO, BITBYT 0-2047 | o mesmo numero | Resultado: Faixa 0-2047: mesmo numero (analogico, SOANLG). |
| PNTNO → BITBYT, PNTNO 0-2046 par | 10000 + PNTNO / 2 | Resultado: Bloco 2WAY sem timestamp (Secao 21). Se for analogico (SOANLG): BITBYT = PNTNO. |
| PNTNO → BITBYT, PNTNO 7000-8192 | 0 | Aviso: Faixa de pseudo ponto: BITBYT 0 nas UTRs padrao. SEMD1, SEMD3 e SEMD4 tem pontos reais aqui. |
| Qualquer outro resultado valido | o numero | nenhuma |

Espacos nas pontas sao ignorados. Ate a 1.4.0 o app so conhecia parte dos blocos 4WAY e LACH (25000-25063,
36000-36063 e 36088-36095) e respondia "Entrada fora dos intervalos validos" para enderecos validos que existem no
banco, como 36086/5798 e 25133/4869. Nenhum resultado que ja era numero mudou.

### Conversao Raw Counts - Bias/Scale (calculadora analogica)

Segue a planilha original "Escala de conversao entre a UTR e o SCADA". Nao ha botao `Calcular`: ao digitar em
qualquer campo os outros sao recalculados na hora, e o que foi digitado nunca e apagado nem reescrito.

1. `Transdutor`: `Tipo (mA)` `0-20`, `4-20` ou `Outro` e `Faixa` `Unipolar` (comeca em 0: corrente de 0 ou
   4 a 20 mA, `INT16` de 0 a 32767) ou `Bipolar` (tem - e +: sempre -20 a +20 mA, tipo 0-20, `INT16` de
   -32768 a 32767). Escolher `Bipolar` passa o tipo para 0-20 e escolher 4-20 volta para `Unipolar`. O tipo
   preenche `Lim. inferior` e `Lim. superior`; limites digitados escolhem o tipo que bate (4 e 20 -> 4-20) ou
   `Outro` (ex.: 1 e 5 mA). No bipolar os limites tem de ser simetricos. `Faixa INT16` mostra os limites.
2. `Escala do equipamento`: `Range inf` e `Range sup` (valor de engenharia nos limites de corrente; no bipolar,
   em -20 e +20 mA) e `BIAS` e `SCALE`. A faixa define a escala e `BIAS`/`SCALE` acompanham, para cadastrar o
   ponto. Enquanto `BIAS` ou `SCALE` e digitado (lidos do banco do SCADA) e a faixa que acompanha, so onde o
   caminho e unico e exato, com o tipo escolhido: 4-20 `max = SCALE`, `min = (4*BIAS + SCALE)/5`; 0-20
   `min = BIAS`, `max = SCALE`; bipolar `min = 2*BIAS - SCALE`, `max = SCALE`. Com tipo `Outro` nao ha inverso
   (o mesmo `BIAS`/`SCALE` serve para varias correntes): aparece o erro e a faixa nao muda.
3. `Valor (UTR → SCADA)`: `Medido` (engenharia), `mA`, `INT16` (-32768 a 32767) e `HEX16` (`0000` a `ffff`,
   com ou sem `0x`; acima de `7fff` e negativa). Qualquer um dos quatro pode ser digitado; os outros seguem.
   Ao mudar a escala ou o transdutor, o ultimo valor digitado fica e os outros sao recalculados.

`BIAS` e `SCALE` sao os do SCADA NMR5, que le o ponto como `eng = BIAS + (SCALE - BIAS) * INT16 / 32767`:
`BIAS` e o valor de engenharia em `INT16` 0 (0 mA) e `SCALE` o valor em `INT16` 32767 (limite superior de
corrente), ou seja, o proprio `Range sup` (desde a 1.6.0 copiado direto; antes era recomposto como
`BIAS` + inclinacao e perdia precisao em faixas extremas: 4-20 mA, -1e16..0.1 dava `SCALE` errado). `SCALE` nao
e a inclinacao. Exemplos: 4-20 mA, 0..100 -> `BIAS` -25, `SCALE` 100; 4-20 mA,
0..80 -> `BIAS` -20, `SCALE` 80; 0-20 mA, 0..100 -> `BIAS` 0, `SCALE` 100; bipolar -100..100 -> `BIAS` 0,
`SCALE` 100.

Contagem como na planilha: corrente positiva `INT(mA/20*32767)`; no bipolar, negativa `ROUNDDOWN(mA/20*32768)`
(-20 mA = -32768) e `INT16` negativo volta como `INT16*20/32768` mA. No unipolar a contagem negativa usa 32767
e e `FORA ESCALA`. `INT16` e `HEX16` de 0 a 32767 dao o valor que o SCADA mostra (formula acima); como a ida
(engenharia -> `INT16`) trunca, a volta difere no maximo 1 contagem (ex.: 4-20 mA, 0..100: 75 -> 26213 ->
74.9977).

A linha de status mostra `<mA> mA | <%> range | <%> raw`. Com corrente fora dos limites do transdutor ou
contagem fora da `Faixa INT16` ela comeca com `FORA ESCALA` e fica em destaque; se a contagem nao cabe em 16
bits, `INT16` e `HEX16` mostram `--`. Decimais com virgula ou ponto (`3,5` ou `3.5`; nao use separador de
milhar). Valores com 6 algarismos significativos. Erros de digitacao aparecem na linha de status (ex.:
`Range inf: valor numerico invalido.`) e nenhum outro campo muda ate o valor ficar valido.

`Grafico` (ou `NMR5 RTU > Grafico da escala`) abre o grafico da planilha: a reta do SCADA (`ENG` x `INT16`,
com mA embaixo), cheia na faixa do transdutor e tracejada fora dela, o valor atual em destaque e a tabela de 5
pontos da planilha (min, 25%, 50%, 75%, max; no bipolar com faixa simetrica: -max, -50%, `BIAS`, +50%, max)
com engenharia, mA, `INT16`, `HEXA` e o valor que o SCADA mostra. Acompanha a calculadora enquanto fica aberto.

### Tabelas

- Janela principal: `Localizacao das UTRs` (66 UTRs, com SEMD1 e SEMD3 no fim; a observacao abaixo dela explica
  o protocolo das UTR506 e UTR506-1) e `Codigo e Cores dos Cabos de UTRs` (documento 6006-DC-7199-E R1).
  As linhas dos grupos Laranja e Violeta da tabela de cabos abrem e fecham os 9 condutores do grupo com um
  clique (ou Enter/Espaco com a linha selecionada).
- `Tabelas > Canais e protocolos`: janela propria com UTR, Logic, canal, canal alternativo, endereco no canal,
  protocolo (IEC 60870-5-101 ou IEC 60870-5-104), tipo do canal, baud, IP e porta, da base SCADA NMR5 de
  2026-07-14.
- Pesquisa: `Pesquisar nas tabelas` (janela principal, vale para UTRs e cabos) e `Pesquisar` (janela de canais)
  filtram enquanto se digita, em todas as colunas, sem diferenciar maiusculas, minusculas e acentos (`forca`
  acha `Força`). `Filtro ativo` mostra o texto; `Limpar` (ou o `x` da janela de canais) volta tudo. Um grupo de
  cabos aparece quando o texto esta em um dos seus condutores.
- Ordenar: clique no titulo da coluna (de novo inverte). Numeros sao ordenados como numeros.
- Selecionar: clique em uma celula; Ctrl+clique soma ou tira uma linha; Shift+clique ou Shift+seta seleciona um
  intervalo; Ctrl+A seleciona tudo. Um clique no botao com o nome da tabela leva o teclado para ela.
- Copiar: clique direito (ou tecla Menu, Shift+F10, ou menu `Editar`): `Copiar valor`, `Copiar linha` (valores
  separados por TAB: colados no Excel, cada um cai numa coluna), `Copiar linha com cabecalho`, `Selecionar
  tudo`. Ctrl+C copia o valor da celula (com varias linhas selecionadas, as linhas); Ctrl+Shift+C copia as
  linhas; duplo clique copia o valor.
- Cada coluna tem a largura do seu maior texto; nada e cortado. Janela estreita: a tabela rola para o lado.

### Tabelas em CSV externo (opcional)

As tres tabelas vem embutidas no programa. Para usar uma versao editada sem recompilar, edite o CSV na pasta do
app; ele tem prioridade sobre a tabela embutida:

| Produto | Pasta dos CSV |
| --- | --- |
| zip | `share\nmr5-rtu\data\` (ja vem com os tres arquivos) |
| instalador | `C:\Program Files\NMR5 RTU BitByte (C++)\share\nmr5-rtu\data\` (editar exige administrador; a reinstalacao sobrescreve) |
| exe unico | nao use: o cache e extraido de novo quando um arquivo muda e a edicao se perde. Use o zip. |

Arquivos: `rtu_rows.csv`, `cable_rows.csv`, `rtu_channel_rows.csv`. UTF-8, separador virgula, mesma primeira
linha (cabecalho) e mesmo numero de colunas do arquivo original; aspas duplas para valores com virgula (ex.:
`"127,6"`). Se o arquivo estiver invalido (cabecalho diferente, linha com colunas a mais ou a menos, vazio) o
app usa a tabela embutida, sem aviso na tela. Feche e abra o app depois de editar.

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
| 1.5.0 (2026-11-17) | Windows 11 Pro 10.0.26300 amd64, Qt 6.12.0, MSVC 19.52: exe unico de release guiado so por UI Automation: BITBYT 36086 -> PNTNO 5798, dica do `?` com as excecoes, temas Claro e Escuro no tamanho padrao e maximizada, `Ajuda > Guia NMR5` aberto sem bloquear a janela principal (conversao feita com o guia aberto). Debian 13 (WSL): build, testes e conferencia do pacote (`LICENSE` e `copyright`); nao aberto em tela. Instalador nao executado (so extraido e conferido). |
| 1.3.1 (2026-11-16) | Windows 11 Pro 10.0.26300 amd64, Qt 6.12.0, MSVC 19.52, tela 1920x1200: exe unico de release aberto de uma pasta com espaco e acento, sem administrador; janela a 100% igual a 1.3.0 e, com escala 140% (equivale a um notebook 1920x1080 a 125%), janela dentro da tela e calculadora com rolagem. Debian 13 (WSL): build, testes e conferencia do pacote; nao aberto em tela. |
| 1.3.0 (2026-11-15) | Mesmo Windows: conversoes PTNO/BitByte nos limites das faixas, calculadora (modo `Medido` e mensagens de erro pela tela; `mA`, `INT16` e `HEX16` pelos testes automaticos), os 6 temas, Sobre, pesquisa, grupos de cabos, copia pelo menu `Editar`, janela de canais, duas aberturas ao mesmo tempo do exe unico. Instalador (2026-11-15): atualizacao a partir da 1.2.0 instalada, app aberto da pasta instalada, desinstalacao removeu pasta, registro e atalho. |
| Runtime | O app leva Qt 6.12.0 e o runtime VC++ 14.52 (Windows) ou Qt 6.8.2 (Debian 13). |

O instalador da 1.3.1 e o mesmo script NSIS da 1.3.0 (so o app dentro mudou); o teste de instalacao com
administrador foi feito na 1.3.0.

## Limitacoes conhecidas

- Executaveis sem assinatura digital (aviso do SmartScreen na primeira vez).
- O instalador pede administrador; sem ele, use o exe unico ou o zip.
- A data do build no `Sobre` e em UTC (um build feito a noite no Brasil aparece com a data do dia seguinte).
- PNTNO -> BITBYT so responde onde a conta e unica: PNTNO de pseudo ponto (7000 a 8192) da sempre BITBYT 0 com
  aviso, e PNTNO impar ou de bloco vazio da erro.
- O conversor nao sabe de qual UTR e o ponto: aplica a regra da Secao 21 do SDRM, que nao vale para todas as
  UTRs (ver o paragrafo "Regra da Secao 21 do SDRM" em Como usar). Os blocos 20000-20255 e 33000-33255 vem so
  do SDRM: nenhum ponto do banco DB4 os usa.
- Engenharia -> `INT16` trunca, entao ida e volta diferem ate 1 contagem. `BIAS`/`SCALE` -> faixa so com tipo
  0-20 ou 4-20 (ou bipolar); com limites digitados (`Outro`) nao ha inverso.
- Nao ha tema "do sistema": o tema e escolhido em `Configuracoes > Tema` (igual nos apps Java e Python).
- CSV externo invalido e ignorado sem aviso (ver acima).
- Debian: gerado e testado sem tela (offscreen) no WSL; macOS, Arch e arm64 nao fazem parte desta release.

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
| Versao do app | 1.6.0 | CMake `PROJECT_VERSION`, tela Sobre, nomes dos pacotes | `scripts/VERSION` | Editar o arquivo e a linha "Versao atual" deste README. O teste `nmr5_version_check` falha se divergirem. |
| Windows | 11 Pro 10.0.26300 amd64 | Build e pacote Windows | sistema | Windows Update. |
| Visual Studio | 2026, versao principal 18 (validado com 18.12.0 Community), carga C++ | Compilador e linker MSVC | `tools/versions.env` chave `W11_VS_MAJOR`, conferido com `vswhere` | Visual Studio Installer. O atalho imprime a linha `winget` se faltar. |
| MSVC | toolset minimo 14.51, o dos runners do GitHub (validado no PC com 14.52.37025, `cl` 19.52.37029) | Compilar app, testes e launcher | `tools/versions.env` chave `W11_MSVC_TOOLSET_MIN` | Visual Studio Installer. |
| Windows SDK | 10.0.28000.0 | Cabecalhos e `rc.exe` | sistema (impresso no log do build) | Visual Studio Installer. |
| Runtime VC++ no pacote | o redist mais novo do Visual Studio do build (hoje 14.52.37029) | DLLs ao lado do `nmr5-rtu-bitbyte-cpp.exe` | `scripts/package_w11.ps1` (pasta mais nova em `VC\Redist\MSVC`) | Acompanha o Visual Studio. |
| Qt (Windows) | 6.12.0 `msvc2022_64` / `msvc2022_arm64` | Bibliotecas Qt, `windeployqt` | `tools/versions.env` chave `W11_QT_VERSION`, pasta em `$env:QT_ROOT` | Instalar o novo kit pelo Qt Online Installer (exige conta Qt, nao da para baixar sozinho) e trocar a versao no manifesto. |
| CMake (Windows) | 4.5.0 | Configurar, build, instalar, `ctest` | `tools/versions.env` chave `W11_CMAKE_VERSION` mais URL e SHA-256 por arquitetura | Trocar versao, URL e SHA-256 (arquivo `cmake-<versao>-SHA-256.txt` da Kitware). |
| Ninja (Windows) | 1.13.2 | Gerador de build | `tools/versions.env` chave `W11_NINJA_VERSION` mais URL e SHA-256 por arquitetura | Trocar versao, URL e SHA-256 (calculado do zip oficial, o projeto nao publica checksum). |
| NSIS (Windows) | 3.12 | Gerar o instalador `-installer.exe` (`tools/installer/nmr5_rtu.nsi`) | `tools/versions.env` chave `W11_NSIS_VERSION` mais URL e SHA-256 (um zip x86 para as duas arquiteturas) | Trocar versao, URL e SHA-256 (calculado do zip oficial do SourceForge, o projeto nao publica SHA-256). |
| PowerShell | Windows PowerShell 5.1 ou PowerShell 7 | Scripts `.ps1` | sistema | Windows Update / `winget upgrade Microsoft.PowerShell`. |
| WSL | Debian 13 (trixie) amd64 | Build e pacote Debian a partir do Windows | sistema | `wsl --update`, `sudo apt full-upgrade`. |
| g++ (Debian) | 14.2.0 | Compilar no Debian | `tools/versions.env` chave `DEBIAN_GXX_VERSION`, pacote apt | Mudar de versao do Debian e atualizar o manifesto. |
| Qt (Debian) | 6.8.2 (`qt6-base-dev`, `qt6-declarative-dev`, `qt6-wayland`, `qml6-module-*`) | Bibliotecas, plugins e modulos QML, copiados para dentro do produto normal | `tools/versions.env` chave `DEBIAN_QT_VERSION` e lista `DEBIAN_BUILD_PACKAGES` | Mudar de versao do Debian e atualizar o manifesto. |
| CMake (Debian) | 3.31.6 | Build e CPack (`.deb`) | `tools/versions.env` chave `DEBIAN_CMAKE_VERSION`, pacote apt | Idem. |
| Ninja (Debian) | 1.12.1 | Gerador de build | `tools/versions.env` chave `DEBIAN_NINJA_VERSION`, pacote apt | Idem. |
| dpkg-dev | o do Debian 13 | `dpkg-shlibdeps` para o `Depends` do `.deb` | apt | `sudo apt upgrade`. |
| Qt (macOS) | 6.12.0 (kit oficial universal arm64 + x86_64) | Bibliotecas Qt, `macdeployqt` | `tools/versions.env` chave `MACOS_QT_VERSION`, pasta em `$QT_ROOT`; alvo minimo macOS 26.0 em `CMakeLists.txt:4` | Trocar a versao no manifesto. No PC: Qt Online Installer (ou Homebrew, sem versao fixa). |
| C++ | C++20 | Padrao da linguagem | `CMakeLists.txt` (`CMAKE_CXX_STANDARD`) | Editar o arquivo. |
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
    launcher `nmr5-rtu-bitbyte-cpp` na raiz, `bin/`, `lib/`, `plugins/`, `qml/` e `share/`.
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
entrada, formatos de imagem basicos), os modulos QML que o
`qmlimportscanner` do Qt encontra nos arquivos `qml/` (estilos Basic e Fusion)
e um `bin/qt.conf`. Nao ha `patchelf`: o launcher `nmr5-rtu-bitbyte-cpp` da raiz ajusta o
`LD_LIBRARY_PATH` so para o app. O script termina com duas conferencias: o
`ldd` so pode resolver bibliotecas de dentro da pasta (ou da lista de base do
sistema) e o app e iniciado em modo offscreen com ambiente limpo para conferir
em `/proc/<pid>/maps` que nenhum Qt do sistema foi carregado.

Na raiz ficam so os atalhos `build_<os>_<arch>.*`, `build_debian_amd64_wsl.ps1` e `clean.*`. Variantes de
desenvolvimento: `scripts/build_<os>.sh` / `scripts\build_w11.ps1` (mesmo build, sem conferir arquitetura nem
arvore limpa; fora do atalho o Sobre mostra `build dev`) e `scripts/variants/build_run_<os>.sh` /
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
  sudo apt install libqt6core6t64 libqt6gui6 libqt6qml6 libqt6quick6 libqt6quickcontrols2-6 \
    qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
    qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtqml-workerscript
  ```

- Os arquivos Qt do Debian nao ficam em `runtimes/`: sao copiados dos pacotes
  apt da maquina de build (versao conferida pelo bootstrap) para dentro do
  produto normal.
- Nada passa de 90 MB, entao nao ha links externos. Versoes, origem, SHA-256 e
  licenca estao em [runtimes/README.md](runtimes/README.md).

## Origem dos dados

| Tabela | Fonte | Verificacao |
|---|---|---|
| Codigo e cores dos cabos de UTRs (`data/cable_rows.csv`, `src/TableData.cpp`) | Documento Itaipu `6006-DC-7199-E R1`, "Tabla de correspondencia para diagramas de interconexiones - cables para TADMIC y SCADA", copia em `docs/6006-DC-7199-E_R1.pdf` | Teste `cableTableMatchesSourceDocument` fixa as linhas agrupadas do documento; em 2026-11-13 o fio do grupo II Laranja foi corrigido de 61-99 para 61-69 |
| Localizacao das UTRs (`data/rtu_rows.csv`, `src/TableData.cpp`) | Configuracao do SCADA NMR5 (UTRs e seus canais/enlaces de comunicacao); nao ha documento publicado | Logic = `RTUNUM` e Link = `PHYADD` conferidos com a base NMR5 de 2026-07-14 nas UTRs IEC 60870-5-101; UTR506 e UTR506-1 usam IEC 60870-5-104 e mantem o Link historico, com observacao abaixo da tabela; SEMD1 e SEMD3 tem so Logic e Link (da base), os demais campos ficam `-` |
| Canais e protocolos das UTRs (`data/rtu_channel_rows.csv`, `src/TableData.cpp`) | Base SCADA NMR5 de 2026-07-14, `RANGER_SORTU` + `RANGER_SOPCP` (copia em `docs/nmr5_db4_2026-07-14/`); gerado por `uv run --no-project python tools/gen_rtu_channel_table.py` | Teste `channelTable` fixa 66 linhas e os valores de UTR501, UTR506, UTR506-1 e SEMD3 |

O CSV e o `TableData.cpp` precisam mudar juntos (o teste `compiledTablesMatchCsv` falha se divergirem). Ao alterar uma tabela, cite a fonte aqui e atualize o teste.

## Requisitos para compilar

### Windows 11

- Visual Studio 2026 (versao 18, `W11_VS_MAJOR` do manifesto; Community ou Build Tools) com a carga
  "Desenvolvimento para desktop com C++": MSVC, Windows 11 SDK. Para arm64,
  tambem as ferramentas MSVC ARM64.
- Qt 6.12.0 pelo Qt Online Installer: kit `MSVC 2022 64-bit` (ou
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
  qt6-base-dev qt6-declarative-dev qt6-wayland \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
  qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtquick-shapes \
  qml6-module-qtqml-workerscript
```

E a lista `DEBIAN_BUILD_PACKAGES` de `tools/versions.env`. O atalho
`build_debian_<arch>.sh` imprime essa mesma linha se faltar algum pacote. Os
pacotes `qt6-wayland` e `qml6-module-*` sao necessarios porque seus arquivos
sao copiados para dentro do produto normal.

O codigo usa `QQmlApplicationEngine::loadFromModule`, que exige Qt 6.5 ou mais
novo; o Qt 6.4 do Debian 12 e do Ubuntu 24.04 nao serve.

### Arch/Artix

```bash
sudo pacman -Syu --needed base-devel cmake ninja qt6-base qt6-declarative
```

### macOS

```bash
xcode-select --install
brew install cmake ninja
```

Qt 6.12.0 pelo Qt Online Installer (kit `macOS`), com a pasta do kit em
`QT_ROOT` antes de rodar o atalho; o `macdeployqt` desse kit copia para dentro
do app os modulos QML que o codigo importa:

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
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\msvc2022_64
cmake --build build
ctest --test-dir build --output-on-failure
```

No Windows o `build\nmr5-rtu-bitbyte-cpp.exe` so abre com `C:\Qt\6.12.0\msvc2022_64\bin`
no `PATH`; para um app que abre sozinho use o atalho de build.

## Validacao local

- `ctest --test-dir build --output-on-failure`: testes QtTest dos calculos e das tabelas
  (`nmr5_calculator_tests`), da janela numa tela pequena (`nmr5_window_tests`, offscreen) e
  `nmr5_version_check` (versao unica em `scripts/VERSION`).
- `./scripts/variants/check_runtime_log_macos.sh`: procura erros comuns no log de inicializacao
  QML (macOS).
- `./scripts/variants/check_visual_smoke_macos.sh`: captura uma imagem da janela para revisao
  visual antes de alterar layout (macOS).
- `nmr5_version_check` tambem confere `tools/versions.env` contra a tabela
  "Ferramentas e versoes" e contra os arquivos de CI.
- CI: `.github/workflows/ci.yml` roda, em um container Debian 13, shellcheck,
  build Release e `ctest`, sem gerar pacote. `.gitlab-ci.yml` (nao executado
  hoje) roda o atalho `build_debian_amd64.sh` inteiro.

## Temas (desenvolvimento)

Os temas ficam em `qml/Theme.qml` (mesmos nomes e ordem nos apps Java, Python e C++). O escolhido fica gravado
em QSettings `NMR5` / `NMR5 RTU`, chave `theme` (no Windows `HKEY_CURRENT_USER\Software\NMR5\NMR5 RTU`).
Novos temas devem alterar somente tokens de cor em `qml/Theme.qml`. Nao use variavel de ambiente, flags de
linha de comando ou ajustes de largura/altura para trocar tema.

O `Sobre` mostra `Versao <x.y.z> - build <N> (<AAAA-MM-DD>)`: N = `git rev-list --count HEAD` e a data UTC do
build oficial, gravados no binario pelo CMake; fora dos atalhos de build aparece `build dev`.

## Conteudo

- `src/AppBackend.*`: facade C++ exposta ao QML para conversao BITBYT/PNTNO e calculo analogico.
- `src/AnalogCalculator.*`: regras analogicas Raw Counts BIAS/SCALE.
- `src/PointCalculator.*`: regras de conversao BITBYT/PNTNO (nomes internos antigos: ptno = BITBYT, bitbyte = PNTNO).
- `src/TableData.*`: dados compilados das tabelas de UTRs, canais/protocolos e cabos.
- `src/InputText.h`: regra de entrada dos campos numericos (espacos Unicode nas pontas, so caracteres ASCII).
- `src/TableProvider.*`: filtro e exposicao das tabelas para QML.
- `src/DisplayMode.*`: no Linux, X11 primeiro e Wayland como reserva, com o aviso "Modo de exibicao".
- `qml/Main.qml`: interface QML com paineis de calculadora e tabelas; janela "Canais e protocolos das UTRs" aberta pelo menu `Tabelas`.
- `tools/gen_rtu_channel_table.py`: gera `data/rtu_channel_rows.csv` a partir de `docs/nmr5_db4_2026-07-14/` e `data/rtu_rows.csv`.
- `qml/DataPanel.qml`, `qml/CopyMenu.qml`: tabela (ordenacao, selecao, grupos) e menu de copia usado no clique direito e no menu `Editar`.
- `qml/ScaleChart.qml`: janela `Grafico da escala` (reta do SCADA e tabela de 5 pontos).
- `qml/Theme.qml`: tokens de cor e selecao interna dos temas da interface.
- `data/*.csv`: tabelas de UTRs, canais/protocolos e cabos, embutidas no executavel; um CSV externo valido na pasta de dados do app tem prioridade (ver `src/TableProvider.cpp`).
- `guia/`: Guia NMR5 (`guia.html` e figuras 1x/2x), conteudo gerado fora deste repo e igual nos cinco apps; copiar sem editar.
- `LICENSE`: texto da GPL v2; `tools/linux/copyright`: arquivo de licenca do `.deb`.
- `CMakeLists.txt`: projeto Qt 6 com QML module, testes e CPack.
- `build_<os>_<arch>.*`: atalhos de build por sistema e arquitetura (os unicos na raiz, com `clean.*`).
- `scripts/variants/`: variantes de desenvolvimento (`build_run_*`) e conferencias do macOS.
- `scripts/VERSION`: versao unica do projeto.
- `scripts/build_<os>.*`, `scripts/package_*`: build, teste e pacote por sistema.
- `scripts/bundle_debian.sh`: monta e confere a pasta do produto normal do Debian (Qt dentro).
- `scripts/lib/`: funcoes comuns dos scripts (bash e PowerShell), incluindo o bootstrap das ferramentas.
- `tools/versions.env`: manifesto unico de versoes, URLs e SHA-256 das ferramentas.
- `tools/sfx/`: launcher do exe unico do Windows e arquivos do `.run` e do bundle do Debian.
- `tools/installer/nmr5_rtu.nsi`: script NSIS do instalador do Windows.
- `tools/windows/version.rc.in`: recurso de versao do exe do Windows (Propriedades > Detalhes), preenchido pelo CMake.
- `tools/icon/`: icone da janela e da barra de tarefas em PNG de 16 a 256 px (`src/AppIcon.h`); o mesmo desenho esta em `tools/sfx/nmr5_rtu.ico` (exe e instalador) e em `tools/linux/nmr5-rtu-bitbyte-cpp.png` (menu do Linux).
- `.github/workflows/ci.yml`: verificacoes leves do GitHub (sem pacote).
- `.github/workflows/publication_check.yml`: checagem de publicacao do GitHub (autoria, credito de IA, arquivos de segredo e caminhos de usuario).
- `runtimes/`: instaladores de runtime.
- `tests/calculator_tests.cpp`: testes QtTest dos calculos principais.
- `tests/window_tests.cpp`: teste QtTest da janela principal numa tela pequena (offscreen).
- `tests/check_version.cmake`: teste de consistencia da versao.
- `layout_baselines/`: snapshots de layouts QML aprovados.
- `TECHNICAL_RISKS.md`, `VALIDATION_MATRIX.md`: riscos conhecidos e o que foi validado.

## Referencias

- Qt CMake command line: https://doc.qt.io/qt-6/cmake-build-on-cmdline.html
- Qt Windows deployment: https://doc.qt.io/qt-6/windows-deployment.html
- Qt macOS deployment: https://doc.qt.io/qt-6/macos-deployment.html
- Apple Command Line Tools: https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/
- Homebrew Qt: https://formulae.brew.sh/formula/qt
- Debian `qt6-declarative-dev`: https://packages.debian.org/stable/qt6-declarative-dev
- Artix `qt6-base`: https://packages.artixlinux.org/packages/world/x86_64/qt6-base/
- Artix `qt6-declarative`: https://packages.artixlinux.org/packages/world/x86_64/qt6-declarative/
- Microsoft winget: https://learn.microsoft.com/windows/package-manager/winget/

## Notas de layout

- O redimensionamento deve preservar a proporcao visual atual entre calculadoras e tabelas.
- As tabelas devem ter sobra para conforto visual, mas colunas nao devem crescer sem necessidade.
- A tabela de localizacao deve reservar espaco suficiente para `Cota [m]` e `Eixo` sem depender de esconder colunas.
- A coluna `Localizacao` deve caber nomes como `Casa de Forca` com pequena reserva, sem consumir espaco excessivo.
- A tabela de cabos inclui `Cor an.`; por isso `Anilha` deve ficar apenas com o conforto necessario para valores como `I`, `II` e `III`.
- Ajustes de largura devem manter a soma total coerente e evitar aumentar a janela inicial como solucao primaria.

## Licenca

Licenca: GPL v2 ou posterior (`GPL-2.0-or-later`), texto em `LICENSE` (vai junto no zip, no exe unico, no
instalador, no `.run` e no `.deb`). Qt e o runtime VC++ que vao dentro dos pacotes seguem as licencas deles.
