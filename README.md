# NMR5 RTU BitByte (C++)

Conversao BitByte/PTNO, calculadora analogica, UTRs e cabos do SCADA NMR5, em C++20 com Qt 6 QML.

Nomes: o app aparece como `NMR5 RTU BitByte (C++)` (janela, Sobre, menu
Iniciar, instalador) e todo binario, pacote e arquivo de release comeca com
`nmr5-rtu-bitbyte-cpp`. Ate a 0.2.5 os nomes eram `NMR5 RTU`, `nmr5_rtu` e
`nmr5-rtu`; o instalador do Windows e o `.deb` substituem a instalacao antiga.

Versao atual: `1.3.0`

Este repositorio foi separado, com historico, da pasta `cpp/` do repositorio
`Hitachi_NMR5_bibyte_java2qt6_port` (hoje `NMR5_RTU_BitByte_Python`) em
2026-11-13. Ele e independente: todos os
comandos rodam a partir da raiz deste repositorio. A mesma familia de apps
existe em Java (`NMR5_RTU_BitByte_Java`) e em Python PyQt6
(`NMR5_RTU_BitByte_Python`).

Remotos: `origin` busca do GitHub e publica nos dois.

- GitHub: <https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp>
- GitLab: <https://gitlab.com/mauricio.menon/hitachi_nmr5_bibyte_cpp>

## Downloads prontos

Baixe o arquivo do seu sistema na pagina de releases. `<versao>` e a versao
atual acima e `<arch>` e `amd64` (PC comum) ou `arm64`. O produto NORMAL leva
dentro o runtime de que precisa (Qt incluso): e so abrir. O produto `-thin` e
o `.deb` usam o Qt do sistema.

