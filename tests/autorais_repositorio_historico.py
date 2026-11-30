"""Testes autorais do repositorio de historico SQLite."""

import tempfile
import unittest
from pathlib import Path

from supervisor.repositorio_historico import RepositorioHistorico


def telemetria(sessao="s1", ciclo=1, nivel=50.0, temperatura=25.0):
    return {
        "versao": 1,
        "sessao": sessao,
        "ciclo": ciclo,
        "timestamp": "2026-10-21T18:00:00Z",
        "leituras": [
            {"tag": "LT-01", "tipo": "nivel", "valor": nivel, "unidade": "%",
             "status": "operando"},
            {"tag": "TT-01", "tipo": "temperatura", "valor": temperatura,
             "unidade": "C", "status": "operando"},
        ],
        "atuadores": {"bomba": 10.0, "aquecedor": 20.0},
        "ultimo_comando": 5,
        "erro_comando": None,
        "motivo_seguro": None,
        "alarmes": [],
    }


class TestRepositorioHistorico(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.repo = RepositorioHistorico(Path(self.tmp.name) / "hist.db")
        self.addCleanup(self.repo.fechar)

    def test_caso_comum(self):
        self.assertTrue(self.repo.registrar(telemetria(ciclo=1)))
        self.assertEqual(self.repo.total(), 1)
        linhas = self.repo.consultar()
        self.assertEqual(len(linhas), 1)
        self.assertEqual(linhas[0].sessao, "s1")
        self.assertEqual(linhas[0].ciclo, 1)
        self.assertEqual(linhas[0].nivel, 50.0)
        self.assertEqual(linhas[0].temperatura, 25.0)
        self.assertEqual(linhas[0].bomba, 10.0)
        self.assertEqual(linhas[0].aquecedor, 20.0)

    def test_dedup_por_sessao_ciclo(self):
        self.assertTrue(self.repo.registrar(telemetria(ciclo=1)))
        self.assertFalse(self.repo.registrar(telemetria(ciclo=1, nivel=99.0)),
                         "mesmo (sessao, ciclo) nao deve duplicar")
        self.assertEqual(self.repo.total(), 1)
        linhas = self.repo.consultar()
        self.assertEqual(linhas[0].nivel, 50.0, "primeira insercao preservada")

    def test_ciclos_diferentes_sao_aceitos(self):
        self.assertTrue(self.repo.registrar(telemetria(ciclo=1)))
        self.assertTrue(self.repo.registrar(telemetria(ciclo=2)))
        self.assertEqual(self.repo.total(), 2)

    def test_sessoes_diferentes_mesmo_ciclo(self):
        self.assertTrue(self.repo.registrar(telemetria(sessao="s1", ciclo=1)))
        self.assertTrue(self.repo.registrar(telemetria(sessao="s2", ciclo=1)))
        self.assertEqual(self.repo.total(), 2)

    def test_alarmes_json_roundtrip(self):
        t = telemetria()
        t["alarmes"] = [
            {"codigo": "NIVEL_BAIXO", "mensagem": "x", "severidade": "aviso"},
        ]
        self.repo.registrar(t)
        linhas = self.repo.consultar()
        self.assertEqual(len(linhas[0].alarmes), 1)
        self.assertEqual(linhas[0].alarmes[0]["codigo"], "NIVEL_BAIXO")

    def test_leitura_falha_armazena_none(self):
        t = telemetria()
        t["leituras"][0]["valor"] = None
        t["leituras"][0]["status"] = "falha"
        self.repo.registrar(t)
        linhas = self.repo.consultar()
        self.assertIsNone(linhas[0].nivel)

    def test_consulta_vazia(self):
        self.assertEqual(self.repo.total(), 0)
        self.assertEqual(self.repo.consultar(), [])

    def test_limite_respeitado(self):
        for i in range(1, 6):
            self.repo.registrar(telemetria(ciclo=i))
        self.assertEqual(len(self.repo.consultar(limite=3)), 3)


if __name__ == "__main__":
    unittest.main()
