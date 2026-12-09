# Resonanz Strings

Instrumento MIDI **VST3 para Windows x64**, desenvolvido em C++17 com JUCE 8.0.6. Não é um efeito de entrada de áudio nem uma simulação no navegador.

## Síntese

Modelo físico de corda friccionada com dois caminhos de guia de onda digital, atrasos fracionários, reflexões na ponte/nut, perdas dependentes do amortecimento, contato não linear stick/slip do arco e seis modos ressonantes do corpo. Não usa samples, soundfonts ou serviços externos. O timbre é uma aproximação física: não foi calibrado com medições de um violino real e não se promete equivalência a uma gravação acústica. O realismo precisa de audição e ajuste em uma DAW Windows.

- Oito vozes com roubo da voz mais antiga; ataque do arco de 30 ms e soltura de 120 ms.
- Controles automatizáveis: pressão, velocidade e posição do arco, ressonância do corpo, amortecimento, vibrato e saída (-36 a +12 dB).
- Velocidade MIDI influencia o arco; CC1 acrescenta vibrato, CC11 controla expressão, CC64 sustenta notas; pitch bend de ±2 semitons.
- CC120 interrompe o som; CC123 solta todas as notas. Todos os canais MIDI alimentam o mesmo instrumento (não é multitimbral/MPE).
- Teclado virtual, medidor de pico, interface redimensionável e estado dos parâmetros salvo pela DAW.
- Saída mono ou estéreo dual-mono, sem latência declarada e sem reverberação embutida.

## Segurança de áudio

O **último processamento de áudio no `processBlock`** é `OutputSafety::process`: saneamento de NaN/infinito, limiter estéreo vinculado com ataque instantâneo e recuperação de 80 ms, clipper final em **-1 dBFS (±0,891250938)** e saneamento explícito de valores abaixo de `1e-20`. `juce::ScopedNoDenormals` também ativa FTZ/DAZ onde há suporte. Estados da síntese são saneados e os atrasos limitados para não propagar erros numéricos.

Esse é um limiter de **pico de amostra**, não true-peak/inter-sample: não substitui a proteção do sistema de monitoração nem garante ausência de picos na conversão analógica. Não há opção de desligar a proteção. A síntese não aloca memória por amostra; buffers de guia de onda são pré-alocados. A fila do teclado virtual usa a implementação padrão do JUCE.

## Compilação somente Windows

Requisitos: Windows 10/11 x64, Visual Studio 2022 com **Desktop development with C++**, Windows SDK, CMake ≥3.22, Git e acesso à internet para baixar JUCE. O CMake recusa outros sistemas operacionais para o plugin. O projeto não gera AU, AAX, VST2, standalone, Linux ou macOS.

Na raiz do repositório que contém `native/` e `.github/`:

```powershell
cmake -S native/resonanz-strings -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Resultado: `build/ResonanzStrings_artefacts/Release/VST3/Resonanz Strings.vst3/`.

## GitHub Actions

1. Extraia o ZIP e envie **o conteúdo** da pasta `Resonanz-Strings-Project` à raiz de um repositório GitHub. Inclua a pasta oculta `.github`; não coloque tudo dentro de uma pasta adicional.
2. Abra **Actions → Resonanz Strings - Windows VST3 → Run workflow**. O fluxo também executa em push/pull request quando os arquivos nativos mudam.
3. O fluxo compila em `windows-2022` com MSVC x64 e executa os testes DSP e os testes reais do `processBlock`. Falhas bloqueiam o empacotamento.
4. Baixe o artefato **Resonanz-Strings-Windows-x64**. Extraia o ZIP de artefatos do GitHub e o ZIP do plugin que ele contém; preserve a pasta `.vst3` inteira.

O pacote entregue aqui contém **código-fonte**, não um binário Windows pré-compilado. O fluxo está preparado, mas não foi executado em um repositório GitHub nesta entrega. Binário sem assinatura digital; nenhum certificado está incluído. Para distribuí-lo, teste e assine com seu próprio certificado se necessário.

## Testes e limites de validação

`tests/DSPTests.cpp` verifica NaN, infinito, denormals, teto/ganho estéreo, energia audível, periodicidade A4, 44,1/48/96/192 kHz, controles extremos, roubo de voz e término da cauda. Pode ser executado isoladamente com um compilador C++17 sem JUCE:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -ISource tests/DSPTests.cpp -o dsp-tests
./dsp-tests
```

`tests/ProcessorTests.cpp` verifica o processador JUCE real: timestamp MIDI, geração de áudio, teto, finitude, denormals, estado e all-sound-off. É executado no fluxo Windows. Antes de distribuir, abra em uma DAW Windows (por exemplo REAPER/Cubase), teste automação, diferentes tamanhos de bloco, recuperação de sessão e suspensão; passe também um validador VST3/pluginval. A compilação Windows e a integração com uma DAW não foram verificadas neste ambiente.

## Licenças

JUCE 8 usa licenciamento comercial ou AGPLv3, conforme os termos oficiais: https://juce.com/legal/juce-8-licence/ . Para distribuição proprietária/comercial, obtenha uma licença JUCE compatível; para distribuição sob AGPL, cumpra suas exigências, inclusive código-fonte e avisos. Os arquivos JUCE baixados não são incluídos neste ZIP. Revise também os termos do VST3 SDK incluído pelo JUCE. Este projeto não atribui uma licença de distribuição aos seus arquivos originais: o titular deve definir a licença antes de publicar/distribuir. Nenhuma chave, conta ou licença é fornecida.


## Atualização da interface e compilação

- A arte `Resources/ResonanzStringsArtwork.png` é incorporada ao binário VST3 por `juce_add_binary_data`; não é necessário distribuir a imagem separadamente.
- A interface exibe a arte na faixa superior e mantém os controles de síntese, presets, teclado MIDI e medidor de saída.
- A exportação de presets usa `JucePlugin_ManufacturerCode` (nome correto da macro JUCE) e `JucePlugin_PluginCode`, com `JuceHeader.h` incluído para disponibilizar as definições geradas.
