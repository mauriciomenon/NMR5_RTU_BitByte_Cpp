# Changelog

Formato: secoes por versao, mais recente primeiro. Versao: `scripts/VERSION` (fonte unica).

## 2.0.2 - 2026-12-25

Correcoes de calculo da calculadora de Pontos Analogicos, as mesmas nas cinco versoes (Java, Python, C++, Rust e Web).

### Corrigido
- INT16 saia 1 a menos em alguns valores (0-20 mA, maximo 0,94, ENG 0,94: 32766 em vez de 32767).
- O app recusava numero que ele mesmo escrevia com expoente (`8e-05`, `1e+06`, `-1.38778e-17`): os campos saem com 10
  algarismos, sem expoente, e a sobra de arredondamento vira 0.
- "Dentro da escala" aparecia com BIAS ou SCALE invalido na tela: o erro fica, sem tabela nem grafico, ate a escala valer.
- Editar o BIAS mudava o Valor de ENG maximo digitado (123456,7 virava 123457).
- Valor invalido (ENG `abc`) deixava o ponto anterior no grafico e na legenda.
- INT16 6553 em 4-20 mA (a contagem de ENG no minimo) dizia "Fora da escala".
- A copia da tabela trazia `1.23457e+06`: a tabela e o grafico nao usam mais expoente.
- A celula selecionada na tabela da calculadora apontava para outro ponto quando a linha `Atual` entrava ou saia.
- Cabos: Enter depois de ordenar abria outro grupo.
- `Ctrl+C` com texto da linha de estado selecionado copiava a tabela; agora copia o texto.
- Guia NMR5 abria maior que a tela em 1920x1080 a 150%.
- Linux e FreeBSD: os rotulos `Valor de ENG minimo` e `maximo` saiam cortados com fontes mais largas.
- FreeBSD 15.1: o codigo nao compilava com a libc++ 19 (`std::from_chars` de double).

### Alterado
- Valores aceitos de -1000000000 a 1000000000; fora disso, "Valor de ENG maximo fora de -1000000000 a 1000000000."

## 2.0.1 - 2026-12-25

- Celula selecionada com a cor do tema na janela real do Windows 11. Na 2.0.0 o estilo do sistema ignorava a cor e so
  desenhava uma barra.

## 2.0.0 - 2026-12-25

Interface nova, a mesma do app Rust 2.0.0, em Qt Widgets (era QML).

### Alterado
- Janela em cinco abas: Pontos Analogicos, Pontos Digitais, Localizacao das UTRs, Canais e Protocolos e Cabos
  (`Ctrl+1` a `Ctrl+5`). Menus Arquivo, Editar, Exibir, Configuracoes e Ajuda, nativos (atalhos, teclado, dicas).
  Janela maximizada mantem o desenho: o conteudo para em 1240 px de largura e fica centralizado.
- Textos da tela com acentos e iguais aos do app Rust.
- Pontos Analogicos: transdutor (0-20 mA, 4-20 mA) e faixa (Unipolar, Bipolar) por botoes; oito campos (Valor de
  ENG minimo e maximo, BIAS, SCALE, Valor de ENG, Corrente, INT16 e HEX16) e qualquer um recalcula os outros
  enquanto se digita, sem apagar o que foi digitado. Estado em uma linha: "Dentro da escala" ou "Fora da escala
  (4-20 mA Unipolar)"; erros curtos ("Valor de ENG invalido.", "INT16 fora de -32768 a 32767.", "Minimo igual ao
  maximo.", "Resultado fora da faixa numerica.").
- Grafico pequeno ao lado dos campos, acompanhando o calculo, com a linha "BIAS: -25   SCALE: 100   (6553, 0)".
  `Grafico` (`Ctrl+G`) abre a janela grande, onde o ponto vermelho pode ser arrastado sobre a reta e atualiza
  campos, tabela e os dois graficos. INT16 negativo em Unipolar alarga o eixo.
- Tabela da calculadora: Ponto (0% a 100%), Valor de ENG, Corrente (mA), INT16, HEX16 e SCADA, com ate 4 casas
  decimais; a linha "Atual" entra na ordem do INT16, em negrito.
- Pontos Digitais: uma linha por sentido (BITBYTE → PNTNO e PNTNO → BITBYTE) com campo, `Converter` e resultado;
  so "Entrada invalida." ao lado do resultado. Tabela "Faixas definidas" com a equacao de cada bloco e a
  referencia no fim da aba.
- Tabelas: colunas de mesma largura, numeros e codigos centralizados, uma celula por clique, duplo clique copia a
  celula, ordenar por clique no cabecalho, sem coluna de numero e sem barra de rolagem. Clique direito: Copiar
  valor, Copiar linha, Copiar tabela; no cabecalho, Copiar cabecalho.
