NMR5 RTU C++ (Qt6) - BUILD, PRODUTOS E LIMPEZA
================================================
Guia pratico de build. O README.md descreve o app; este arquivo diz onde clicar e onde fica cada coisa.
Versao: scripts/VERSION (fonte unica).


1. REGRAS (valem para todos os comandos abaixo)
-----------------------------------------------
- Um comando por sistema e arquitetura. Ele faz tudo: confere ferramentas, compila em Release, roda os
  testes, gera os pacotes e so no fim troca dist/<os>/<arch>/. Se algo falhar, os produtos anteriores
  ficam intactos em dist/.
- Commite antes. Com alteracao nao commitada o comando para (codigo 2) e mostra os arquivos. Ele imprime
  "Source: <tag>-<n>-g<commit>": esse e o commit que esta dentro do pacote.
- Sem build cruzado: cada pacote e gerado no proprio sistema/arquitetura.
- Debian pelo WSL: SEMPRE num clone no disco do Linux (ex.: ~/src/Hitachi_NMR5_bibyte_Cpp). Na pasta do
  Windows (/mnt/c/..., ou ~/git, que e um link para ela) todos os scripts Linux recusam (codigo 2).
- Arch: feito no proprio Arch, independente do Debian.
- Codigos de saida: 0 ok, 1 falha de build/teste, 2 maquina/pasta errada ou arvore suja,
  3 ferramenta faltando (o comando imprime a linha exata para instalar).


2. "MAKE" - BUILD COMPLETO (rodar na raiz do repo)
--------------------------------------------------
  Windows 11 amd64   .\build_w11_amd64.ps1      -> dist\w11\amd64\
  Windows 11 arm64   .\build_w11_arm64.ps1      -> dist\w11\arm64\
  Debian 13 amd64    ./build_debian_amd64.sh    -> dist/debian/amd64/
  Debian 13 arm64    ./build_debian_arm64.sh    -> dist/debian/arm64/
  macOS arm64        ./build_macos_arm64.sh     -> dist/macos/arm64/
  macOS amd64        ./build_macos_amd64.sh     -> dist/macos/amd64/
  Arch amd64/arm64   ./build_arch_amd64.sh / ./build_arch_arm64.sh -> dist/arch/<arch>/

Requisitos:
  Windows: Visual Studio 2026 (versao 18) com "Desenvolvimento para desktop com C++" (arm64: + MSVC ARM64)
           e Qt 6.12.0 em C:\Qt\6.12.0\msvc2022_64 (arm64: msvc2022_arm64) ou na pasta de $env:QT_ROOT.
           CMake, Ninja e NSIS sao baixados sozinhos para .tools\ (SHA-256 conferido).
  Debian:  pacotes apt de tools/versions.env (DEBIAN_BUILD_PACKAGES); se faltar algo o comando imprime
           a linha "sudo apt install ..." completa.
  macOS:   kit oficial Qt 6.12.0 em $QT_ROOT.


3. "MAKE CLEAN" - LIMPAR
------------------------
  Windows:  .\clean.ps1          apaga build\, build.stage.*\, dist\.stage\ (intermediarios)
            .\clean.ps1 -Dist    idem e tambem dist\ (todos os produtos)
  Linux/mac: ./clean.sh          idem
             ./clean.sh --dist   idem e tambem dist/
  .tools\ (CMake/Ninja/NSIS baixados) nunca e apagado; apague a mao para forcar novo download.
  O build completo (secao 2) ja comeca limpo; clean so e preciso para liberar espaco.


4. ONDE FICA CADA PRODUTO
-------------------------
Windows - dist\w11\<arch>\
  nmr5-rtu-<versao>-w11-<arch>.exe            EXECUTAVEL unico: duplo clique, sem instalar.
                                              Na 1a execucao extrai para
                                              %LOCALAPPDATA%\NMR5_RTU_cache\nmr5-rtu-cpp-<versao>-<hash>\
                                              (confere essa pasta a cada execucao; versoes antigas sao
                                              apagadas quando nao estao abertas).
  nmr5-rtu-<versao>-w11-<arch>-installer.exe  INSTALADOR: instala em C:\Program Files\NMR5 RTU\,
                                              cria "NMR5 RTU" no menu Iniciar; desinstalar por
                                              Configuracoes > Apps ou C:\Program Files\NMR5 RTU\uninstall.exe.
  nmr5-rtu-<versao>-w11-<arch>.zip            pasta do app zipada; executavel: bin\nmr5_rtu.exe.
  nmr5_rtu\                                   a mesma pasta, aberta (uso local; nao vai para o release).
                                              Executavel: nmr5_rtu\bin\nmr5_rtu.exe

