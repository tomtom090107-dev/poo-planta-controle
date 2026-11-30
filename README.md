# Planta, controlador e supervisório — entrega final

> Trabalho individual, autorizado pelo docente. Fork de entrega:
> `tomtom090107-dev/poo-planta-controle`.

## 1. Identificação e contexto

- **Autor:** Marco A. Oliveira
- **Disciplina:** Programação Orientada a Objetos — projeto final 2026/2
- **Fork base:** `rafaelrezo/poo-planta-controle` (material do docente)
- **Fork de entrega:** `tomtom090107-dev/poo-planta-controle`
- **Modalidade:** trabalho individual, autorizado pelo docente por ausência
  de dupla. A autorização está registrada por mensagem do docente.
- **Data de entrega:** 08/12/2026

Este documento é o guia de leitura da entrega. Ele explica o cenário, as
decisões de projeto, os padrões aplicados, os testes, a cobertura e os
limites conhecidos. O material original do starter está preservado em
`docs/README_STARTER.md`; o contrato JSON completo está em
`docs/CONTRATO.md`; o guia de testes do starter, em `docs/TESTES.md`.

## 2. Cenário e limites

### 2.1 Processo simulado

Tanque didático com duas grandezas e dois atuadores:

| Grandeza | Tag | Unidade | Faixa | Leitura |
|---|---|---|---|---|
| Nível | `LT-01` | `%` | 0–100 | contínua, ruído em [-0.2, 0.2] |
| Temperatura | `TT-01` | `C` | 0–100 | contínua, ruído em [-0.1, 0.1] |

| Atuador | Faixa | Efeito por ciclo |
|---|---|---|
| Bomba | 0–100 % | aumenta o nível em até 3 pontos (proporcional); consumo fixo de 1 ponto |
| Aquecedor | 0–100 % | acrescenta até 1.5 °C; relaxamento de 4 % em direção a 20 °C |

Parâmetros de controle escolhidos e testados:

- **Política `nivel`:** alvo 50 %, ganho 4 → bomba = `clamp(50 + 4·(alvo − nível), 0, 100)`; aquecedor fixo em 0.
- **Política `conservadora`:** alvo 30 °C, ganho 20 → aquecedor = `clamp(50 + 20·(alvo − temp), 0, 100)`; bomba fixa em 30 %.
- **Limiares de alarme:** nível baixo < 20 %, nível alto > 85 %, temperatura alta > 40 °C.
- **Timeout de atuação:** 5 ciclos, configurável com `--timeout-comando` na planta.
- **Limiar de obsolescência no supervisor:** 5 s por padrão, ajustável com `POO_IDADE_MAX`.

### 2.2 O que o modelo **não** é

A dinâmica é didática, com equações lineares e perturbação pseudoaleatória.
Ela não representa um tanque físico calibrado, não inclui inércia térmica,
perda de carga, saturação de bomba real, nem não linearidades. Os limiares
de alarme e os alvos das políticas são escolhas de engenharia justificadas
nos testes, não parâmetros medidos em campo.

### 2.3 O que o modelo **não** promete

- **Snapshots, não histórico.** `planta.json` guarda o estado mais recente;
  um leitor lento pode perder ciclos. O histórico é responsabilidade do
  supervisor (`SQLite`), deduplicado por `(sessao, ciclo)`, sem promessa de
  aquisição sem perdas.
- **Sem transação entre arquivos.** A escrita atômica (`temp + rename`)
  garante documento completo por arquivo, não consistência entre
  `planta.json`, `comando_planta.json` e `telemetria.json` no mesmo instante.
- **Sem TCP.** A versão entregue é 100 % por arquivos JSON locais.

## 3. Arquitetura em uma página

### 3.1 Três processos, um arquivo por escritor

    Planta (Python) --planta.json--> Controlador (C++)
          ^                                  |
          +------comando_planta.json---------+
                                             v
                              Supervisor (Streamlit + SQLite)
                              <--telemetria.json

Arquivos e escritores únicos:

- `dados/planta.json` — escritor: planta; leitor: controlador.
- `dados/comando_planta.json` — escritor: controlador; leitor: planta.
- `dados/telemetria.json` — escritor: controlador; leitor: supervisor.
- `dados/controlador_estado.json` — escritor: controlador.
- `dados/historico.db` — escritor: supervisor (SQLite, dedup por `(sessao, ciclo)`).

### 3.2 Camadas do controlador

    controlador/
    +-- dominio/          value objects com invariantes no construtor
    +-- infraestrutura/   arquivo puro (bytes, sem semantica)
    +-- aplicacao/        servicos que orquestram o dominio
    +-- main.cpp          CLI; exit code != 0 sem tocar telemetria

- dominio: `medicao`, `atuadores`, `aquisicao`, `comando`, `estado_controlador`, `alarme`
- infraestrutura: `leitor_arquivo`, `escritor_arquivo` (temp + rename)
- aplicacao: `validador_aquisicao`, `publicador_telemetria`, `avaliador_alarmes`, `politica` (interface) + `politica_nivel`/`politica_conservadora`, `repositorio_estado`, `gerenciador_comando`

### 3.3 Camadas do supervisor

