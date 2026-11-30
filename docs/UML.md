# Diagrama de classes — entrega

Diagrama em PlantUML. Para renderizar: cole o conteúdo de um bloco em
<https://www.plantuml.com/plantuml/uml/> ou use a extensão PlantUML do VSCode.

## 1. Controlador C++

    @startuml
    skinparam classAttributeIconSize 0
    hide empty members

    package "dominio" {
      class Medicao {
        +tag: string
        +tipo: TipoMedicao
        +valor: optional<double>
        +unidade: string
        +status: StatusMedicao
        +operando(): bool
      }
      class Atuadores {
        +bomba: double
        +aquecedor: double
      }
      class Aquisicao {
        +versao: int
        +sessao: string
        +ciclo: int
        +timestamp: string
        +leituras: vector<Medicao>
        +atuadores: Atuadores
        +ultimo_comando: int
        +erro_comando: optional<string>
        +motivo_seguro: optional<string>
      }
      class Comando {
        +versao: int
        +sessao: string
        +id: int
        +atuadores: Atuadores
      }
      class EstadoControlador {
        +sessao: string
        +ultimo_ciclo: int
        +proximo_id: int
      }
      class Alarme {
        +codigo: string
        +mensagem: string
        +severidade: string
      }
      enum TipoMedicao
      enum StatusMedicao
    }

    Aquisicao "1" *-- "*" Medicao
    Aquisicao "1" *-- "1" Atuadores
    Comando "1" *-- "1" Atuadores
    Medicao --> TipoMedicao
    Medicao --> StatusMedicao
    @enduml

## 2. Aplicação C++ (serviços e padrões)

    @startuml
    skinparam classAttributeIconSize 0
    hide empty members

    interface Politica {
      +decidir(Aquisicao): Atuadores
      +nome(): string
    }
    class PoliticaNivel
    class PoliticaConservadora
    Politica <|.. PoliticaNivel
    Politica <|.. PoliticaConservadora

    class ValidadorAquisicao {
      +validar_texto(string): ResultadoValidacao
      +validar(json): ResultadoValidacao
    }
    class ResultadoValidacao {
      +aquisicao: optional<Aquisicao>
      +erro: string
      +ok(): bool
    }
    class PublicadorTelemetria {
      +publicar(Aquisicao, vector<Alarme>): void
    }
    class AvaliadorAlarmes {
      +avaliar(Aquisicao): vector<Alarme>
    }
    class RepositorioEstado {
      +carregar(): optional<EstadoControlador>
      +salvar(EstadoControlador): void
    }
    class GerenciadorComando {
      +processar(Aquisicao): bool
    }

    ValidadorAquisicao ..> ResultadoValidacao
    ValidadorAquisicao ..> Aquisicao
    PublicadorTelemetria ..> Aquisicao
    PublicadorTelemetria ..> Alarme
    AvaliadorAlarmes ..> Aquisicao
    AvaliadorAlarmes ..> Alarme
    RepositorioEstado ..> EstadoControlador
    GerenciadorComando --> Politica
    GerenciadorComando --> RepositorioEstado
    GerenciadorComando ..> Comando
    GerenciadorComando ..> Aquisicao
    @enduml

Notas de padrão:

- **Strategy:** `GerenciadorComando` conhece apenas `Politica`; `PoliticaNivel`
  e `PoliticaConservadora` são substituíveis.
- **Command:** `Comando` carrega `id` e é produzido por `GerenciadorComando`
  antes de ser publicado em `comando_planta.json`.
- **Repository:** `RepositorioEstado` isola o formato de
  `controlador_estado.json` das regras do gerenciador.

## 3. Supervisor Python

    @startuml
    skinparam classAttributeIconSize 0
    hide empty members

    class ResultadoLeitura {
      +telemetria: dict | None
      +erro: str | None
      +idade_segundos: float | None
      +obsoleta: bool
      +alarmes: list
    }
    class LeitorTelemetria {
      +carregar(dados, limiar, agora): ResultadoLeitura
    }
    class RepositorioHistorico {
      +registrar(telemetria): bool
      +consultar(limite): list<LinhaHistorico>
      +total(): int
    }
    class LinhaHistorico {
      +sessao: str
      +ciclo: int
      +nivel: float | None
      +temperatura: float | None
      +bomba: float
      +aquecedor: float
      +alarmes: list
    }
    class ExportadorCSV {
      +exportar(list<LinhaHistorico>): str
    }
    class Apresentacao {
      +tabela_leituras(telemetria)
      +tabela_atuacao(telemetria)
      +tabela_comando(telemetria)
      +tabela_alarmes(telemetria)
      +diagnostico(idade, obsoleta, limiar)
      +series_para_grafico(list)
    }
    class AppStreamlit {
      +main()
    }

    LeitorTelemetria ..> ResultadoLeitura
    RepositorioHistorico ..> LinhaHistorico
    ExportadorCSV ..> LinhaHistorico
    Apresentacao ..> LinhaHistorico
    AppStreamlit --> LeitorTelemetria
    AppStreamlit --> RepositorioHistorico
    AppStreamlit --> Apresentacao
    AppStreamlit --> ExportadorCSV
    @enduml

Notas:

- `AppStreamlit` é o único módulo que importa `streamlit`. Os quatro
  anteriores são testáveis isoladamente.
- `RepositorioHistorico` implementa **Repository**: a PK `(sessao, ciclo)`
  é a identidade do registro, e `INSERT` que colide com a PK retorna
  `False` (dedup por atualização de tela).

## 4. Sequência de um ciclo

    @startuml
    actor Operador
    participant "Planta" as P
    participant "Controlador" as C
    participant "Estado\n(controlador_estado.json)" as E
    participant "Supervisor" as S

    P -> P : passo()
    P -> P : grava planta.json
    C -> P : le planta.json
    C -> C : ValidadorAquisicao.validar
    alt invalido
      C --> Operador : exit != 0, telemetria intacta
    else valido
      C -> C : AvaliadorAlarmes.avaliar
      C -> S : grava telemetria.json
      C -> E : carrega estado
      alt mesmo (sessao, ciclo)
        C --> C : nao emite comando
      else ciclo novo
        C -> C : Politica.decidir
        C -> E : salva proximo_id
        C -> P : grava comando_planta.json
      end
      S -> S : carrega + registra SQLite
    end
    @enduml

Leitura: o supervisor **nunca** escreve em `planta.json` nem em
`comando_planta.json`; ele só consome `telemetria.json` e persiste
histórico.
