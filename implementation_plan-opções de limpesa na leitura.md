# Plano de Implementação - Tratamento de Ruído e Estabilidade (HX711)

Este plano apresenta opções para reduzir a oscilação nas casas decimais da leitura da célula de carga (HX711) no Arduino, mantendo o código de processamento e exibição do LCD limpos e separados.

---

## 🔍 Levantamento da Abordagem Atual

No código atual, a leitura é feita por:
```cpp
pesoAtual = scale.get_units(3);
```
**Análise**:
*   Esse método simplesmente obtém 3 leituras rápidas da biblioteca `HX711` e tira a média.
*   **Limitação**: 3 amostras são insuficientes para remover ruídos elétricos de alta frequência ou vibrações mecânicas da célula de carga de 5Kg, resultando em oscilações frequentes de até ±0.5g ou mais nas casas decimais.

---

## 🛠️ Opções de Recursos de Software para Filtro

Para suavizar a leitura sem afetar o desempenho e mantendo toda a lógica de cálculo fora da renderização do LCD, podemos adotar um dos seguintes métodos na função `lerPeso()`:

### Opção 1: Filtro Exponencial Adaptativo (Recomendado)
Aplica um peso dinâmico ($\alpha$) na nova leitura com base no tamanho da variação.
*   **Como funciona**:
    *   Se a variação de peso for **pequena** (balança em repouso ou ajuste fino), o filtro fica **forte** (ex: $\alpha = 0.05$). A oscilação some.
    *   Se a variação de peso for **grande** (colocando pote ou despejando tinta), o filtro fica **fraco** (ex: $\alpha = 0.8$) para responder instantaneamente sem lentidão.
*   **Vantagens**: Excelente tempo de resposta para despejar tintas, e estabilidade perfeita ao parar. Não usa arrays/buffers de memória.

### Opção 2: Média Móvel Ponderada (Moving Average)
Mantém um histórico (buffer) das últimas 10 ou 15 leituras e calcula a média a cada ciclo.
*   **Como funciona**:
    *   Mantém um array de tamanho $N$. Toda vez que uma nova leitura é feita, ela substitui a mais antiga.
*   **Vantagens**: Muito estável e fácil de implementar.
*   **Desvantagens**: Adiciona um pequeno atraso (delay de resposta) ao despejar a tinta rapidamente.

### Opção 3: Filtro Mediano (Rejeição de Outliers)
Tira 5 ou 7 amostras, ordena os valores de forma crescente e descarta os extremos (maior e menor valor), tirando a média apenas dos valores centrais.
*   **Como funciona**: Limpa picos espúrios de ruído elétrico da rede elétrica ou pequenas batidas na mesa.
*   **Vantagens**: Protege contra leituras erráticas extremas.

---

## 📋 Proposta de Implementação (Filtro Exponencial Adaptativo)

Para implementar a **Opção 1** de forma limpa, as alterações serão focadas exclusivamente dentro da função `lerPeso()` e nas variáveis globais associadas. O display LCD continuará lendo a variável global `pesoAtual` já suavizada, sem fazer nenhum cálculo internamente.

### Estrutura do Novo Código da Função `lerPeso`:

```cpp
void lerPeso() {
  if (scale.is_ready()) {
    // 1. Obtém leitura rápida bruta da célula de carga
    float pesoBruto = scale.get_units(1);
    
    // 2. Calcula a diferença para determinar se houve variação brusca
    float diferenca = abs(pesoBruto - pesoAtual);
    float alpha;

    // Lógica adaptativa para o fator do filtro (alpha)
    if (diferenca > 15.0) {
      alpha = 0.70; // Grande mudança: resposta rápida
    } else if (diferenca > 1.0) {
      alpha = 0.30; // Mudança média: resposta moderada
    } else {
      alpha = 0.06; // Repouso ou ajuste fino: filtro muito forte para travar a oscilação
    }

    // 3. Aplicação da fórmula do Filtro Exponencial
    pesoAtual = (alpha * pesoBruto) + ((1.0 - alpha) * pesoAtual);

    // 4. Lógica de estabilidade baseada no peso filtrado
    if (abs(pesoAtual - pesoAnterior) > margemEstabilidade) {
      pesoEstavel = false;
      ultimoTempoEstabilidade = millis();
    } else if (millis() - ultimoTempoEstabilidade > 1000) { // 1 segundo estável
      pesoEstavel = true;
    }
    pesoAnterior = pesoAtual;
  }
}
```

---

## Perguntas para o Usuário

> [!IMPORTANT]
> 1. Você concorda em usar o **Filtro Exponencial Adaptativo (Opção 1)**? Ele é o mais indicado para balanças de tintas porque responde rápido ao despejar tinta e trava as oscilações quando o despejo para.
> 2. Se preferir a **Média Móvel Simples (Opção 2)**, qual tamanho de buffer você gostaria de testar (ex: 10 ou 15 leituras)?