- `leitor_telemetria.py` — le + valida + calcula idade e obsolescencia
- `repositorio_historico.py` — SQLite com PK `(sessao, ciclo)`
- `exportador_csv.py` — funcao pura: linhas -> CSV
- `apresentacao.py` — tabelas, diagnostico, series (puras)
- `app.py` — Streamlit; delega para os modulos acima

Os quatro primeiros modulos **nao importam Streamlit** — sao testaveis isoladamente.

### 3.4 Fluxo de um ciclo

1. Planta le `comando_planta.json` (se existir) e aplica.
2. Planta calcula proximo estado e grava `planta.json`.
3. Controlador le `planta.json` e valida. Invalido -> exit != 0, sem tocar telemetria.
4. Controlador avalia alarmes e grava `telemetria.json`.
5. Controlador consulta `controlador_estado.json`; mesmo `(sessao, ciclo)` -> nao emite.
6. Caso contrario, aplica politica, monta comando com `id` > `ultimo_comando`, grava `comando_planta.json`, persiste estado.
7. Supervisor le `telemetria.json`, valida, insere no SQLite (`INSERT OR IGNORE`), apresenta.

Diagrama de classes completo em `docs/UML.md`.

## 4. Decisões de projeto

Cada decisão segue o formato: **problema → alternativas → escolha →
justificativa → evidência**. O critério é o que o docente pediu: explicar
por que, não só o que.

### 4.1 Cenário: tanque do starter, sem adaptação

- **Problema:** escolher o domínio do projeto.
- **Alternativas:** irrigação, climatização, reservatório.
- **Escolha:** manter o tanque fornecido (nível + temperatura).
- **Justificativa:** o enunciado diz que adaptar não é requisito para nota máxima; a planta já vem com 12 testes; manter o cenário elimina risco de incompatibilidade com fixtures.
- **Evidência:** `planta/simulador.py` intacto; `test_planta.py` passa sem alteração.

### 4.2 Strategy com duas políticas estruturalmente distintas

- **Problema:** o controlador precisa escolher atuação, mas a política de controle pode mudar (demonstração, ajuste de engenharia).
- **Alternativas:** `if/else` no `main`; uma única política parametrizada por alvo; interface com duas implementações.
- **Escolha:** interface `Politica` com `PoliticaNivel` e `PoliticaConservadora`.
- **Justificativa:** o `if/else` acoplaria a decisão à CLI e impediria testar a política sem compilar o `main`. Uma única política parametrizada não atenderia ao requisito de **duas estratégias com comportamentos distintos**: as duas controlam grandezas diferentes (nível vs. temperatura) e saturam em pontos diferentes. A interface permite testar cada política isoladamente, sem aleatoriedade.
- **Evidência:** `controlador/aplicacao/politica.hpp`, `politica_nivel.hpp`, `politica_conservadora.hpp`; testes em `tests/cpp/autorais_politicas.cpp` (10 casos, incluindo `testa_decisoes_diferentes_mesma_entrada`). Seleção por `--politica nivel|conservadora` em `main.cpp`.

### 4.3 Command com id monotônico e rastreável

- **Problema:** a planta precisa distinguir pedido novo de releitura do mesmo arquivo. Sem identidade no comando, um leitor que reprocessa o mesmo `planta.json` reenviaria a atuação e mascararia timeout.
- **Alternativas:** deduplicar por timestamp; comparar conteúdo do comando; `id` inteiro no comando.
- **Escolha:** `id` inteiro positivo, sempre maior que `ultimo_comando` da aquisição, associado ao par `(sessao, ciclo)`.
- **Justificativa:** timestamp não serve como identidade (o próprio contrato avisa que vários ciclos podem compartilhar o mesmo segundo). Comparar conteúdo não distingue "mesmo comando por coincidência" de "reenvio". O `id` é o mecanismo que a planta já entende: ela rejeita `id <= ultimo_comando`, e ignora `id == ultimo_comando` sem zerar atuadores.
- **Evidência:** `controlador/dominio/comando.hpp`; `controlador/aplicacao/gerenciador_comando.hpp` calcula `id = max(proximo_id_estado, ultimo_comando + 1)`; testes `testa_id_cobre_ultimo_comando` e `testa_mesmo_ciclo_nao_reemite` em `autorais_gerenciador_comando.cpp`.

### 4.4 Repository em dois lugares: estado (C++) e histórico (Python)

- **Problema:** o controlador precisa lembrar, entre execuções `--uma-vez`, qual `(sessao, ciclo)` já processou. O supervisor precisa persistir histórico sem depender da tela.
- **Alternativas:** variável estática em memória; arquivo texto solto; repositório com operações nomeadas.
- **Escolha:** `RepositorioEstado` (C++, `controlador_estado.json`) e `RepositorioHistorico` (Python, SQLite).
- **Justificativa:** memória não sobrevive a `--uma-vez` (e o contrato exige que a releitura do mesmo ciclo não renove comando). Arquivo texto solto espalharia o formato de estado por vários pontos. Repositório isola o formato de persistência e permite testar a lógica sem a camada de cima: `RepositorioEstado` é testado sem `GerenciadorComando`; `RepositorioHistorico` é testado sem Streamlit. Cada um tem a sua identidade: estado é por `sessao` e `(sessao, ciclo)`; histórico é por `(sessao, ciclo)` com chave primária composta.
- **Evidência:** `controlador/aplicacao/repositorio_estado.hpp`, `supervisor/repositorio_historico.py`; testes `autorais_repositorio_estado.cpp` e `autorais_repositorio_historico.py` (round-trip, dedup, arquivo inválido).

