"""Testes autorais das funcoes puras de apresentacao."""

import unittest

from supervisor.apresentacao import (
    diagnostico,
    series_para_grafico,
    tabela_alarmes,
    tabela_atuacao,
    tabela_comando,
    tabela_leituras,
)
from supervisor.repositorio_historico import LinhaHistorico


def telemetria():
    return {
        "versao": 1, "sessao": "s1", "ciclo": 3,
        "timestamp": "2026-10-21T18:00:00Z",
        "leituras": [
            {"tag": "LT-01", "tipo": "nivel", "valor": 48.5, "unidade": "%",
             "status": "operando"},
            {"tag": "TT-01", "tipo": "temperatura", "valor": None, "unidade": "C",
             "status": "falha"},
        ],
        "atuadores": {"bomba": 10.0, "aquecedor": 20.0},
        "ultimo_comando": 2,
        "erro_comando": "x",
        "motivo_seguro": None,
        "alarmes": [
            {"codigo": "NIVEL_BAIXO", "mensagem": "y", "severidade": "aviso"},
        ],
    }


def linha(ciclo, nivel, temperatura):
    return LinhaHistorico(
        sessao="s1", ciclo=ciclo, timestamp="2026-10-21T18:00:00Z",
        nivel=nivel, temperatura=temperatura, bomba=10.0, aquecedor=20.0,
        ultimo_comando=1, erro_comando=None, motivo_seguro=None, alarmes=[],
    )


class TestApresentacao(unittest.TestCase):
    def test_tabela_leituras(self):
        t = tabela_leituras(telemetria())
        self.assertEqual(len(t), 2)
        self.assertEqual(t[0]["tag"], "LT-01")
        self.assertEqual(t[0]["valor"], 48.5)
        self.assertEqual(t[1]["valor"], "")
        self.assertEqual(t[1]["status"], "falha")

    def test_tabela_atuacao(self):
        t = tabela_atuacao(telemetria())
        self.assertEqual(len(t), 2)
        self.assertEqual(t[0]["atuador"], "bomba")
        self.assertEqual(t[0]["valor_observado"], 10.0)

    def test_tabela_comando(self):
        t = tabela_comando(telemetria())
        self.assertEqual(len(t), 1)
        self.assertEqual(t[0]["ultimo_comando"], 2)
        self.assertEqual(t[0]["erro_comando"], "x")
        self.assertEqual(t[0]["motivo_seguro"], "")

    def test_tabela_alarmes(self):
        t = tabela_alarmes(telemetria())
        self.assertEqual(len(t), 1)
        self.assertEqual(t[0]["codigo"], "NIVEL_BAIXO")
        self.assertEqual(t[0]["severidade"], "aviso")

    def test_diagnostico_atual(self):
        d = diagnostico(1.5, False, 5.0)
        self.assertEqual(d["nivel"], "ok")
        self.assertIn("1.5", d["mensagem"])

    def test_diagnostico_obsoleto(self):
        d = diagnostico(10.0, True, 5.0)
        self.assertEqual(d["nivel"], "aviso")
        self.assertIn("antigo", d["mensagem"])

    def test_diagnostico_sem_idade(self):
        d = diagnostico(None, False, 5.0)
        self.assertEqual(d["nivel"], "erro")

    def test_series_para_grafico_ordena(self):
        linhas = [linha(2, 60.0, 26.0), linha(1, 50.0, 25.0)]
        s = series_para_grafico(linhas)
        self.assertEqual(s["nivel"], [50.0, 60.0])
        self.assertEqual(s["temperatura"], [25.0, 26.0])
        self.assertEqual(len(s["rotulos"]), 2)

    def test_series_vazias(self):
        s = series_para_grafico([])
        self.assertEqual(s["nivel"], [])
        self.assertEqual(s["rotulos"], [])


if __name__ == "__main__":
    unittest.main()
