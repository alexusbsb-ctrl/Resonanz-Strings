# Validação da versão com teclado

## Executado nesta revisão

- Conferência sintática C++17 de `PluginEditor.cpp` e `PluginProcessor.cpp`
  contra os headers reais de JUCE 8.0.6, com GCC: sem erros.
- Compilação e execução de `Tests/CoreTests.cpp`, com o STK incluído:
  todos os testes existentes passaram (saída não finita, denormais, teto
  de -1 dBFS, estéreo, recuperação, violino/cello, taxas de amostragem,
  polifonia, release e sustain).
- Compilação e execução de `Tests/KeyboardTests.cpp`, com os módulos reais
  `juce_audio_basics` e `juce_core` de JUCE 8.0.6: todos os testes passaram.
  Verificados: mapeamento A–' para MIDI 60–77; canal 1; alcance 12–108;
  preservação de canal/tempo das notas externas; acorde virtual junto com
  controlador; envio e consumo único dos note-offs; isolamento de canais;
  CC123; reset; nota virtual gerando áudio no motor e decaindo até silêncio
  após liberação.
- O workflow Windows foi atualizado para compilar e executar também
  `ResonanzKeyboardTests` antes de empacotar o VST3.
- Conferência do conteúdo do ZIP de fontes, incluindo `.github/workflows`,
  sem build, binários gerados, JUCE baixada ou metadados de repositório Git.

## Não executado neste ambiente

- Compilação final com MSVC / Windows SDK e execução do workflow GitHub.
- Abertura e reprodução em uma DAW Windows; envio físico de controlador USB.
- Interação real de mouse/teclado PC, aparência da janela e comportamento
  de foco/fechamento em um host VST3. Esses caminhos usam o componente
  MidiKeyboardComponent da JUCE; dependem de a DAW enviar as teclas ao plugin.
- Avaliação auditiva e validação por ferramenta de host VST3.

## Como concluir a verificação no Windows

1. Envie o conteúdo desta pasta ao repositório GitHub existente, incluindo
   `.github/workflows`, e execute **Actions → Resonanz Strings - Windows VST3**.
2. Confira a compilação e os dois testes, baixe o artefato e instale a pasta
   VST3 inteira conforme o README.
3. Na DAW, confira primeiro uma nota pelo controlador MIDI com monitoramento
   habilitado; verifique a tecla acesa e a liberação.
4. Clique no piano e solte uma nota; arraste para outra; depois toque A/W/S
   e um acorde A/D/G no teclado PC. Habilite o envio de teclas ao plugin se
   a DAW oferecer essa opção.
5. Com uma nota PC/mouse mantida, mude o foco e depois feche/reabra o editor;
   confirme a liberação após o release, sem pedal sustain pressionado.
6. Confira que os parâmetros, sustain/pitch bend, salvamento da sessão e
   reprodução MIDI com a janela fechada continuam funcionando.

Este ZIP contém **código-fonte atualizado**, não um VST3 Windows pré-compilado.
