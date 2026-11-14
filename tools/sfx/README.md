# tools/sfx: exe unico para Windows

Gera o `nmr5-rtu-<versao>-w11-<arch>.exe`: um unico arquivo que o usuario abre
com duplo clique, sem instalar nada e sem procurar pasta.

## Como funciona

O exe unico e um launcher pequeno com o zip do app colado no final:

```text
[launcher exe][zip][utf8 "cacheId|exeRelPath"][u32 cfgLen][u64 zipLen]["NMR5SFX1"]
```

- `zip`: a pasta do app (mesmo conteudo do `.zip` distribuido).
- `cacheId|exeRelPath`: nome da pasta de cache e caminho do exe dentro do zip,
  por exemplo `nmr5-rtu-cpp-<versao>-<sha12>|bin\nmr5_rtu.exe`. O `sha12` sao os
  12 primeiros digitos do SHA-256 do zip, entao um pacote refeito nunca reusa
  uma extracao antiga.
- `cfgLen` e `zipLen`: inteiros little-endian.
- `NMR5SFX1`: marca de 8 bytes no fim do arquivo.

Na primeira execucao o launcher extrai o zip com `C:\Windows\System32\tar.exe`
para `%LOCALAPPDATA%\NMR5_RTU_cache\<cacheId>` e inicia o app. Nas seguintes ele
so inicia o app. O launcher e GUI (nao abre console) e mostra uma caixa de erro
se algo falhar. Para liberar espaco, apague a pasta `NMR5_RTU_cache`; ela e
recriada na proxima execucao.

## Arquivos

| Arquivo | Funcao |
| --- | --- |
| `sfx_launcher.cpp` | Codigo do launcher (Win32 puro, C++20). |
| `app.rc`, `nmr5_rtu.ico` | Icone do app, usado no launcher e no `nmr5_rtu.exe`. |
| `bin/nmr5_sfx_launcher-amd64.exe`, `bin/nmr5_sfx_launcher-arm64.exe` | Launchers prontos, versionados no git. |
| `make_single_exe.ps1` | Cola launcher + zip + rodape. So precisa de PowerShell. |
| `build_launcher.ps1` | Recompila um launcher com MSVC. |

## Uso

`scripts/package_w11.ps1` ja chama isto. Uso manual:

```powershell
.\tools\sfx\make_single_exe.ps1 -Zip app.zip -CacheId nmr5-rtu-cpp-<versao> `
    -ExeRel bin\nmr5_rtu.exe -Launcher .\tools\sfx\bin\nmr5_sfx_launcher-amd64.exe -Out app.exe
```

O script falha se `-ExeRel` nao existir dentro do zip.

## Quando recompilar o launcher

So quando `sfx_launcher.cpp`, `app.rc` ou `nmr5_rtu.ico` mudarem. Nao precisa
recompilar a cada versao do app: versao e hash ficam no rodape, nao no launcher.

```powershell
.\tools\sfx\build_launcher.ps1 -Arch amd64
.\tools\sfx\build_launcher.ps1 -Arch arm64
```

O script acha o Visual Studio com `vswhere` e carrega o `vcvarsall.bat`; o
launcher arm64 pode ser compilado em um PC amd64. Ele usa CRT estatica (`/MT`)
para abrir em um PC sem runtime VC++ e `/Brepro` para gerar os mesmos bytes a
cada recompilacao com o mesmo compilador.

## Linux

O produto normal do Debian e `nmr5-rtu-<versao>-debian-<arch>.run`: um script
bash com um `tar.gz` colado no final.

| Arquivo | Funcao |
| --- | --- |
| `run_header.sh` | Cabecalho do `.run` (modelo com `@ID@` e `@EXE_REL@`). Extrai uma vez para `${XDG_CACHE_HOME:-~/.cache}/nmr5_rtu/<id>-<sha12>` e executa o app. |
| `make_run.sh` | Preenche o cabecalho e cola o `tar.gz` da pasta do app. O `sha12` vem do SHA-256 do `tar.gz`. |
| `bundle_launcher.sh` | Vira o `nmr5_rtu` da raiz da pasta do app: ajusta `LD_LIBRARY_PATH` para `lib/` e executa `bin/nmr5_rtu`. |
| `bundle_qt.conf` | Vira `bin/qt.conf`: aponta plugins e modulos QML para a propria pasta. |

A pasta do app e montada e conferida por `scripts/bundle_debian.sh` e
`scripts/build_debian.sh` chama o `make_run.sh`. Uso manual:

```bash
./tools/sfx/make_run.sh nmr5-rtu-cpp-<versao> nmr5_rtu/nmr5_rtu <pasta_pai> nmr5_rtu app.run
```

Para liberar espaco, apague `~/.cache/nmr5_rtu`; ela e recriada na proxima
execucao.
