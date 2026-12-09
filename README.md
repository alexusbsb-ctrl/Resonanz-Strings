# Resonanz Strings

Instrumento VST3 de violino e cello por modelagem física, para **Windows x64**.
Versão 1.0.0 com teclado virtual. C++17, JUCE 8.0.6 e Synthesis ToolKit (STK) 4.6.2.

## Conteúdo

- Modelo de corda friccionada por guia de onda digital STK Bowed: propagação da corda,
  interação não linear arco/corda e ressonâncias de corpo; sem biblioteca de samples.
- Violino: resposta de corpo original do STK. Cello: perfil de corpo próprio com
  ressonâncias mais baixas e maior amortecimento. São timbres sintetizados, não
  gravações nem uma simulação certificada de instrumentos acústicos específicos.
- Oito vozes; entrada MIDI com velocity, pitch bend ±2 semitons, sustain CC64,
  All Notes Off CC123 e All Sound Off CC120.
- Pressão e posição do arco, vibrato, ataque, release e ganho de saída automatizáveis.
  Selecionar instrumento afeta as próximas notas; as já ativas conservam seu corpo.
- Saída mono ou estéreo; estado de parâmetros salvo pela DAW.
- Piano virtual por mouse, teclado do PC e indicação das notas recebidas do controlador MIDI.
- Segurança sempre ativa no **fim de processBlock**: ScopedNoDenormals, limpeza de
  NaN/Inf e valores menores que 1e-20, limiter de pico estéreo vinculado com ataque
  instantâneo e release de 80 ms, soft clipper e teto final de **-1 dBFS**.
  Não há bypass da proteção. Não é limiter true-peak: picos entre amostras não são medidos.

## Tocar com o teclado virtual

O piano aparece abaixo dos controles, preservando todos os parâmetros existentes.

- **Controlador MIDI:** na DAW, escolha seu controlador como entrada da pista,
  arme a pista e habilite o monitoramento MIDI conforme a DAW. O VST3 recebe
  MIDI pela DAW, não abre diretamente a porta USB. Os 16 canais são aceitos;
  notas recebidas acendem no piano. Sustain e pitch bend continuam funcionando.
- **Mouse:** clique nas teclas do piano e mantenha pressionado para sustentar a
  nota; solte para liberar. Arrastar com o botão pressionado muda a nota.
  A altura do clique determina a intensidade. As setas laterais percorrem
  o intervalo MIDI 12–108.
- **Teclado do PC:** primeiro clique no piano para dar foco à janela. Se a DAW
  tiver uma opção de enviar teclas ao plugin, habilite-a; atalhos capturados
  pela própria DAW não chegam ao VST3. A sequência abaixo toca cromaticamente:

  | Tecla PC | A | W | S | E | D | F | T | G | Y | H | U | J | K | O | L | P | ; | ' |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
  | Nota | C4 | C#4 | D4 | D#4 | E4 | F4 | F#4 | G4 | G#4 | A4 | A#4 | B4 | C5 | C#5 | D5 | D#5 | E5 | F5 |

  C4 corresponde ao MIDI 60. O PC usa intensidade fixa de 80%, canal 1;
  é possível pressionar várias teclas para acordes, até o limite de oito vozes
  do instrumento. O alcance do PC é fixo; rolar o piano muda somente a região
  visível. Alguns teclados físicos limitam combinações simultâneas de teclas.
- Ao perder o foco ou fechar o editor, as notas de PC/mouse mantidas pelo editor
  são liberadas, respeitando o release e eventual pedal sustain. O processamento
  MIDI da DAW continua mesmo com o editor fechado.

## Compilar no GitHub (somente Windows)

1. Extraia o ZIP. Crie um repositório GitHub e envie **o conteúdo** da pasta
   `Resonanz-Strings`, de modo que `CMakeLists.txt` fique na raiz do repositório.
2. Inclua a pasta oculta `.github/workflows`; sem ela o GitHub não executa a compilação.
   O upload web pode não incluir arquivos ocultos: prefira Git ou GitHub Desktop.