- Localizacao das UTRs: SOM com tres digitos em cada numero (A001R001), "Casa de Força"; busca com `Ir` (ou Enter)
  que marca as celulas encontradas pela cor do texto. A busca saiu de Canais e Cabos.
- Canais e Protocolos virou aba. IP e Porta sairam das colunas: dica da linha e "Copiar IP e porta"; UTR506 e
  UTR506-1 tem "*" explicado na nota.
- Cabos: quadradinho da cor ao lado do nome em Cor, P&B e Cor Anilha; grupos Laranja e Violeta abrem e fecham os 9
  condutores por clique, Enter ou Espaco.
- Sete temas (Gruvbox, Escuro, Claro, Cinza, Azul, Dracula e Rust); o padrao e o Rust. Quadradinho a direita das
  abas troca o tema. O tema escolhido fica em `%APPDATA%\NMR5\nmr5-rtu-bitbyte-cpp.ini`.
- Sobre, Guia NMR5 e Grafico em janelas proprias, nao modais; titulos terminam em "- NMR5 RTU BitByte". Sobre com
  "Versao 2.0.0 - commit <hash> - <data>" no build oficial. Guia NMR5 com "Abrir no navegador".
- Tabelas lidas so dos CSV embutidos no app. Removido: CSV externo em `data/` ao lado do exe ou na pasta atual e a
  copia das tabelas no codigo.
- Erros e avisos do Qt vao para `%LOCALAPPDATA%\NMR5\nmr5-rtu-bitbyte-cpp-erro.log` (o exe nao tem console).
- Extrato do banco do SCADA em `docs/banco_scada/`.
- Qt 6.12.1 no Windows; C++23.
- Icone novo ("SCADA" sobre "NMR5"; em 16-24 px so "NMR5") no exe, no exe unico, no instalador, no menu do Linux e
  na janela (no Linux a janela nao tinha icone).
- Removido: transdutor "Outro" (limites de corrente digitados); ficam 0-20 mA e 4-20 mA, como no app Rust.
- Celula selecionada com a cor do tema tambem no Windows 11 (o estilo do sistema so desenhava um quadro).
- Tela pequena (1366x768, ou 1920x1080 a 150%): a janela abre dentro da area util e as abas Pontos Analogicos e
  Pontos Digitais rolam, como desde a 1.3.1.
- Valor de ENG maximo com mais de 300 algarismos: a celula sem numero mostra "--" (mostrava "inf").

## 1.6.0 - 2026-11-18

Rodada 3 dos cinco apps NMR5: mesmo calculo, mesmos textos e mesmo Guia NMR5 no Web, Python, Java, C++ e Rust.

### Corrigido
- SCALE agora e o Range sup direto (corrige perda de precisao com faixas extremas). Antes era recomposto como
  BIAS + inclinacao: 4-20 mA com Range -10000000000000000 a 0.1 nao dava SCALE 0.1. Bipolar: SCALE = Range sup
  tambem. Os vetores anteriores nao mudam (4-20 mA, 0..100 -> BIAS -25, SCALE 100).

### Alterado
- Conversor (SOSTAT): nota `Regra do SDRM Secao 21. Para um ponto especifico, o banco e a referencia.`; dica do
  `?`: `Excecoes: SEMD1, SEMD3, SEMD4, CAG60, UTRCLP, UTRs pseudo e 4WAY de CD01, ECCANDE e 765kV. Ha pontos
  divergentes tambem em UTRs padrao (ex.: UTR670-1).`; PNTNO 0-2047 (PNTNO → BITBYT): `Resultado: Bloco 2WAY sem
  timestamp (Secao 21). Se for analogico (SOANLG): BITBYT = PNTNO.`
- Guia NMR5 revisado: texto em tom formal, explicacoes mais completas, pontos fora da regra em UTRs padrao e a
  ambiguidade do PNTNO 0-2047; figuras regeneradas.
- Retoques: cabecalhos e numeros de linha das tabelas na fonte base do app (antes 10 px); grafico da escala com
  `ENG` no eixo e na tabela, rotulos na fonte do app e janela menor (820 x 600).
- Linux: X11 primeiro e Wayland so como reserva, com o aviso "Modo de exibicao" na abertura (causa, comando da
  distro com `Copiar`, link `Ajuda` para a secao "Linux: X11 e Wayland" do README); sem X11 e sem Wayland,
  mensagem no terminal e saida com codigo 2.
- Tabelas (UTRs, cabos, canais e a do `Grafico`): numeros a direita, faixas e codigos (0-2047, 0x4ccc, IP)
  centralizados, texto a esquerda, com o cabecalho alinhado a coluna. Setas na tela como `→` (ex.:
  `Valor (UTR → SCADA)`).

