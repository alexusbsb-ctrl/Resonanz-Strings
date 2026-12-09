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
