"""Testes autorais do leitor de telemetria (unittest)."""

import json
import tempfile
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path

from supervisor.leitor_telemetria import carregar

AGORA = datetime(2026, 10, 21, 18, 0, 10, tzinfo=timezone.utc)


def telemetria_valida(timestamp="2026-10-21T18:00:00Z"):
    return {
        "versao": 1,
        "sessao": "s1",
        "ciclo": 3,
        "timestamp": timestamp,
        "leituras": [
            {"tag": "LT-01", "tipo": "nivel", "valor": 48.5, "unidade": "%",
             "status": "operando"},
            {"tag": "TT-01", "tipo": "temperatura", "valor": 26.2, "unidade": "C",
             "status": "operando"},
        ],
        "atuadores": {"bomba": 10.0, "aquecedor": 20.0},
        "ultimo_comando": 2,
        "erro_comando": None,
        "motivo_seguro": None,
        "alarmes": [],
    }


class TestLeitorTelemetria(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dados = Path(self.tmp.name)

    def gravar(self, conteudo):
        (self.dados / "telemetria.json").write_text(conteudo, encoding="utf-8")

    def test_caso_comum(self):
        self.gravar(json.dumps(telemetria_valida()))
        r = carregar(self.dados, limiar_idade_segundos=15.0, agora=AGORA)
        self.assertTrue(r.ok)
        self.assertEqual(r.telemetria["sessao"], "s1")
        self.assertEqual(r.telemetria["ciclo"], 3)
        self.assertAlmostEqual(r.idade_segundos, 10.0, places=3)
        self.assertFalse(r.obsoleta)

    def test_idade_obsoleta_acima_do_limiar(self):
        self.gravar(json.dumps(telemetria_valida()))
        r = carregar(self.dados, limiar_idade_segundos=5.0, agora=AGORA)
        self.assertTrue(r.obsoleta)

    def test_arquivo_ausente(self):
        r = carregar(self.dados, agora=AGORA)
        self.assertFalse(r.ok)
        self.assertIn("ausente", r.erro)

    def test_json_invalido(self):
        self.gravar("{")
        r = carregar(self.dados, agora=AGORA)
        self.assertFalse(r.ok)
        self.assertIn("JSON", r.erro)

    def test_campo_ausente(self):
        t = telemetria_valida()
        del t["alarmes"]
        self.gravar(json.dumps(t))
        r = carregar(self.dados, agora=AGORA)
        self.assertFalse(r.ok)
        self.assertIn("alarmes", r.erro)

    def test_timestamp_invalido(self):
        self.gravar(json.dumps(telemetria_valida(timestamp="nao-eh-data")))
        r = carregar(self.dados, agora=AGORA)
        self.assertFalse(r.ok)

    def test_alarmes_repassados(self):
        t = telemetria_valida()
        t["alarmes"] = [
            {"codigo": "NIVEL_BAIXO", "mensagem": "x", "severidade": "aviso"},
        ]
        self.gravar(json.dumps(t))
        r = carregar(self.dados, agora=AGORA)
        self.assertEqual(len(r.alarmes), 1)
        self.assertEqual(r.alarmes[0]["codigo"], "NIVEL_BAIXO")

    def test_timestamp_futuro_nao_gera_idade_negativa(self):
        futuro = (AGORA + timedelta(seconds=30)).strftime("%Y-%m-%dT%H:%M:%SZ")
        self.gravar(json.dumps(telemetria_valida(timestamp=futuro)))
        r = carregar(self.dados, limiar_idade_segundos=15.0, agora=AGORA)
        self.assertTrue(r.ok)
        self.assertEqual(r.idade_segundos, 0.0)


if __name__ == "__main__":
    unittest.main()
