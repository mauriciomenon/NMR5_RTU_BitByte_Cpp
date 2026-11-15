# Changelog

Formato: secoes por versao, mais recente primeiro. Versao: `scripts/VERSION` (fonte unica).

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