## 1.5.0 - 2026-11-17

Correcao do conversor digital (BITBYT <-> PNTNO, tabela SOSTAT). Mesma regra, mesmos textos e mesmos vetores de
teste nos cinco apps (Web, Python, Java, C++ e Rust).

### Corrigido
- Conversor digital (SOSTAT): os blocos de 2 bits do SDRM Secao 21.4 estavam incompletos. O app so conhecia
  25000-25063, 36000-36063 e 36088-36095; o resto dos blocos dava "Entrada fora dos intervalos validos". Agora
  valem os quatro blocos inteiros, nos dois sentidos: 20000-20255 <-> 4096-4599, 25000-25255 <-> 4608-5111,
  33000-33255 <-> 5120-5623 e 36000-36255 <-> 5632-6135. Pontos que existem no banco e davam erro:
  36086/5798, 36087/5799 (UTR509A e UTR618A), 25133/4869 e 25143/4887 (ECCANDE).
- Nenhum numero que a versao anterior ja dava mudou (conferido de -5 a 70000 nos dois sentidos, teste
  `sostatNoRegression`); 888 entradas em cada sentido passaram de erro para numero.

### Adicionado
- Ajuda > Guia NMR5: o guia dos pontos analogicos e digitais (o mesmo nos cinco apps), numa janela propria que nao
  bloqueia a principal e abre no inicio do guia; abrir de novo traz a mesma janela para frente.

### Alterado
- Nomes alinhados ao banco e ao SDRM: o antigo campo PTNO e o BITBYT; o antigo BitByte e o PNTNO.
- Conversor com os textos dos cinco apps: um campo `BITBYT (endereco IEC) ou PNTNO (ponto NM)`, botoes
  `BITBYT → PNTNO` (tambem Enter), `PNTNO → BITBYT` e `Limpar` (sai o `x`), rotulo do resultado
  (ex.: `PNTNO do BITBYT 36086`) e uma linha de mensagem `Resultado`/`Aviso`/`Erro`. Erro unico:
  `Entrada invalida ou fora das faixas do SDRM.` Pseudo ponto (PNTNO 7000-8192, continua dando 0): `Faixa de
  pseudo ponto: BITBYT 0 nas UTRs padrao. SEMD1, SEMD3 e SEMD4 tem pontos reais aqui.`
- Uma linha de alcance, `Regra do SDRM Secao 21, valida para as UTRs padrao.`, com um `?` cujas excecoes aparecem
  na dica; o texto completo do alcance e a tabela de faixas estao no README.
- Sairam da tela a dica dos grupos de cabos e a frase sobre Baud/IP na janela de canais. Observacao das UTRs:
  "Obs.: UTR506 e UTR506-1 utilizam o protocolo IEC 60870-5-104 (TCP); os valores de Link mantidos sao os do
  enlace anterior." No grafico da escala, `eng` virou `ENG` (dica: "Unidades de Engenharia").
- Rotulos, valores e linha de status da calculadora na mesma fonte do resto do app (antes menores).
- Texto mais nitido em telas com escala (125%, 150%): escala exata da tela e fonte desenhada pelo sistema. O `?` do
  conversor tem a altura de uma linha do texto ao lado.
- Licenca: GPL v2 ou posterior (antes: sem licenca). `LICENSE` com o texto da GPL v2, linha `Licenca` no `Sobre`;
  o zip, o exe unico, o instalador, o `.run` e o `.deb` levam o `LICENSE` (o `.deb` tambem
  `/usr/share/doc/nmr5-rtu-bitbyte-cpp/copyright`).

### Testes
- Todos os vetores da especificacao (ida, volta e erros, com titulo e mensagem), ida e volta nos 3072 enderecos
  sem PNTNO repetido, varredura de nao-regressao de -5 a 70000 nos dois sentidos, as 5 mensagens possiveis de -5
  a 9000, teste da janela (36086 -> 5798, cada botao do conversor uma vez so, nenhum texto visivel com os nomes
  antigos) e da licenca.

## 1.4.0 - 2026-11-17

Calculadora analogica v2, como a planilha original "Escala de conversao entre a UTR e o SCADA".

### Adicionado
- `Transdutor`: tipo `0-20`, `4-20` ou `Outro` (limites digitados) e faixa `Unipolar` (comeca em 0) ou
  `Bipolar` (tem - e +: sempre -20 a +20 mA, tipo 0-20, `INT16` de -32768 a 32767). Escolher `Bipolar` passa
  para 0-20; escolher 4-20 com `Bipolar` volta para `Unipolar`. Bipolar exige limites simetricos.
