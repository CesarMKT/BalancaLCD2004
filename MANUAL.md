# Manual de Instruções - Balança de Mistura de Tintas

Este manual detalha a operação, calibração e os procedimentos de diagnóstico da balança de mistura de tintas baseada em Arduino.

---

## ⚖️ Operação Básica

### 1. Inicialização
*   Ligue a balança. O display LCD exibirá:
    ```text
       BALANCA TINTAS
       INICIALIZANDO
       Aguarde, zerando...
    ```
*   **Importante**: Não deixe nenhum peso sobre a balança durante a inicialização, pois ela realiza uma autotara/autozero para calibrar o ponto zero inicial.

### 2. Medição com Recipiente (TARA)
1.  Coloque o recipiente vazio sobre a balança. O visor exibirá o peso do recipiente.
2.  Pressione o botão **TARA** na balança (ou envie o comando `T` pelo computador).
3.  O visor mudará para `0.00 g` e a palavra `[ESTAVEL]` aparecerá na terceira linha.
4.  Adicione a tinta até atingir o peso alvo.

### 3. Alternando Unidade de Medida
*   Pressione o botão **UNIDADE** para alternar a exibição no LCD entre Gramas (`g`) e Quilogramas (`kg`).
*   A unidade selecionada afeta também o formato de exibição no LCD e o retorno via porta Serial.

### 4. Confirmação (Botão OK)
*   Após pesar um componente, pressione o botão **OK**. A balança enviará o sinal de confirmação `OK` para o computador e exibirá temporariamente no visor `OK CONFIRMADO!`, indicando ao sistema gerenciador que o peso foi aceito e está pronto para o próximo passo.

---

## 🛠️ Procedimento de Calibração

Caso perceba desvios de precisão na pesagem, execute o procedimento de calibração a seguir:

### Requisitos:
*   Um computador conectado ao Arduino via USB.
*   Um software de terminal serial (pode ser o Monitor Serial do Arduino IDE configurado para **9600 baud**).
*   Um **peso padrão conhecido** (ex: um peso de calibração de 1000g ou outro objeto de peso exato conhecido).

### Passo a Passo:
1.  Remova qualquer peso da balança.
2.  No Monitor Serial, envie o comando `T` para zerar (tarar) a balança. O visor deve exibir `0.00 g`.
3.  Coloque o seu peso padrão (ex: de 1000g) centralizado no prato da balança.
4.  No campo de envio do terminal serial, digite o comando correspondente ao valor do peso:
    *   Exemplo para peso de 1000 gramas:
        ```text
        CAL=1000.0
        ```
5.  Aperte **Enter** para enviar.
6.  O display LCD exibirá `CALIBRANDO...` e em seguida mostrará o novo fator calculado. A balança enviará de volta via Serial a confirmação:
    ```text
    CALIBRACAO OK! Fator: <NovoFator>
    ```
7.  Remova o peso. A balança está calibrada e o valor permanecerá salvo permanentemente, mesmo que ela seja desligada.

---

## 🔍 Solução de Problemas

*   **O peso oscila demais ou não entra em modo `[ESTAVEL]`**:
    *   Verifique se a balança está sobre uma mesa firme e sem correntes de vento no sensor.
    *   A margem de estabilidade está configurada para `0.15g`. Caso necessário, este parâmetro pode ser ligeiramente aumentado no código do Arduino (`margemEstabilidade`).
*   **O LCD não acende ou não exibe texto**:
    *   Verifique o potenciômetro de contraste localizado na parte de trás da placa adaptadora I2C do display LCD. Use uma chave de fenda pequena para ajustá-lo até as letras ficarem nítidas.
*   **Erro `ES` no terminal Serial**:
    *   O comando enviado pelo computador não foi reconhecido. Certifique-se de enviar comandos em maiúsculas (ex: `S`, `SI`, `T`, `Z`).
