"""Repositorio de historico em SQLite, deduplicado por (sessao, ciclo).

Este modulo nao importa Streamlit: e testavel isoladamente.
"""

from __future__ import annotations

import json
import sqlite3
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

SCHEMA = """
CREATE TABLE IF NOT EXISTS leituras (
    sessao TEXT NOT NULL,
    ciclo INTEGER NOT NULL,
    timestamp TEXT NOT NULL,
    nivel REAL,
    temperatura REAL,
    bomba REAL,
    aquecedor REAL,
    ultimo_comando INTEGER,
    erro_comando TEXT,
    motivo_seguro TEXT,
    alarmes_json TEXT NOT NULL,
    registrado_em TEXT NOT NULL,
    PRIMARY KEY (sessao, ciclo)
);
"""


@dataclass
class LinhaHistorico:
    sessao: str
    ciclo: int
    timestamp: str
    nivel: float | None
    temperatura: float | None
    bomba: float
    aquecedor: float
    ultimo_comando: int
    erro_comando: str | None
    motivo_seguro: str | None
    alarmes: list[dict[str, Any]]


def _extrair_grandeza(telemetria: dict[str, Any], tipo: str) -> float | None:
    for leitura in telemetria.get("leituras", []):
        if leitura.get("tipo") == tipo:
            valor = leitura.get("valor")
            return float(valor) if isinstance(valor, (int, float)) else None
    return None


def linha_de_telemetria(telemetria: dict[str, Any]) -> LinhaHistorico:
    at = telemetria.get("atuadores", {})
    return LinhaHistorico(
        sessao=telemetria["sessao"],
        ciclo=int(telemetria["ciclo"]),
        timestamp=telemetria["timestamp"],
        nivel=_extrair_grandeza(telemetria, "nivel"),
        temperatura=_extrair_grandeza(telemetria, "temperatura"),
        bomba=float(at.get("bomba", 0.0)),
        aquecedor=float(at.get("aquecedor", 0.0)),
        ultimo_comando=int(telemetria.get("ultimo_comando", 0)),
        erro_comando=telemetria.get("erro_comando"),
        motivo_seguro=telemetria.get("motivo_seguro"),
        alarmes=list(telemetria.get("alarmes", [])),
    )


class RepositorioHistorico:
    def __init__(self, caminho: Path):
        self.caminho = Path(caminho)
        self.caminho.parent.mkdir(parents=True, exist_ok=True)
        self._con = sqlite3.connect(str(self.caminho))
        self._con.execute(SCHEMA)
        self._con.commit()

    def fechar(self) -> None:
        self._con.close()

    def registrar(self, telemetria: dict[str, Any]) -> bool:
        """Registra uma telemetria. Retorna True se inseriu, False se ja existia."""
        linha = linha_de_telemetria(telemetria)
        agora = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
        try:
            self._con.execute(
                "INSERT INTO leituras VALUES (?,?,?,?,?,?,?,?,?,?,?,?)",
                (linha.sessao, linha.ciclo, linha.timestamp, linha.nivel,
                 linha.temperatura, linha.bomba, linha.aquecedor,
                 linha.ultimo_comando, linha.erro_comando, linha.motivo_seguro,
                 json.dumps(linha.alarmes), agora),
            )
            self._con.commit()
            return True
        except sqlite3.IntegrityError:
            return False

    def consultar(self, limite: int = 500) -> list[LinhaHistorico]:
        cursor = self._con.execute(
            "SELECT sessao, ciclo, timestamp, nivel, temperatura, bomba, aquecedor,"
            " ultimo_comando, erro_comando, motivo_seguro, alarmes_json"
            " FROM leituras ORDER BY registrado_em DESC, ciclo DESC LIMIT ?",
            (limite,),
        )
        resultado: list[LinhaHistorico] = []
        for row in cursor.fetchall():
            resultado.append(LinhaHistorico(
                sessao=row[0], ciclo=row[1], timestamp=row[2],
                nivel=row[3], temperatura=row[4],
                bomba=row[5], aquecedor=row[6],
                ultimo_comando=row[7], erro_comando=row[8],
                motivo_seguro=row[9], alarmes=json.loads(row[10]),
            ))
        return resultado

    def total(self) -> int:
        return int(self._con.execute("SELECT COUNT(*) FROM leituras").fetchone()[0])