### 4.5 Vendorização do json.hpp e efeito na cobertura

- **Problema:** o controlador precisa de uma biblioteca JSON em C++; o contrato sugere nlohmann/json. Instalar via apt/vcpkg criaria dependência externa difícil de reproduzir no WSL da defesa.
- **Alternativas:** apt (`libnlohmann-json3-dev`); FetchContent via CMake; header único vendorizado no repositório.
- **Escolha:** `json.hpp` versão 3.11.3 vendorizado em `controlador/vendor/json.hpp`.
- **Justificativa:** o header único não exige Makefile extra (basta `-Icontrolador/vendor`), não exige internet na defesa e garante a mesma versão em qualquer máquina. O diretório `vendor/` é explicitamente excluído pelo `gcovr` (`--exclude controlador/(vendor|third_party)/`), então a métrica de cobertura mede **apenas** o código autoral.
- **Evidência:** comparativo antes/depois da mudança:
  - Antes (em `controlador/include/`): C++ 53,2% em 3801 linhas.
  - Depois (em `controlador/vendor/`): C++ 86,2% em 501 linhas.
  - A diferença de linhas mostra que o relatório estava medindo a biblioteca, não o código da equipe.

### 4.6 Cinco regras de alarme, não duas

- **Problema:** o enunciado exige pelo menos dois alarmes com regra e fronteira explícitas. Duas regras cumprem o mínimo, mas deixam buracos operacionais: um deles é o próprio comando rejeitado pela planta.
- **Alternativas:** apenas `NIVEL_BAIXO` e `NIVEL_ALTO`; alarmes calculados no supervisor; alarmes calculados no controlador.
- **Escolha:** cinco regras no controlador, avaliadas sobre a aquisição já validada.
- **Justificativa:** o controlador já tem a aquisição validada em mãos; calcular alarmes no supervisor duplicaria a validação e faria dois lugares divergirem. As duas regras de grandeza sozinhas não cobrem falhas de comunicação: `erro_comando` presente e `motivo_seguro == comando_expirado` são condições que o operador precisa ver e que não aparecem em nível ou temperatura. Cinco regras cobrem três falhas de processo e duas de faixa.
- **Evidência:** `controlador/aplicacao/avaliador_alarmes.hpp` (função pura, sem estado) e `tests/cpp/autorais_alarmes.cpp` (8 casos: sem alarme, fronteiras `20.0` vs `19.999` e `85.0` vs `85.001` e `40.0` vs `40.001`, comando inválido, atuação expirada, múltiplos simultâneos, leitura em falha não dispara).

### 4.7 Exceção nos value objects, retorno de erro no validador

- **Problema:** entradas inválidas precisam de tratamento consistente. Usar exceção em todos os níveis mistura violação de invariante com fluxo esperado (JSON malformado é fluxo, não exceção).
- **Alternativas:** só exceções; só retorno de erro; divisão por camada.
- **Escolha:** exceção (`std::invalid_argument`) nos value objects (`Medicao`, `Atuadores`, `Aquisicao`, `Comando`, `EstadoControlador`, `Alarme`); retorno `ResultadoValidacao` no `ValidadorAquisicao`.
- **Justificativa:** os value objects só existem se os invariantes forem verdadeiros — construir um `Medicao` com valor fora de `[0,100]` é bug de programação, não dado do mundo. Exceção é o sinal correto para isso. Já o `ValidadorAquisicao` recebe JSON arbitrário: um arquivo truncado, um tipo trocado, uma chave extra — todas são situações esperadas e o `main` precisa decidir o que fazer (retornar != 0, não sobrescrever telemetria). Exceção aí complicaria o fluxo do `main` sem ganho.
- **Evidência:** construtores dos value objects lançam; `ValidadorAquisicao::validar_texto` retorna `ResultadoValidacao{aquisicao, erro}`; `main` trata o resultado sem `try` no caminho feliz; `testa_falhas_de_construcao` e `testa_forms_invalidos` exercitam os dois estilos.

### 4.8 Sem Observer, sem TCP

