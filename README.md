# NMR5 RTU (C++ Qt 6 QML)

Interface NMR5 RTU em C++20 com Qt 6 QML: conversao PTNO/BitByte, calculo
analogico Raw Counts BIAS/SCALE e tabelas de UTRs e cabos.

Versao atual: `0.2.2`

Este repositorio foi separado, com historico, da pasta `cpp/` do repositorio
`Hitachi_NMR5_bibyte_java2qt6_port` em 2026-11-13. Ele e independente: todos os
comandos rodam a partir da raiz deste repositorio. A mesma familia de apps
existe em Java (`BiByte_java`) e em Python PyQt6
(`Hitachi_NMR5_bibyte_java2qt6_port`).

Remotos: `origin` busca do GitHub e publica nos dois.

- GitHub: <https://github.com/mauriciomenon/Hitachi_NMR5_bibyte_Cpp>
- GitLab: <https://gitlab.com/mauricio.menon/hitachi_nmr5_bibyte_cpp>

## Downloads prontos

Baixe o arquivo do seu sistema na pagina de releases. `<versao>` e a versao
atual acima e `<arch>` e `amd64` (PC comum) ou `arm64`.

| Sistema | O que abrir | Runtime necessario |
| --- | --- | --- |
| Windows 11 | `nmr5-rtu-<versao>-w11-<arch>.exe`: arquivo unico, duplo clique. | Nenhum. Qt e runtime VC++ vao dentro. |
| Windows 11 (alternativa) | `nmr5-rtu-<versao>-w11-<arch>.zip`: extrair tudo e abrir `bin\nmr5_rtu.exe`. | Nenhum. |
| Debian 13 | `nmr5-rtu-<versao>-debian-<arch>.deb`: `sudo apt install ./nmr5-rtu-<versao>-debian-<arch>.deb` e depois `nmr5_rtu`. | O apt instala o Qt 6 sozinho. |
| Debian 13 (sem instalar) | `nmr5-rtu-<versao>-debian-<arch>`: executavel unico, `chmod +x` e executar. Ou o `.zip` com `bin/nmr5_rtu`. | Pacotes Qt 6 do apt, ver [Runtimes](#runtimes). |
| Arch/Artix | `nmr5-rtu-<versao>-arch-<arch>.tar.zst` ou `.zip`. | `qt6-base` e `qt6-declarative` do pacman. |
| macOS | `nmr5-rtu-<versao>-macos-with-qt.dmg` ou `.zip` com `NMR5 RTU.app`. | Nenhum. Qt vai dentro do app. |

Notas:

- O exe unico do Windows extrai o app uma vez para
  `%LOCALAPPDATA%\NMR5_RTU_cache` e abre direto nas proximas vezes. Nao abre
  janela de console. Detalhes em [tools/sfx/README.md](tools/sfx/README.md).
- Se o Windows reclamar de `VCRUNTIME140.dll` ao usar o zip, instale o
  instalador da pasta `runtimes/`.
- Os pacotes sao gerados no proprio sistema alvo; uma release pode nao ter
  todos os sistemas. Veja [VALIDATION_MATRIX.md](VALIDATION_MATRIX.md).

## Ferramentas e versoes

Versoes usadas na ultima validacao (2026-11-13). "Onde esta fixado" e o lugar
a editar para trocar a versao; "sistema" significa que vale o que estiver
instalado na maquina de build.

| Ferramenta | Versao | Usado para | Onde esta fixado | Como atualizar |
| --- | --- | --- | --- | --- |
| Versao do app | 0.2.2 | CMake `PROJECT_VERSION`, tela Sobre, nomes dos pacotes | `scripts/VERSION` | Editar o arquivo e a linha "Versao atual" deste README; o teste `nmr5_version_check` falha se divergirem. |
| Windows | 11 Pro 10.0.26300 amd64 | Build e pacote Windows | sistema | Windows Update. |
| Visual Studio | 18.12.0 Community (2026), carga C++ | Compilador e linker MSVC | sistema, achado por `vswhere` em `scripts/lib/w11_env.ps1` | Visual Studio Installer. |
| MSVC | toolset 14.52.37025, `cl` 19.52.37029 | Compilar app, testes e launcher | sistema (o padrao do `vcvarsall.bat`) | Visual Studio Installer. |
| Windows SDK | 10.0.28000.0 | Cabecalhos e `rc.exe` | sistema | Visual Studio Installer. |
| Runtime VC++ no pacote | o do toolset MSVC do build (14.52.37025) | DLLs ao lado do `nmr5_rtu.exe` | `scripts/package_w11.ps1` (copia de `VCToolsRedistDir`) | Acompanha o Visual Studio. |
| Qt (Windows) | 6.12.0 `msvc2022_64` / `msvc2022_arm64` | Bibliotecas Qt, `windeployqt` | `scripts/lib/w11_env.ps1:5` (`$Nmr5QtVersion`), ou `$env:QT_ROOT` | Instalar o novo kit pelo Qt Online Installer e trocar a versao no arquivo; no CI (`.github/workflows/ci.yml`) so se o aqtinstall ja suportar a versao. |
| CMake (Windows) | 3.30.5 (`C:\Qt\Tools\CMake_64`) | Configurar, build, instalar | sistema; minimo 3.21 em `CMakeLists.txt:1` | Qt Maintenance Tool ou `winget upgrade Kitware.CMake`. |
| Ninja (Windows) | 1.12.1 (`C:\Qt\Tools\Ninja`) | Gerador de build | sistema | Qt Maintenance Tool ou `winget upgrade Ninja-build.Ninja`. |
| PowerShell | Windows PowerShell 5.1 ou PowerShell 7 | Scripts `.ps1` | sistema | Windows Update / `winget upgrade Microsoft.PowerShell`. |
| WSL | Debian 13 (trixie) amd64 | Build e pacote Debian a partir do Windows | sistema | `wsl --update`, `sudo apt full-upgrade`. |
| g++ (Debian) | 14.2.0 | Compilar no Debian | apt | `sudo apt upgrade`. |
| Qt (Debian) | 6.8.2 (`qt6-base-dev`, `qt6-declarative-dev`) | Bibliotecas Qt e modulos QML | apt; lista de runtime em `CMakeLists.txt` (`CPACK_DEBIAN_PACKAGE_DEPENDS`) | `sudo apt upgrade`. |
| CMake / Ninja (Debian) | 3.31.6 / 1.12.1 | Build e CPack (`.deb`) | apt | `sudo apt upgrade`. |
| dpkg-dev | o do Debian 13 | `dpkg-shlibdeps` para o `Depends` do `.deb` | apt | `sudo apt upgrade`. |
| Qt (macOS) | 6.11.0 (instalador oficial) ou Homebrew | Bibliotecas Qt, `macdeployqt` | sistema; alvo minimo macOS 26.0 em `CMakeLists.txt:4` | Qt Online Installer ou `brew upgrade qt`. |
| C++ | C++20 | Padrao da linguagem | `CMakeLists.txt` (`CMAKE_CXX_STANDARD`) | Editar o arquivo. |
| CI GitHub: imagens | `ubuntu-24.04` com container `debian:trixie`; `windows-2025` | Build Release + ctest | `.github/workflows/ci.yml` | Editar o arquivo. |
| CI GitHub: `actions/checkout` | v7.0.1 `3d3c42e5aac5ba805825da76410c181273ba90b1` | Clonar o repositorio | `.github/workflows/ci.yml` | Trocar SHA e comentario da tag. |
| CI GitHub: `jurplel/install-qt-action` | v4.5.0 `b344308e4483fc892e0d27b3cd1b173ebdd95f06` | Instalar Qt 6.11.3 no runner Windows (o aqtinstall 3.3.0 ainda nao baixa o 6.12; a release e compilada localmente com 6.12.0) | `.github/workflows/ci.yml` | Trocar SHA e comentario da tag; voltar para a versao local quando o aqtinstall suportar. |
| CI GitLab: imagem | `debian:trixie` | Build Release + ctest | `.gitlab-ci.yml` | Editar o arquivo. |
| VC++ Redistributable | 14.52.37029.0 | Instalador reserva em `runtimes/` | `runtimes/README.md` | Baixar de novo e atualizar a tabela. |

Este repositorio nao usa JDK, Gradle, Python, uv, PyInstaller nem Nuitka.

## Build rapido

Um atalho na raiz por sistema e arquitetura. Cada atalho confere se a maquina
e do sistema e arquitetura do nome (senao sai com codigo 2; nao ha build
cruzado), limpa `build/`, `build.stage.*/` e `dist/<os>/<arch>/`, compila em
Release, roda os testes, gera todos os pacotes e lista os produtos com tamanho.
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

Windows, em um PowerShell comum (nao precisa de Developer PowerShell):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build_w11_amd64.ps1
```

O atalho acha o Visual Studio com `vswhere` e carrega o `vcvarsall.bat`. O Qt
vem de `$env:QT_ROOT` (pasta do kit, por exemplo `C:\Qt\6.12.0\msvc2022_64`) ou
do padrao fixado em `scripts/lib/w11_env.ps1`. CMake e Ninja vem do `PATH` ou
de `C:\Qt\Tools`.

Debian (ou `wsl -d Debian` no Windows):

```bash
./build_debian_amd64.sh
```

Produtos:

- Windows: `nmr5-rtu-<versao>-w11-<arch>.exe` (arquivo unico),
  `nmr5-rtu-<versao>-w11-<arch>.zip` e a pasta `nmr5_rtu\` (o conteudo do zip,
  usada por `build_run_w11.ps1`).
- Debian: `nmr5-rtu-<versao>-debian-<arch>` (executavel unico),
  `nmr5-rtu-<versao>-debian-<arch>.zip` e `nmr5-rtu-<versao>-debian-<arch>.deb`.
- Arch/Artix: `nmr5_rtu`, `.zip` e `.tar.zst` (tarball com a arvore de
  arquivos, nao um pacote nativo `pacman`).
- macOS: `nmr5_rtu`, `NMR5 RTU.app`, `.zip` e `.dmg` (quando `hdiutil` esta
  disponivel).

Os scripts antigos continuam funcionando: `build_<os>.sh` / `build_w11.ps1`
(mesmo build, sem conferir arquitetura e sem limpar `dist` antes) e
`build_run_<os>.sh` / `build_run_w11.ps1` (build e depois abre o app). Eles
publicam em `dist/<os>/<arch>/` somente depois de build, testes e pacote
concluidos.

## Runtimes

A pasta [runtimes/](runtimes/README.md) guarda o que um usuario pode precisar
instalar a mao:

- `runtimes/windows-amd64/vc_redist.x64.exe` e
  `runtimes/windows-arm64/vc_redist.arm64.exe`: Microsoft Visual C++
  Redistributable. So e necessario se o app nao abrir por falta de
  `VCRUNTIME140.dll`/`MSVCP140.dll`; o exe unico e o zip ja levam essas DLLs.
- Debian: nao ha arquivo, os runtimes sao pacotes apt. O `.deb` puxa tudo. Para
  o executavel unico ou o zip:

  ```bash
  sudo apt install libqt6core6t64 libqt6gui6 libqt6qml6 libqt6quick6 libqt6quickcontrols2-6 \
    qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
    qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtqml-workerscript
  ```

- Nada passa de 90 MB, entao nao ha links externos. Versoes, origem, SHA-256 e
  licenca estao em [runtimes/README.md](runtimes/README.md).

## Requisitos para compilar

### Windows 11

- Visual Studio 2022 ou mais novo (Community ou Build Tools) com a carga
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
sudo apt install build-essential cmake ninja-build git dpkg-dev file \
  qt6-base-dev qt6-declarative-dev
```

O codigo usa `QQmlApplicationEngine::loadFromModule`, que exige Qt 6.5 ou mais
novo; o Qt 6.4 do Debian 12 e do Ubuntu 24.04 nao serve.

### Arch/Artix

```bash
sudo pacman -Syu --needed base-devel cmake ninja qt6-base qt6-declarative
```

### macOS

```bash
xcode-select --install
brew install cmake ninja qt
```

## Build manual para desenvolvimento

Linux e macOS (no macOS use `qt-cmake` ou `$(brew --prefix qt)/bin/qt-cmake`
no lugar do primeiro `cmake`):

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/nmr5_rtu
```

Windows, em um Developer PowerShell do Visual Studio:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.12.0\msvc2022_64
cmake --build build
ctest --test-dir build --output-on-failure
```

No Windows o `build\nmr5_rtu.exe` so abre com `C:\Qt\6.12.0\msvc2022_64\bin`
no `PATH`; para um app que abre sozinho use o atalho de build.

## Validacao local

- `ctest --test-dir build --output-on-failure`: testes QtTest dos calculos e
  `nmr5_version_check` (versao unica em `scripts/VERSION`).
- `./check_runtime_log_macos.sh`: procura erros comuns no log de inicializacao
  QML (macOS).
- `./check_visual_smoke_macos.sh`: captura uma imagem da janela para revisao
  visual antes de alterar layout (macOS).
- CI: `.github/workflows/ci.yml` (Debian 13 e Windows) e `.gitlab-ci.yml`
  (Debian 13) compilam em Release e rodam o `ctest`.

## Temas

O tema padrao e `Gruvbox`, com acento laranja e cores aprovadas do layout atual.
Os temas disponiveis ficam no menu `Tema` da propria janela:

- `Escuro`
- `Claro`
- `Cinza`
- `Azul`
- `Gruvbox`
- `Dracula`

Novos temas devem alterar somente tokens de cor em `qml/Theme.qml`. Nao use
variavel de ambiente, flags de linha de comando ou ajustes de largura/altura
para trocar tema.

## Conteudo

- `src/AppBackend.*`: facade C++ exposta ao QML para conversao PTNO/BitByte e calculo analogico.
- `src/AnalogCalculator.*`: regras analogicas Raw Counts BIAS/SCALE.
- `src/PointCalculator.*`: regras de conversao PTNO/BitByte.
- `src/TableData.*`: dados compilados das tabelas de UTRs e cabos.
- `src/TableProvider.*`: filtro e exposicao das tabelas para QML.
- `qml/Main.qml`: interface QML com paineis de calculadora e tabelas.
- `qml/Theme.qml`: tokens de cor e selecao interna dos temas da interface.
- `data/*.csv`: tabelas de UTRs e cabos, embutidas no executavel; um CSV externo valido na pasta de dados do app tem prioridade (ver `src/TableProvider.cpp`).
- `CMakeLists.txt`: projeto Qt 6 com QML module, testes e CPack.
- `build_<os>_<arch>.*`: atalhos de build por sistema e arquitetura.
- `scripts/VERSION`: versao unica do projeto.
- `scripts/build_<os>.*`, `scripts/package_*`: build, teste e pacote por sistema.
- `scripts/lib/`: funcoes comuns dos scripts (bash e PowerShell).
- `tools/sfx/`: launcher do exe unico do Windows.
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
