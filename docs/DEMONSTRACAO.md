# Roteiro de demonstração (10–12 minutos)

Preparação **antes** de começar (fora dos 10–12 min):

1. Três terminais abertos na raiz do fork.
2. `.venv` criado e dependências instaladas.
3. `dados/` limpo, para mostrar o fluxo desde o início.
4. `make test ETAPA=03 PYTHON=.venv/bin/python` já executado uma vez
   (só para aquecer cache; a execução oficial é durante a demonstração).
5. `build/relatorios/` gerado por `make cobertura`.

Ordem sugerida e tempo-alvo:

| Bloco | Tempo | O que mostra |
|---|---|---|
| Abertura | 30 s | problema, três processos, fork de entrega |
| Estado inicial | 1 min | planta parada, `dados/` vazio, supervisor avisa ausência |
| Ciclo completo | 2 min | três terminais rodando, leituras mudando, comando confirmado |
| Políticas | 1 min 30 s | `nivel` vs. `conservadora`, decisões diferentes |
| Alarme | 1 min | provocar nível baixo, ver alarme na telemetria e na tela |
| Falha com recuperação | 1 min 30 s | JSON inválido, controlador sai != 0, telemetria intacta |
| Histórico persistido | 1 min | fechar e reabrir o supervisor, histórico permanece |
| Testes e cobertura | 2 min | `make test`, explicar dois testes autorais; abrir relatórios |
| Encerramento | 1 min | decisões principais, limitações, trabalhos futuros |

## 1. Abertura (30 s)

Falar, sem abrir nada ainda:

- "Três processos independentes, comunicação por arquivos JSON, sem TCP."
- "Planta é fornecida; controlador em C++; supervisor em Streamlit + SQLite."
- "Entrega individual autorizada pelo docente; fork é
  `tomtom090107-dev/poo-planta-controle`."

## 2. Estado inicial (1 min)

No terminal 3:

    .venv/bin/python -m streamlit run supervisor/app.py --browser.gatherUsageStats=false

Mostrar o aviso "Telemetria indisponivel" — é o comportamento esperado
com `dados/` vazio. Em seguida, abrir o navegador na URL do Streamlit e
deixar visível.

## 3. Ciclo completo (2 min)

Abrir os terminais 1 e 2.

Terminal 1:

    make planta

Terminal 2:

    make controlador

Observar as três saídas: planta escrevendo `planta.json`, controlador
escrevendo `telemetria.json` e `comando_planta.json`, supervisor
mostrando leituras novas, gráfico crescendo e idade abaixo de 5 s.

Mostrar em outro terminal:

    python3 -m json.tool dados/planta.json
    python3 -m json.tool dados/comando_planta.json

Apontar: `ultimo_comando` no `planta.json` é igual ao `id` do
`comando_planta.json` — a confirmação da planta.

## 4. Políticas (1 min 30 s)

Parar o terminal 2 com `Ctrl+C`. Em seguida, no terminal 2:

    ./build/controlador --dados dados --politica conservadora

Mostrar no supervisor que a atuação observada mudou: bomba fixa em 30 %
e aquecedor subindo até a temperatura alvo (30 °C).

Apontar a diferença no código:

- `controlador/aplicacao/politica_nivel.hpp` — ajusta bomba, aquecedor zero.
- `controlador/aplicacao/politica_conservadora.hpp` — aquecedor proporcional, bomba fixa.

Voltar para `nivel` com `Ctrl+C` e `make controlador`, para o próximo
bloco.

## 5. Alarme (1 min)

Com planta e controlador rodando, observar nível no supervisor. Se estiver
estável perto de 50 %, forçar o cenário: no terminal 2, parar o controlador
com `Ctrl+C`. A planta zera atuadores após 5 ciclos (`comando_expirado`);
o nível começa a cair.

Em outro terminal:

    python3 -m json.tool dados/telemetria.json

Procurar `alarmes` — `NIVEL_BAIXO` aparece quando o nível passa de 20 %.
No supervisor, mostrar a tabela de alarmes ativa com severidade `aviso`.

Retomar o controlador com `make controlador`. O alarme desaparece quando
o nível volta para a faixa normal.

## 6. Falha com recuperação (1 min 30 s)

Parar o controlador (`Ctrl+C` no terminal 2). Fazer backup da telemetria:

    cp dados/telemetria.json /tmp/telemetria_antes.json

Corromper o `planta.json` propositalmente:

    printf '{' > dados/planta.json

Rodar o controlador em modo isolado:

    ./build/controlador --dados dados --uma-vez
    echo "exit=$?"

Mostrar: `exit` diferente de zero, mensagem de erro na CLI. Confirmar
que a telemetria não foi alterada:

    diff /tmp/telemetria_antes.json dados/telemetria.json && echo "telemetria intacta"