- Caminho inverso: digitando `BIAS` e `SCALE` (do banco do SCADA) o app calcula a faixa de engenharia. So onde a
  conta e unica e exata, com o tipo escolhido: 4-20 mA `max = SCALE`, `min = (4*BIAS + SCALE)/5`; 0-20 mA
  `min = BIAS`, `max = SCALE`; bipolar `min = 2*BIAS - SCALE`. Com `Outro` nao ha inverso (erro, faixa nao
  muda). Mesma regra e mesmos vetores de teste do app Web 0.2.0.
- `Medido`, `mA`, `INT16` e `HEX16` sao todos editaveis: digitar em um recalcula os outros na hora. O que o
  usuario digitou nunca e apagado nem reescrito; valor invalido so mostra o erro na linha de status.
- Grafico da escala (botao `Grafico` e menu `NMR5 RTU > Grafico da escala`): reta do SCADA (engenharia x `INT16`,
  com mA), valor atual em destaque e a tabela de 5 pontos da planilha com o valor lido pelo SCADA. Desenhado com
  Canvas do Qt Quick, sem modulo novo.
- `Ajuda > Sobre` com visual novo e links do GitHub e do GitLab clicaveis.

### Alterado
- Titulo da janela: `NMR5 RTU BitByte 1.4.0 - C++` (era `NMR5 RTU BitByte (C++) 1.3.2`). Nome de instalacao,
  pasta, atalho e pacotes nao mudam.
- Os botoes `0-20 mA`/`4-20 mA`, a `Entrada`, o `Valor` e o botao `Calcular` sairam: o tipo preenche os
  limites e cada campo e entrada e resultado ao mesmo tempo. `Lim. inferior`/`Lim. superior` continuam
  editaveis.
- Bipolar, como na planilha: corrente negativa `ROUNDDOWN(mA/20*32768)` (-20 mA = -32768) e `INT16` negativo
  volta como `INT16*20/32768` mA (-32768 = -20 mA, -100%); contagem negativa nao e `FORA ESCALA`. Unipolar
  nao muda (32767 dos dois lados).
- Valores iniciais da calculadora: 4-20 mA unipolar, 0..100, `Medido` 50 (`BIAS` -25, `SCALE` 100).

### Testes
- Vetores da planilha (unipolar 0..80 e bipolar -80..80) e do app Web 0.2.0 (INT16 de -20 a 20 mA a cada
  0,1 mA, -32768 bipolar, -10 mA unipolar, 6553 e 7fff), caminho inverso nos tres transdutores e sem inverso
  com `Outro`, erros, os quatro campos de valor, ida e volta engenharia -> `INT16` -> engenharia dentro de 1
  contagem, e teste da janela que digita nos campos e confere que nada do que foi digitado e apagado.

## 1.3.2 - 2026-11-16

Correcao grave da calculadora analogica.

### Corrigido
- `SCALE` estava errado sempre que `BIAS` diferente de 0, ex. todo ponto 4-20 mA. O app mostrava a inclinacao
  (`limite superior * faixa de engenharia / faixa de corrente`), mas o SCADA NMR5 le o ponto como
  `eng = BIAS + (SCALE - BIAS) * INT16 / 32767`: `SCALE` e o valor de engenharia em `INT16` 32767. Exemplos:
  4-20 mA, 0..100 mostrava `SCALE` 125, o certo e 100 (`BIAS` -25, como no banco DB4 e na planilha original);
  4-20 mA, 0..80 mostrava 100, o certo e 80; 0-20 mA, -36..36 mostrava 72, o certo e 36. Com `BIAS` 0
  (0-20 mA a partir de 0, ou bipolar simetrico) o valor ja estava certo. O erro existia desde a primeira
  versao. `BIAS` e as conversoes entre medido, mA, INT16 e HEX16 nao mudaram. Pontos cadastrados com o
  `SCALE` copiado de versoes anteriores devem ser conferidos.
- Testes novos com os vetores da planilha original (tabela 4-20 mA, 0..80) e ida e volta pela formula do
  SCADA.

## 1.3.1 - 2026-11-16

Versao de correcao.

### Corrigido
- A janela principal nao cabia em telas menores: num notebook 1920x1080 com escala 125% (padrao do Windows) ou
  numa tela 1366x768 ela abria mais alta que a area util e a altura minima (820) nao deixava diminuir; o fim
  da calculadora (mA, BIAS, SCALE, linha de status) e as observacoes abaixo das tabelas ficavam fora da tela.
  Agora largura, altura e tamanho minimo param na area util da tela e a coluna das calculadoras ganha barra de
  rolagem quando a janela e mais baixa que ela. Em tela grande a 100% o tamanho e o mesmo da 1.3.0. Teste novo
  `nmr5_window_tests` (abre o `Main.qml` numa tela offscreen pequena).

