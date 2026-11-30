"""Testes autorais do exportador CSV."""

import csv
import io
import unittest

from supervisor.exportador_csv import CABECALHO, exportar
from supervisor.repositorio_historico import LinhaHistorico


def linha(ciclo=1, nivel=50.0, temperatura=25.0, alarmes=None):
    return LinhaHistorico(
        sessao="s1", ciclo=ciclo, timestamp="2026-10-21T18:00:00Z",
        nivel=nivel, temperatura=temperatura, bomba=10.0, aquecedor=20.0,
        ultimo_comando=5, erro_comando=None, motivo_seguro=None,
        alarmes=alarmes or [],
    )


class TestExportadorCsv(unittest.TestCase):
    def test_caso_comum(self):
        texto = exportar([linha()])
        linhas = list(csv.reader(io.StringIO(texto)))
        self.assertEqual(linhas[0], CABECALHO)
        self.assertEqual(len(linhas), 2)
        self.assertEqual(linhas[1][0], "s1")
        self.assertEqual(linhas[1][1], "1")
        self.assertEqual(linhas[1][3], "50.0")

    def test_vazio_so_cabecalho(self):
        texto = exportar([])
        linhas = list(csv.reader(io.StringIO(texto)))
        self.assertEqual(len(linhas), 1)
        self.assertEqual(linhas[0], CABECALHO)

    def test_nivel_none_vira_vazio(self):
        texto = exportar([linha(nivel=None)])
        linhas = list(csv.reader(io.StringIO(texto)))
        self.assertEqual(linhas[1][3], "")

    def test_alarmes_concatenados(self):
        a = [{"codigo": "NIVEL_BAIXO"}, {"codigo": "TEMPERATURA_ALTA"}]
        texto = exportar([linha(alarmes=a)])
        linhas = list(csv.reader(io.StringIO(texto)))
        self.assertEqual(linhas[1][10], "NIVEL_BAIXO;TEMPERATURA_ALTA")

    def test_multiplas_linhas(self):
        texto = exportar([linha(ciclo=1), linha(ciclo=2), linha(ciclo=3)])
        linhas = list(csv.reader(io.StringIO(texto)))
        self.assertEqual(len(linhas), 4)
        self.assertEqual([l[1] for l in linhas[1:]], ["1", "2", "3"])


if __name__ == "__main__":
    unittest.main()
