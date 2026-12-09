# Validação desta entrega

## Executado neste ambiente

- Testes DSP em C++17: todos passaram.
- AddressSanitizer e UndefinedBehaviorSanitizer: nenhuma falha detectada nos cenários testados.
- NaN, infinidades positivas/negativas e denormals: saída convertida em zero.
- Limiter/clipper: teto de -1 dBFS confirmado, incluindo overload e valores float extremos; ganho vinculado entre canais confirmado.
- Energia audível e periodicidade de A4 em 44,1/48/96/192 kHz: passaram. Frequências estimadas por autocorrelação: 441,00 / 444,44 / 442,40 / 440,37 Hz. A afinação é aproximada e ainda requer calibração perceptiva.
- Controles extremos, oito vozes/roubo de voz, release, all-sound-off, sustain e retrigger: cenários passaram.
- Verificação de sintaxe C++ dos arquivos do processador, editor e teste de integração com os cabeçalhos originais JUCE 8.0.6: passou. Isso não equivale a linkar um plugin Windows.
- YAML do GitHub Actions: analisado; runner Windows e etapa de testes conferidos.

## Não executado neste ambiente

- Compilação/linkedição MSVC Windows x64 ou geração do binário VST3.
- Execução do workflow em um repositório GitHub.
- Execução de `ProcessorTests` com JUCE ligado: o workflow Windows executará esses testes antes de empacotar.
- Carregamento/validação em DAW Windows, pluginval ou validador oficial VST3.
- Audição crítica, comparação com violino acústico, medição de CPU em tempo real e verificação da interface nativa em Windows.
- Assinatura digital e definição da licença do código original.

O ZIP é um projeto fonte completo com fluxo de compilação preparado; não contém um VST3 pré-compilado nem uma garantia de realismo acústico. O teste do limiter é de pico de amostra, não true-peak.


## Revisão da interface (correção solicitada)

- A arte incorporada agora é exibida por `juce::ImageComponent`, com proporção preservada e sem depender do desenho manual em `paint()`.
- O seletor de presets é inicializado explicitamente com o programa ativo; os oito nomes continuam sendo adicionados a partir de `getNumPrograms()` e `getProgramName()`.
- O layout foi reorganizado para dar uma área própria à arte, ao seletor e aos controles.
- Esta revisão foi verificada estaticamente no código-fonte e no conteúdo do ZIP. A compilação MSVC/Windows e a abertura em uma DAW ainda precisam ser executadas no GitHub Actions/Windows.
