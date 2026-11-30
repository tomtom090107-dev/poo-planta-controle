"""Exportacao CSV do historico consultado.

Funcao pura: recebe as linhas ja consultadas e devolve o texto CSV.
Nao importa Streamlit nem acessa banco.
"""

from __future__ import annotations

import csv
import io
import json

from supervisor.repositorio_historico import LinhaHistorico

CABECALHO = [
    "sessao", "ciclo", "timestamp", "nivel", "temperatura",
    "bomba", "aquecedor", "ultimo_comando", "erro_comando",
    "motivo_seguro", "alarmes",
]


def _alarmes_texto(alarmes: list[dict]) -> str:
    if not alarmes:
        return ""
    return ";".join(a.get("codigo", "") for a in alarmes)


def exportar(linhas: list[LinhaHistorico]) -> str:
    buffer = io.StringIO()
    escritor = csv.writer(buffer, lineterminator="\n")
    escritor.writerow(CABECALHO)
    for linha in linhas:
        escritor.writerow([
            linha.sessao,
            linha.ciclo,
            linha.timestamp,
            "" if linha.nivel is None else linha.nivel,
            "" if linha.temperatura is None else linha.temperatura,
            linha.bomba,
            linha.aquecedor,
            linha.ultimo_comando,
            linha.erro_comando or "",
            linha.motivo_seguro or "",
            _alarmes_texto(linha.alarmes),
        ])
    return buffer.getvalue()