- **Problema:** o enunciado sugere Observer como segundo padrão possível, e oferece bônus por TCP.
- **Alternativas:** acrescentar Observer para alarmes; acrescentar TCP para trocar arquivos por socket; entregar apenas por arquivos com três padrões (Strategy + Command + Repository).
- **Escolha:** nenhum dos dois. O segundo padrão é Command, o terceiro é Repository.
- **Justificativa:** Observer resolve notificação desacoplada quando existem vários observadores reagindo a eventos. Aqui, `AvaliadorAlarmes` é função pura chamada uma vez por ciclo: não há múltiplos interessados, não há estado a sincronizar, não há desacoplamento a ganhar. Forçá-lo seria padrão de fachada, o que a seção 5 proíbe ("mudar apenas o nome de duas classes não caracteriza variação"). Sobre TCP: o enunciado diz que a entrega por arquivos pode obter 10 sem a extensão; o bônus não substitui requisito básico. Acrescentar TCP antes de fechar a documentação e o ensaio da demonstração é risco desnecessário.
- **Evidência:** três padrões com necessidade demonstrada — Strategy (`politica.hpp`), Command (`comando.hpp` + `gerenciador_comando.hpp`), Repository (`repositorio_estado.hpp` + `repositorio_historico.py`). O requisito é "pelo menos dois"; entregamos três. Seção 9 (limitações) registra TCP como trabalho futuro, não como promessa.

## 5. Padrões aplicados

Três padrões com necessidade demonstrada. Para cada um: problema,
classes participantes, testes, alternativa mais simples rejeitada.

### 5.1 Strategy

- **Problema:** a política de controle varia (demonstração, ajuste de
  engenharia) sem que a aquisição mude.
- **Classes:** `Politica` (interface), `PoliticaNivel`,
  `PoliticaConservadora`; `GerenciadorComando` consome a interface.
- **Testes:** `autorais_politicas.cpp` — 10 casos com entradas
  conhecidas, saturação em 0 e 100, determinismo, decisões diferentes
  para a mesma aquisição.
- **Alternativa mais simples rejeitada:** `if/else` no `main` por
  `--politica`. Acoplaria a decisão à CLI e impediria testar a política
  sem compilar o `main`.

### 5.2 Command

- **Problema:** a solicitação de atuação precisa de identidade para
  distinguir pedido novo de releitura do mesmo arquivo.
- **Classes:** `Comando` (value object com `id`); `GerenciadorComando`
  monta e publica o comando, guardando o par `(sessao, ciclo, id)` em
  `RepositorioEstado`.
- **Testes:** `autorais_comando.cpp` (invariantes e fronteiras);
  `autorais_gerenciador_comando.cpp` — emissão inicial, mesmo ciclo não
  reemite, ciclo novo incrementa `id`, reinício de sessão reinicia `id`,
  `id` cobre `ultimo_comando + 1`, ciclo fora de ordem ignorado,
  persistência entre instâncias.
- **Alternativa mais simples rejeitada:** deduplicar por timestamp.
  O contrato avisa que vários ciclos podem compartilhar o mesmo segundo;
  timestamp não é identidade.

### 5.3 Repository

- **Problema:** isolar persistência (estado do controlador e histórico
  do supervisor) das camadas que decidem e das que apresentam.
- **Classes:** `RepositorioEstado` (C++, arquivo JSON com escrita
  atômica); `RepositorioHistorico` (Python, SQLite com PK composta).
- **Testes:** `autorais_repositorio_estado.cpp` (round-trip, ausente,
  inválido, substituição); `autorais_repositorio_historico.py` (caso
  comum, dedup `(sessao, ciclo)`, sessões distintas, alarmes em JSON,
  leitura em falha, consulta vazia, limite).
- **Alternativa mais simples rejeitada:** variável estática em memória.
  Não sobrevive a `--uma-vez`, que é o modo exigido pelo contrato.

Com três padrões entregues (mínimo exigido é dois), a entrega cumpre a
seção 5 do enunciado sem precisar justificar Observer artificial.

## 6. Matriz de testes

Cada linha relaciona objeto, comportamento verificado, tipo de caso
(comum/fronteira/falha), arquivo de teste e lacuna conhecida.

### 6.1 C++ — testes autorais

