# QML layout baselines

Esta pasta guarda snapshots versionados de layouts QML aprovados.

Regras:

- Nao editar os arquivos dentro dos snapshots.
- Criar novo snapshot quando houver nova aprovacao visual relevante.
- Usar timestamp no nome do arquivo.
- Registrar plataforma, commit base e observacoes de validacao.
- Guardar snapshots como `.tar.gz` para deixar claro que sao backup historico,
  nao QML ativo do app.

O objetivo e permitir comparacao e rollback manual de layout sem depender de
memoria visual ou screenshots soltos.

Snapshot atual:

- `2026-11-15_211202_w11_ok.tar.gz`
- Commit base: `77db54e` (versao 1.3.0)
- Plataforma validada: Windows 11 amd64, Qt 6.12.0 (Fusion), escala 100%
- App: `dist/w11/amd64/nmr5-rtu-bitbyte-cpp-1.3.0-w11-amd64.exe`
- Comentario: mesmo layout do snapshot de 2026-05-08, com os menus `Configuracoes > Tema` e `Ajuda > Sobre`,
  colunas com a largura do conteudo (rolagem lateral em vez de corte), janela aberta no tamanho do
  conteudo, status da calculadora em duas linhas e texto de ajuda dos grupos de cabos. Conferido em
  capturas do exe de release; aprovacao visual do dono pendente. Os arquivos `.tar.gz` sao gravados com
  dono numerico 0 (`tar --owner=0 --group=0 --numeric-owner`), sem nome de usuario.

Snapshot anterior:

- `2026-05-08_001348_mac_ok.tar.gz`
- Commit base: `860068c` neste repositorio (era `155b615` no repositorio de origem `Hitachi_NMR5_bibyte_java2qt6_port`, antes da separacao em 2026-11-13)
- Plataforma validada: macOS
- App: `build/nmr5_rtu`
- Comentario: layout aprovado visualmente no macOS apos ajuste de proporcao,
  alinhamento e largura da area de calculadoras.
