# Riscos tecnicos do NMR5 RTU BitByte (C++)

Este arquivo registra os pontos frageis atuais do app C++/Qt. Ele nao e um pedido para refatorar tudo agora; use
como guia para proteger a interface que esta funcionando e escolher mudancas futuras pequenas.

## Referencia visual

Desde a 2.0.0 a tela e a do app Rust 2.0.0 (`NMR5_RTU_BitByte_Rust`), em Qt Widgets: as medidas (linhas de 23 e
19 px, tabelas de 32 e 30 px, menus de 29 px, conteudo de no maximo 1240 px) e as cores dos 7 temas vem de la. Toda
mudanca de layout se confere por captura nativa (PrintWindow) do exe empacotado ao lado do app Rust, nos 7 temas,
com os menus `Editar`, `Configuracoes > Tema` e o clique direito abertos.

## Premissas de dominio

- INT16 de 0 a 32767 no unipolar e de -32768 a 32767 no bipolar.
- O HEX16 representa o INT16 em 16 bits (complemento de dois); fora de 16 bits mostra `--`.
- Intervalos BITBYTE e PNTNO seguem a Secao 21 do SDRM (IEC-870-5 nao balanceado); valem so para as UTRs padrao.
- As tabelas de UTRs, canais e cabos sao os CSV de `data/` embutidos no exe (uma fonte so).
- Entrada decimal aceita ponto ou virgula, por exemplo `12.5` ou `12,5`.

## Registro de riscos atual

| Area | Risco | Mitigacao atual |
| --- | --- | --- |
| Estilo do Windows 11 | A folha de estilo que alcanca `QMenu` sem regras `QMenu::item` faz o Qt medir os itens por um estilo e desenhar por outro (atalho sobre o nome). | `resources/style.qss` tem `QMenu::item`, `:selected`, `:disabled` e `::separator`; `theme_tests` confere; captura nativa com os menus abertos antes de publicar. |
| Pacote Windows | Sem o plugin `styles\qmodernwindowsstyle.dll` o Qt usa outro estilo e a tela muda so no app empacotado. | `scripts/package_w11.ps1` falha se o windeployqt nao copiar o plugin; capturas do exe de `dist\`. |
| Excecoes C++ | Uma excecao saindo de um slot do Qt e comportamento indefinido. | Codigo sem excecao no caminho normal (`std::expected`, `std::optional`); `QApplication::notify` com try/catch grava no log e segue; falta de memoria fecha com codigo 1; `std::terminate` grava no log. |
| Avisos do Qt | O exe nao tem console: um aviso do Qt (folha de estilo invalida, recurso ausente) se perderia. | `qInstallMessageHandler` grava todo aviso no log de erro. |
| Bundle Debian com Qt dentro | O `.run`/`.zip` leva copias das bibliotecas do Debian 13 (Qt, ICU). Elas nao recebem as atualizacoes de seguranca do apt e exigem glibc igual ou mais nova que a do Debian 13. | O app nao abre conexoes de rede. Gerar nova release a cada atualizacao relevante do Debian; quem quer atualizacao pelo apt usa o `.deb`. |
| Bundle Debian sem `patchelf` | As bibliotecas sao achadas por `LD_LIBRARY_PATH` no launcher `nmr5-rtu-bitbyte-cpp`; executar `bin/nmr5-rtu-bitbyte-cpp` direto usa o Qt do sistema ou falha. | README manda usar o launcher da raiz; o `.run` sempre usa o launcher. |
| Linux, macOS e arm64 na 2.0.0 | Os scripts de Debian, Arch, macOS e arm64 mudaram para Qt Widgets sem rodar nesta versao. | `VALIDATION_MATRIX.md` marca "nao rodado"; rodar antes de publicar esses pacotes. |
| Regras BITBYTE/PNTNO | Intervalos e offsets de dominio sao constantes internas. | `bitbyte_tests` com os vetores 6.2/6.3 da auditoria SOSTAT e a ida e volta dos 3072 enderecos. |

## Ordem preferida para hardening futuro

1. Capturar a tela nativa e revisar ao lado do app Rust antes de tocar no layout.
2. Rodar os scripts de Linux e macOS e atualizar a matriz.
3. Assinar os executaveis do Windows.