### Documentacao
- README reorganizado para quem recebe o programa: link da release, qual arquivo escolher, requisitos (admin so
  para o instalador), uso de cada tela e menu, CSV externo, versoes testadas e limitacoes conhecidas. Link do
  GitLab corrigido (`nmr5_rtu_bitbyte_cpp`).

## 1.3.0 - 2026-11-15

Paridade com os apps Java 7.4.0 e Python 1.3.0.

### Adicionado
- Menu `Configuracoes > Tema` com os 6 temas, mesmos nomes e ordem nos tres apps: Gruvbox (padrao), Escuro,
  Claro, Cinza, Azul e Dracula. O tema escolhido fica gravado (QSettings) e volta na proxima execucao; a
  bolinha ao lado de `Ir` continua trocando de tema e tambem grava.
- Menu `Ajuda > Sobre`. O Sobre mostra, nesta ordem: nome, `Versao 1.3.0 - build <N> (<AAAA-MM-DD>)`, a funcao
  em uma linha, Qt e C++, autor e codigo. N e a data (UTC) sao gravados no binario pelos atalhos de build
  (`git rev-list --count HEAD`); fora deles aparece `build dev`.
- Pesquisa da janela principal filtra enquanto se digita (Enter e `Ir` continuam valendo).
- Pesquisa sem diferenciar acentos nas tres tabelas (`forca` acha `Força` e vice-versa).
- Ctrl+Shift+C copia as linhas selecionadas; Shift+F10 (como a tecla Menu) abre o menu de copia na linha
  selecionada.
- Janela de canais: botao `x` que limpa o `Pesquisar`.
- Texto de ajuda abaixo da tabela de cabos: "Grupos Laranja e Violeta: clique na linha (ou Enter/Espaco) abre e
  fecha os 9 condutores."
- Os botoes-titulo acima das tabelas agora tem acao: levam o foco do teclado para a tabela e voltam a primeira
  linha.

### Alterado
- Temas e `Sobre` sairam do 1o menu (`NMR5 RTU` fica so com `Limpar filtros/calculos`).
- Colunas ajustadas ao conteudo em todas as tabelas, inclusive a janela de canais (IP inteiro): cada coluna tem a
  largura do maior texto (titulo ou valor) e o texto nao encolhe mais. A janela abre larga o bastante; se for
  estreitada, a tabela rola para o lado em vez de cortar.
- A janela abre alta o bastante para a coluna das calculadoras e as observacoes abaixo das tabelas (antes
  cortadas no fim da janela); a linha de status da calculadora quebra em duas linhas em vez de cortar.
- Presets `0-20 mA` e `4-20 mA` voltam a entrada para `Medido`, como no Java e no Python.
- Resultados da calculadora com 6 algarismos significativos (`%.6g`) e linha de status
  `<mA, 4 algarismos> mA | <%> range | <%> raw`, com o prefixo `FORA ESCALA | ` quando fora de escala.
- Mensagens de erro da calculadora iguais as do Java e do Python: `<campo>: valor numerico invalido.`
  (campos `Limite inferior`, `Limite superior`, `Range inf`, `Range sup`, `Valor`),
  `<campo>: valor deve ser um numero finito.`, `INT16 deve ser um inteiro entre -32768 e 32767.`,
  `HEX16 deve estar entre 0x0000 e 0xffff.`, `Modo analogico invalido.` e `INT16: resultado fora da faixa numerica.`
- Exe unico do Windows (`tools/sfx/sfx_launcher.cpp`, identico nos tres repositorios): a limpeza do cache apaga
  `<cache>\<prefixo>*`, com prefixo = `cacheId` sem o trecho final `-<versao>-<sha12>` (o mesmo app e variante),
  e tambem os caches com os nomes antigos (`nmr5-rtu-*`, nunca um `nmr5-rtu-bitbyte-*` de outro app, e
  `BitByte-*`) que nao estejam em uso.
- Raiz do repositorio so com um atalho por sistema/arquitetura e `clean.*`. As cascas `build_<os>.sh`,
  `build_w11.ps1`, `build_run_*` foram apagadas (os scripts reais estao em `scripts/`); `build_run_*` e as
  conferencias do macOS foram para `scripts/variants/`.

## 1.2.0 - 2026-11-15

### Adicionado
- Copia nas tres tabelas (Localizacao das UTRs, cabos e Canais e protocolos), pelo menu do clique direito e
  pelo menu `Editar` de cada janela:
  - `Copiar valor`: o valor da celula selecionada (tambem com Ctrl+C e com duplo clique).
  - `Copiar linha`: a linha inteira, com os valores separados por TAB; colada no Excel, cada valor cai em uma
    coluna.
  - `Copiar linha com cabecalho`: a mesma copia, com os titulos das colunas na primeira linha.
  - `Selecionar tudo` (Ctrl+A): todas as linhas mostradas, por exemplo o resultado de uma pesquisa.
