# Riscos tecnicos do NMR5 RTU BitByte (C++)

Este arquivo registra os pontos frageis atuais do app C++/Qt. Ele nao e um
pedido para refatorar tudo agora; use como guia para proteger a interface que
esta funcionando e escolher mudancas futuras pequenas.

## Preservar baseline visual atual

O layout QML esta intencionalmente ajustado para a visualizacao desktop atual.
Nao alterar larguras, alturas, fontes, espacamentos, pesos das tabelas ou
posicoes de secoes sem checagem visual contra o baseline aprovado em
`layout_baselines/`.

## Premissas de dominio

- Valores analogicos raw usam atualmente faixa positiva de 15 bits: `0..32767`; no bipolar, `-32768..32767`.
- O HEX de 16 bits representa o inteiro raw atual formatado com quatro digitos.
- Intervalos BITBYT e PNTNO seguem a Secao 21 do SDRM (IEC-870-5 nao balanceado); valem so para as UTRs padrao.
- Linhas de UTR e cabos usam CSV versionado com fallback compilado.
- Entrada decimal aceita ponto ou virgula, por exemplo `12.5` ou `12,5`.

## Registro de riscos atual

| Area | Risco | Mitigacao atual |
| --- | --- | --- |
| Layout QML | Medidas pixel-tuned podem regredir em outro DPI, fonte ou plataforma. | Manter baseline QML aprovado, capturar screenshot e revisar visualmente antes de edicoes de layout. |
| Larguras de tabela | Pesos de coluna sao manuais e a ultima coluna absorve a sobra. | Alterar proporcoes de tabela somente com revisao visual. |
| Temas QML | Tema pode virar refatoracao de layout se misturar cores com medidas. | Trocar tema somente via tokens em `Theme.qml`, sem alterar larguras, alturas ou posicoes. |
| Contrato do modo analogico | QML envia ids em string para C++. | Labels estao desacoplados dos ids, e testes cobrem os ids aceitos. |
| Faixa raw analogica | Equipamento com outra faixa raw calcularia valores errados. | Maximo raw centralizado em `AnalogCalculator::RawMax`. |
| Bundle Debian com Qt dentro | O `.run`/`.zip` leva copias das bibliotecas do Debian 13 (Qt, ICU e tambem OpenSSL, GnuTLS, curl e Kerberos, que o `libQt6Network` puxa). Elas nao recebem as atualizacoes de seguranca do apt e exigem glibc igual ou mais nova que a do Debian 13. | O app nao abre conexoes de rede. Gerar nova release a cada atualizacao relevante do Debian; quem quer atualizacao pelo apt usa o `.deb`. OpenGL, X11/Wayland e fontes ficam por conta do sistema para nao conflitar com os drivers. |
| Bundle Debian sem `patchelf` | As bibliotecas sao achadas por `LD_LIBRARY_PATH` no launcher `nmr5-rtu-bitbyte-cpp`; executar `bin/nmr5-rtu-bitbyte-cpp` direto usa o Qt do sistema ou falha. | README manda usar o launcher da raiz; o `.run` sempre usa o launcher. |
| Regras BITBYT/PNTNO | Intervalos e offsets de dominio sao constantes internas. | Testes de borda cobrem as faixas recuperadas. |
| Dados de tabela | CSV externo pode ser alterado com schema ou colunas invalidas. | Validar cabecalho e numero de colunas antes de substituir o fallback compilado. |
| Empacotamento | Ferramentas Qt variam por plataforma e origem de instalacao. | Manter scripts por plataforma e matriz de validacao. |
| Smoke runtime | Checagem de log nao valida clipping visual ou interacao. | Usar como smoke test, nao como aceitacao visual. |

## Ordem preferida para hardening futuro

1. Capturar screenshot e revisar visualmente antes de tocar no layout de novo.
2. Validar temas novos em Windows e Linux antes de considerar baseline multiplataforma.
3. Validar constantes BITBYT/PNTNO contra fonte Java ou documentacao operacional. Feito na 1.5.0: faixas
   conferidas com a Secao 21 do SDRM (ver CHANGELOG).
4. Decidir se a faixa raw precisa virar configuracao.
5. Validar CSVs de UTR/cabos em Windows e Linux, mantendo fallback compilado.
6. Trocar contratos QML por interface mais tipada somente se a API crescer.