| Objeto / método | Comportamento | Caso | Teste | Lacuna |
|---|---|---|---|---|
| `Medicao` construtor | guarda valor válido | comum | `autorais_medicao::testa_caso_comum` | — |
| `Medicao` construtor | aceita 0 e 100 | fronteira | `::testa_fronteiras` | — |
| `Medicao` construtor | recusa -1, 101, NaN, Inf, unidade errada, operando sem valor, falha com valor | falha | `::testa_falhas_de_construcao` | — |
| `Medicao` estado | falha preserva unidade e ausência de valor | fronteira | `::testa_estado_falha` | — |
| `Atuadores` construtor | guarda bomba e aquecedor | comum | `autorais_atuadores::testa_caso_comum` | — |
| `Atuadores` construtor | aceita 0/0, 100/100, 0/100 | fronteira | `::testa_fronteiras` | — |
| `Atuadores` construtor | recusa -1, 101, NaN, Inf | falha | `::testa_falhas_de_construcao` | — |
| `Aquisicao` construtor | envelope válido com 2 leituras | comum | `autorais_aquisicao::testa_caso_comum` | — |
| `Aquisicao` construtor | ciclo 1, ultimo_comando 0, motivo presente | fronteira | `::testa_fronteiras` | — |
| `Aquisicao` construtor | versão != 1, sessão vazia, ciclo 0, timestamp vazio, sem leituras, ultimo_comando negativo | falha | `::testa_falhas_de_construcao` | — |
| `LeitorArquivo` / `EscritorArquivo` | round-trip e rename atômico | comum | `autorais_infraestrutura::testa_roundtrip` | — |
| `EscritorArquivo` | substituição de conteúdo | comum | `::testa_substituicao` | — |
| `LeitorArquivo` | arquivo ausente lança | falha | `::testa_leitura_ausente` | — |
| `ValidadorAquisicao` | JSON válido passa | comum | `autorais_validador::testa_valido` | — |
| `ValidadorAquisicao` | `{`, `null`, `[]`, `{}` rejeitados com erro | falha | `::testa_forms_invalidos` | — |
| `ValidadorAquisicao` | tipos errados (versão booleana/string, bomba booleana, unidade errada) | falha | `::testa_tipos_errados` | — |
| `ValidadorAquisicao` | atuador extra rejeitado | falha | `::testa_atuador_extra` | — |
| `ValidadorAquisicao` | bomba 150, nível -1 rejeitados | fronteira | `::testa_fora_de_faixa` | — |
| `ValidadorAquisicao` | timestamp sem T/Z rejeitado | falha | `::testa_timestamp_invalido` | — |
| `PublicadorTelemetria` | campos preservados + alarmes | comum | `autorais_publicador::testa_publicacao_com_alarmes` | — |
| `PublicadorTelemetria` | nulos e alarmes vazios | fronteira | `::testa_publicacao_sem_alarmes_e_nulos` | — |
| `Comando` construtor | id 5, sessão, atuadores | comum | `autorais_comando::testa_caso_comum` | — |
| `Comando` construtor | id 1, extremos 0/100 | fronteira | `::testa_fronteiras` | — |
| `Comando` construtor | versão 2, sessão vazia, id 0, id negativo | falha | `::testa_falhas` | — |
| `PoliticaNivel` | nível 50 -> bomba 50; nível 49 -> 54; nível 51 -> 46 | comum | `autorais_politicas::testa_nivel_*` | — |
| `PoliticaNivel` | nível 30 satura 100; nível 70 satura 0 | fronteira | `::testa_nivel_*_satura_*` | — |
| `PoliticaConservadora` | temp 30 -> aquecedor 50; temp 20 -> 100; temp 40 -> 0 | comum/fronteira | `::testa_conservadora_*` | — |
| Políticas | decisões diferentes para mesma aquisição | comum | `::testa_decisoes_diferentes_mesma_entrada` | — |
| Políticas | determinismo | comum | `::testa_determinismo` | — |
| Políticas | leitura em falha ignorada | falha | `::testa_leitura_falha_ignora` | — |
| `RepositorioEstado` | round-trip JSON | comum | `autorais_repositorio_estado::testa_caso_comum` | — |
| `RepositorioEstado` | ausente e versão errada -> nullopt | falha | `::testa_arquivo_ausente`, `::testa_arquivo_invalido` | — |
| `RepositorioEstado` | substituição | comum | `::testa_substituicao` | — |
| `GerenciadorComando` | emissão inicial com id 1 | comum | `autorais_gerenciador_comando::testa_emissao_inicial` | — |
| `GerenciadorComando` | mesmo ciclo não reemite | fronteira | `::testa_mesmo_ciclo_nao_reemite` | — |
| `GerenciadorComando` | id incrementa por ciclo | comum | `::testa_ciclo_avanca_emite_novo_id` | — |
| `GerenciadorComando` | reinício de sessão reinicia id | fronteira | `::testa_reinicio_de_sessao_reinicia_id` | — |
| `GerenciadorComando` | id > ultimo_comando | fronteira | `::testa_id_cobre_ultimo_comando` | — |
| `GerenciadorComando` | ciclo fora de ordem ignorado | falha | `::testa_ciclo_fora_de_ordem_ignora` | — |
| `GerenciadorComando` | persistência entre instâncias | comum | `::testa_persistencia_entre_instancias` | — |
| `AvaliadorAlarmes` | sem alarme para aquisição normal | comum | `autorais_alarmes::testa_sem_alarme` | — |
| `AvaliadorAlarmes` | fronteira 20.0 vs 19.999 | fronteira | `::testa_fronteira_nivel_baixo` | — |
| `AvaliadorAlarmes` | fronteira 85.0 vs 85.001 | fronteira | `::testa_fronteira_nivel_alto` | — |
| `AvaliadorAlarmes` | fronteira 40.0 vs 40.001 | fronteira | `::testa_fronteira_temperatura` | — |
| `AvaliadorAlarmes` | comando inválido e atuação expirada | falha | `::testa_erro_comando`, `::testa_atuacao_expirada` | — |
| `AvaliadorAlarmes` | múltiplos simultâneos | comum | `::testa_multiplos` | — |
| `AvaliadorAlarmes` | leitura em falha não dispara | falha | `::testa_leitura_falha_nao_dispara` | — |

### 6.2 Python — testes autorais

