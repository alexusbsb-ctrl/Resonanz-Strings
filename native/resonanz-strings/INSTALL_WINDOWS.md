# Instalar Resonanz Strings no Windows

1. Feche sua DAW. Extraia o pacote compilado obtido no GitHub Actions.
2. Copie a **pasta inteira** `Resonanz Strings.vst3` para:
   `C:\Program Files\Common Files\VST3\`
   Essa operação pode pedir autorização de administrador. Não copie apenas o arquivo interno do bundle.
3. Abra sua DAW Windows x64, atualize a lista de plugins e adicione **Resonanz Strings** como instrumento em uma trilha MIDI.
4. Conecte seu teclado MIDI ou use o teclado virtual. Comece com a monitoração baixa e toque entre G3 e A6 para avaliar o timbre.
5. Ajuste pressão, velocidade e posição do arco; use CC1 para vibrato e CC11 para expressão.

O limiter/clipper é obrigatório e limita picos de amostra a -1 dBFS. Não é um limiter true-peak e não substitui o cuidado com o volume de monitoração.

Suporte: Windows 10/11 x64, host VST3 x64. Este pacote não inclui instalador, assinatura digital, AU/AAX/VST2 ou versão macOS/Linux. Consulte `README.md` do código-fonte para requisitos e licenças.
