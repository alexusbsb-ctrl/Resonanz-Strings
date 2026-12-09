# Resonanz Strings — projeto VST3 Windows

Este pacote contém o código-fonte completo do instrumento. Não inclui um binário VST3 pré-compilado.

1. Extraia esta pasta.
2. Envie seu **conteúdo** à raiz de um repositório GitHub, preservando `.github/workflows/windows-vst3.yml` e `native/resonanz-strings/`.
3. No GitHub, abra **Actions → Resonanz Strings - Windows VST3 → Run workflow**.
4. Após a compilação e os testes passarem, baixe **Resonanz-Strings-Windows-x64**.

Documentação detalhada:
- `native/resonanz-strings/README.md`: arquitetura física, controles, compilação e licenças.
- `native/resonanz-strings/INSTALL_WINDOWS.md`: instalação na DAW Windows.
- `native/resonanz-strings/VALIDATION.md`: o que foi testado e o que continua sem verificação.

O modelo físico é uma aproximação de violino, sem samples. Inclui limiter/clipper obrigatório em -1 dBFS e proteção NaN/denormals na saída do processBlock. JUCE exige atenção ao licenciamento antes da distribuição.

## Presets (v4)

Escolha o instrumento na lista no canto superior direito do plugin ou pela lista de presets da sua DAW.
Cada preset troca o corpo ressonante do instrumento e ajusta os knobs.

Violinos
1. Solo Violin — o som original, sem alterações
2. Stradivari Messiah 1716 — doce, prateado e refinado
3. Guarneri Il Cannone 1743 — escuro, potente, com graves cheios
4. Stradivari Lady Blunt 1721 — brilhante e com muita projeção

Cellos (tocam uma oitava abaixo da tecla, corpo com ressonâncias graves, arco mais lento e cauda longa)
5. Stradivari Davidov 1712 — quente e cantante
6. Montagnana Sleeping Beauty 1739 — o mais grave e pesado
7. Goffriller Casals 1733 — terroso, amadeirado e intenso
8. Stradivari Duport 1711 — focado, nobre e potente

Os sons são modelos físicos inspirados no caráter de cada instrumento, não gravações dos instrumentos reais.