3. Na aba **Actions**, habilite os workflows se solicitado e abra
   **Resonanz Strings - Windows VST3** → **Run workflow**.
4. Aguarde a execução. O workflow usa Windows Server 2022 / Visual Studio 2022 x64,
   compila o VST3 em Release, executa os testes de DSP e teclado e só depois publica o artefato.
5. Baixe o artefato **Resonanz-Strings-Windows-x64**. Extraia o ZIP do GitHub e o ZIP
   de distribuição que estiver dentro dele.

Também executa em pushes para `main`/`master`, tags `v*` e pull requests.
Não inclui jobs macOS/Linux, AU, AAX, VST2 ou Standalone. As Actions precisam de
acesso à internet para baixar JUCE; STK mínimo e sua licença já estão no projeto.
O workflow foi preparado, mas não foi executado em uma conta GitHub nesta entrega.

## Instalar na DAW

Com a DAW fechada, copie **a pasta inteira** `Resonanz Strings.vst3` para:

```text
C:\Program Files\Common Files\VST3\
```

Pode ser necessário permitir acesso de administrador. Abra uma DAW Windows x64 com
suporte a instrumentos VST3, refaça a busca por plugins e adicione Resonanz Strings
em uma pista de instrumento. Envie notas MIDI. Notas fora de MIDI 12–108 são ignoradas.
Comece com volume de monitoramento baixo: proteção digital não garante volume acústico seguro.

## Compilar localmente no Windows

Instale Visual Studio 2022 com **Desktop development with C++**, Windows SDK,
CMake 3.22 ou mais recente e acesso à internet. Na raiz:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --target ResonanzStrings_VST3 ResonanzCoreTests ResonanzKeyboardTests --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Resultado:
`build/ResonanzStrings_artefacts/Release/VST3/Resonanz Strings.vst3`.

## Projeto e validação

`Source/PluginProcessor.cpp` integra MIDI, estado, síntese e proteção final;
`StringEngine.*` concentra a modelagem; `OutputSafety.h` é independente da JUCE;
`Tests/CoreTests.cpp` testa dados não finitos, denormals, teto, vinculação estéreo,
recuperação, emissão dos dois instrumentos, cinco taxas, polifonia, release e sustain.
`Tests/KeyboardTests.cpp` verifica mapeamento do PC, MIDI externo, mesclagem de
notas da interface, acordes, canais, liberação, reset e geração de áudio.

O núcleo STK opera em 44,1 kHz fixos, com interpolação linear por voz para a taxa da
DAW: não altera o sample rate global do STK, permitindo instâncias em taxas diferentes.
A interpolação não é um resampler band-limited; em taxas baixas pode haver aliasing.
As alocações dos modelos ocorrem fora do callback. A integração do teclado usa
a sincronização breve de MidiKeyboardState da JUCE para mesclar os eventos da interface.
A troca/roubo de voz é imediato e pode produzir cliques; não é legato orquestral avançado.
Não há reverb, MPE, round robins, instalador, assinatura digital nem DRM.

Para validar apenas o núcleo sem gerar plugin (inclusive em outro sistema):

```sh
cmake -S . -B build-core -DRESONANZ_CORE_TESTS_ONLY=ON -DBUILD_TESTING=ON
cmake --build build-core --parallel 2
ctest --test-dir build-core --output-on-failure
```

A compilação VST3 e abertura em uma DAW Windows dependem da execução no Windows;
não são apresentadas como verificadas nesta entrega. Testes de DSP não substituem
avaliação auditiva, teste em DAWs reais ou validação de host VST3.

## Licenças

O código autoral desta entrega é disponibilizado sob **AGPL-3.0-only** (arquivo
`LICENSE`), compatível com a opção aberta de JUCE 8. Veja `THIRD_PARTY_NOTICES.md`.
Para distribuição fechada/comercial, obtenha as licenças e permissões apropriadas;
uma licença comercial JUCE, sozinha, não muda a licença deste código.
O nome de fabricante técnico usado é `Resonanz Audio`; os IDs de plugin estão no
CMake. Antes de distribuir outro produto, reserve IDs próprios para evitar colisões.