| Objeto / método | Comportamento | Caso | Teste | Lacuna |
|---|---|---|---|---|
| `leitor_telemetria.carregar` | telemetria válida -> ok, idade calculada | comum | `autorais_leitor_telemetria::test_caso_comum` | — |
| `carregar` | idade > limiar -> obsoleta | fronteira | `::test_idade_obsoleta_acima_do_limiar` | — |
| `carregar` | arquivo ausente | falha | `::test_arquivo_ausente` | — |
| `carregar` | JSON inválido | falha | `::test_json_invalido` | — |
| `carregar` | campo ausente | falha | `::test_campo_ausente` | — |
| `carregar` | timestamp inválido | falha | `::test_timestamp_invalido` | — |
| `carregar` | alarmes repassados | comum | `::test_alarmes_repassados` | — |
| `carregar` | timestamp futuro -> idade 0 (não negativa) | fronteira | `::test_timestamp_futuro_nao_gera_idade_negativa` | — |
| `RepositorioHistorico.registrar` | insere, consulta devolve linha | comum | `autorais_repositorio_historico::test_caso_comum` | — |
| `registrar` | mesmo `(sessao, ciclo)` não duplica | fronteira | `::test_dedup_por_sessao_ciclo` | — |
| `registrar` | ciclos diferentes aceitos | comum | `::test_ciclos_diferentes_sao_aceitos` | — |
| `registrar` | sessões diferentes, mesmo ciclo | fronteira | `::test_sessoes_diferentes_mesmo_ciclo` | — |
| `registrar` | alarmes serializados e recuperados | comum | `::test_alarmes_json_roundtrip` | — |
| `registrar` | leitura em falha armazena NULL | falha | `::test_leitura_falha_armazena_none` | — |
| `consultar` | vazio | fronteira | `::test_consulta_vazia` | — |
| `consultar` | limite respeitado | fronteira | `::test_limite_respeitado` | — |
| `exportador_csv.exportar` | cabeçalho + linha | comum | `autorais_exportador_csv::test_caso_comum` | — |
| `exportar` | vazio -> só cabeçalho | fronteira | `::test_vazio_so_cabecalho` | — |
| `exportar` | None vira campo vazio | fronteira | `::test_nivel_none_vira_vazio` | — |
| `exportar` | alarmes concatenados | comum | `::test_alarmes_concatenados` | — |
| `exportar` | múltiplas linhas | comum | `::test_multiplas_linhas` | — |
| `apresentacao.tabela_leituras` | preserva tag, valor, status | comum | `autorais_apresentacao::test_tabela_leituras` | — |
| `apresentacao.tabela_atuacao` | bomba e aquecedor | comum | `::test_tabela_atuacao` | — |
| `apresentacao.tabela_comando` | ultimo_comando, erro, motivo | comum | `::test_tabela_comando` | — |
| `apresentacao.tabela_alarmes` | código e severidade | comum | `::test_tabela_alarmes` | — |
| `apresentacao.diagnostico` | atual, obsoleto, sem idade | comum/fronteira | `::test_diagnostico_*` | — |
| `apresentacao.series_para_grafico` | ordenação por `(sessao, ciclo)` | comum | `::test_series_para_grafico_ordena` | — |
| `series_para_grafico` | vazio | fronteira | `::test_series_vazias` | — |
| `app.py` (AppTest) | tabela exibe valor real de telemetria | comum | `test_supervisor::test_apresenta_leitura_do_controlador` | ramos de UI não cobertos (Streamlit) |
| `app.py` (AppTest) | ausência e JSON inválido mostram aviso/erro | falha | `test_supervisor::test_ausencia_e_json_invalido_sao_visiveis` | idem |

### 6.3 Lacunas conhecidas

- **`app.py` linhas 30–31, 61–64, 89, 99, 109** — ramos do Streamlit que dependem de interação humana (clique em botão, troca de aba, ausência de histórico). Não são exercitados pelo `AppTest` e não justificam teste artificial; são comportamento visual verificável na demonstração.
- **`json.hpp`** — não medido, código de terceiros em `vendor/`.
- **`planta/simulador.py`** — código fornecido; a cobertura dele não é evidência de teste autoral.

## 7. Cobertura e lacunas justificadas

Resultado de `make cobertura ETAPA=03 PYTHON=.venv/bin/python`:

| Linguagem | Medida | Cobertura | Base |
|---|---|---|---|
| C++ (autoral) | linhas | 86,2 % (432/501) | `controlador/` exceto `vendor/` |
| C++ (autoral) | funções | 98,5 % (65/66) | idem |
| C++ (autoral) | ramos | 47,5 % (578/1216) | idem |
| Python (autorais + app) | linhas | 91 % (319/341) | exclui testes, `exemplos/`, `.venv`, `build` |

Relatórios HTML em `build/relatorios/cpp/index.html` e
`build/relatorios/python/index.html`; resumos JSON nas mesmas pastas.

### 7.1 Por que a métrica mudou de 53,2 % para 86,2 %

A primeira medição incluía `controlador/include/json.hpp` (24 mil linhas,
biblioteca de terceiros). O `gcovr` só exclui `vendor/` e `third_party/`;
com o header em `include/`, ele era contado como código autoral. Mover
para `controlador/vendor/json.hpp` foi o ajuste — não mudou uma linha
de código nosso, só a pasta. A comparação honesta é:

- com a biblioteca no relatório: 53,2 % em 3801 linhas;
- sem a biblioteca: 86,2 % em 501 linhas.

Ambos os números estão registrados aqui; o segundo é o que representa o
trabalho autoral.