Deixar a planta reescrever `planta.json` (próximo ciclo). Rodar de novo
o controlador: agora passa. Retomar o loop com `make controlador`.

## 7. Histórico persistido (1 min)

No supervisor (navegador), observar o gráfico com várias leituras.

Fechar o Streamlit com `Ctrl+C` no terminal 3. Reabrir:

    .venv/bin/python -m streamlit run supervisor/app.py --browser.gatherUsageStats=false

O gráfico volta com o histórico, porque está em `dados/historico.db`.
Mostrar que rodar de novo não duplica: contar linhas antes e depois.

    sqlite3 dados/historico.db "SELECT COUNT(*) FROM leituras;"

Se `sqlite3` não estiver disponível, usar Python:

    python3 -c "import sqlite3; print(sqlite3.connect('dados/historico.db').execute('SELECT COUNT(*) FROM leituras').fetchone())"

## 8. Testes e cobertura (2 min)

Parar planta e controlador (`Ctrl+C` nos terminais 1 e 2). Rodar:

    make test ETAPA=03 PYTHON=.venv/bin/python

Mostrar no final: `Resumo: PASSOU; 11 executaveis autorais C++ e 30
casos autorais Python.` Escolher dois testes e explicar:

- `autorais_politicas::testa_decisoes_diferentes_mesma_entrada` —
  comprova que as duas políticas decidem diferente para a mesma
  aquisição (nivel: bomba 100, aquecedor 0; conservadora: bomba 30,
  aquecedor 100).
- `autorais_alarmes::testa_fronteira_nivel_baixo` — comprova a fronteira
  `20.0` (sem alarme) vs. `19.999` (com alarme).

Rodar `make cobertura ETAPA=03 PYTHON=.venv/bin/python`. Abrir os HTMLs:

    build/relatorios/cpp/index.html
    build/relatorios/python/index.html

Mostrar C++ 86,2 % em 501 linhas autorais. Explicar: o número subiu
depois de mover `json.hpp` para `vendor/`; sem isso, media a biblioteca.
Explicar uma lacuna: `app.py` linhas 89, 99, 109 — ramos do Streamlit
não exercitados por `AppTest`.

## 9. Encerramento (1 min)

Fechar o Streamlit (`Ctrl+C` no terminal 3). Resumir oralmente:

- **Três padrões entregues:** Strategy (`Politica`), Command (`Comando`
  + `GerenciadorComando`), Repository (`RepositorioEstado` +
  `RepositorioHistorico`). O requisito era dois.
- **Cinco alarmes com fronteira explícita**, dois deles de comunicação
  (`erro_comando`, `comando_expirado`), não só de grandeza.
- **Idempotência:** o par `(sessao, ciclo)` é a identidade de
  processamento. Mesmo ciclo não gera comando novo; mesmo ciclo não
  duplica histórico.
- **O que ficou de fora, e por quê:** Observer (não há múltiplos
  observadores), TCP (bônus, sem substituir requisito básico).

Encerrar com uma frase: "O código está pronto; a documentação
completa está no README, no UML e no AI_LOG."

## Notas para a defesa individual

Perguntas prováveis e respostas curtas:

- **"Por que `vendor/json.hpp` e não `apt`?"** Build offline, sem
  dependência de rede na defesa, e a métrica de cobertura mede só o
  código autoral (86,2 % em 501 linhas, não 53,2 % em 3801).
- **"Por que Strategy e não Observer?"** Strategy resolve variação de
  política; Observer resolve notificação desacoplada quando há vários
  observadores reagindo a eventos. Aqui, `AvaliadorAlarmes` é função
  pura chamada uma vez por ciclo; Observer seria fachada.
- **"Como o controlador evita reenviar comando ao reler o mesmo ciclo?"**
  Persiste `(sessao, ultimo_ciclo, proximo_id)` em
  `controlador_estado.json` entre execuções `--uma-vez`; mesmo ciclo
  retorna `false` sem tocar no arquivo de comando.
- **"O que acontece se a planta reiniciar?"** A sessão muda. O
  `GerenciadorComando` detecta sessão diferente e reinicia a numeração
  de `id`; o `id` no próximo comando é `max(1, ultimo_comando + 1)`.
- **"Como o histórico não duplica ao atualizar a tela?"** PK composta
  `(sessao, ciclo)` no SQLite; `INSERT` que colide retorna `False` e
  não altera a linha existente.
- **"O que a cobertura não prova?"** Que o resultado está correto.
  Cobertura mede execução de linha; a matriz de testes da seção 6
  registra o comportamento esperado de cada caso.
