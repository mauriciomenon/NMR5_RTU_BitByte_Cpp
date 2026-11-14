Pacotes gerados pelo workflow `release.yml` em runners do GitHub. Cada job roda o mesmo atalho
`build_<os>_<arch>` da raiz do repositorio (build Release, testes e pacotes).

| Sistema | Arquivo | Como usar |
| --- | --- | --- |
| Windows 11 | `nmr5-rtu-<versao>-w11-<arch>-installer.exe` | Instalador: copia para `Arquivos de Programas`, cria atalho no menu Iniciar e desinstalador. |
| Windows 11 | `nmr5-rtu-<versao>-w11-<arch>.exe` | Arquivo unico, duplo clique, nao instala nada. |
| Windows 11 | `nmr5-rtu-<versao>-w11-<arch>.zip` | Extrair tudo e abrir `bin\nmr5_rtu.exe`. |
| Debian 13 | `nmr5-rtu-<versao>-debian-<arch>.run` | Arquivo unico com o Qt dentro: `chmod +x` e executar. |
| Debian 13 | `nmr5-rtu-<versao>-debian-<arch>.zip` | A mesma pasta do `.run`: extrair e executar `./nmr5_rtu`. |
| Debian 13 | `nmr5-rtu-<versao>-debian-<arch>.deb` | `sudo apt install ./<arquivo>.deb`; usa o Qt 6 do sistema. |
| Debian 13 | `nmr5-rtu-<versao>-debian-<arch>-thin` | So o binario; precisa dos pacotes Qt 6 do apt. |
| macOS 26 | `nmr5-rtu-<versao>-macos-<arch>.dmg` | Abrir e arrastar `NMR5 RTU.app` para Aplicativos. |
| macOS 26 | `nmr5-rtu-<versao>-macos-<arch>.zip` | Extrair e abrir `NMR5 RTU.app`. |

`<arch>` e `amd64` (Intel/AMD) ou `arm64` (Apple Silicon, Windows on Arm, Linux aarch64).

Avisos:

- macOS: o app NAO e assinado com Developer ID nem notarizado pela Apple (so assinatura ad hoc). Na
  primeira vez o Gatekeeper bloqueia: abra com o botao direito > Abrir, ou libere em Ajustes do
  Sistema > Privacidade e Seguranca > "Abrir Mesmo Assim". Alternativa pelo terminal:
  `xattr -dr com.apple.quarantine "/Applications/NMR5 RTU.app"`.
- Windows: os executaveis nao tem assinatura digital; o SmartScreen pode pedir confirmacao
  ("Mais informacoes" > "Executar assim mesmo").
- Confira a integridade com o arquivo `SHA256SUMS` (`sha256sum -c SHA256SUMS` ou
  `Get-FileHash <arquivo>`).