### 7.2 Lacunas justificadas

- **Ramos C++ (47,5 %)** — a maior parte dos ramos não executados vem
  dos `try/catch` gerados pelo compilador em torno dos value objects.
  Cada `throw` cria um ramo que só é exercitado quando a exceção
  realmente ocorre; os testes autorais exercitam as exceções, mas o
  compilador gera ramos adicionais para o caminho de desenrolamento.
  Os arquivos com maior cobertura de ramos são `avaliador_alarmes.hpp`
  e `gerenciador_comando.hpp`, justamente os que concentram as regras
  de decisão.
- **`app.py` (linhas 30–31, 61–64, 89, 99, 109)** — ramos do Streamlit
  que dependem de clique em botão, ausência de histórico ou troca de
  aba. Não são exercitáveis pelo `AppTest` sem simular interação; são
  verificados na demonstração.
- **`planta/simulador.py` (95 %)** — código fornecido; a cobertura dele
  não é evidência de teste autoral e não deve ser usada como métrica da
  equipe.
- **`leitor_telemetria.py` (80 %)** — as linhas 38, 44, 46, 48, 52, 54,
  56 e 71–72 cobrem ramos de erro que já são testados indiretamente
  pelos testes de arquivo ausente e JSON inválido; a linha 84 (retorno
  após `_validar`) é o caminho nominal exercitado pelo `app.py`.

### 7.3 O que a cobertura não prova

Cobertura mede execução de linha, não correção de resultado. Um teste
sem `assert` aumenta a cobertura e não verifica nada. Por isso a matriz
da seção 6 lista o comportamento esperado de cada teste, e a defesa
mostra o teste rodando. O percentual não é meta; é evidência auxiliar.

## 8. Como reproduzir

Comandos reproduzíveis em ambiente limpo (Linux, WSL ou equivalente).
Testado em Ubuntu 25.10 (WSL2), g++ 14, Python 3.14, GNU Make.

### 8.1 Dependências do sistema

- `g++` com C++17 (`-std=c++17 -Wall -Wextra -Werror -pedantic`).
- `python3` 3.12 ou superior com `venv`.
- `make`, `git`.

Em Debian/Ubuntu: `sudo apt install build-essential python3-venv python3-pip make git`.

### 8.2 Dependências C++

`nlohmann/json` versão 3.11.3, header único, **vendorizado** em
`controlador/vendor/json.hpp`. Não requer instalação no sistema; o
`Makefile` passa `-Icontrolador/vendor`. O arquivo está commitado no
repositório, então o build funciona offline.

### 8.3 Dependências Python

    python3 -m venv .venv
    .venv/bin/python -m pip install -r requirements-dev.txt

`requirements-dev.txt` puxa `streamlit>=1.41`, `coverage>=7.10` e
`gcovr>=8`. A planta isolada usa apenas a biblioteca padrão.

### 8.4 Compilar e executar os três processos

Três terminais, todos na raiz do fork. Terminal 1, planta (Ctrl+C encerra e cria nova sessão):

    make planta

Terminal 2, controlador com política padrão (nivel) em laço contínuo:

    make controlador

Terminal 3, supervisor:

    .venv/bin/python -m streamlit run supervisor/app.py --browser.gatherUsageStats=false

A planta grava `dados/planta.json` a cada ciclo (padrão: 1 s). O
controlador lê, valida, grava `dados/telemetria.json`, decide e grava
`dados/comando_planta.json`. O supervisor lê `telemetria.json`, persiste
em `dados/historico.db` e apresenta. Para alternar a política:

    ./build/controlador --dados dados --politica conservadora

### 8.5 Rodar testes e medir cobertura

    make test ETAPA=03 PYTHON=.venv/bin/python
    make cobertura ETAPA=03 PYTHON=.venv/bin/python

Saída esperada dos testes: `Resumo: PASSOU; 11 executaveis autorais C++
e 30 casos autorais Python.` Relatórios HTML de cobertura em
`build/relatorios/cpp/index.html` e `build/relatorios/python/index.html`.

### 8.6 Ciclo isolado (sem laço) e configurações

Para depuração ou demonstração controlada:

    python3 -m planta.simulador --dados dados --passos 3 --intervalo 0 --seed 7
    ./build/controlador --dados dados --uma-vez
    python3 tools/inspecionar.py --dados dados

Variáveis de ambiente:

- `POO_DADOS` — diretório de integração do supervisor (padrão: `dados`).
- `POO_IDADE_MAX` — limiar de obsolescência em segundos (padrão: `5`).

## 9. Limitações e trabalhos futuros

### 9.1 O que a entrega não faz

- **Sem TCP.** A comunicação é 100 % por arquivos JSON locais, que é a
  versão obrigatória. A extensão TCP (bônus de até 0,5 ponto) não foi
  implementada.
- **Sem comandos de operador pela tela.** A tela é somente leitura. Se o
  operador pudesse enviar comandos, eles teriam que passar pelo
  controlador (arquivo próprio), nunca escrever direto em
  `comando_planta.json`.
