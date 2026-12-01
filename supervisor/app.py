"""Supervisor Streamlit: apresenta telemetria do controlador C++.

Nao escreve na planta. Consome apenas telemetria.json.
Persiste historico em SQLite, deduplicado por (sessao, ciclo).
"""

from __future__ import annotations

import os
from pathlib import Path

import streamlit as st

from supervisor.apresentacao import (
    diagnostico,
    series_para_grafico,
    tabela_alarmes,
    tabela_atuacao,
    tabela_comando,
    tabela_leituras,
)
from supervisor.exportador_csv import exportar
from supervisor.leitor_telemetria import carregar
from supervisor.repositorio_historico import RepositorioHistorico


def _limiar_idade() -> float:
    try:
        return float(os.environ.get("POO_IDADE_MAX", "5"))
    except ValueError:
        return 5.0


def main() -> None:
    st.set_page_config(page_title="Supervisor da planta", layout="wide")
    dados = Path(os.environ.get("POO_DADOS", "dados"))
    st.title("Supervisor da planta didatica")
    st.caption(f"Diretorio de integracao: {dados}")

    limiar = _limiar_idade()
    resultado = carregar(dados, limiar_idade_segundos=limiar)

    if not resultado.ok:
        st.warning(f"Telemetria indisponivel: {resultado.erro}")
        st.stop()

    telemetria = resultado.telemetria
    assert telemetria is not None

    db = dados / "historico.db"
    repo = RepositorioHistorico(db)
    try:
        repo.registrar(telemetria)
        linhas = repo.consultar()
    finally:
        repo.fechar()

    diag = diagnostico(resultado.idade_segundos, resultado.obsoleta, limiar)
    if diag["nivel"] == "ok":
        st.success(diag["mensagem"])
    elif diag["nivel"] == "aviso":
        st.warning(diag["mensagem"])
    else:
        st.error(diag["mensagem"])

    col_a, col_b, col_c = st.columns(3)
    with col_a:
        st.metric("Sessao", str(telemetria.get("sessao", ""))[:8])
    with col_b:
        st.metric("Ciclo", telemetria.get("ciclo", 0))
    with col_c:
        idade = resultado.idade_segundos
        st.metric("Idade da aquisicao", f"{idade:.1f}s" if idade is not None else "-")

    st.subheader("Leituras")
    st.dataframe(tabela_leituras(telemetria), use_container_width=True)

    col1, col2 = st.columns(2)
    with col1:
        st.subheader("Atuacao observada")
        st.dataframe(tabela_atuacao(telemetria), use_container_width=True)
    with col2:
        st.subheader("Comando")
        st.dataframe(tabela_comando(telemetria), use_container_width=True)

    st.subheader("Alarmes")
    alarmes = tabela_alarmes(telemetria)
    if alarmes:
        st.dataframe(alarmes, use_container_width=True)
    else:
        st.info("Sem alarmes ativos.")

    st.subheader("Historico")
    series = series_para_grafico(linhas)
    if series["nivel"]:
        import pandas as pd
        df = pd.DataFrame(
            {"nivel": series["nivel"], "temperatura": series["temperatura"]},
            index=series["rotulos"],
        )
        st.line_chart(df)
    else:
        st.info("Sem historico ainda.")

    st.download_button(
        label="Exportar historico em CSV",
        data=exportar(linhas),
        file_name="historico.csv",
        mime="text/csv",
    )


if __name__ == "__main__":
    main()