Debian - dist/debian/<arch>/
  nmr5-rtu-<versao>-debian-<arch>.run         EXECUTAVEL unico com o Qt dentro: chmod +x e rodar.
                                              Extrai para ~/.cache/nmr5_rtu/nmr5-rtu-cpp-<versao>-<hash>/
  nmr5-rtu-<versao>-debian-<arch>.zip         mesma pasta do .run; executavel: ./nmr5_rtu (launcher).
  nmr5-rtu-<versao>-debian-<arch>-thin        so o binario; usa o Qt do sistema (apt).
  nmr5-rtu-<versao>-debian-<arch>.deb         PACOTE: sudo apt install ./<arquivo>.deb
                                              instala /usr/bin/nmr5_rtu e /usr/share/nmr5-rtu/data/.
                                              ATENCAO: o .deb do PyQt6 instala /usr/local/bin/nmr5_rtu;
                                              com os dois instalados, o comando nmr5_rtu abre o PyQt6.

macOS - dist/macos/<arch>/
  NMR5 RTU.app, nmr5-rtu-<versao>-macos-<arch>.zip, .dmg (sem assinatura Developer ID).

Arch - dist/arch/<arch>/
  nmr5_rtu (binario, Qt do sistema), nmr5-rtu-<versao>-arch-<arch>.zip e .tar.zst.


5. PASTAS DE TRABALHO (podem ser apagadas; o build recria)
----------------------------------------------------------
  build\                 build CMake de desenvolvimento (build_run_*)
  build.stage.<pid>\     build CMake do comando da secao 2 (apagado no fim)
  dist\.stage\           pacotes sendo montados antes de irem para dist\<os>\<arch>\
  .tools\                CMake, Ninja e NSIS fixados (Windows)
  Tudo isso esta no .gitignore.


6. ONDE ESTA A CHAMADA DO COMPILADOR (cadeia de scripts)
--------------------------------------------------------
Windows:
  build_w11_<arch>.ps1
   -> scripts\build_w11_shortcut.ps1   confere host e arvore, limpa
   -> scripts\lib\w11_env.ps1          acha Qt, CMake, Ninja, NSIS e o MSVC (vcvars do Visual Studio)
   -> scripts\build_w11.ps1            cmake -G Ninja (cl.exe), cmake --build, ctest
   -> scripts\package_w11.ps1          windeployqt, zip, exe unico (tools\sfx\make_single_exe.ps1),
                                       instalador (tools\installer\nmr5_rtu.nsi)
Debian / Arch / macOS:
  build_<os>_<arch>.sh
   -> scripts/build_shortcut.sh        confere host e arvore, limpa, bootstrap (apt no Debian)
   -> scripts/build_<os>.sh            cmake -G Ninja (g++/clang), cmake --build, ctest, cmake --install
   -> Debian: scripts/bundle_debian.sh (pasta com Qt), tools/sfx/make_run.sh (.run), cpack -G DEB (.deb)
      macOS:  scripts/package_macos.sh
  Funcoes comuns: scripts/lib/build_common.sh. Projeto/flags do compilador: CMakeLists.txt.
  Versoes fixadas das ferramentas: tools/versions.env.


7. SCRIPTS DE DESENVOLVIMENTO (nao usar para release)
-----------------------------------------------------
  .\build_run_w11.ps1, ./build_run_<os>.sh   compila e abre o app
  .\build_w11.ps1, ./build_<os>.sh           so o build, sem conferir maquina nem arvore limpa
  tools\sfx\build_launcher.ps1               recompila o launcher do exe unico (so quando
                                             tools\sfx\sfx_launcher.cpp mudar)


8. RELEASE
----------
  1. Build completo em cada maquina (secao 2), a partir do mesmo commit.
  2. git tag -a v<versao> -m "<versao>" && git push origin v<versao>
  3. gh release create v<versao> --title "NMR5 RTU C++ Qt6 <versao>" --notes-file <secao da versao do CHANGELOG.md>
  4. gh release upload v<versao> dist/<os>/<arch>/*-<versao>* --clobber
     (so os arquivos com a versao no nome; a pasta nmr5_rtu\ nao vai)
  O GitHub Actions so roda verificacoes leves; nenhum pacote e gerado la.