- **Sem autenticação, sem multiusuário.** Um único supervisor, local.
- **Sem garantia de aquisição sem perdas.** `planta.json` é snapshot; um
  supervisor lento pode pular ciclos. O histórico no SQLite registra o
  que foi visto, não o que existiu.
- **Sem alarme histórico.** Alarmes são avaliados por ciclo e publicados
  em `telemetria.json`; não há estado de “alarme reconhecido pelo
  operador” nem histerese.
- **Sem limite de tamanho no SQLite.** O histórico cresce
  indefinidamente; a consulta é limitada a 500 linhas por padrão, mas
  não há política de retenção.

### 9.2 O que ficaria como próximo incremento

- **TCP com enquadramento e reconexão.** Substituir a troca por arquivos
  por socket, preservando sessão/ciclo e o contrato de mensagens.
  Manter a versão por arquivo como fallback.
- **Comandos de operador com validação.** Arquivo próprio
  (`operador.json`), lido pelo controlador, com `id` e autenticação
  simples.
- **Histórico com retenção.** Rotação por número de ciclos ou por janela
  temporal; exportação em lote.
- **Alarme com histerese e reconhecimento.** Estado por código de
  alarme, com transição explícita entre ativo/reconhecido/resolvido.
- **Testes de integração ponta a ponta automatizados.** Hoje a
  integração é verificada por `test_controlador.py` e
  `test_supervisor.py` com dados sintéticos; um teste que sobe os três
  processos reais ficaria como evolução.

### 9.3 Riscos conhecidos

- **Timestamps em UTC.** O supervisor calcula a idade comparando com
  `datetime.now(timezone.utc)`. Se o sistema estiver com relógio errado,
  a idade fica errada — o limiar de 5 s mascara desvios pequenos, mas
  não desvios grandes.
- **Dependência do `gcovr` para cobertura C++.** Se a versão do `gcovr`
  ou do `g++` mudar, o relatório pode divergir. O README fixa
  `gcovr>=8,<9`.
- **`json.hpp` vendorizado.** Atualizar a biblioteca exige substituir o
  arquivo manualmente; não há `dependabot` nem verificação automática de
  versão.

## 10. Registro de uso de IA

O projeto usou IA (Claude, da Anthropic) como assistente de
desenvolvimento, em todas as etapas. O registro detalhado, com data,
pedido, o que foi aceito ou rejeitado, justificativa técnica e
validação, está em [`AI_LOG.md`](AI_LOG.md).

Resumo do que foi feito com assistência:

- **Arquitetura e modelagem.** Discussão das camadas (domínio,
  infraestrutura, aplicação), da separação entre controle e
  apresentação, e da escolha dos padrões. Cada decisão está justificada
  na seção 4 e foi validada por teste.
- **Implementação.** O código foi escrito com assistência, revisado
  linha a linha, compilado com `-Werror -pedantic` e coberto por testes
  autorais. Bugs encontrados durante o desenvolvimento foram corrigidos
  com base em falhas de teste reais (por exemplo, a expectativa errada
  no teste da `PoliticaConservadora`, corrigida após o teste acusar
  saturação em 100 em vez de 50).
- **Testes.** Os testes autorais foram projetados para casos comuns,
  fronteiras e falhas, e cada um verifica resultado, não apenas
  execução.
- **Documentação.** Este README, o UML e o roteiro de demonstração
  foram redigidos com assistência e revisados.

O que **não** foi delegado: a responsabilidade técnica. Todo o código
entregue é compreendido integralmente pelo autor, incluindo o que foi
gerado com assistência, e pode ser explicado e modificado na defesa
individual.

## 11. Divisão de trabalho

### 11.1 Modalidade

Trabalho **individual**, autorizado pelo docente, por ausência de dupla. A autorização está registrada por mensagem do
docente e arquivada junto a este projeto.

O enunciado prevê duplas; a entrega individual foi acordada com o
professor antes do início da etapa 04. O código das etapas 00 a 03 já
estava pronto e mergeado nesse momento, com CI verde em todas as PRs.

### 11.2 Histórico de contribuição

Todo o trabalho foi realizado pelo autor. O histórico completo está no
fork `tomtom090107-dev/poo-planta-controle`, com quatro PRs mergeadas
para a `main`:

| PR | Branch | Escopo | CI |
|---|---|---|---|
| #1 | `projeto/01-aquisicao` | domínio, infraestrutura, validador, publicador | verde |
| #2 | `projeto/02-controle` | Strategy, Command, estado persistido | verde |
| #3 | `projeto/03-supervisor` | alarmes, Streamlit, SQLite, CSV | verde |
| #4 | `projeto/04-entrega` | documentação, UML, AI_LOG, ensaio | verde |

Cada PR inclui objetivo, teste, resultado local, link da CI e
explicação do diff.

### 11.3 Sobre a revisão cruzada

O enunciado pede que cada integrante revise o código do colega. Como a
entrega é individual e autorizada, não houve revisão cruzada. Em
compensação, cada etapa passou por:

- revisão do próprio autor antes do commit;
- verificação automática via `make test` e `make cobertura` em cada PR;
- inspeção dos relatórios de cobertura com identificação das lacunas
  justificadas (seção 7).

A ausência de revisão cruzada foi tratada com o docente no momento da
autorização.
