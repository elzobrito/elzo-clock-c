import importlib.machinery
import importlib.util
import json
import sys
from pathlib import Path

import pytest

SCRIPT = Path(__file__).with_name("eclock-sky")
SP = {"name": "São Paulo", "latitude": -23.5475, "longitude": -46.63611,
      "country": "Brasil", "country_code": "BR"}
PT = {"name": "São Paulo", "latitude": 39.955, "longitude": -8.36583,
      "country": "Portugal", "country_code": "PT"}


@pytest.fixture
def sky(tmp_path, monkeypatch):
    monkeypatch.setenv("XDG_CACHE_HOME", str(tmp_path))
    monkeypatch.setattr(sys, "dont_write_bytecode", True)
    loader = importlib.machinery.SourceFileLoader("eclock_sky", str(SCRIPT))
    module = importlib.util.module_from_spec(importlib.util.spec_from_loader("eclock_sky", loader))
    loader.exec_module(module)
    monkeypatch.setattr(module, "fetch", offline)
    return module


def offline(*_args, **_kwargs):
    raise OSError("sem rede")


def test_consulta_uma_vez_e_depois_funciona_offline(sky, monkeypatch, capsys):
    names = []
    monkeypatch.setattr(sky, "search", lambda name: names.append(name) or [PT, SP])
    assert sky.main(["São Paulo, SP, Brasil"]) == 0
    assert names == ["São Paulo, SP"]
    monkeypatch.setattr(sky, "search", offline)
    capsys.readouterr()
    assert sky.main(["sao paulo,  sp, BRASIL"]) == 0
    assert capsys.readouterr().out == "geo -23.55 -46.64\n"


def test_outra_cidade_nao_usa_o_cache_antigo(sky, monkeypatch, capsys):
    monkeypatch.setattr(sky, "search", lambda name: [SP])
    sky.main(["São Paulo"])
    monkeypatch.setattr(sky, "search", offline)
    capsys.readouterr()
    assert sky.main(["Recife, PE"]) == 1
    assert capsys.readouterr().out.startswith("erro:")


@pytest.mark.parametrize("text", ["", "{", "[]", json.dumps({"query": "sao paulo", "latitude": 999, "longitude": 0})])
def test_cache_invalido_e_ignorado(sky, monkeypatch, text):
    sky.cache_path().parent.mkdir(parents=True)
    sky.cache_path().write_text(text)
    assert sky.read_cache("São Paulo") is None


def test_cidade_inexistente_ou_vazia(sky, monkeypatch, capsys):
    monkeypatch.setattr(sky, "search", lambda name: [])
    assert sky.main(["Xyzzy"]) == 1
    assert sky.main([]) == 2
    assert not sky.cache_path().exists()


def current(cover=80, code=63, temperature=21.4):
    return {"current": {"cloud_cover": cover, "weather_code": code, "temperature_2m": temperature}}


def run(sky, capsys, *args):
    assert sky.main(["São Paulo", *args]) == 0
    return capsys.readouterr().out.splitlines()


def test_previsao_cache_e_validade(sky, monkeypatch, capsys):
    monkeypatch.setattr(sky, "search", lambda name: [SP])
    clock = [1_000_000]
    monkeypatch.setattr(sky.time, "time", lambda: clock[0])
    monkeypatch.setattr(sky, "fetch", lambda url, query: current())
    assert run(sky, capsys) == ["geo -23.55 -46.64", "weather 1000000 80 65 21.4"]
    monkeypatch.setattr(sky, "fetch", lambda url, query: current(cover=10, code=1))
    clock[0] += 300
    assert run(sky, capsys)[1] == "weather 1000000 80 65 21.4"  # ainda recente
    clock[0] += 600
    assert run(sky, capsys)[1] == "weather 1000900 10 0 21.4"
    monkeypatch.setattr(sky, "fetch", offline)
    clock[0] += 2 * 3600
    assert run(sky, capsys)[1] == "weather 1000900 10 0 21.4"  # sem rede
    clock[0] += 3600
    assert run(sky, capsys) == ["geo -23.55 -46.64"]  # vencida


@pytest.mark.parametrize("answer", [{}, {"current": None}, {"current": {"cloud_cover": "x"}},
                                    current(cover=None), current(temperature=float("nan"))])
def test_previsao_incompleta_e_ignorada(sky, monkeypatch, capsys, answer):
    monkeypatch.setattr(sky, "search", lambda name: [SP])
    monkeypatch.setattr(sky, "fetch", lambda url, query: answer)
    assert run(sky, capsys) == ["geo -23.55 -46.64"]


def test_sem_previsao_nao_consulta(sky, monkeypatch, capsys):
    monkeypatch.setattr(sky, "search", lambda name: [SP])
    monkeypatch.setattr(sky, "fetch", lambda url, query: pytest.fail("não deveria consultar"))
    assert run(sky, capsys, "--no-weather") == ["geo -23.55 -46.64"]
