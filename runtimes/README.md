# Runtimes

Instaladores de runtime para quem recebe o app e ele nao abre. Na maioria dos
casos nada disto e necessario: o exe unico e o zip do Windows ja levam o Qt e o
runtime VC++ ao lado do `nmr5-rtu-bitbyte-cpp.exe`.

## Windows: Microsoft Visual C++ Redistributable

Use so como plano B, se o Windows reclamar de `VCRUNTIME140.dll`,
`MSVCP140.dll` ou similar. Execute o instalador da arquitetura do PC e abra o
app de novo.

| Arquivo | Versao | Tamanho | SHA-256 |
| --- | --- | --- | --- |
| `windows-amd64/vc_redist.x64.exe` | 14.52.37029.0 | 18863624 bytes | `9c02c9ed120f671b900e6b9471d890e3b2414117a7e53f4ae2e855466fa2b7c9` |
| `windows-arm64/vc_redist.arm64.exe` | 14.52.37029.0 | 11967280 bytes | `3c81bcf5b06156858362400d7066f65ece38e8accb5e687fc65bef5735f31ffc` |

- Origem (baixado em 2026-11-13, somente da Microsoft):
  - <https://aka.ms/vc14/vc_redist.x64.exe>
  - <https://aka.ms/vc14/vc_redist.arm64.exe>
- Verificacao: assinatura Authenticode `Valid` nos dois arquivos, assinante
  `CN=Microsoft Corporation, O=Microsoft Corporation, L=Redmond, S=Washington, C=US`,
  emissor `Microsoft Code Signing PCA 2024`.
- Licenca: Microsoft Software License Terms do Visual C++ Redistributable
  (redistribuicao permitida para usuarios licenciados do Visual Studio):
  <https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files>

Para conferir de novo no PowerShell:

```powershell
Get-AuthenticodeSignature .\runtimes\windows-amd64\vc_redist.x64.exe | Format-List Status, SignerCertificate
Get-FileHash -Algorithm SHA256 .\runtimes\windows-amd64\vc_redist.x64.exe
```

Para atualizar: baixar de novo dos links acima, conferir a assinatura e
atualizar versao, tamanho e SHA-256 nesta tabela.

Observacao: as DLLs do runtime que vao dentro do pacote vem do Visual Studio
usado no build (`VC\Redist\MSVC\<versao>\<arch>\Microsoft.VC*.CRT`); no build de
2026-11-13 elas sao da mesma versao 14.52.37029.0 deste instalador. O app sempre
usa as DLLs que estao ao lado dele.

## Debian: pacotes apt

O produto normal do Debian (`nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.run` e `.zip`) ja
leva o Qt dentro e nao precisa de nada desta secao em um desktop. Em uma
instalacao minima, sem ambiente grafico, ele precisa so dos componentes de
base do sistema (lista `DEBIAN_BUNDLE_BASE_PACKAGES` de `tools/versions.env`):

```bash
sudo apt install libegl1 libglx0 libopengl0 libfontconfig1 libfreetype6 libx11-6 libx11-xcb1 \
  libxcb1 libxcb-glx0 libxcb-randr0 libxcb-shm0 libxcb-sync1 libxcb-xfixes0 \
  libwayland-client0 libwayland-cursor0 libwayland-egl1 zlib1g libexpat1 libstdc++6
```

Os runtimes Qt do Debian sao pacotes do sistema, por isso nao ha `.deb` de
terceiros aqui. O `.deb` do app (variante do gerenciador de pacotes) ja declara
estas dependencias; instale com
`sudo apt install ./nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>.deb` e o apt resolve tudo.

Para rodar o binario `nmr5-rtu-bitbyte-cpp-<versao>-debian-<arch>-thin`, que usa o Qt do
sistema, sem instalar o `.deb` (Debian 13):

```bash
sudo apt update
sudo apt install libqt6core6t64 libqt6gui6 libqt6qml6 libqt6quick6 libqt6quickcontrols2-6 \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
  qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtqml-workerscript
```

`qml6-module-qtqml` e `qml6-module-qtqml-models` nao precisam aparecer na
lista: `qml6-module-qtquick` depende de `qml6-module-qtqml`, que depende de
`qml6-module-qtqml-models` (conferido com `apt-cache depends` no Debian 13,
Qt 6.8.2).

## Qt

O Qt nao tem instalador de runtime separado. No Windows e no macOS ele vai
dentro do pacote (`windeployqt` / `macdeployqt`). No Debian o produto normal
tambem leva o Qt dentro (`scripts/bundle_debian.sh` copia os arquivos dos
pacotes apt da maquina de build); o `-thin`, o `.deb` e o Arch usam o Qt do
apt/pacman.