- Selecao de varias linhas: Ctrl+clique soma ou tira uma linha, Shift+clique (ou Shift+seta) seleciona um
  intervalo. Com mais de uma linha selecionada, `Copiar linha` e Ctrl+C copiam todas, uma por linha de texto,
  na ordem da tabela. As linhas selecionadas ficam destacadas.
- As linhas dos condutores de um grupo aberto da tabela de cabos sao copiadas como qualquer outra linha.
- Janela "Canais e protocolos das UTRs": campo `Pesquisar`, que filtra enquanto se digita, em todas as colunas
  (UTR, canal, protocolo, tipo, baud, IP, porta), sem diferenciar maiusculas de minusculas.
- Tecla Menu do teclado abre o menu de copia da tabela.

### Alterado
- O clique direito em uma celula abre o menu de copia; antes ele copiava o valor na hora.
- Pesquisa da janela principal: tambem acha um grupo da tabela de cabos (Laranja, Violeta) pelo valor de um
  dos seus 9 condutores, por exemplo o fio `55`. O campo passa a se chamar `Pesquisar nas tabelas`.
- Um valor que tenha TAB ou quebra de linha e copiado, na linha, com espaco no lugar.

## 1.1.0 - 2026-11-15

### Adicionado
- Tabela "Canais e protocolos das UTRs" em janela propria, aberta so pelo menu `Tabelas > Canais e protocolos`:
  UTR, Logic, canal, canal alternativo, endereco no canal, protocolo, tipo do canal, baud, IP e porta das 66
  UTRs, da base SCADA NMR5 de 2026-07-14 (`RANGER_SORTU` + `RANGER_SOPCP`). Dados em
  `data/rtu_channel_rows.csv`, gerados por `tools/gen_rtu_channel_table.py`.
- Tabela "Localizacao das UTRs": linhas `SEMD1` (Logic 102, Link 68) e `SEMD3` (Logic 105, Link 72); os campos
  de localizacao nao existem na base e aparecem como `-`. A tabela passa de 64 para 66 linhas.
- Tabela de cabos: os grupos Laranja e Violeta (pares 17-20 ... 37-40) abrem e fecham. Um clique na linha do
  grupo (ou Enter/Espaco com a linha selecionada) insere logo abaixo as 9 linhas dos condutores, um valor por
  coluna, conforme o documento 6006-DC-7199-E (padrao de cores do grupo Rosa, pares e fios do grupo); outro
  clique fecha. A marca de fechado/aberto fica na celula do numero dos pares (`> 37-40`). Setas para cima/baixo mudam a
  linha selecionada da tabela.
- Teste `compiledTablesMatchCsv`: os CSV de `data/` e as tabelas compiladas em `src/TableData.cpp` tem de ser
  iguais.

### Alterado
- Campos numericos (PTNO/BitByte, limites, ranges, valor, INT16, HEX16), mesma regra dos apps Java e Python:
  espacos de qualquer tipo Unicode no inicio e no fim sao ignorados (tab, espaco sem quebra, U+3000 etc.);
  depois disso valem so sinal `+`/`-` opcional e digitos ASCII `0-9`, mais ponto ou virgula decimal nos campos
  decimais e, no HEX16, prefixo `0x` opcional e digitos hexadecimais ASCII. Digitos de outros alfabetos
  (largura total, arabico-indicos, devanagari), espacos no meio, `_`, letras e sinal duplo sao recusados com a mensagem de erro do campo.
- Campos decimais nao aceitam mais expoente (`1e3`); `.5` e `5.` continuam validos.
- HEX16: `0x-1` (sinal depois do prefixo) passa a ser "Valor raw invalido"; `0x0x10` e `0x+ff` tambem.

## 1.0.0 - 2026-11-14

Nota de atualizacao: o app passa a se chamar `NMR5 RTU BitByte (C++)` e todo binario, pacote e arquivo de release
comeca com `nmr5-rtu-bitbyte-cpp`. As instalacoes antigas sao substituidas: o instalador do Windows desinstala
sozinho o "NMR5 RTU" anterior e o `.deb` `nmr5-rtu-bitbyte-cpp` remove o pacote `nmr5-rtu`. Configuracoes e CSVs
externos continuam nos mesmos lugares (nomes Qt `NMR5` / `NMR5 RTU` e pasta `share/nmr5-rtu/data` inalterados).

### Corrigido
- O `.deb` instalava o comando `nmr5_rtu`, o mesmo nome do `.deb` da versao Python; agora o comando e
  `/usr/bin/nmr5-rtu-bitbyte-cpp` e nao ha conflito entre as versoes Java, Python e C++.
