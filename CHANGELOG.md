# Changelog

Formato: secoes por versao, mais recente primeiro. Versao: `scripts/VERSION` (fonte unica).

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
