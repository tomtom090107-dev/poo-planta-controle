"""Leitura e validacao da telemetria produzida pelo controlador C++.

Este modulo nao importa Streamlit: e testavel isoladamente.
"""

from __future__ import annotations

import json
from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


@dataclass
class ResultadoLeitura:
    telemetria: dict[str, Any] | None = None
    erro: str | None = None
    idade_segundos: float | None = None
    obsoleta: bool = False
    alarmes: list[dict[str, Any]] = field(default_factory=list)

    @property
    def ok(self) -> bool:
        return self.telemetria is not None and self.erro is None


def _parse_timestamp(texto: str) -> datetime | None:
    try:
        return datetime.strptime(texto, "%Y-%m-%dT%H:%M:%SZ").replace(tzinfo=timezone.utc)
    except (TypeError, ValueError):
        return None


def _validar(telemetria: Any) -> str | None:
    """Retorna None se valida; string de erro caso contrario."""
    if not isinstance(telemetria, dict):
        return "raiz da telemetria nao e objeto"
    for chave in ("versao", "sessao", "ciclo", "timestamp", "leituras", "atuadores",
                  "ultimo_comando", "alarmes"):
        if chave not in telemetria:
            return f"campo ausente: {chave}"
    if telemetria["versao"] != 1:
        return "versao diferente de 1"
    if not isinstance(telemetria["sessao"], str) or not telemetria["sessao"]:
        return "sessao invalida"
    if not isinstance(telemetria["ciclo"], int) or telemetria["ciclo"] <= 0:
        return "ciclo invalido"
    if _parse_timestamp(telemetria["timestamp"]) is None:
        return "timestamp invalido"
    if not isinstance(telemetria["leituras"], list) or not telemetria["leituras"]:
        return "leituras invalidas"
    if not isinstance(telemetria["atuadores"], dict):
        return "atuadores invalidos"
    if not isinstance(telemetria["alarmes"], list):
        return "alarmes invalidos"
    return None


def carregar(dados: Path, limiar_idade_segundos: float = 5.0,
             agora: datetime | None = None) -> ResultadoLeitura:
    """Le telemetria.json e devolve dados validados + idade.

    O parametro ``agora`` permite injetar o instante em testes deterministicos.
    """
    caminho = Path(dados) / "telemetria.json"
    if not caminho.exists():
        return ResultadoLeitura(erro=f"telemetria ausente em {caminho}")
    try:
        texto = caminho.read_text(encoding="utf-8")
    except OSError as exc:
        return ResultadoLeitura(erro=f"falha de leitura: {exc}")
    try:
        telemetria = json.loads(texto)
    except json.JSONDecodeError as exc:
        return ResultadoLeitura(erro=f"JSON invalido: {exc}")

    erro = _validar(telemetria)
    if erro is not None:
        return ResultadoLeitura(erro=erro)

    instante = _parse_timestamp(telemetria["timestamp"])
    if instante is None:
        return ResultadoLeitura(erro="timestamp invalido apos validacao")
    referencia = agora or datetime.now(timezone.utc)
    idade = max(0.0, (referencia - instante).total_seconds())
    alarmes = list(telemetria.get("alarmes", []))
    return ResultadoLeitura(
        telemetria=telemetria,
        idade_segundos=idade,
        obsoleta=idade > limiar_idade_segundos,
        alarmes=alarmes,
    )