- Build Windows: a pasta `.tools\<ferramenta>-<versao>` era aceita so por existir; agora a ferramenta tem de
  informar a versao fixada, senao e baixada de novo.

### Adicionado
- Tela Sobre: nome, versao, funcao do app, linguagem (C++ e versao do Qt em uso), autor e link do codigo.
- Titulo da janela `NMR5 RTU BitByte (C++) <versao>`.
- `.deb`: atalho de menu (`/usr/share/applications/nmr5-rtu-bitbyte-cpp.desktop`) com icone, e-mail do mantenedor
  e `Conflicts`/`Replaces`/`Provides: nmr5-rtu`.
- `.run` do Debian: confere a pasta extraida contra um manifesto (`.nmr5-manifest`) a cada execucao e extrai de
  novo se faltar ou mudar algum arquivo; apaga as extracoes antigas do mesmo app que nao estao abertas.
- Instalador do Windows: desinstala a instalacao antiga (chave `NMR5RTU`) antes de instalar.
- Aviso `WARNING` no build Windows quando `CPP_CMAKE_CMD`, `NMR5_CMAKE_GENERATOR` ou `WINDEPLOYQT` trocam uma
  ferramenta fixada.
- O teste `nmr5_version_check` tambem fixa o nome de exibicao, o slug e a linha da versao na tabela do README.

### Alterado
- Nomes dos produtos: `nmr5-rtu-<versao>-...` virou `nmr5-rtu-bitbyte-cpp-<versao>-<os>-<arch>.<ext>`.
- Executavel: `nmr5_rtu` / `nmr5_rtu.exe` virou `nmr5-rtu-bitbyte-cpp` / `nmr5-rtu-bitbyte-cpp.exe`; a pasta do
  app em `dist/` e o launcher do bundle Debian tem o mesmo nome.
