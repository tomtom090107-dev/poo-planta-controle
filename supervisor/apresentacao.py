"""Funcoes puras de apresentacao. Nao importa Streamlit.

Recebem telemetria ja validada e devolvem estruturas simples
(listas/dicts) que o app.py traduz para widgets.
"""

from __future__ import annotations

from typing import Any

from supervisor.repositorio_historico import LinhaHistorico


def tabela_leituras(telemetria: dict[str, Any]) -> list[dict[str, Any]]:
    linhas = []
    for leitura in telemetria.get("leituras", []):
        valor = leitura.get("valor")
        linhas.append({
            "tag": leitura.get("tag", ""),
            "tipo": leitura.get("tipo", ""),
            "valor": "" if valor is None else valor,
            "unidade": leitura.get("unidade", ""),
            "status": leitura.get("status", ""),
        })
    return linhas


def tabela_atuacao(telemetria: dict[str, Any]) -> list[dict[str, Any]]:
    at = telemetria.get("atuadores", {}) or {}
    return [
        {"atuador": "bomba", "valor_observado": at.get("bomba", 0.0)},
        {"atuador": "aquecedor", "valor_observado": at.get("aquecedor", 0.0)},
    ]


def tabela_comando(telemetria: dict[str, Any]) -> list[dict[str, Any]]:
    return [{
        "ultimo_comando": telemetria.get("ultimo_comando", 0),
        "erro_comando": telemetria.get("erro_comando") or "",
        "motivo_seguro": telemetria.get("motivo_seguro") or "",
    }]


def tabela_alarmes(telemetria: dict[str, Any]) -> list[dict[str, Any]]:
    return [
        {
            "codigo": a.get("codigo", ""),
            "severidade": a.get("severidade", ""),
            "mensagem": a.get("mensagem", ""),
        }
        for a in telemetria.get("alarmes", [])
    ]


def diagnostico(idade_segundos: float | None, obsoleta: bool,
                limiar_segundos: float) -> dict[str, Any]:
    if idade_segundos is None:
        return {"nivel": "erro", "mensagem": "Sem idade disponivel"}
    texto = f"Aquisicao com {idade_segundos:.1f}s (limiar {limiar_segundos:.1f}s)"
    if obsoleta:
        return {"nivel": "aviso", "mensagem": "Dado antigo: " + texto}
    return {"nivel": "ok", "mensagem": "Dado atual: " + texto}


def series_para_grafico(linhas: list[LinhaHistorico]) -> dict[str, list]:
    ordenadas = sorted(linhas, key=lambda l: (l.sessao, l.ciclo))
    return {
        "rotulos": [f"{l.sessao[:6]}/{l.ciclo}" for l in ordenadas],
        "nivel": [l.nivel for l in ordenadas],
        "temperatura": [l.temperatura for l in ordenadas],
    }