| Sistema | O que abrir | Runtime necessario |
| --- | --- | --- |
| Windows 11 | `nmr5-rtu-bitbyte-cpp-<versao>-w11-<arch>.exe`: arquivo unico, duplo clique. | Nenhum. Qt e runtime VC++ vao dentro. |
| Windows 11 (instalador) | `nmr5-rtu-bitbyte-cpp-<versao>-w11-<arch>-installer.exe`: instala em `Arquivos de Programas`, cria atalho no menu Iniciar e desinstalador. | Nenhum. Qt e runtime VC++ vao dentro. |
| Windows 11 (alternativa) | `nmr5-rtu-bitbyte-cpp-<versao>-w11-<arch>.zip`: extrair tudo e abrir `bin\nmr5-rtu-bitbyte-cpp.exe`. | Nenhum. |
| Debian 13 (normal) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.run`: arquivo unico, `chmod +x` e executar. | Nenhum. Qt 6 vai dentro. |
| Debian 13 (normal, pasta) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.zip`: extrair tudo e executar `./nmr5-rtu-bitbyte-cpp` na raiz da pasta. | Nenhum. Qt 6 vai dentro. |
| Debian 13 (gerenciador de pacotes) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.deb`: `sudo apt install ./nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.deb` e depois `nmr5-rtu-bitbyte-cpp`. | O apt instala o Qt 6 do sistema sozinho. |
| Debian 13 (thin) | `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>-thin`: so o binario, `chmod +x` e executar. | Pacotes Qt 6 do apt, ver [Runtimes](#runtimes). |
| Arch/Artix | `nmr5-rtu-bitbyte-cpp-<versao>-arch-<arch>.tar.zst` ou `.zip`. | `qt6-base` e `qt6-declarative` do pacman. |
| macOS 26 | `nmr5-rtu-bitbyte-cpp-<versao>-macos-<arch>.dmg` ou `.zip` com `NMR5 RTU BitByte (C++).app` (`arm64` = Apple Silicon, `amd64` = Intel). Sem assinatura Developer ID nem notarizacao: na primeira vez abra com botao direito > Abrir. | Nenhum. Qt vai dentro do app. |

Notas:

- O exe unico do Windows extrai o app uma vez para
  `%LOCALAPPDATA%\NMR5_RTU_cache` e abre direto nas proximas vezes. Nao abre
  janela de console. Detalhes em [tools/sfx/README.md](tools/sfx/README.md).
- O `.run` do Debian extrai o app uma vez para `~/.cache/nmr5_rtu` e abre
  direto nas proximas vezes. Ele leva o Qt 6.8.2, o ICU e as demais bibliotecas
  que o Qt carrega. Ficam por conta do sistema so os componentes de base que
  todo desktop Linux ja tem: glibc, libstdc++, OpenGL/EGL, X11/Wayland e
  fontconfig/freetype (lista em [Runtimes](#runtimes)). Foi gerado no Debian
  13 e precisa de um sistema com glibc igual ou mais nova (Debian 13, Ubuntu
  25.04 ou mais novos).
- Se o Windows reclamar de `VCRUNTIME140.dll` ao usar o zip, instale o
  instalador da pasta `runtimes/`.
- Os pacotes sao gerados no proprio sistema alvo. Uma release pode nao ter
  todos os sistemas. Veja [VALIDATION_MATRIX.md](VALIDATION_MATRIX.md).

## Ferramentas e versoes

Toda versao de ferramenta, URL de download e SHA-256 que o build usa fica em
um unico arquivo: [tools/versions.env](tools/versions.env) (formato
`CHAVE=VALOR`, lido pelos scripts bash e PowerShell). Para trocar uma versao,
edite esse arquivo e a linha correspondente da tabela abaixo. O teste
`nmr5_version_check` falha se a tabela, os arquivos de CI e o manifesto
divergirem. "sistema" significa que vale o que estiver instalado na maquina de
build. Ultima validacao: 2026-11-13.

| Ferramenta | Versao | Usado para | Onde esta fixado | Como atualizar |
| --- | --- | --- | --- | --- |
| Versao do app | 1.3.0 | CMake `PROJECT_VERSION`, tela Sobre, nomes dos pacotes | `scripts/VERSION` | Editar o arquivo e a linha "Versao atual" deste README. O teste `nmr5_version_check` falha se divergirem. |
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

- `ctest --test-dir build --output-on-failure`: testes QtTest dos calculos e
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

## Tabelas

A janela principal mostra "Localizacao das UTRs" (66 linhas, com SEMD1 e SEMD3 no fim) e a tabela de cabos.
Na tabela de cabos, as linhas dos grupos Laranja e Violeta abrem com um clique (ou Enter/Espaco com a linha
selecionada): as 9 linhas dos condutores do grupo aparecem logo abaixo, uma por fio; outro clique fecha.

O menu `Tabelas > Canais e protocolos` abre, em janela propria, a tabela "Canais e protocolos das UTRs"
(canal, canal alternativo, endereco no canal, protocolo, tipo do canal, baud, IP e porta de cada UTR). Ela nao
aparece na janela principal.

Copia e pesquisa, iguais nas tres tabelas:

- Clique direito em uma celula (ou tecla Menu, ou o menu `Editar` da janela): `Copiar valor`, `Copiar linha`
  (valores separados por TAB, cola em colunas no Excel), `Copiar linha com cabecalho` e `Selecionar tudo`.
  Ctrl+C copia o valor da celula; com mais de uma linha selecionada, copia as linhas.
- Ctrl+clique soma ou tira uma linha da selecao; Shift+clique ou Shift+seta seleciona um intervalo; Ctrl+A
  seleciona tudo. Na janela principal o menu `Editar` vale para a tabela em que foi feita a ultima selecao.
- `Pesquisar nas tabelas` (janela principal) filtra as tabelas de UTRs e de cabos enquanto se digita (Enter e
  `Ir` continuam valendo); `Pesquisar` (janela de canais, botao `x` limpa) tambem. As duas procuram o texto em
  todas as colunas, sem diferenciar maiusculas de minusculas nem acentos (`forca` acha `Força`). Um grupo de cabos tambem aparece quando o texto esta em um dos seus condutores.
- O texto copiado e montado em `TableData::rowsText` e o filtro em `TableData::filteredRows` (testes
  `copiedRowsText`, `searchCoversEveryColumn` e `searchIgnoresAccents`).
- Ctrl+Shift+C copia as linhas selecionadas; a tecla Menu ou Shift+F10 abre o menu de copia na linha
  selecionada. Um clique no titulo de uma tabela leva o foco do teclado para ela e volta a primeira linha.
- Cada coluna tem a largura do seu maior texto (titulo ou valor), nada e cortado; com a janela estreita a
  tabela rola para o lado.

## Temas

O tema padrao e `Gruvbox`, com acento laranja e cores aprovadas do layout atual.
Os temas ficam no menu `Configuracoes > Tema`, com os mesmos nomes nos apps Java, Python e C++:

- `Gruvbox` (padrao)
- `Escuro`
- `Claro`
- `Cinza`
- `Azul`
- `Dracula`

O tema escolhido fica gravado (QSettings `NMR5` / `NMR5 RTU`, chave `theme`; no Windows em
`HKEY_CURRENT_USER\Software\NMR5\NMR5 RTU`) e volta na proxima execucao. A bolinha ao lado de `Ir` continua
trocando para o proximo tema.

O `Sobre` fica em `Ajuda > Sobre`: nome, `Versao <x.y.z> - build <N> (<AAAA-MM-DD>)` (N =
`git rev-list --count HEAD` e data UTC do build oficial, gravados no binario pelo CMake; fora dos atalhos de
build aparece `build dev`), funcao, versoes de Qt e C++, autor e codigo.

Novos temas devem alterar somente tokens de cor em `qml/Theme.qml`. Nao use
variavel de ambiente, flags de linha de comando ou ajustes de largura/altura
para trocar tema.

## Conteudo

- `src/AppBackend.*`: facade C++ exposta ao QML para conversao PTNO/BitByte e calculo analogico.
- `src/AnalogCalculator.*`: regras analogicas Raw Counts BIAS/SCALE.
- `src/PointCalculator.*`: regras de conversao PTNO/BitByte.
- `src/TableData.*`: dados compilados das tabelas de UTRs, canais/protocolos e cabos.
- `src/InputText.h`: regra de entrada dos campos numericos (espacos Unicode nas pontas, so caracteres ASCII).
- `src/TableProvider.*`: filtro e exposicao das tabelas para QML.
- `qml/Main.qml`: interface QML com paineis de calculadora e tabelas; janela "Canais e protocolos das UTRs" aberta pelo menu `Tabelas`.
- `tools/gen_rtu_channel_table.py`: gera `data/rtu_channel_rows.csv` a partir de `docs/nmr5_db4_2026-07-14/` e `data/rtu_rows.csv`.
- `qml/DataPanel.qml`, `qml/CopyMenu.qml`: tabela (ordenacao, selecao, grupos) e menu de copia usado no clique direito e no menu `Editar`.
- `qml/Theme.qml`: tokens de cor e selecao interna dos temas da interface.
- `data/*.csv`: tabelas de UTRs, canais/protocolos e cabos, embutidas no executavel; um CSV externo valido na pasta de dados do app tem prioridade (ver `src/TableProvider.cpp`).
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
- `.github/workflows/ci.yml`: verificacoes leves do GitHub (sem pacote).
- `runtimes/`: instaladores de runtime.
- `tests/calculator_tests.cpp`: testes QtTest dos calculos principais.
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