- Windows: instala em `C:\Program Files\NMR5 RTU BitByte (C++)\`, atalho `NMR5 RTU BitByte (C++)`, chave de
  desinstalacao `nmr5-rtu-bitbyte-cpp`. Cache do exe unico: `NMR5_RTU_cache\nmr5-rtu-bitbyte-cpp-<versao>-<hash>`.
- macOS: o app e `NMR5 RTU BitByte (C++).app`.
- Repositorio no GitHub: `mauriciomenon/NMR5_RTU_BitByte_Cpp`.

### Removido
- Nomes `nmr5_rtu` e `nmr5-rtu` dos produtos (ficam so nas linhas de substituicao do `.deb` e do instalador).

## 0.2.5 - 2026-11-14

### Corrigido
- Debian `-thin` e `nmr5_rtu` do Arch: o binario saia com um RUNPATH provisorio do CMake que fazia o Linux
  procurar bibliotecas na pasta atual (uma `libQt6*.so` plantada ali seria carregada); agora sai sem RUNPATH e
  usa so o Qt do sistema.
- Todos os scripts de build Linux (nao so os atalhos) recusam a pasta do Windows pelo WSL.
- Uma falha de build ou de teste nao apaga mais os produtos anteriores de `dist/<os>/<arch>/`.
- Windows, exe unico: ao limpar uma extracao incompleta, o launcher chamava `cmd.exe` sem caminho e o Windows o
  procurava primeiro na pasta do exe (ex.: Downloads); agora usa o `cmd.exe` de System32.
- `build_w11_<arch>.ps1` devolvia 0 mesmo quando o build saia com codigo 2/3 (ferramenta faltando).
- `.run` e `.tar.zst`: arquivos gravados como root (uid/gid 0), nao com o usuario que fez o build.
- Windows, exe unico: antes de reutilizar a pasta extraida em `%LOCALAPPDATA%\NMR5_RTU_cache`, confere se cada
  arquivo do pacote existe com o tamanho certo; se faltar algo, extrai de novo.

### Adicionado
- Informacao de versao (Propriedades > Detalhes) no `nmr5_rtu.exe`, no exe unico e no instalador.
- Windows, exe unico: apaga as extracoes de versoes antigas que nao estao abertas.
- `clean.ps1` / `clean.sh` (equivalente a `make clean`) e `README-BUILD.txt` com cada comando, pasta e produto.

### Alterado
- Os atalhos `build_<os>_<arch>` recusam arvore com alteracoes nao commitadas e imprimem o commit usado.
- `ctest` falha se nenhum teste estiver registrado (`--no-tests=error`).

### Removido
- Alvos `package_pure`, `package_with_qt` e `package_all` do CMake e `scripts/package_debian.sh`: geravam pacote
  sem rodar os testes. Os pacotes saem so dos atalhos `build_<os>_<arch>`.

## 0.2.4 - 2026-11-14

### Corrigido
- Raw fora da faixa int16: o campo Hexa mostrava um valor mascarado com cara de leitura valida; agora mostra `--`
  (Hexa e INT16), como na versao Python.
- Faixas que estouram o double (ex.: -1e308..1e308) davam resultado com infinito; agora dao erro.
  Ambos achados no teste diferencial entre as tres versoes.

### Adicionado
- Observacao abaixo da tabela de UTRs: UTR506 e UTR506-1 agora usam o protocolo IEC 60870-5-104 (os valores de
  Link mantidos sao os do enlace anterior); conferido com a base SCADA NMR5 de 2026-07-14.
- Extrato da base NMR5 (UTRs, canais, IEC, pontos) em `docs/nmr5_db4_2026-07-14/`.
- Windows: instalador NSIS `nmr5-rtu-<versao>-w11-<arch>-installer.exe` (Arquivos de Programas, atalho no menu
  Iniciar, desinstalador), gerado pelo atalho de build com o NSIS 3.12 do manifesto.
- Atalho `build_macos_amd64.sh` (Mac Intel).

### Alterado
- Atalhos Linux recusam rodar na pasta do Windows pelo WSL (`/mnt/c`, codigo 2): o build Linux vai num clone no
  disco do Linux e nao mistura arquivos com o build Windows.
- Ferramentas de build atualizadas: CMake 4.5.0 e Ninja 1.13.2 no Windows; scripts macOS sem heredoc.
- macOS: pacotes renomeados para `nmr5-rtu-<versao>-macos-<arch>.dmg` e `.zip` (antes `-macos-with-qt`); com o kit
  oficial do Qt em `QT_ROOT` o `macdeployqt` copia os modulos QML que o app importa.
- Toolset MSVC minimo do manifesto: 14.51 (o dos runners do GitHub).
- GitHub Actions so roda verificacoes leves (shellcheck, build e ctest em Debian 13); builds e pacotes sao
  gerados localmente pelos atalhos da raiz e anexados ao release com `gh release upload`.

## 0.2.3 - 2026-11-13

### Corrigido
- Tabela de cores dos cabos: grupo II Laranja (pares 21-24) e fio 61-69, nao 61-99, conforme o documento
  Itaipu 6006-DC-7199-E R1 (copia em `docs/`); o titulo da tabela agora cita o documento e um teste fixa as faixas.

### Adicionado
- Debian: produto normal com o Qt dentro (`.run` de arquivo unico e `.zip`), conferido no build
  (`ldd` e execucao offscreen sem Qt do sistema).
- `tools/versions.env`: manifesto unico de versoes, URLs e SHA-256 das ferramentas, conferido contra
  o README e o CI pelo teste `nmr5_version_check`.
- Bootstrap nos atalhos de build (Windows e Debian): confere cada ferramenta, imprime caminho e
  versao e, se faltar algo, sai com codigo 3 e o comando exato. CMake e Ninja do Windows sao
  baixados para `.tools/` com SHA-256 conferido.

### Alterado
- Debian: o binario que usa o Qt do sistema passa a se chamar `nmr5-rtu-<versao>-debian-<arch>-thin`;
  o `.zip` agora e a pasta do produto normal.
- CI: roda o atalho `build_debian_amd64.sh` inteiro em container fixado por digest e executa o `.run`
  em um Debian 13 sem Qt; runner `ubuntu-26.04`.

## 0.2.2 - 2026-11-13

### Corrigido
- Windows: o executavel era build Debug (so abria com Visual Studio instalado) e abria um console junto;
  agora e Release, app grafico, com runtime VC++ incluido.
- HEX16 aceitava negativos e dava resultado errado sem avisar; INT16 limitado a -32768..32767.
- Modos raw: o valor digitado e mantido (antes 9424 de 65536 valores voltavam com 1 a menos).
- `inf`/`nan` rejeitados; fundo de escala exato nao e mais marcado fora de escala.
- Tabelas: Ctrl+C funciona no painel em foco, selecao nao fica errada apos busca, ordenacao consistente.
- CSV externo (`data/`, `share/nmr5-rtu/data/`) agora tem prioridade sobre os dados embutidos.
- `.deb` declara as dependencias do Qt6; zips sem caminho de stage; scripts param se um teste falhar.

### Adicionado
- Executavel unico Windows (`nmr5-rtu-<versao>-w11-amd64.exe`) e binario unico Debian.
- Atalhos de build por SO/arquitetura na raiz; CI no GitHub e GitLab; instaladores VC++ em `runtimes/`.
- Versao unica em `scripts/VERSION`, verificada por teste.

### Alterado
- Repositorio separado de `Hitachi_NMR5_bibyte_java2qt6_port/cpp` com historico (2026-11-13).
- Testes: 19 -> 28 funcoes.

## 0.2.1 - 2026-11-13
- Primeira release do repositorio separado (zip Windows republicado como Release).
