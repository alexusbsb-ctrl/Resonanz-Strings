# Resonanz Guitar — VST3 Physical Modeling Electric Guitar

**Resonanz Guitar** é um instrumento virtual **VST3** de guitarra elétrica construído em C++17 com JUCE 8 e síntese por **modelagem física** (Digital Waveguide / Karplus-Strong estendido), projetado para uso em DAWs no Windows (FL Studio, Ableton Live, Reaper, Cubase, Studio One, Bitwig).

## Recursos principais

### Nova versão 1.1 — área tocável integrada

- **Braço de guitarra com seis cordas tocáveis**: arraste o mouse na vertical para palhetar, clique nas casas para trocar a nota e use as teclas `1`–`6` para tocar cada corda.
- **Acordes prontos e digitados**: `Solta`, `Em`, `G`, `C`, `D`, `Am`, `E` e `A`, além do campo para digitar acordes como `F#m7`, `Bb`, `Csus4`, `Cadd9`, `G/B` e power chords (`5`). Os acordes digitados ficam disponíveis na lista **Salvos** até fechar o editor.
- **Palhetada para baixo e para cima**, com a barra de espaço como atalho para a palhetada para baixo.
- **Teclado de piano de E2 a E6**, tocável com clique ou arraste do mouse. A entrada MIDI da DAW continua funcionando normalmente, incluindo teclados controladores.
- **Retrigger por corda**: tocar novamente a mesma corda substitui sua vibração anterior sem cortar as demais cordas.

- **Physical Modeling de Guitarra Elétrica (`Source/DSP/PhysicalString.h`, `ElectricGuitarAmp.h`)**:
  - Linha de atraso fracionária com controle de posição da palheta (`Pick Position`), posição do captador magnético (`Pickup Position`), brilho (`Brightness`), sustentação (`Sustain`), amortecimento (`Damping`), rigidez de cordas de aço (`String Stiffness`) e abafamento de palma (`Palm Mute`).
  - Estágio de pré-amplificador elétrico com saturação assimétrica (`Drive`), controle passivo de `Tone` e modelagem sutil de gabinete 1x12.
- **Modos de Performance — Poly, Strumming e Arpeggio (`Source/DSP/StrumArpEngine.h`)**:
  - **Poly**: execução polifônica direta (até 12 vozes com voice stealing inteligente).
  - **Strum**: captura acordes MIDI e palheta corda a corda nas direções `Down`, `Up` ou `Alternate`, com controle de velocidade (`5 ms` a `90 ms`) e `Humanize`.
  - **Arpeggio**: arpejador sincronizado ao BPM da DAW (`1/4`, `1/8`, `1/8T`, `1/16`, `1/32`), padrões `Up`, `Down`, `Up-Down` e `Random`, 1 a 3 oitavas e `Gate`.
- **Segurança no `processBlock` (`Source/DSP/SafetyOutputStage.h`)**:
  - `juce::ScopedNoDenormals` para ativar flags FTZ/DAZ da CPU.
  - Sanitização amostra a amostra contra **NaN**, **+Inf/-Inf** e **denormals** (`< 1e-15`).
  - Filtro DC-blocker na saída e **Safety Limiter / Soft-Clipper** estéreo com teto configurável (`-6.0 dBFS` a `-0.1 dBFS`) e medidores em tempo real na interface.

## Compilação automática para Windows via GitHub Actions

O workflow `.github/workflows/build-windows.yml` está configurado **exclusivamente para Windows (`windows-latest`, Visual Studio 2022 x64)**:

1. Crie um repositório no GitHub e envie os arquivos deste projeto para a branch `main` (ou `master`).
2. Acesse a aba **Actions** no GitHub — o workflow **Build Resonanz Guitar VST3 (Windows Only)** será iniciado automaticamente (também pode ser disparado manualmente em *Run workflow*).
3. O pipeline baixa o JUCE `8.0.4` via CMake `FetchContent`, compila o `Resonanz Guitar.vst3` em modo `Release` com runtime MSVC estático (sem dependência externa de DLLs) e executa os testes unitários do motor DSP e do interpretador de acordes.
4. Ao finalizar, baixe o artefato **`ResonanzGuitar-VST3-Windows-x64`** na página do workflow.

## Instalação na DAW (Windows)

1. Extraia o arquivo baixado do GitHub Actions.
2. Copie a pasta `Resonanz Guitar.vst3` para:
   ```
   C:\Program Files\Common Files\VST3\
   ```
3. Reescaneie os plugins na sua DAW e carregue **Resonanz Guitar** em uma faixa de instrumento MIDI.
